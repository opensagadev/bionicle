// from matohero src/game/gameai.cpp
#include "nu2api/nucore/nutypes.h"
#include <stddef.h>

extern "C" {
#include "gameapi/ai/aisys/aisys.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/numath/nuvu0.h"
#include "nu2api/nu3d/nuqfnt.h"
#include "nu2api/nucore/nulist.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/gamelib/gcutscn.h"
#include "nu2api/nu3d/nuhgobj.h"
#include "nu2api/nucore/folded.h"
#include <string.h>
#include <stdio.h>
}
#define AIMESSAGE AIMESSAGE_s
#define AIAREA AIAREA_s
#include "game/creature.h"
#include "game/creaturemgr.h"
#include "game/lev.h"
#include "game/gamesys.h"
#include "game/profile.h"
#include "game/player.h"
#include "game/support.h"
#include "gameapi/charsys/charbase.h"
#include "game/cutscn.h"
#include "game/levelmgr.h"
#include "game/gameai.h"
#include "game/terrchar.h"
#undef AIMESSAGE
#undef AIAREA

extern "C" {
    extern float default_path_node_radius;
    extern float default_path_heighttol;
    extern unsigned char default_activate_difficulty;
    extern char default_min_n_respawns;
    extern char default_max_n_respawns;
    extern float default_min_t_respawn;
    extern float default_max_t_respawn;
    extern float ai_moveradius;
    extern float DAT_00609288;
    extern float DAT_0060929c;
}

extern Profile TheProfile;
extern CreatureData CData;
extern NUQFNT *DAT_006524f0;
void DbgPrint(int x, int y, int z, unsigned int colour, char *fmt, ...);
extern char *DAT_006509e8; /* the level's data (leveldata_s) */
extern LevelManager *DAT_006517c0;
#define LEV ((leveldata_s *)DAT_006509e8)

int GameAI::RemapCreatureId(int Id) {
    creaturedata_s *cd;
    if (Id >= 0 && (cd = CData.m_CData[Id]) != NULL && cd->DiffRemapIndxA >= 0 && LEV->CanIgnoreCreatureRemaps == 0) {
        creaturedata_s *remap =
            Game.CreatureDiffRemaps[Game.CreatureDiffLevels[TheProfile.CreatureDiffLev][cd->DiffRemapIndxA][cd->DiffRemapIndxB] +
                                    cd->DiffRemapIndxA * 6];
        if (remap != NULL) {
            Id = remap->id;
        }
    }
    return Id;
}

static __inline int LocalStrLen(char *str) {
    char *p = str;
    char *s1 = str + 1;
    char c;

    do {
        c = *p;
        p++;
    } while (c != '\0');
    return (int)(p - s1);
}

int GameAI::GetAllSplinePaths(char *name, BIOSPLINE **ppSplines, int maxsplines) {
    int i = 0;
    int nFound = 0;
    int len;

    len = strlen(name);
    if (maxsplines <= 0) {
        return 0;
    }
    if (NumAiSplines >= 0) {
        do {
            if (AiSplines[i] != NULL && NuStrNICmp(AiSplines[i]->Name, name, len) == 0) {
                nFound++;
                *ppSplines++ = AiSplines[i];
                maxsplines--;
                if (maxsplines <= 0) {
                    break;
                }
            }
            i++;
        } while (i <= NumAiSplines);
    }
    return nFound;
}

int GameAI::AssignSplinePath(Creature *cr, char *name, float range) {
    float nearest_distsqr = 3.4028235e+38f;
    int nearest_spline = -1;
    float rangesqr = range * range;
    VuVec v = cr->GetFootPos();
    int i = 0;

    if (0 < NumAiSplines) {
        do {
            if (cr->aispline != AiSplines[i] && (name == NULL || NuStrIStr(AiSplines[i]->Name, name) != NULL)) {
                VuVec dv = v - *AiSplines[i]->Points;
                float d = dv.x * dv.x + dv.y * dv.y + dv.z * dv.z;
                if (d < rangesqr && d < nearest_distsqr) {
                    nearest_distsqr = d;
                    nearest_spline = i;
                }
            }
            i++;
        } while (i < NumAiSplines);
        if (nearest_spline >= 0) {
            cr->aispline = AiSplines[nearest_spline];
            goto done;
        }
    }
    cr->aispline = NULL;
done:
    return cr->aispline != NULL;
}

creaturedata_s *GameAI::FindAIByName(char *name) {
    AISYS_s *sys = aisys;
    int i;

    if (sys != NULL) {
        for (i = 0; i < sys->ncreatures; i++) {
            AICREATURE_s *c = &sys->creatures[i];
            if (c->aitype != 0xff && NuStrICmp(name, c->name) == 0) {
                return CData.GetCData(c->aitype);
            }
            sys = aisys;
        }
    }
    return NULL;
}

void GameAI::FindDamageAreas() {
    int i;
    int j;

    for (i = 0; i < aisys->nareas; i++) {
        if (NuStrIStr(aisys->areas[i].name, "Damage") != NULL) {
            aisys->areas[i].flags |= 8;
            for (j = 0; j < NuStrLen(aisys->areas[i].name); j++) {
                if (aisys->areas[i].name[j] == '>') {
                    if (-1 < j) {
                        aisys->areas[i].pad = NuAToI(&aisys->areas[i].name[j + 1]);
                        goto next;
                    }
                    break;
                }
            }
            aisys->areas[i].pad = 100;
        }
    next:;
    }
}

static int MessageDisplayX = 400;

static int MessageDisplayY = 50;
float DEFENDTIME = 4.0f;
float DROP_BACK_IN_TIME = 2.0f;
float OFFSCREEN_CATCHUP_TIME = 1.0f;

void GameAI::Display() {
    int dy;
    int x;
    int y;
    AIMESSAGE_s *pCurr;

    if (Game.GenFlags[0x3c] != 0) {
        NuQFntPushPrintMode(2);
        NuQFntPushCoordinateSystem((NUQFNT_CSMODE)1);
        NuQFntSet(DAT_006524f0);
        NuQFntSetScale(DAT_006524f0, 0.8f, 0.8f);
        NuQFntSetColour(DAT_006524f0, 0x80808080);
        dy = (int)NuQFntHeight(DAT_006524f0);
        x = MessageDisplayX;
        y = MessageDisplayY;
        pCurr = QueryAIMessage(aimessagesys, NULL);
        while (pCurr != NULL) {
            DbgPrint(x, y, 0, 0x40000000, "Message '%s' = %3.3f", pCurr->name, (double)pCurr->val);
            pCurr = QueryAIMessage(aimessagesys, pCurr);
            y += dy;
        }
        NuQFntSetScale(DAT_006524f0, 1.0f, 1.0f);
        NuQFntPopCoordinateSystem();
        NuQFntPopPrintMode();
    }
}

extern char *DAT_0064dc80;
extern float FRAMETIME;

static float GetCharacterGoalSpeed(APIOBJECT *apiobj) {
    Creature *c;

    if (apiobj != NULL && apiobj->ai != NULL) {
        c = (Creature *)apiobj->objptr;
        switch (apiobj->ai->speed) {
            case 0:
                return FRAMETIME * c->cdata->RUNSPEED;
            case 1:
                return FRAMETIME * c->cdata->WALKSPEED;
            case 2:
                return FRAMETIME * c->cdata->CHARGESPEED;
        }
    }
    return 0.0f;
}

static float GetViewRange(int id) {
    if (id == -1) {
        return 0.0f;
    }
    return CData.GetCData(id)->VIEWDISTANCE;
}

