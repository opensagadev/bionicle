// from matohero src/game/effectsmgr.cpp
#include "game/effectsmgr.h"
#include "game/gamesys.h"
#include "game/lev.h"
#include "game/cutscn.h"
#include "game/scenemgr.h"
#include "game/WeaponManager.h"
#include "game/support.h"
#include "gameapi/gui/guimaker/guimaker.h"

extern "C" {
#include <stdio.h>
#include "nu2api/nucore/nustring.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/numem.h"
#include "gameapi/gamelib/edbits.h"
#include "gameapi/gamelib/edgra.h"
#include "gameapi/gamelib/edptl.h"
#include "gameapi/effects/objects/part.h"
#include "gameapi/vfx/vfx_sys.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/gamelib/gcutscn.h"
}

/* Other files' globals (placeholders in src/stubs/ under their addresses). */
extern char *DAT_006509e8; /* the level's data (leveldata_s) */
extern VARIPTR *DAT_0064ecd0;
extern unsigned int DAT_0064eccc;
extern float FRAMETIME;
extern int gui_input_blocked_65251c;

int fnGetNumCutscenes();
void fnGetCutsceneInfo(int id, char **name, int *info);
void fnGetCutsceneName(int id, char **name);
char fnRequestCutscene(char *name);
int fnGetNumGameFuncs();
int fnGetNumParams();
void fnGetParamInfo(int id, char **name, float **ptr);

#define CURLEV ((leveldata_s *)DAT_006509e8)

EffectsManager *TheEffectsManager;
RIGIDEXPLOSION *EffectsManager::RigidExplosion;
VFXCUTLIST *EffectsManager::VFXLoadList;

int EffectsManager::GetPartDebris(char *Name) {
    if (Name != NULL && *Name != 0) {
        return PARTLookupType(Name);
    }
    return -1;
}

int EffectsManager::GetPartDebrisPageOnly(char *Name, int Page) {
    if (Name != NULL && *Name != 0) {
        return PARTLookupTypePageOnly(Name, Page);
    }
    return -1;
}

void EffectsManager::AddPartDebris(int Type, VuVec *Pos) {
    if (Type != -1) {
        AddFiniteShotPART(Type, (NUVEC *)Pos, 1);
    }
}

/* The shader description of a NUMTL, by offset (NUMTL::desc starts at 0xb8). */
#define MTL_INT(mtl, off) (*(unsigned int *)((char *)(mtl) + (off)))
#define MTL_FLOAT(mtl, off) (*(float *)((char *)(mtl) + (off)))

void EffectsManager::InitEffectMtl(NUMTL *mtl) {
    int i;

    for (i = 3; i >= 0; i--) {
        MTL_INT(mtl, 0xcc + i * 4) = 0xff000000;
    }
    for (i = 3; i >= 0; i--) {
        MTL_INT(mtl, 0xbc + i * 4) = 0xffffffff;
    }
    for (i = 3; i >= 0; i--) {
        MTL_FLOAT(mtl, 0xdc + i * 4) = 1.0f;
    }
    for (i = 3; i >= 0; i--) {
        MTL_FLOAT(mtl, 0xec + i * 4) = 1.0f;
    }
    MTL_FLOAT(mtl, 0x130) = 1.0f;
    mtl->fxid = 0x9d;
    MTL_INT(mtl, 0xb8) = 0;
    MTL_FLOAT(mtl, 0x134) = 25.0f;
    mtl->shader_flags = mtl->shader_flags & 0xffffcfff | 0x909;
    mtl->unknown_b4 = 1;
}

static NAMEID EffectMtlNames[4] = {
    {3, "Silver"},
    {4, "Gold"},
    {5, "Blue"},
    {-1, 0},
};

