// from matohero src/game/levelmgr_puzzle.cpp
#include "game/levelmgr.h"
#include "game/edshootable.h"
#include "game/gamesys.h"
#include "game/lev.h"
#include "game/profile.h"
#include "game/download.h"
#include "game/jiggy.h"
#include "game/creaturemgr.h"
#include "gameapi/gui/guimaker/guimaker.h"
#include "game/cutscn.h"
#include "game/scenemgr.h"
#include "game/target.h"
#include "game/creature.h"
#include "game/pickup.h"
#include "game/terrchar.h"
#include "game/WeaponManager.h"
#include "game/camera.h"
#include "game/frontend.h"
#include "game/support.h"
#include "gameapi/DynoSDK/Geoms/Geom.h"
#include "gameapi/DynoSDK/Entities/RigidBody.h"
#include "gameapi/DynoSDK/Engine/DynoScene.h"
#include "gameapi/DynoSDK/Engine/RigidMass.h"
#include "gameapi/DynoSDK/Entities/SpecialObj.h"
#include "gameapi/edlevel/edobject.h"
#include "gameapi/edlevel/edspecialobj.h"
#include "gameapi/DynoSDK/Editor/DynoEditor.h"
#include "gameapi/DynoSDK/Geoms/BoxGeom.h"
#include "gameapi/DynoSDK/Geoms/SphereGeom.h"
extern "C" {
#include <stdio.h>
#include <string.h>
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nuvu0.h"
#include "nu2api/nu3d/nuportal.h"
#include "nu2api/nucore/folded.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/numemblk.h"
#include "nu2api/gamelib/debris.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuqfnt.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/gamelib/gcutscn.h"
#include "gameapi/rtl/rtl.h"
#include "gameapi/vfx/vfx_sys.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/effects/objects/part.h"
    float instCutSceneTimeElapsed(struct instNUGCUTSCENE_s *icutscene);
}

extern char *DAT_006509e8;
#define LEV ((leveldata_s *)DAT_006509e8)

PUZZLE *LevelManager::CreateInstPuzzleByName(char *szPuzzleName, VuVec *pos, SHOOTABLE *shoot, VARIPTR *buff, VARIPTR *buffend,
                                             SHOOTABLE *data) {
    PUZZLE *puzz;
    PUZZLE *refPuzz;
    PUZZLESEGMENT *seg;
    PUZZLESEGMENT *oldnewSeg;
    PUZZLESEGMENT *newSeg;
    SHOOTABLEINIT *init;
    VuVec vec;
    VuVec *v1;
    int i;

    oldnewSeg = NULL;
    if (LEV->LevelControl.PuzzleRef == NULL) {
        return NULL;
    }
    refPuzz = FindRefPuzzleByName(szPuzzleName);
    if (refPuzz == NULL) {
        return NULL;
    }
    seg = refPuzz->PuzzleSegment;
    v1 = (VuVec *)&seg->TriggerMtx.m[3][0];
    vec.x = pos->x - v1->x;
    vec.y = pos->y - v1->y;
    vec.z = pos->z - v1->z;
    puzz = (PUZZLE *)((buff->intaddr + 15) & ~15);
    buff->intaddr = ((buff->intaddr + 15) & ~15) + sizeof(PUZZLE);
    NuMemMove(puzz, refPuzz, sizeof(PUZZLE));
    puzz->HiddenByShootable = shoot;
    puzz->Ref = 0;
    puzz->FromRef = 1;
    puzz->Pos = *pos;
    if (shoot != NULL) {
        puzz->Pos.y = shoot->Init->PuzzYOff + puzz->Pos.y;
        puzz->RoomId = shoot->RoomId;
    }
    for (seg = refPuzz->PuzzleSegment; seg != NULL; seg = seg->Next) {
        newSeg = (PUZZLESEGMENT *)((buff->intaddr + 15) & ~15);
        buff->intaddr = ((buff->intaddr + 15) & ~15) + sizeof(PUZZLESEGMENT);
        NuMemMove(newSeg, seg, sizeof(PUZZLESEGMENT));
        newSeg->Parent = puzz;
        if (oldnewSeg != NULL) {
            oldnewSeg->Next = seg;
            newSeg->Prev = oldnewSeg;
        } else {
            puzz->PuzzleSegment = newSeg;
            newSeg->Prev = NULL;
        }
        newSeg->Next = NULL;
        if (newSeg->BecomeShootableType != NULL && (init = FindNamedShootableInit(newSeg->BecomeShootableType)) != NULL) {
            newSeg->BecomeShootable = data;
            RegisterShootableSingle(init, newSeg->BecomeShootableName, newSeg, buff, buffend, data, NULL);
            *(VuVec *)&newSeg->BecomeShootable->Mtx.m[3][0] = *(VuVec *)&shoot->Mtx.m[3][0];
            newSeg->BecomeShootable->SpecialCase = 1;
            newSeg->BecomeShootable->RoomId = shoot->RoomId;
        }
        *(VuVec *)&newSeg->MagnetMtx.m[3][0] = VuVec(vec.x, vec.y, vec.z);
        *(VuVec *)newSeg->TriggerMtx.m[3] += vec;
        newSeg->CritterPos += vec;
        newSeg->HaloPos += vec;
        newSeg->Trigger.Mtx = &newSeg->TriggerMtx;
        puzz->MovedToRoot = 0;
        newSeg->ICut = newSeg->InstCutScenes->RefCuts[0];
        instNuGCutSceneReset(newSeg->ICut);
        oldnewSeg = newSeg;
    }
    puzz->Prev = LEV->LevelControl.PuzzleRef->Prev;
    puzz->Prev->Next = puzz;
    LEV->LevelControl.PuzzleRef->Prev = puzz;
    for (i = 0; i < 50; i++) {
        if (refPuzz->Child->child[i] == NULL) {
            refPuzz->Child->child[i] = puzz;
            return puzz;
        }
    }
    return puzz;
}