static float GetHearDistance(int id) {
    if (id == -1) {
        return 0.0f;
    }
    return CData.GetCData(id)->HEARDISTANCE;
}

static float GetMaxViewHeight(int id) {
    if (id == -1) {
        return 0.0f;
    }
    return CData.GetCData(id)->MAX_VIEWHEIGHT;
}

static float GetMinViewHeight(int id) {
    if (id == -1) {
        return 0.0f;
    }
    return CData.GetCData(id)->MIN_VIEWHEIGHT;
}

static int GameParamToFloat(AIPACKET *ai, AISCRIPTPROCESS *processor, char *param, float *value) {
    int found = 0;
    AIMESSAGE_s *message;

    if (DAT_0064dc80 != NULL) {
        message = QueryAIMessage(((GameAI *)DAT_0064dc80)->aimessagesys, NULL);
        while (message != NULL) {
            if (NuStrICmp(message->name, param) == 0) {
                *value = message->val;
                found = 1;
            }
            message = QueryAIMessage(((GameAI *)DAT_0064dc80)->aimessagesys, message);
        }
        if (found) {
            return found;
        }
    }
    if (ai != NULL && ai->apiobj != NULL && ai->apiobj->objptr != NULL) {
        return ((Creature *)ai->apiobj->objptr)->GetParam(param, value);
    }
    return found;
}

/* The API object inside a creature (PS2: Creature::apiobj). */
#define CREATURE_APIOBJ(cr) ((APIOBJECT *)((char *)(cr) + 0x28))
extern char *DAT_006c89f4;
extern float DAT_0069a9e8; /* the frame's time step (not FRAMETIME) */

int MidSpecialMove(AISYS_s *aisys, AIPACKET_s *ai, APIOBJECT_s *apiobj) {
    Creature *cr;
    int valid;

    cr = (Creature *)apiobj->objptr;
    cr->SpecialMoveTimer = cr->SpecialMoveTimer - DAT_0069a9e8;
    if (cr->SpecialMoveTimer < 0.0f) {
        cr->SpecialMoveTimer = 0.0f;
    }
    if (cr->ai_x218 != NULL) {
        if (ai->jumpmode == 5 && cr->ContextMove == 1) {
            ai->jumpmode = 0;
        }
        if (((AIPATHNODE *)cr->ai_x218)->on_platform == 0 || (((AIPATHNODE *)cr->ai_x218)->flags & 2) == 0) {
            valid = 0;
        } else {
            valid = 1;
            if ((AIPATH *)cr->ai_pathinfo[0] != NULL) {
                if ((((AIPATH *)cr->ai_pathinfo[0])->updatedpos[((AIPATHNODE *)cr->ai_x218 - ((AIPATH *)cr->ai_pathinfo[0])->nodes) / 8] &
                     (1 << (((AIPATHNODE *)cr->ai_x218 - ((AIPATH *)cr->ai_pathinfo[0])->nodes) % 8))) == 0) {
                    AIPathNodeUpdatePos(aisys, (AIPATH *)cr->ai_pathinfo[0], (AIPATHNODE *)cr->ai_x218);
                }
            }
            if (cr->ApiGround != 0 && CREATURE_APIOBJ(cr)->platform != -1 && DAT_006c89f4 != NULL) {
                if (NuSpecialGetInstanceix(&((AIPATHNODE *)cr->ai_x218)->platform) ==
                    *(i16 *)(*(char **)(DAT_006c89f4 + 0x68) + CREATURE_APIOBJ(cr)->platform * 0x6c + 0x4a)) {
                    valid = 0;
                }
            }
        }
        if (apiobj->stuck_time > 2.0f) {
            cr->ai_x218 = NULL;
        } else if (valid == 0 && cr->ai_insidenodeix == (AIPATHNODE *)cr->ai_x218 - ((AIPATH *)cr->ai_pathinfo[0])->nodes) {
            cr->ai_x218 = NULL;
        } else if (cr->ContextMove != 1 && CREATURE_APIOBJ(cr)->pos.y < ((AIPATHNODE *)cr->ai_x218)->miny) {
            cr->ai_x218 = NULL;
        }
        if (cr->ai_x218 != NULL) {
            cr->ai_goalp = *(NUVEC *)&((AIPATHNODE *)cr->ai_x218)->p;
            cr->ai_goalr = 0.0f;
            apiobj->push_priority |= 0x4000;
            return 1;
        }
    }
    cr->SpecialMoveState[0] = 0;
    cr->SpecialMoveState[1] = 0;
    return 0;
}

/* The locator groups the game always creates: each is a list of locator name prefixes (the
 * first names the group), and the group's index in AiLocatorGroupSys is stored back in id. */
struct LOCATORGROUPDEF {
    char **names;
    int id;
};

static VuVecData DAT_00600950 = {1.0f, 1.0f, 1.0f, 1.0f};
static char *LocatorGroupNames0[2] = {
    "Spawn",
    NULL,
};

static char *LocatorGroupNames1[3] = {
    "Attack",
    "Snipe",
    NULL,
};

static char *LocatorGroupNames2[2] = {
    "Cover",
    NULL,
};

static LOCATORGROUPDEF LocatorGroupDefs[4] = {
    {LocatorGroupNames0, 0},
    {LocatorGroupNames1, 0},
    {LocatorGroupNames2, 0},
    {NULL, 0},
};

__inline int AiLocatorGroup::AddLocator(AILOCATOR_s *locator) {
    if (locator != NULL && nlocators < 96) {
        locators[nlocators] = locator;
        assigned[nlocators] = NULL;
        nlocators++;
        return 1;
    }
    return 0;
}

AiLocatorGroup *AiLocatorGroupSys::CreateLocatorGroup(char *Name) {
    if (ngroups < 16) {
        NuStrNCpy(groups[ngroups].name, Name, 16);
        return &groups[ngroups++];
    }
    return NULL;
}

AiLocatorGroup *AiLocatorGroupSys::FindLocatorGroup(char *Name) {
    int i;

    for (i = 0; i < ngroups; i++) {
        if (NuStrICmp(groups[i].name, Name) == 0) {
            return &groups[i];
        }
    }
    return NULL;
}

void AiLocatorGroup::AddLocators(AISYS_s *aisys, char *Name) {
    int len = NuStrLen(Name);
    int i;

    for (i = 0; i < aisys->nlocators; i++) {
        if (nlocators >= 96) {
            return;
        }
        if (NuStrNICmp(Name, aisys->locators[i].name, len) == 0) {
            AddLocator(&aisys->locators[i]);
        }
    }
}

int AiLocatorGroupSys::GetLocatorGroupId(char *Name) {
    int i;
    int j;
    LOCATORGROUPDEF *def;

    for (i = 0; LocatorGroupDefs[i].names != NULL; i++) {
        def = &LocatorGroupDefs[i];
        j = 0;
        if (def->names[0] != NULL) {
            do {
                if (NuStrICmp(def->names[j], Name) == 0) {
                    return LocatorGroupDefs[i].id;
                }
                j++;
            } while (def->names[j] != NULL);
        }
    }
    return -1;
}

__inline AiLocatorGroup *AiLocatorGroupSys::GetLocatorGroup(int id) {
    return &groups[id];
}