void EffectsManager::InitEffectMtls() {
    int i;
    NUHSPECIAL Special;

    for (i = 0; i < 10; i++) {
        EffectMtl[i] = NULL;
    }
    NAMEID *Obj;
    for (Obj = EffectMtlNames; Obj->Name != NULL; Obj++) {
        if (NuSpecialFind(GeneralScene, &Special, Obj->Name, 0) == 0) {
            continue;
        }
        EffectMtl[Obj->Id] = NuSpecialGetMtl(&Special, 0);
    }

    NUMTL *mtl = NuMtlCreate(1);
    mtl->diffuse.r = 2.0f;
    mtl->diffuse.g = 0.0f;
    mtl->diffuse.b = 0.0f;
    mtl->attrib.colour = 0;
    mtl->sort_pri = 0xcd;
    InitEffectMtl(mtl);
    mtl->attrib.alpha = 1;
    MTL_INT(mtl, 0xcc) = 0xff0000ff;
    NuMtlUpdate(mtl);
    EffectMtl[0] = mtl;

    mtl = NuMtlCreate(1);
    mtl->diffuse.r = 0.0f;
    mtl->diffuse.g = 2.0f;
    mtl->diffuse.b = 0.0f;
    mtl->attrib.colour = 0;
    mtl->sort_pri = 0xcd;
    InitEffectMtl(mtl);
    mtl->attrib.alpha = 1;
    MTL_INT(mtl, 0xcc) = 0xff00ff00;
    NuMtlUpdate(mtl);
    EffectMtl[1] = mtl;

    mtl = NuMtlCreate(1);
    mtl->attrib.colour = 0;
    mtl->diffuse.r = 0.0f;
    mtl->diffuse.g = 0.0f;
    mtl->diffuse.b = 2.0f;
    InitEffectMtl(mtl);
    MTL_INT(mtl, 0xcc) = 0xffff0000;
    NuMtlUpdate(mtl);
    EffectMtl[2] = mtl;

    if (EffectMtl[3] == NULL) {
        mtl = NuMtlCreate(1);
        mtl->diffuse.r = 2.0f;
        mtl->diffuse.g = 0.0f;
        mtl->diffuse.b = 0.0f;
        mtl->attrib.colour = 0;
        InitEffectMtl(mtl);
        MTL_INT(mtl, 0xcc) = 0xff0000ff;
        NuMtlUpdate(mtl);
        EffectMtl[3] = mtl;
    }
    if (NULL == EffectMtl[4]) {
        mtl = NuMtlCreate(1);
        mtl->diffuse.r = 0.0f;
        mtl->diffuse.g = 2.0f;
        mtl->diffuse.b = 0.0f;
        mtl->attrib.colour = 0;
        InitEffectMtl(mtl);
        MTL_INT(mtl, 0xcc) = 0xff00ff00;
        NuMtlUpdate(mtl);
        EffectMtl[4] = mtl;
    }
    if (EffectMtl[5] == NULL) {
        mtl = NuMtlCreate(1);
        mtl->diffuse.r = 0.0f;
        mtl->diffuse.g = 0.0f;
        mtl->diffuse.b = 2.0f;
        mtl->attrib.colour = 0;
        InitEffectMtl(mtl);
        MTL_INT(mtl, 0xcc) = 0xffff0000;
        NuMtlUpdate(mtl);
        EffectMtl[5] = mtl;
    }

    mtl = NuMtlCreate(1);
    mtl->attrib.colour = 0;
    mtl->diffuse.r = 2.0f;
    mtl->diffuse.g = 2.0f;
    mtl->diffuse.b = 2.0f;
    InitEffectMtl(mtl);
    MTL_INT(mtl, 0xcc) = 0xffffffff;
    NuMtlUpdate(mtl);
    EffectMtl[6] = mtl;

    mtl = NuMtlCreate(1);
    mtl->diffuse.r = 2.0f;
    mtl->diffuse.g = 2.0f;
    mtl->diffuse.b = 0.0f;
    mtl->attrib.colour = 0;
    mtl->sort_pri = 0xcd;
    InitEffectMtl(mtl);
    mtl->attrib.alpha = 1;
    MTL_INT(mtl, 0xcc) = 0xff008cff;
    NuMtlUpdate(mtl);
    EffectMtl[7] = mtl;

    mtl = NuMtlCreate(1);
    mtl->diffuse.r = 0.5f;
    mtl->diffuse.g = 0.5f;
    mtl->diffuse.b = 0.5f;
    mtl->fxid = 0x82;
    mtl->power = 0.0625f;
    mtl->sort_pri = 300;
    mtl->attrib.colour = 0;
    mtl->attrib.alpha = 1;
    InitEffectMtl(mtl);
    MTL_INT(mtl, 0xcc) = 0xff808080;
    MTL_INT(mtl, 300) = 0xffffffff;
    MTL_FLOAT(mtl, 0xdc) = 0.02f;
    MTL_INT(mtl, 0xb8) |= 0x40428;
    MTL_FLOAT(mtl, 0x140) = 0.25f;
    MTL_FLOAT(mtl, 0x144) = 1.0f;
    MTL_FLOAT(mtl, 0x130) = 1.0f;
    NuMtlUpdate(mtl);
    EffectMtl[9] = mtl;

    for (i = 0; i < 10; i++) {
        mtl = EffectMtl[i];
        if (mtl != NULL) {
            unsigned int shaders[12];
            shaders[0] = mtl->shader_flags | 0x28020;
            shaders[1] = shaders[0] & 0xffffffdf | 0x400000;
            shaders[2] = shaders[0] & 0xffffc7ff;
            shaders[3] = shaders[1] & 0xffffc7ff;
            shaders[4] = shaders[0] & 0xffffffdf;
            shaders[5] = shaders[4] & 0xfffd7fff;
            shaders[6] = shaders[2] & 0xffffffdf;
            shaders[7] = shaders[0] | 0x600;
            shaders[8] = shaders[0] & 0xffffffdf | 0x600;
            shaders[9] = shaders[0] & 0xffffffdf | 0x400600;
            shaders[10] = 0x901;
            shaders[11] = shaders[0] & 0xffffcfff | 0x428f29;
            ((void (*)(NUMTL *, unsigned int *, int))NuMtlCreateVariants)(mtl, shaders, 12);
        }
    }
}