void AiLocatorGroupSys::AddLocatorGroup(AISYS_s *aisys, char *Name, int always_create) {
    AILOCATOR_s *found[96];
    int i;
    int n = 0;
    int len;
    AiLocatorGroup *group;

    if (Name != NULL) {
        len = NuStrLen(Name);
        for (i = 0; i < aisys->nlocators; i++) {
            if (n >= 96) {
                break;
            }
            if (NuStrNICmp(Name, aisys->locators[i].name, len) == 0) {
                found[n] = &aisys->locators[i];
                n++;
            }
        }
        if (n != 0) {
            goto create;
        }
    }
    if (always_create == 0) {
        return;
    }
create:
    group = FindLocatorGroup(Name);
    if (group == NULL) {
        group = CreateLocatorGroup(Name);
        if (group == NULL) {
            return;
        }
    }
    for (i = 0; i < n; i++) {
        group->AddLocator(found[i]);
    }
}

AiLocatorGroup *AiLocatorGroupSys::GetLocatorGroup(char *Name) {
    AiLocatorGroup *group = FindLocatorGroup(Name);
    int id;

    if (group == NULL) {
        id = GetLocatorGroupId(Name);
        if (id >= 0) {
            group = GetLocatorGroup(id);
        }
    }
    if (group != NULL && group->nlocators == 0) {
        group = NULL;
    }
    return group;
}

void AiLocatorGroupSys::Reset(AISYS_s *aisys) {
    int i;
    int j;
    AiLocatorGroup *group;

    memset(this, 0, sizeof(*this) - 4);
    ngroups = 0;
    for (i = 0; LocatorGroupDefs[i].names != NULL; i++) {
        LocatorGroupDefs[i].id = ngroups;
        group = CreateLocatorGroup(LocatorGroupDefs[i].names[0]);
        for (j = 0; LocatorGroupDefs[i].names[j] != NULL; j++) {
            group->AddLocators(aisys, LocatorGroupDefs[i].names[j]);
        }
    }
}

/* The creature's APIOBJECT and AI packet (inside Creature; see gameaiscript.cpp). */
#define CREATURE_APIOBJ(cr) ((APIOBJECT *)((char *)(cr) + 0x28))
#define CREATURE_AI(cr) ((AIPACKET *)((char *)(cr) + 0xa8))

void AiLocatorGroup::AssignLocator(AISYS_s *aisys, Creature *cr, float min_range, float max_range, int player_range,
                                   float off_screen_radius, int los_check, int nofallback) {
    int nearest = -1;
    int nearest_close = -1;
    float maxsqr = 3.4028235e+38f;
    float minsqr = 0.0f;
    float close_dist = 0.0f;
    NUVEC *ref;
    NUVEC tmp;
    int i;
    float d;

    if (cr != NULL) {
        if (max_range > 0.0f) {
            maxsqr = max_range * max_range;
        }
        if (min_range > 0.0f) {
            minsqr = min_range * min_range;
        }
        if (player_range != 0) {
            ref = &aisys->player->pos;
        } else {
            ref = (NUVEC *)((char *)cr + 0x3c);
        }
        i = 0;
        if (0 < nlocators) {
            do {
                if (assigned[i] == NULL) {
                    if (CREATURE_AI(cr)->pathinfo.path == locators[i]->pathinfo.path) {
                        if (los_check == 0) {
                            goto check;
                        } else if (los_check == 1) {
                            if ((flags[i] & 2) != 0) {
                                goto check;
                            }
                        } else if (los_check == 2 && (flags[i] & 2) == 0) {
                        check:
                            if (off_screen_radius == 0.0f ||
                                NuCameraClipTestSphere(&locators[i]->pos, off_screen_radius, &numtx_identity) != 0) {
                                d = NuVecDistSqr(ref, &locators[i]->pos, &tmp);
                                if (d < maxsqr && d > minsqr) {
                                    maxsqr = d;
                                    nearest = i;
                                } else if (d <= minsqr && d > close_dist) {
                                    close_dist = d;
                                    nearest_close = i;
                                }
                            }
                        }
                    }
                } else if (assigned[i] == cr) {
                    assigned[i] = NULL;
                }
                i++;
            } while (i < nlocators);
            if (nearest == -1) {
                if (nearest_close == -1) {
                    return;
                }
                if (nofallback == 0) {
                    nearest = nearest_close;
                }
            }
            CREATURE_APIOBJ(cr)->ai->locator = locators[nearest];
            assigned[nearest] = cr;
        }
    }
}

void AiLocatorGroup::AssignRandomLocator(AISYS_s *aisys, Creature *cr, float min_range, float max_range, int player_range,
                                         float off_screen_radius, int los_check) {
    int i;
    float maxsqr = 3.4028235e+38f;
    float minsqr = 0.0f;
    NUVEC *ref;
    NUVEC tmp;
    int candidates[96];
    int ncandidates;
    int pick;
    float d;

    if (cr != NULL) {
        if (max_range > 0.0f) {
            maxsqr = max_range * max_range;
        }
        if (min_range > 0.0f) {
            minsqr = min_range * min_range;
        }
        if (player_range == 0 || aisys == NULL || aisys->player == NULL) {
            ref = (NUVEC *)((char *)cr + 0x3c);
        } else {
            ref = &aisys->player->pos;
        }
        i = 0;
        ncandidates = 0;
        if (0 < nlocators) {
            do {
                if (assigned[i] == NULL) {
                    if (CREATURE_AI(cr)->pathinfo.path == locators[i]->pathinfo.path) {
                        if (los_check == 0) {
                            goto check;
                        } else if (los_check == 1) {
                            if ((flags[i] & 2) != 0) {
                                goto check;
                            }
                        } else if (los_check == 2 && (flags[i] & 2) == 0) {
                        check:
                            if ((off_screen_radius == 0.0f ||
                                 NuCameraClipTestSphere(&locators[i]->pos, off_screen_radius, &numtx_identity) != 0) &&
                                (d = NuVecDistSqr(ref, &locators[i]->pos, &tmp), d <= maxsqr && d > minsqr)) {
                                candidates[ncandidates] = i;
                                ncandidates++;
                            }
                        }
                    }
                } else if (assigned[i] == cr) {
                    assigned[i] = NULL;
                }
                i++;
            } while (i < nlocators);
            if (ncandidates != 0) {
                pick = candidates[NuRandInt() % (unsigned int)ncandidates];
                CREATURE_APIOBJ(cr)->ai->locator = locators[pick];
                assigned[pick] = cr;
            }
        }
    }
}

void AiLocatorGroupSys::ReleaseLocator(Creature *cr) {
    int i;
    int j;

    for (i = 0; i < ngroups; i++) {
        for (j = 0; j < groups[i].nlocators; j++) {
            if (groups[i].assigned[j] == cr) {
                groups[i].assigned[j] = NULL;
            }
        }
    }
}

void AIPathCnxControlSysReset(AIPATHCNXCONTROLSYS_s *sys) {
    int i;

    if (sys != NULL) {
        memset(&sys->free_controllers, 0, sizeof(AIPATHCNXCONTROLLER));
        memset(&sys->used_controllers, 0, sizeof(AIPATHCNXCONTROLLER));
        memset(sys->controllers, 0, sys->ncontrollers * sizeof(AIPATHCNXCONTROLLER));
        for (i = 0; i < sys->ncontrollers; i++) {
            NuListAppend(&sys->free_controllers, &sys->controllers[i].lnk);
        }
    }
}

/* Takes a controller off the free list and puts it on the used one. */
#define AIPATHCNX_ALLOC(controller, sys)                                                                                                   \
    controller = (AIPATHCNXCONTROLLER_s *)NuListGetHead(&(sys)->free_controllers);                                                         \
    if (controller != NULL) {                                                                                                              \
        NuListRemove(&(sys)->free_controllers, &controller->lnk);                                                                          \
        NuListAppend(&(sys)->used_controllers, &controller->lnk);                                                                          \
    }

AIPATHCNXCONTROLLER_s *AIPathCnxControllerCreate(AIPATHCNXCONTROLSYS_s *sys, AISYS_s *aisys, AIPATH_s *path, char *fromnode, char *tonode,
                                                 char *objname, char *cutscenename) {
    int dir;
    AIPATHCNXCONTROLLER_s *controller = NULL;
    AIPATHCNX_s *cnx;
    SHOOTABLE *shootable;
    PUZZLE *puzzle;
    NUHSPECIAL sph;
    instNUGCUTSCENE *cutscene;

    if (sys != NULL && fromnode != NULL && tonode != NULL && (objname != NULL || cutscenename != NULL)) {
        if (cutscenename != NULL) {
            cnx = AIPAthFindPathCnx(aisys, path, fromnode, tonode, &dir);
            cutscene = theCutSceneManager->FindCutSceneInst(cutscenename);
            if (cnx != NULL && cutscene != NULL) {
                AIPATHCNX_ALLOC(controller, sys)
                if (controller != NULL) {
                    controller->cnx = cnx;
                    controller->dir = dir;
                    controller->cutscene = (struct instNUGCUTSCENE_s *)cutscene;
                }
            }
        } else {
            shootable = DAT_006517c0->FindShootableByName(objname);
            puzzle = DAT_006517c0->FindPuzzleByName(objname);
            GetAIMessage(((GameAI *)DAT_0064dc80)->aimessagesys, objname, NULL);
            cnx = AIPAthFindPathCnx(aisys, path, fromnode, tonode, &dir);
            if (cnx != NULL && shootable != NULL) {
                AIPATHCNX_ALLOC(controller, sys)
                if (controller != NULL) {
                    controller->cnx = cnx;
                    controller->dir = dir;
                    controller->shootable = shootable;
                }
            } else if (cnx != NULL && puzzle != NULL) {
                AIPATHCNX_ALLOC(controller, sys)
                if (controller != NULL) {
                    controller->cnx = cnx;
                    controller->dir = dir;
                    controller->puzzle = puzzle;
                }
            } else {
                NuSpecialFind(aisys->scene, &sph, objname, 1);
                cnx = AIPAthFindPathCnx(aisys, path, fromnode, tonode, &dir);
                if (cnx != NULL && NuSpecialExistsFn(&sph) != 0) {
                    AIPATHCNX_ALLOC(controller, sys)
                    if (controller != NULL) {
                        controller->cnx = cnx;
                        controller->dir = dir;
                        controller->hspecial = sph;
                    }
                }
            }
        }
    }
    return controller;
}

void AIPathCnxControllerSetOnRange(AIPATHCNXCONTROLLER_s *controller, int from, int to) {
    int nframes;
    int i;
    NUINSTANIM *anim;

    if (controller != NULL) {
        nframes = 1;
        if (controller->cutscene != NULL) {
            nframes = (int)controller->cutscene->cutscene->nframes;
        } else {
            anim = NuSpecialGetInstAnim(&controller->hspecial);
            if (anim != NULL) {
                nframes = (int)controller->hspecial.scene->instanimdata[anim->anim_ix]->time;
            }
        }
        if (nframes > 0x400) {
            nframes = 0x400;
        }
        if (from == -1) {
            from = nframes;
        }
        if (to == -1) {
            to = nframes;
        }
        if (from == -2) {
            from = nframes - 1;
        }
        if (to == -2) {
            to = nframes - 1;
        }
        if (from < 1) {
            from = 1;
        }
        if (to > nframes) {
            to = nframes;
        }
        to--;
        for (i = from - 1; i <= to; i++) {
            controller->bitfield[i % 32] |= 1 << (i / 32);
        }
    }
}

AIPATHCNXCONTROLSYS_s *AIPathCnxControlSysCreate(VARIPTR *buff, VARIPTR *endbuff, int ncontrollers) {
    AIPATHCNXCONTROLSYS_s *sys = (AIPATHCNXCONTROLSYS_s *)AISysBufferAlloc(buff, endbuff, sizeof(AIPATHCNXCONTROLSYS_s));

    if (sys != NULL) {
        memset(sys, 0, sizeof(AIPATHCNXCONTROLSYS_s));
        sys->controllers = (AIPATHCNXCONTROLLER_s *)AISysBufferAlloc(buff, endbuff, ncontrollers * sizeof(AIPATHCNXCONTROLLER_s));
        if (sys->controllers != NULL) {
            sys->ncontrollers = ncontrollers;
            AIPathCnxControlSysReset(sys);
        }
    }
    return sys;
}

void AIPathCnxControlSysUpdate(AIPATHCNXCONTROLSYS_s *sys) {
    AIPATHCNXCONTROLLER_s *c;
    int nframes;
    int frame;
    int bit;
    NUINSTANIM *anim;

    if (sys != NULL) {
        for (c = (AIPATHCNXCONTROLLER_s *)NuListGetHead(&sys->used_controllers); c != NULL;
             c = (AIPATHCNXCONTROLLER_s *)NuListGetNext(&sys->used_controllers, &c->lnk)) {
            if (c->cutscene != NULL) {
                nframes = (int)c->cutscene->cutscene->nframes;
                if (nframes > 0x400) {
                    nframes = 0x400;
                }
                frame = (int)((instNUGCUTSCENE *)c->cutscene)->cframe;
                if (frame < 1) {
                    frame = 1;
                } else if (frame > nframes) {
                    frame = nframes;
                }
                frame--;
                bit = (1 << (frame / 32)) & c->bitfield[frame % 32];
            test:
                if (bit != 0) {
                    goto on;
                }
                goto off;
            on:
                c->cnx->open = c->on_open;
                c->cnx->flags[c->dir] &= ~c->off_flags;
                c->cnx->flags[c->dir] |= c->on_flags;
                if (c->bothways) {
                    c->cnx->flags[~c->dir & 1] &= ~c->off_flags;
                    c->cnx->flags[~c->dir & 1] |= c->on_flags;
                }
            } else {
                if (c->puzzle != NULL) {
                    if (!((PUZZLE *)c->puzzle)->PuzzleSegment->Completed) {
                        goto on;
                    }
                } else if (c->shootable != NULL) {
                    bit = ((SHOOTABLE *)c->shootable)->Active;
                    goto test;
                } else if (c->message != NULL) {
                    if (c->message->val != 0.0f) {
                        goto on;
                    }
                } else if (!c->checkvisible || NuSpecialGetVisibilityFn(&c->hspecial) != 0) {
                    anim = NuSpecialGetInstAnim(&c->hspecial);
                    if (anim != NULL) {
                        nframes = (int)c->hspecial.scene->instanimdata[anim->anim_ix]->time;
                        if (nframes > 0x400) {
                            nframes = 0x400;
                        }
                        frame = (int)anim->ltime;
                        if (frame < 1) {
                            frame = 1;
                        } else if (frame > nframes) {
                            frame = nframes;
                        }
                    } else {
                        frame = 1;
                    }
                    frame--;
                    bit = (1 << (frame / 32)) & c->bitfield[frame % 32];
                    goto test;
                }
            off:
                c->cnx->open = c->off_open;
                c->cnx->flags[c->dir] &= ~c->on_flags;
                c->cnx->flags[c->dir] |= c->off_flags;
                if (c->bothways) {
                    c->cnx->flags[~c->dir & 1] &= ~c->on_flags;
                    c->cnx->flags[~c->dir & 1] |= c->off_flags;
                }
            }
        }
    }
}