void EffectsManager::AddRigidObj() {
    RIGIDEXPLOSION *currentRigid;
    NUHSPECIAL Special;
    NUHSPECIAL *obj;
    int i;

    for (currentRigid = RigidExplosion; currentRigid != NULL; currentRigid = currentRigid->next) {
        obj = LegoObj;
        for (i = 28; i < 35; obj++, i++) {
            if (NuSpecialExistsFn(obj) == 0) {
                if (NuSpecialFind(GeneralScene, &Special, currentRigid->Name, 0) != 0) {
                    LegoObj[i] = Special;
                    currentRigid->Id = i;
                }
                break;
            }
            if (NuStrICmp(NuSpecialGetName(obj), currentRigid->Name) == 0) {
                currentRigid->Id = i;
                break;
            }
        }
    }
}

NAMEID EffectsManager::PartNames[4] = {
    {1, "LEV01"},
    {2, "GEN01"},
    {3, "NOTHERE"},
    {4, 0},
};

void EffectsManager::InitPartIds() {
    NAMEID *NameId;
    int Id;
    int i;

    for (i = 0; i < 4; i++) {
        PartId[i] = -1;
    }
    for (NameId = PartNames; NameId->Name != NULL; NameId++) {
        if (NameId->Name != NULL && *NameId->Name != 0) {
            Id = PARTLookupType(NameId->Name);
            if (Id != -1) {
                PartId[NameId->Id] = Id;
            }
        }
    }
}

void EffectsManager::LoadEffectsData(leveldata_s *Lev, VARIPTR *Pntr, VARIPTR *End) {
    char Name[128];

    if (Lev != NULL && Lev->Scene != NULL) {
        edbitsRegisterBaseScene(Lev->Scene);
        sprintf(Name, "%s\\Level.ptl", Lev->Path);
        edbitsRegisterSaveFormat("misc", "general", 0, Lev->Path, "Level", 0);
        if (NuFileExists(Name) != 0) {
            ParticlePage = edppLoadPage(Name, 1, Lev->Scene);
            edppStartPage((char)ParticlePage);
        }
        sprintf(Name, "%s/Level.par", Lev->Path);
        if (NuFileExists(Name) != 0) {
            LevelPartPage = edpartLoadPage(Name, 1, Lev->Scene);
            if (LevelPartPage != -1) {
                edpartStartPage((char)LevelPartPage);
            }
        }
    }
}

void EffectsManager::AddtoWeaponVFXLoadList(bulletdef_s *buldef, char slot, VARIPTR *ptr, VARIPTR *end) {
    VFXCUTLIST *cur;

    for (cur = VFXLoadList; cur != NULL; cur = cur->next) {
        if (cur->type == VFX_LOAD_BULLET && NuStrCmp(buldef->Name, cur->bulDef->Name) == 0) {
            return;
        }
    }
    cur = (VFXCUTLIST *)((BigBuffer.MemPtr->intaddr + 15) & 0xfffffff0);
    BigBuffer.MemPtr->intaddr = (BigBuffer.MemPtr->intaddr + 15) & 0xfffffff0;
    BigBuffer.MemPtr->intaddr += sizeof(VFXCUTLIST);
    if (cur != NULL) {
        memset(cur, 0, sizeof(VFXCUTLIST));
        cur->BuffPtr = ptr;
        cur->BuffEnd = end;
        cur->playerCutscene = slot;
        cur->next = VFXLoadList;
        cur->type = VFX_LOAD_BULLET;
        cur->bulDef = buldef;
        VFXLoadList = cur;
    }
}