static int CheckPosAIArea(AIAREA_s *area, NUVEC *pos) {
    NUVEC d;

    NuVecSub(&d, pos, &area->pos);
    NuVecRotateY(&d, &d, -area->roty);
    if (-area->size.x <= d.x && d.y >= -0.1f && -area->size.z <= d.z && d.x <= area->size.x && d.y <= area->size.y && d.z <= area->size.z) {
        return 1;
    }
    return 0;
}

void GameAI::CheckAIArea(AIAREA_s *area, int justplayer) {
    APIOBJECT *player;
    Creature *cr;

    area->checks = 0;
    area->flags &= ~7;
    player = aisys->player;
    if (player->dead == 0 && CheckPosAIArea(area, &player->pos)) {
        area->checks |= (u64)1 << player->objid;
        area->flags |= 1;
    }
    if (justplayer == 0) {
        for (cr = theCreatureManager->m_Creatures.head; cr != NULL; cr = cr->next) {
            if (cr->ApiDead == 0 && CheckPosAIArea(area, &cr->ApiPos)) {
                area->checks |= (u64)1 << *((unsigned char *)cr + 0x93);
                area->flags &= 8;
                if (area->flags != 0) {
                    cr->TargetDamage((int)((float)area->pad * FRAMETIME), 0, 0, NULL, 0, NULL);
                }
            }
        }
    }
}

/* The big callbacks of GameAISysInit, still stubs (src/stubs). */
struct EDCREATURE;
void GlobalCharacterRender(NUVEC *p, i16 roty, int id, int highlight, EDCREATURE *edcreat);
int PreparingForSpecialMove(AIPACKET_s *ai, APIOBJECT_s *apiobj, int ground);
int MidSpecialMove(AISYS_s *aisys, AIPACKET_s *ai, APIOBJECT_s *apiobj);
extern AICONDITIONDEF game_conditions[];
extern AIACTIONDEF game_actions[];

extern FPSPlayer *DAT_00652cbc;
extern VARIPTR *DAT_0064ecd0;
extern unsigned int DAT_0064eccc;

void GameAI::InitSplinePaths(VARIPTR *MemPtr, VARIPTR *MemEnd) {
    SPLINEHOLDER spath[64];
    SPLINEHOLDER aipath[64];
    int i;
    int bClose;
    int spathCount;
    int aipathCount;
    char *pC;

    spathCount = GenSplineFindAllBeg(*(NUGSCN **)(DAT_006509e8 + 0xc), "spath", spath, 64);
    aipathCount = GenSplineFindAllBeg(*(NUGSCN **)(DAT_006509e8 + 0xc), "aipath", aipath, 64);
    NumAiSplines = spathCount + aipathCount;
    AiSplines = (BIOSPLINE **)MemPtr->voidptr;
    MemPtr->intaddr += (spathCount + aipathCount) * 4;
    NumAiSplines = 0;
    for (i = 0; i < spathCount; i++) {
        bClose = 1;
        pC = NuStrRChr(spath[i].Name, '_');
        if (pC != NULL) {
            if (NuStrIStr(pC, "noclose") != NULL) {
                bClose = 0;
            }
            if (NuStrIStr(pC, "open") != NULL) {
                bClose = 0;
            }
        }
        AiSplines[NumAiSplines] = GenerateBioSpline(&spath[i], 0, bClose, 0, 0.0f, MemPtr, MemEnd);
        NumAiSplines++;
    }
    for (i = 0; i < aipathCount; i++) {
        bClose = 0;
        pC = NuStrRChr(aipath[i].Name, '_');
        if (pC != NULL && NuStrIStr(pC, "close") != NULL) {
            bClose = 1;
        }
        AiSplines[NumAiSplines] = GenerateBioSpline(&aipath[i], 0, bClose, 0, 0.0f, MemPtr, MemEnd);
        NumAiSplines++;
    }
}

GameAI::~GameAI() {
    DAT_0064dc80 = NULL;
}

void GameAI::LoadLevelData(leveldata_s *Lev, VARIPTR *Pntr, VARIPTR *End) {
    char *path;
    char *levname;

    path = NuStrIStr(LEV->Path, "levels");
    if (path != NULL) {
        path += 7;
    } else {
        path = LEV->Path;
    }
    ResetAIMessageSys(aimessagesys);
    if (Game.CmdLineLevel[0] != '\0') {
        levname = Game.CmdLineLevel;
    } else {
        levname = LEV->SceneName;
    }
    aisys = AISysLoad(DAT_0064ecd0, (VARIPTR *)&DAT_0064eccc, 0x20000, LEV->Scene, path, levname, "ai");
    FindDamageAreas();
    LocatorGroups = (AiLocatorGroupSys *)AISysBufferAlloc(Pntr, End, sizeof(AiLocatorGroupSys));
    aipathcnxcontrolsys = AIPathCnxControlSysCreate(DAT_0064ecd0, (VARIPTR *)&DAT_0064eccc, 0x40);
    if (theCutSceneManager != NULL) {
        theCutSceneManager->CheckProxies();
    }
}

void GameAI::BeginLevel(leveldata_s *Lev, VARIPTR *Pntr, VARIPTR *End) {
    Game.MemWatchStart("SplinePaths");
    InitSplinePaths(DAT_0064ecd0, (VARIPTR *)&DAT_0064eccc);
    Game.MemWatchStop();
    if (DAT_00652cbc != NULL) {
        aisys->player = (APIOBJECT_s *)((char *)DAT_00652cbc + 0x38);
    }
}

void GameAI::ExitLevel(leveldata_s *Lev, int Completed) {
    if (aisys != NULL) {
        aisys->player = NULL;
    }
}

void GameAI::Process(gamepad_s *GamePad, NUPAD **Pad) {
    GameAISysStartFrame(aisys);
    AIPathCnxControlSysUpdate(aipathcnxcontrolsys);
}

void GameAI::Reset() {
    GameAISysReset(aisys);
    ClearAIMessageSys(aimessagesys);
    DAT_006517c0->FindColSplineMessages();
    FindDamageAreas();
    AIScriptInitConditions(aisys);
}

void GameAI::GameAISysReset(AISYS_s *aisys) {
    char name[32];
    int i;

    if (aisys != NULL) {
        memset(processors, 0, sizeof(processors));
        memset(ai, 0, sizeof(ai));
        AISysSetLevelPath(aisys, NULL);
        nprocessors = 0;
        for (i = 0; i < 8; i++) {
            if (i != 0) {
                sprintf(name, "Level%d", i);
            } else {
                sprintf(name, "Level");
            }
            if (AIScriptFind(aisys, name, 0, 1, 0) != NULL) {
                AIScriptProcessorInit(aisys, NULL, (AISCRIPTPROCESS *)processors[nprocessors++], NULL, name, NULL, 0, NULL, NULL);
            }
        }
        AIPathCnxControlSysReset(aipathcnxcontrolsys);
        LocatorGroups->Reset(aisys);
        LocatorGroups->Reset(aisys);
        for (i = 0; i < aisys->nareas; i++) {
            AIAREA_s *area = &aisys->areas[i];

            area->checks = 0;
            area->flags = 0;
        }
    }
}