void EffectsManager::AddtoWeaponVFXLoadList(char *name, char type, char slot, VARIPTR *ptr, VARIPTR *end) {
    VFXCUTLIST *cur;

    for (cur = VFXLoadList; cur != NULL; cur = cur->next) {
        if (cur->type == VFX_LOAD_BULLETNAME && NuStrCmp(cur->name, name) == 0) {
            return;
        }
    }
    cur = (VFXCUTLIST *)((BigBuffer.MemPtr->intaddr + 15) & 0xfffffff0);
    BigBuffer.MemPtr->intaddr = (BigBuffer.MemPtr->intaddr + 15) & 0xfffffff0;
    BigBuffer.MemPtr->intaddr += sizeof(VFXCUTLIST);
    if (cur != NULL) {
        memset(cur, 0, sizeof(VFXCUTLIST));
        cur->BuffPtr = ptr;
        cur->BuffEnd = end;
        cur->playerCutscene = slot;
        cur->next = VFXLoadList;
        cur->type = type;
        cur->name = name;
        VFXLoadList = cur;
    }
}

void EffectsManager::LoadWeaponVFXCutscenes() {
    VFXCUTLIST *curVFX;
    BULLETDEF *bulletDef;
    char forceVFXLoad;

    for (curVFX = VFXLoadList; curVFX != NULL; curVFX = curVFX->next) {
        theCutSceneManager->LoadingGlobal(curVFX->BuffPtr, curVFX->BuffEnd, curVFX->playerCutscene);
        forceVFXLoad = curVFX->playerCutscene != 0;
        switch (curVFX->type) {
            case VFX_LOAD_BULLETNAME:
                bulletDef = TheWeaponManager->GetBulletDef(TheWeaponManager->FindBulletType(curVFX->name));
                if (bulletDef != NULL) {
                    break;
                }
            case VFX_LOAD_BULLET:
                bulletDef = curVFX->bulDef;
                break;
            default:
                continue;
        }
        if (bulletDef != NULL) {
            if (bulletDef->BeamVfx >= 0) {
                VFX_RequestCutscenes(bulletDef->BeamVfx, forceVFXLoad);
            }
            if (bulletDef->MuzzleVfx >= 0) {
                VFX_RequestCutscenes(bulletDef->MuzzleVfx, forceVFXLoad);
            }
            if (bulletDef->DetonateVfx >= 0) {
                VFX_RequestCutscenes(bulletDef->DetonateVfx, forceVFXLoad);
            }
            if (bulletDef->PlasmaVfx >= 0) {
                VFX_RequestCutscenes(bulletDef->PlasmaVfx, forceVFXLoad);
            }
        }
    }
    theCutSceneManager->LoadingGlobal(NULL, NULL, -1);
}

void EffectsManager::LoadGrassFile() {
    char Name[256];

    Game.MemWatchStart("Grass");
    GrassPage = -1;
    edgraClumpsReset();
    sprintf(Name, "%s/level.gra", CURLEV->Path);
    if (NuFileSize(Name) > 0) {
        GrassPage = edgraLoadPage(Name, CURLEV->Scene, SceneMgr->GetTerrain(), DAT_0064ecd0, (VARIPTR *)&DAT_0064eccc);
        edgraStartPage((char)GrassPage);
    }
    Game.MemWatchStop();
}

/* The last four frame times (the particle thinning follows the slowest). */
static float FrameTimes[4];
static int FrameTimeIndx;

void EffectsManager::ProcessEvenWhenPaused(gamepad_s *GamePad, NUPAD **Pad) {
    float slowest;

    if (Game.GenFlags[0x68] == 0) {
        FrameTimes[FrameTimeIndx] = FRAMETIME;
        FrameTimeIndx = (FrameTimeIndx + 1) % 4;
        slowest = FrameTimes[0] > FrameTimes[1] ? FrameTimes[0] : FrameTimes[1];
        slowest = FrameTimes[2] > slowest ? FrameTimes[2] : slowest;
        slowest = FrameTimes[3] > slowest ? FrameTimes[3] : slowest;
        slowest *= 50.0f;
        Game.ParticleThinning = slowest < 4.0f ? slowest : 4.0f;
        DebrisSetThinningLevel(Game.ParticleThinning);
        UpdateParts(Game.Field3c0 != 0 && gui_input_blocked_65251c == 0 ? 0.0f : FRAMETIME);
    }
}

void EffectsManager::Slot30() {
    int paused;

    if (Game.Field3c0 != 0 && gui_input_blocked_65251c == 0) {
        paused = 1;
    } else {
        paused = 0;
    }
    DrawParts(paused);
}

void Squiggle::Update(VuVec &_A, VuVec &_B, float _ValidTime) {
    A = _A;
    B = _B;
    ValidTime = _ValidTime;
    InitValidTime = _ValidTime;
}

void Squiggle::Process() {
    float t;
    float fStep;
    int a;

    t = ValidTime - FRAMETIME;
    ValidTime = t > 0.0f ? t : 0.0f;
    fRandomLife -= FRAMETIME;
    if (fRandomLife <= 0.0f) {
        bRandomStateOn = 0xffffffff - bRandomStateOn;
        if (bRandomStateOn != 0) {
            fRandomLife = NuRandFloat() * BeamFlickerOnSpread + BeamFlickerOnBase;
        } else {
            fRandomLife = NuRandFloat() * BeamFlickerOffSpread + BeamFlickerOffBase;
        }
    }
    a = (int)(RotationOffsVal * 65536.0f);
    fStep = NU_SIN_LUT(a) * BeamAmp * FRAMETIME;
    fStep *= BeamSpeed;
    Rotations[0] = fStep + FRAMETIME * BeamSpeed + Rotations[0];
    if (Rotations[0] > 1.0f) {
        Rotations[0] -= 1.0f;
    } else if (Rotations[0] < 0.0f) {
        Rotations[0] += 1.0f;
    }
    RotationOffsVal = FRAMETIME * BeamAmpSpeed + RotationOffsVal;
    if (RotationOffsVal > 1.0f) {
        RotationOffsVal -= 1.0f;
    }
}

int Plasma::IsPlasmaCutscene(instNUGCUTSCENE_s *icut) {
    int i;

    if (m_PlasmaVfxHandle >= 0) {
        for (i = 0; i < 2; i++) {
            if (icut == VFX_GetIcut(m_PlasmaVfxHandle, i)) {
                return 1;
            }
        }
    }
    return 0;
}

int PlasmaMgr::IsPlasmaCutscene(instNUGCUTSCENE_s *icut) {
    int i;

    if (icut == NULL) {
        return 0;
    }
    if (icut->ichars == NULL) {
        return 0;
    }
    for (i = 0; i < 8; i++) {
        if (Plasma_instances[i].IsPlasmaCutscene(icut) != 0) {
            return Plasma_instances[i].UniqueId + 1;
        }
    }
    return 0;
}

int PlasmaMgr::GetPlasmaJointMatrices(int plasma, int num_joints, NUMTX **xmtx) {
    if (plasma >= 0 && plasma < 8) {
        return Plasma_instances[plasma].GetPlasmaJointMatrices(num_joints, xmtx);
    }
    return 0;
}

static float plasma_length = 7.1f;
static int PlasmaRippleLife = 8;
static int PlasmaSineSteps = 10;
static float plasma_radius = 0.3f;
static float plasma_length_scale = 1.0f;
static float plasma_muzzle_taper_dist = 2.0f;
static int ray_sub = 1;