void GameAI::GameAISysStartFrame(AISYS_s *aisys) {
    int i;

    if (Game.LevelTime > 1.0f) {
        for (i = 0; i < aisys->nareas; i++) {
            CheckAIArea(&aisys->areas[i], 0);
        }
        aisys->nextareacheck++;
        if (aisys->nextareacheck >= aisys->nareas) {
            aisys->nextareacheck = 0;
        }
    }
    for (i = 0; i < nprocessors; i++) {
        AIScriptProcess(aisys, NULL, (AIPACKET *)ai[i], (AISCRIPTPROCESS *)processors[i], FRAMETIME);
    }
}

static unsigned char LevelCharacterTypeID(char *name) {
    int i;
    int j;

    if (NuStrICmp(name, "Everyone") == 0) {
        return 0x40;
    }
    for (i = 0; i < Game.NumPermCreatures; i++) {
        if (Game.PermCreature[i] != NULL && Game.PermCreature[i]->name != NULL) {
            if (NuStrICmp(name, Game.PermCreature[i]->name) == 0) {
                return LEV->NumLevelChars + 6 + i;
            }
        }
    }
    if (LEV->CanIgnoreCreatureRemaps != 0) {
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 6; j++) {
                if (Game.CreatureColourRemaps[i * 6 + j] != NULL) {
                    if (NuStrICmp(name, Game.CreatureColourRemaps[i * 6 + j]->name) == 0) {
                        return LEV->NumLevelChars + (3 + i * 3) * 2 + Game.NumPermCreatures + j;
                    }
                }
            }
        }
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 2; j++) {
            if (Game.CreatureDiffSimpleName[i][j] != NULL) {
                if (NuStrICmp(name, Game.CreatureDiffSimpleName[i][j]) == 0 ||
                    NuStrICmp(name, Game.CreatureColourRemaps[i * 6 + j]->name) == 0) {
                    return j + i * 2;
                }
            }
        }
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 2; j++) {
            if (Game.CreatureColourRemaps[i * 6 + j] != NULL && Game.CreatureColourRemaps[i * 6 + j]->name != NULL) {
                if (NuStrICmp(name, Game.CreatureColourRemaps[i * 6 + j]->name) == 0) {
                    return j + i * 2;
                }
            }
        }
    }
    for (i = 0; i < LEV->NumLevelChars; i++) {
        if (NuStrICmp(name, LEV->LevelChars[i]->name) == 0) {
            return 6 + i;
        }
    }
    for (i = 0; i < 3; i++) {
        for (j = 2; j < 6; j++) {
            if (Game.CreatureColourRemaps[i * 6 + j] != NULL && Game.CreatureColourRemaps[i * 6 + j]->name != NULL) {
                if (NuStrICmp(name, Game.CreatureColourRemaps[i * 6 + j]->name) == 0) {
                    return i * 2;
                }
            }
        }
    }
    return 0xff;
}

static unsigned char LevelCharacterGlobalID(unsigned char id) {
    if (id != 0xff) {
        if (id < 6) {
            return Game.CreatureColourRemaps[(id / 2) * 6 + id % 2]->id;
        }
        id -= 6;
        if (id < LEV->NumLevelChars) {
            return LEV->LevelChars[id]->id;
        }
        id -= LEV->NumLevelChars;
        if (id < Game.NumPermCreatures) {
            return Game.PermCreature[id]->id;
        }
        id -= Game.NumPermCreatures;
        if (LEV->CanIgnoreCreatureRemaps != 0 && id < 18) {
            return Game.CreatureColourRemaps[(id / 6) * 6 + id % 6]->id;
        }
    }
    return 0xff;
}

static int GlobalCharacterTypeID(char *name) {
    return CData.GetID(name);
}

static char *GlobalCharacterName(int id) {
    creaturedata_s *cd = CData.GetCData(id);

    if (cd != NULL) {
        if (cd->DiffRemapIndxA >= 0 && LEV->CanIgnoreCreatureRemaps == 0) {
            if (cd->DiffRemapIndxB < 2) {
                return Game.CreatureDiffSimpleName[cd->DiffRemapIndxA][cd->DiffRemapIndxB];
            }
            return Game.CreatureDiffSimpleName[cd->DiffRemapIndxA][0];
        }
        return cd->name;
    }
    return NULL;
}

int MakeLayerList(NUHGOBJ *obj, i16 *layertab, unsigned int layerbits) {
    int i;
    int count;
    unsigned int bit;

    if (obj == NULL) {
        return 0;
    }
    count = 0;
    bit = 1;
    for (i = 0; i < 32; i++, bit <<= 1) {
        if (obj->num_layers <= i) {
            break;
        }
        if (layerbits & bit) {
            *layertab++ = (i16)i;
            count++;
        }
    }
    return count;
}

/* The editor's locator and creature records (PS2: EDLOCATOR, EDCREATURE; only the members read here). */
struct EDLOCATOR {
    char pad_00[0x18];
    /* 0x18 */ NUVEC pos;
};

struct EDCREATURE {
    char pad_00[0x18];
    /* 0x18 */ char scriptname[16];
    /* 0x28 */ NUVEC pos;
    char pad_34[0x80 - 0x34];
    /* 0x80 */ EDLOCATOR *edlocator;
};

typedef char check_EDCREATURE_edlocator[offsetof(EDCREATURE, edlocator) == 0x80 ? 1 : -1];

int AINumLaunchSteps = 32;
float AILaunchTime = 3.0f;

static float AIStuckTimeTol = 0.1f;
float draw_attention_distance = 2.0f;
static float AISpecialMoveDist = 1.0f;
static float AISpecialMoveHeightTol = 0.5f;
static float AISpecialMoveSlack = 5.0f;

extern "C" void AiRndrLine3dDbg(float x0, float y0, float z0, float x1, float y1, float z1, unsigned int colour);
extern float AIFloat_6009fc;

static __inline VuVec MakeVuVec(float x, float y, float z) {
    VuVec r;
    r.x = x;
    r.y = y;
    r.z = z;
    return r;
}

/* How far a thing launched with velocity Vel has moved after t. */
static __forceinline VuVec LaunchOffset(const VuVec &Vel, const VuVec &Acc, float t) {
    VuVec Fall = Acc * t * t;
    VuVec Move;
    Move = Vel * t;
    return Move + Fall;
}

void GlobalCharacterRender(NUVEC *p, i16 roty, int id, int highlight, EDCREATURE *edcreat) {
    NUMTX m;
    int layerbits;
    i16 layertab[32];
    NUHGOBJ *obj;
    creaturedata_s *cdata;
    int count;
    VuVec pos;
    VuVec loc;
    VuVec u;
    VuVec p0;
    VuVec p1;
    float t;
    float dt;
    int i;

    if (DAT_0064dc80 != NULL) {
        id = ((GameAI *)DAT_0064dc80)->RemapCreatureId(id);
    }
    if (id >= 0 && (cdata = CData.m_CData[id]) != NULL && cdata->CharDef != NULL && (obj = cdata->CharDef->obj) != NULL &&
        (count = MakeLayerList(obj, layertab, layerbits = 0xffffffff >> (0x20 - obj->num_layers))) > 0) {
        roty = (i16)NuAngAdd(roty, 0x8000);
        NuMtxSetTranslation(&m, p);
        NuMtxPreRotateY(&m, roty);
        NuMtxPreScaleUVU0(&m, cdata->SCALE);
        NuHGobjRndr(obj, &m, count, layertab);
    }
    if (edcreat != NULL) {
        if ((NuStrICmp(edcreat->scriptname, "BohrokLaunch") == 0 || NuStrICmp(edcreat->scriptname, "VisorakLaunch") == 0) &&
            edcreat->edlocator != NULL) {
            *(NUVEC *)&pos = edcreat->pos;
            p0 = pos;
            *(NUVEC *)&loc = edcreat->edlocator->pos;
            u = (loc - pos) * AIFloat_6009fc;
            dt = AILaunchTime / (float)AINumLaunchSteps;
            for (i = 0; i < AINumLaunchSteps; i++) {
                t = (float)i * dt;
                VuVec a = MakeVuVec(0.0f, -9.8f, 0.0f);
                p1 = pos + LaunchOffset(u, a, t);
                AiRndrLine3dDbg(p0.x, p0.y, p0.z, p1.x, p1.y, p1.z, 0x80800000);
                p0 = p1;
            }
        }
    }
}