void PlasmaMgr::Process() {
    int i;
    int increment;
    Plasma *plasma;

    if (m_BeamWidthScale > 1.0f) {
        m_BeamWidthScale = 1.0f;
    }
    plasma = Plasma_instances;
    for (i = 0; i < 8; i++, plasma++) {
        if (plasma->m_PlasmaVfxHandle >= 0 && plasma->m_PlasmaVfxUpdated == 0) {
            VFX_Release(plasma->m_PlasmaVfxHandle);
            plasma->m_PlasmaVfxHandle = -1;
            plasma->ValidTime = 0.0f;
        }
        plasma->m_PlasmaVfxUpdated = 0;
    }
    increment = 0;
    m_RippleTimer = FRAMETIME + m_RippleTimer;
    while (m_RippleTimer > 1.0f / 30.0f) {
        m_RippleTimer -= 1.0f / 30.0f;
        increment++;
    }
    if (increment > 0) {
        for (i = 0; i < 6; i++) {
            if (i > 0 && m_Ripple[i] == -1 && NuRandFloat() < 0.05f) {
                m_Ripple[i] = 0;
            } else {
                if (m_Ripple[i] >= 0) {
                    m_Ripple[i] += increment;
                    if (i > 0 && m_Ripple[i] > PlasmaRippleLife * 4) {
                        m_Ripple[i] = -1;
                        if (m_RippleVfxId[i] >= 0) {
                            VFX_Release(m_RippleVfxId[i]);
                            m_RippleVfxId[i] = -1;
                        }
                    }
                }
            }
        }
    }
    m_PlasmaSineRotation += (int)(FRAMETIME * 32768.0f);
    m_PlasmaSineRotationSlow += (int)(FRAMETIME * 21845.0f);
    for (i = 0; i < PlasmaSineSteps; i++) {
        m_PlasmaSinePhase[i] = NU_SIN_LUT(m_PlasmaSineRotation - 65536 * i / PlasmaSineSteps);
    }
    m_PlasmaSinePhaseSlow = NU_SIN_LUT(m_PlasmaSineRotationSlow);
    m_PlasmaSinePhaseFast = NU_SIN_LUT(m_PlasmaSineRotationSlow * 3);
}

void PlasmaMgr::Reset() {
    int i;

    m_PlasmaSineRotation = 0;
    m_BeamWidthScale = 0.0f;
    m_RippleTimer = 0.0f;
    for (i = 0; i < 6; i++) {
        m_Ripple[i] = -1;
        m_RippleVfxId[i] = -1;
    }
    for (i = 0; i < 8; i++) {
        Plasma_instances[i].Mgr = this;
    }
}

static NAMEID LegoObjNames[26] = {
    {0, "LegoAmmo_A_Lvl1"},       {1, "LegoAmmo_B_Lvl1"},
    {2, "LegoAmmo_C_Lvl1"},       {3, "LegoAmmo_D_Lvl1"},
    {4, "LegoAmmo_E_Lvl1"},       {5, "LegoAmmo_F_Lvl1"},
    {6, "LegoAmmo_A_Lvl2"},       {7, "LegoAmmo_B_Lvl2"},
    {8, "LegoAmmo_C_Lvl2"},       {9, "LegoAmmo_D_Lvl2"},
    {10, "LegoAmmo_E_Lvl2"},      {11, "LegoAmmo_F_Lvl2"},
    {12, "LegoAmmo_A_Lvl3"},      {13, "LegoAmmo_B_Lvl3"},
    {14, "LegoAmmo_C_Lvl3"},      {15, "LegoAmmo_D_Lvl3"},
    {16, "LegoAmmo_E_Lvl3"},      {17, "LegoAmmo_F_Lvl3"},
    {18, "Canister_Chrome"},      {19, "Canister_Blue"},
    {20, "Bionicle_HealthHeart"}, {21, "Bionicle_Gold_HealthHeart"},
    {25, "Zamor_Silver"},         {26, "Zamor_Gold"},
    {27, "Zamor_Black"},          {-1, 0},
};
static float DEATHTINTSTRENGTH = 80.0f;

static NAMEID AchievementObjNames[6] = {
    {0, "achievementlocked"}, {1, "ACHLEVEL_4"}, {2, "ACHLEVEL_3"}, {3, "ACHLEVEL_2"}, {4, "ACHLEVEL_1"}, {-1, 0},
};

void EffectsManager::InitLegoObj() {
    NAMEID *Obj;
    NUHSPECIAL Special;

    for (Obj = LegoObjNames; Obj->Name != NULL; Obj++) {
        if (NuSpecialFind(GeneralScene, &Special, Obj->Name, 0) != 0) {
            LegoObj[Obj->Id] = Special;
        }
    }
    for (Obj = AchievementObjNames; Obj->Name != NULL; Obj++) {
        if (NuSpecialFind(GeneralScene, &Special, Obj->Name, 0) != 0) {
            AchievementObj[Obj->Id] = Special;
        }
    }
    AddRigidObj();
}

PlasmaMgr::PlasmaMgr() {
}

void SquiggleMgr::Process() {
    int i;

    for (i = 0; i < 8; i++) {
        if (Squiggles[i].ValidTime != 0.0f) {
            Squiggles[i].Process();
        }
    }
}

void SquiggleMgr::Reset() {
    int i;

    for (i = 0; i < 8; i++) {
        Squiggles[i].Reset();
    }
}

void Squiggle::Init(int _UniqueId, VuVec &_A, VuVec &_B, bulletdef_s *pDef, float _ValidTime) {
    A = _A;
    B = _B;
    UniqueId = _UniqueId;
    ValidTime = _ValidTime;
    InitValidTime = _ValidTime;
    for (int i = 0; i < 1; i++) {
        Rotations[i] = i * 0.25f;
    }
    if (pDef != NULL) {
        ElecSizeW = pDef->ElecSizeW;
        ElecSizeL = pDef->ElecSizeL;
        ElecWibbleAmt = pDef->ElecWibbleAmt;
        ElecArcSize = pDef->ElecArcSize;
        BeamSpeed = pDef->BeamSpeed;
        BeamAmp = pDef->BeamAmp;
        BeamAmpSpeed = pDef->BeamAmpSpeed;
        BeamAmpScale = pDef->BeamAmpScale;
        BeamFlickerOnBase = pDef->BeamFlickerOnBase;
        BeamFlickerOnSpread = pDef->BeamFlickerOnSpread;
        BeamFlickerOffBase = pDef->BeamFlickerOffBase;
        BeamFlickerOffSpread = pDef->BeamFlickerOffSpread;
        iMtl = pDef->TendrilMtl;
    } else {
        ElecSizeW = 0.5f;
        ElecSizeL = 1.0f;
        ElecWibbleAmt = 0.0f;
        ElecArcSize = 0.2f;
        BeamSpeed = 1.1f;
        BeamAmp = 0.5f;
        BeamAmpSpeed = 0.8f;
        BeamAmpScale = 0.2f;
        BeamFlickerOnBase = 3.4028235e+38f;
        BeamFlickerOnSpread = 0.0f;
        BeamFlickerOffBase = 0.0f;
        BeamFlickerOffSpread = 0.0f;
        iMtl = -1;
    }
    bRandomStateOn = 1;
    fRandomLife = GetRandomTime();
    RotationOffsVal = 0.0f;
}

int SquiggleMgr::Add(int UniqueId, int &Indx, VuVec &A, VuVec &B, bulletdef_s *pDef, float fValidTime) {
    if (Indx >= 0 && Squiggles[Indx].ValidTime != 0.0f && Squiggles[Indx].UniqueId == UniqueId) {
        Squiggles[Indx].Update(A, B, fValidTime);
        return 1;
    }
    if (Indx == -2) {
        for (Indx = 0; Indx < 8; Indx++) {
            if (Squiggles[Indx].ValidTime != 0.0f && Squiggles[Indx].UniqueId == UniqueId) {
                Squiggle *s = &Squiggles[Indx];
                s->A = A;
                s->B = B;
                s->ValidTime = fValidTime;
                s->InitValidTime = fValidTime;
                return 1;
            }
        }
    }
    for (Indx = 0; Indx < 8; Indx++) {
        if (Squiggles[Indx].ValidTime == 0.0f) {
            Squiggles[Indx].Init(UniqueId, A, B, pDef, fValidTime);
            return 1;
        }
    }
    Indx = -1;
    return 0;
}

void SquiggleMgr::BeginLevel(leveldata_s *Lev, VARIPTR *Pntr, VARIPTR *End) {
    int i;

    for (i = 0; i < 8; i++) {
        Squiggles[i].Reset();
    }
}

void Squiggle::Render() {
    VuVec Points[3];
    VuVec Forward;
    int i;

    if (bRandomStateOn) {
        Points[0] = A;
        for (i = 1; i < 3; i++) {
            NuVecLerp((NUVEC *)&Points[i], (NUVEC *)&B, (NUVEC *)&A, 1.0f / (float)(1 << (2 - i)));
        }
        Forward = Points[2] - Points[1];
        NuVecNorm((NUVEC *)&Forward, (NUVEC *)&Forward);
    }
}

void SquiggleMgr::Render() {
    int i;

    for (i = 0; i < 8; i++) {
        if (Squiggles[i].ValidTime != 0.0f) {
            Squiggles[i].Render();
        }
    }
}

void EffectsManager::ExitLevel(leveldata_s *Lev, int Completed) {
    if (LevelPartPage >= 0) {
        edpartStopPage((char)LevelPartPage);
        edpartClearPage((char)LevelPartPage);
        LevelPartPage = -1;
    }
    if (ParticlePage >= 0) {
        edppStopPage((char)ParticlePage);
        edppClearPage((char)ParticlePage);
        ParticlePage = -1;
    }
    InitPartIds();
    VFXLoadList = NULL;
    edgraStopPage((char)GrassPage);
}