extern "C" float NuTrigTable[32768];
#define TERRCHAR(c) (*CREATURE_TERRCHAR(c))
#define CR_AI(c) ((AIPACKET *)((char *)(c) + 0xa8))

int PreparingForSpecialMove(AIPACKET_s *ai, APIOBJECT_s *apiobj, int ground) {
    AIPATHCNX *obj_cnx;
    float dist;
    float r;
    float jump_range;
    NUVEC dp;
    int toix;
    int moveflags;
    int inposition;
    AIPATHNODE *fromnode;
    AIPATHNODE *tonode;
    Creature *checkcr;
    Creature *cr;
    VuVec facedir;
    float fDot;

    cr = (Creature *)apiobj->objptr;
    obj_cnx = NULL;
    toix = 0;
    inposition = 0;
    fromnode = NULL;
    tonode = NULL;
    if (ai->pathinfo.cnx->flags[ai->pathinfo.dir] != 0 && (ai->pathinfo.cnx->flags[ai->pathinfo.dir] & 0x40000000) == 0) {
        moveflags = ai->capabilities & ai->pathinfo.cnx->flags[ai->pathinfo.dir];
        if (moveflags == 0 || (ai->pathinfo.cnx->flags[ai->pathinfo.dir] & 0x98000000) != 0) {
            ai->goalp = apiobj->pos;
            ai->goalr = 0.0f;
            apiobj->push_priority |= 0x2000;
            return 1;
        }
        if ((moveflags & 7) != 0) {
            if (ai->pathinfo.onpath != 0) {
                obj_cnx = ai->pathinfo.cnx;
                fromnode = &ai->pathinfo.path->nodes[obj_cnx->ix[ai->pathinfo.dir]];
                toix = obj_cnx->ix[ai->pathinfo.dir == 0];
                tonode = &ai->pathinfo.path->nodes[toix];
                dist = NuVecXZDistSqr(&apiobj->pos, &tonode->p, &dp);
                if (dist < tonode->r2) {
                    ai->jumpmode = 0;
                } else if ((obj_cnx->flags[ai->pathinfo.dir] & 0x200) == 0 && ai->insidenodeix != toix &&
                           (ai->pathinfo.path->occupied[toix / 8] & (1 << (toix % 8))) != 0) {
                    ai->jumpmode = 1;
                } else if (ai->jumpmode == 0) {
                    r = ai->pathinfo.dist * obj_cnx->xzdist;
                    ai->jumpmode = 1;
                    if (ai->pathinfo.dir != 0) {
                        if (r < fromnode->r) {
                            ai->jumpmode = 0;
                        }
                    } else if (r > obj_cnx->xzdist - tonode->r) {
                        ai->jumpmode = 0;
                    }
                }
            } else {
                ai->jumpmode = 0;
            }
            if (ai->jumpmode == 0) {
                return 0;
            }
            dp.x = tonode->p.x - fromnode->p.x;
            dp.y = 0.0f;
            dp.z = tonode->p.z - fromnode->p.z;
            r = fromnode->r;
            if (r < 0.0f) {
                r = 0.0f;
            }
            NuVecScale(&dp, &dp, r / obj_cnx->xzdist);
            NuVecAdd(&ai->goalp, &fromnode->p, &dp);
            dist = NuVecXZDistSqr(&apiobj->pos, &ai->goalp, &dp);
            if (ground != 0 && (dist < AISpecialMoveDist * AISpecialMoveDist || cr->StuckTime > AIStuckTimeTol)) {
                inposition = 1;
                ai->goalp = apiobj->pos;
            }
            r = AISpecialMoveSlack;
            ai->goalr = 0.0f;
            if ((ai->pathinfo.cnx->flags[ai->pathinfo.dir] & 0x800) != 0) {
                ai->jumpmode = 1;
                ai->stuck_dont_jump_now = 1;
            }
            switch (ai->jumpmode) {
                case 1:
                    if (inposition != 0) {
                        VuVec jumpdir;

                        ai->facepos = &tonode->p;
                        cr->LookAng = 0;
                        TerrainCharacter *terr = &TERRCHAR(cr);
                        facedir.x = terr->Mtx.m[2][0];
                        facedir.y = 0.0f;
                        facedir.z = terr->Mtx.m[2][2];
                        *(NUVEC *)&jumpdir = tonode->p;
                        jumpdir = cr->GetPos() - jumpdir;
                        jumpdir.y = 0.0f;
                        jumpdir.Normalise();
                        fDot = (jumpdir.x * facedir.x) + jumpdir.z * facedir.z + jumpdir.y * facedir.y;
                        if ((NuTrigTable[8647] < fDot || (obj_cnx->flags[ai->pathinfo.dir] & 8) != 0) &&
                            ((obj_cnx->flags[ai->pathinfo.dir] & 0x200) != 0 || ai->insidenodeix == toix ||
                             (ai->pathinfo.path->occupied[toix / 8] & (1 << (toix % 8))) == 0) &&
                            (ai->pathinfo.cnx->flags[ai->pathinfo.dir] & 0x800) == 0) {
                            if ((ai->pathinfo.cnx->flags[ai->pathinfo.dir] & 0x400) == 0 && ((tonode->flags | fromnode->flags) & 2) != 0 &&
                                NuSpecialCompare(&fromnode->platform, &tonode->platform) == 0) {
                                ai->jumpmode = 2;
                                apiobj->push_priority |= 0x2000;
                                return 1;
                            }
                            ai->jumpmode = 4;
                            apiobj->push_priority |= 0x2000;
                            return 1;
                        }
                    }
                    break;
                case 2:
                    if ((ai->pathinfo.cnx->flags[ai->pathinfo.dir] & 0x400) != 0) {
                        ai->jumpmode = 4;
                        apiobj->push_priority |= 0x2000;
                        return 1;
                    }
                    dist = NuVecDist(&apiobj->pos, &tonode->p, &dp);
                    if (((fromnode->flags | tonode->flags) & 2) == 0 || r < dist - tonode->r) {
                        ai->jumpmode = 3;
                        if ((tonode->flags & 2) == 0) {
                            cr->SpecialMoveDist = dist;
                            apiobj->push_priority |= 0x2000;
                            return 1;
                        }
                        cr->SpecialMoveDist = 0.0f;
                    }
                    break;
                case 3:
                    if ((ai->pathinfo.cnx->flags[ai->pathinfo.dir] & 0x400) != 0) {
                        ai->jumpmode = 4;
                        apiobj->push_priority |= 0x2000;
                        return 1;
                    }
                    dist = NuVecDist(&apiobj->pos, &tonode->p, &dp);
                    if (((tonode->flags | fromnode->flags) & 2) == 0 || dist - tonode->r < r) {
                        if (((tonode->flags | fromnode->flags) & 2) == 0) {
                            cr->SpecialMoveDist = 0.0f;
                        }
                        if (dist > cr->SpecialMoveDist) {
                            ai->jumpmode = 4;
                            cr->SpecialMoveDist = 0.0f;
                        } else {
                            cr->SpecialMoveDist = dist;
                            apiobj->push_priority |= 0x2000;
                            return 1;
                        }
                    }
                    break;
                case 4:
                    ai->jumpmode = 5;
                case 5:
                    if ((obj_cnx->flags[ai->pathinfo.dir] & 0x200) == 0) {
                        checkcr = theCreatureManager->m_Creatures.head;
                        while (checkcr != NULL) {
                            if ((checkcr->ApiFlags & 1) != 0 && checkcr != cr && (checkcr->ApiFlags & 0x1000) != 0 &&
                                checkcr->ApiDead == 0 &&
                                (CR_AI(checkcr)->pathinfo.cnx != ai->pathinfo.cnx || CR_AI(checkcr)->jumptonode != NULL ||
                                 CR_AI(checkcr)->jumpmode >= ai->jumpmode)) {
                                if (AISpecialMoveHeightTol + tonode->p.y < cr->ApiMin.y) {
                                    if (AISpecialMoveHeightTol + tonode->p.y < checkcr->ApiMin.y) {
                                        checkcr = checkcr->next;
                                        continue;
                                    }
                                } else if (tonode->p.y - AISpecialMoveHeightTol > cr->ApiMin.y) {
                                    if (tonode->p.y - AISpecialMoveHeightTol > checkcr->ApiMin.y) {
                                        checkcr = checkcr->next;
                                        continue;
                                    }
                                }
                                jump_range = checkcr->ai_mover + checkcr->ai_mover + ai->mover;
                                dp.x = checkcr->ApiPos.x - tonode->p.x;
                                if (dp.x < jump_range && -jump_range < dp.x) {
                                    dp.z = checkcr->ApiPos.z - tonode->p.z;
                                    if (dp.z < jump_range && checkcr->ApiMax.y >= tonode->p.y &&
                                        checkcr->ApiMin.y <= cr->cdata->RADIUS + tonode->p.y &&
                                        dp.x * dp.x + dp.z * dp.z < jump_range * jump_range) {
                                        ai->jumpmode = 1;
                                        apiobj->push_priority |= 0x2000;
                                        return 1;
                                    }
                                }
                            }
                            checkcr = checkcr->next;
                        }
                    }
                    ai->jumptonode = tonode;
                    if ((moveflags & 1) != 0) {
                        cr->CPad.aijump = 1;
                    }
                    if ((moveflags & 2) != 0) {
                        cr->CPad.aijumphigh = 1;
                    }
                    if ((moveflags & 4) != 0) {
                        cr->CPad.aijumplong = 1;
                    }
                    break;
            }
            apiobj->push_priority |= 0x2000;
            return 1;
        }
    }
    return 0;
}