void EffectsManager::Reset() {
    VFX_Reset();
    ResetParts();
    SquigMgr.Reset();
    PlasMgr.Reset();
}

void EffectsManager::Process(gamepad_s *GamePad, NUPAD **Pad) {
    if (Game.GenFlags[0x68] == 0) {
        SquigMgr.Process();
        PlasMgr.Process();
        VFX_Process(Game.Field3c0 != 0 && gui_input_blocked_65251c == 0 ? 0.0f : FRAMETIME);
        Game.PlayerTint = 0;
    }
}

void EffectsManager::BeginLevel(leveldata_s *Lev, VARIPTR *Pntr, VARIPTR *End) {
    NUHSPECIAL Special;

    Reset();
    InitPartIds();
    if (NuSpecialFind(GeneralScene, &Special, "ENEMY_SHIELD", 0) != 0) {
        ShieldObj = Special;
    }
    LoadWeaponVFXCutscenes();
    LoadGrassFile();
    SquigMgr.BeginLevel(Lev, Pntr, End);
}

void EffectsManager::PostRender(int Flags) {
    if (Game.GenFlags[0x68] == 0) {
        VFX_Render(Game.Field3c0 != 0 && gui_input_blocked_65251c == 0 ? 1 : 0);
        DrawParts(Game.Field3c0 != 0 && gui_input_blocked_65251c == 0 ? 1 : 0);
        SquigMgr.Render();
    }
}

// ??_EEffectsManager@@UAEPAXI@Z

EffectsManager::EffectsManager() {
    char Name[128];

    Type = TT_EFFECTSMANAGER;
    TheEffectsManager = this;
    LevelPartPage = -1;
    GeneralPartPage = -1;
    ParticlePage = -1;
    Game.MemWatchStart("Init Parts");
    InitParts(110, DAT_0064ecd0, (VARIPTR *)&DAT_0064eccc);
    Game.MemWatchStop();
    Game.MemWatchStart("Scene");
    DAT_0064ecd0->intaddr = (DAT_0064ecd0->intaddr + 0x3f) & 0xffffffc0;
    GeneralScene = theCutSceneManager->FindScene("misc/things.gsc");
    edbitsRegisterThingsScene(GeneralScene);
    Game.MemWatchStop();
    InitLegoObj();
    InitEffectMtls();
    NuMtlSetCurrentRenderPlane(0xf);
    Game.MemWatchStart("Gen.Par");
    NuStrCpy(Name, "Misc\\General.PAR");
    if (NuFileExists(Name) != 0) {
        GeneralPartPage = edpartLoadPage(Name, 0, GeneralScene);
        if (GeneralPartPage != -1) {
            edpartStartPage((char)GeneralPartPage);
        }
    }
    NuMtlSetCurrentRenderPlane(0);
    Game.MemWatchStop();
    InitPartIds();
    Game.MemWatchStart("VFX Init");
    VFX_Init(DAT_0064ecd0, *(VARIPTR *)&DAT_0064eccc, 20, 0x1000, (char)(Game.GenFlags[0x62] | Game.GenFlags[0x2e]));
    Game.MemWatchStop();
    VFX_RegisterScene(GeneralScene);
    VFX_RegisterCallback(VFX_CB_GETNUMPARAMS, (void *)fnGetNumParams);
    VFX_RegisterCallback(VFX_CB_GETPARAMINFO, (void *)fnGetParamInfo);
    VFX_RegisterCallback(VFX_CB_REQUESTCUTSCENE, (void *)fnRequestCutscene);
    VFX_RegisterCallback(VFX_CB_GETCUTSCENENAME, (void *)fnGetCutsceneName);
    VFX_RegisterCallback(VFX_CB_GETNUMCUTSCENES, (void *)fnGetNumCutscenes);
    VFX_RegisterCallback(VFX_CB_GETCUTSCENEINFO, (void *)fnGetCutsceneInfo);
    VFX_RegisterCallback(VFX_CB_GETNUMGAMEFUNCS, (void *)fnGetNumGameFuncs);
    Game.MemWatchStart("VFX Load");
    VFX_LoadData("VFX.cfg", DAT_0064ecd0, *(VARIPTR *)&DAT_0064eccc, (char)Game.GenFlags[0x2e]);
    Game.MemWatchStop();
    VFX_SetFailsafeTimeout(10);
    NuSpecialFind(GeneralScene, &LaserEyeObj, "green_laser", 0);
}