static NUHGOBJ *GlobalCharacterHGobj(int id) {
    creaturedata_s *cd = CData.GetCData(id);

    if (cd != NULL && cd->CharDef != NULL) {
        return cd->CharDef->obj;
    }
    return NULL;
}

static int GameAIActionParseSpeed(char *param, unsigned char *speed) {
    if (NuStrICmp(param, "RUN") == 0) {
        *speed = 0;
        return 1;
    }
    if (NuStrICmp(param, "WALK") == 0) {
        *speed = 1;
        return 1;
    }
    if (NuStrICmp(param, "CHARGE") == 0) {
        *speed = 2;
        return 1;
    }
    return 0;
}

static char *LevelCharacterName(unsigned char id) {
    int gid = LevelCharacterGlobalID(id);

    if (gid != 0xff) {
        return GlobalCharacterName(gid);
    }
    return NULL;
}

void GameAI::GameAISysInit() {
    AISetPathHeightTol(1.0f);
    RegisterAIScriptActions(game_actions);
    RegisterAIScriptConditions(game_conditions);
    InitFn_LevelCharacterTypeID((LEVELCHARACTERTYPEID *)LevelCharacterTypeID);
    InitFn_LevelCharacterName((LEVELCHARACTERNAME *)LevelCharacterName);
    InitFn_LevelCharacterGlobalID((LEVELCHARACTERGLOBALID *)LevelCharacterGlobalID);
    InitFn_GlobalCharacterTypeID((GLOBALCHARACTERTYPEID *)GlobalCharacterTypeID);
    InitFn_GlobalCharacterName((GLOBALCHARACTERNAME *)GlobalCharacterName);
    InitFn_GlobalCharacterRender((GLOBALCHARACTERRENDER *)GlobalCharacterRender);
    InitFn_GlobalCharacterHGobj((GLOBALCHARACTERHGOBJ *)GlobalCharacterHGobj);
    InitFn_GetCharacterGoalSpeedFn((GETCHARACTERGOALSPEED *)GetCharacterGoalSpeed);
    InitFn_GetViewRange((GETVIEWRANGEFN *)GetViewRange);
    InitFn_GetHearDistance((GETHEARDISTANCEFN *)GetHearDistance);
    InitFn_GlobalGetMaxViewHeight((GETMAXVIEWHEIGHTFN *)GetMaxViewHeight);
    InitFn_GlobalGetMinViewHeight((GETMINVIEWHEIGHTFN *)GetMinViewHeight);
    InitFn_GameAILoad((GAMEAILOAD *)NuEmptyFolded);
    InitFn_PreparingForSpecialMove((PREPARINGFORSPECIALMOVE *)PreparingForSpecialMove);
    InitFn_MidSpecialMove((MIDSPECIALMOVE *)MidSpecialMove);
    InitFn_AIActionParseSpeed((AIACTIONPARSESPEED *)GameAIActionParseSpeed);
    InitFn_AIRespawnOnPath((AIRESPAWNONPATH *)NuZeroFolded);
    InitFn_FindAlternativeSpecialObjectFn((FINDALTERNATIVESPECIALOBJECT *)NuZeroFolded);
    InitFn_GetNamedAPIObject((GETNAMEDAPIOBJECT *)NuZeroFolded);
    InitFn_GameParamToFloat((GAMEPARAMTOFLOAT *)GameParamToFloat);
    default_path_node_radius = 1.0f;
    default_path_heighttol = 5.0f;
    default_activate_difficulty = 1;
    default_min_n_respawns = 0;
    default_max_n_respawns = 0;
    default_min_t_respawn = 0.0f;
    default_max_t_respawn = 0.0f;
    DAT_0060929c = 1.0f;
    DAT_00609288 = 1.0f;
    ai_moveradius = 0.5f;
}

GameAI::GameAI() {
    GameAISysInit();
    if (Game.DontUsePakFile != 0) {
        AiSysUsePackFile(0);
    }
    if (Game.OnlyUsePakFile != 0) {
        AiSysOnlyUsePakFile(1);
    }
    AIScriptLoadAll("Scripts", DAT_0064ecd0, (VARIPTR *)&DAT_0064eccc, NULL);
    aimessagesys = CreateAIMessageSys(DAT_0064ecd0, (VARIPTR *)&DAT_0064eccc, 0x40);
    m_UseTeams = 0;
    Type = TT_GAMEAI;
    DAT_0064dc80 = (char *)this;
}
