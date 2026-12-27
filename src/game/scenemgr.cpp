// from matohero src/game/scenemgr.cpp
#define DYNO_EARLY_NEW
#include "gameapi/DynoSDK/Toolkit/Memory.h"
struct DynoScene;

template <> struct DynoEarlyNew<DynoScene> {
    enum { value = 1 };
};

#include "game/scenemgr.h"
#include "gameapi/DynoSDK/Engine/DynoScene.h"
#include "game/gamesys.h"
#include "game/support.h"
#include "game/WeaponManager.h"
#include "game/pickup.h"
#include "gameapi/DynoSDK/Geoms/KdTerrain.h"
#include "gameapi/DynoSDK/Toolkit/Memory.h"
#include "game/lev.h"
#include "gameapi/DynoSDK/Entities/RigidBody.h"
#include "gameapi/DynoSDK/Engine/RigidMass.h"
#include "game/creaturemgr.h"
#include "game/terrchar.h"
#include "game/target.h"

extern "C" {
#include "nu2api/nucore/numemblk.h"
#include "nu2api/nucore/nustring.h"
}

extern NUCAMERA global_camera;
extern float FRAMETIME;
#define TERRCHAR(c) (*CREATURE_TERRCHAR(c))
extern TargetManager *TheTargetManager;
extern CreatureManager *theCreatureManager;
extern "C" void edbitsRegisterBaseTerrain(void *ter);
void PartTerrInit(DynoScene *scene, int mode);
void EdTerrainSetRayTerrain(KdTerrain *terrain);
void EdTerrainSetTerrain(KdTerrain *terrain);
extern char *DAT_006509e8;
extern VARIPTR *DAT_0064ecd0;
extern ShockWaveDesc **DAT_0069a820;
extern VARIPTR *ParseBufferPtr;
extern float FRAMETIME;
char *readcfgStringAlloc(char *String);
unsigned int GetDamageType(NUFPAR *Fp);

KdTerrain *SceneManager::GetTerrain() {
    return Scene->GetTerrain();
}

/* The settings the CFG's GLOBAL block gives (the PS2's initial values). */
int SceneManager::MAXPAIRS = 0x800;
int SceneManager::MAXCONTACTS = 0x800;
int SceneManager::MAXCONSTRAINTS = 0x800;
int SceneManager::MAXBODIES = 100;
int SceneManager::MAXBOXES = 50;
int SceneManager::MAXELLIPSES = 100;
int SceneManager::MAXSPHERES;

/* Whether the terrain gets the PARTTERRAIN setting at level start. */
static int PARTTERRAIN = 1;

/* What a SHOCKWAVE block starts from. */
static ShockWaveDesc ShockWaveDefault = {"default", 0.2f, 20.0f, 30.0f, 1.5f, 910.0f, 0.0f, 0.0f, 0.0f, 0};

ShockWaveDesc **SceneManager::m_ShockWaveDescs;
NUMEMBLK *ShockWave::memblk;
int SceneManager::m_MaxShockWaveDescs;
int SceneManager::m_NumShockWaveDescs;

/* The physics time not yet stepped. */
static float TimeLeft;

SceneManager::~SceneManager() {
    SceneMgr = NULL;
}

void SceneManager::xMaxPairs(NUFPAR *Fp) {
    MAXPAIRS = NuFParGetInt(Fp);
}

void SceneManager::xMaxContacts(NUFPAR *Fp) {
    MAXCONTACTS = NuFParGetInt(Fp);
}

void SceneManager::xMaxConstraints(NUFPAR *Fp) {
    MAXCONSTRAINTS = NuFParGetInt(Fp);
}

void SceneManager::xMaxBodies(NUFPAR *Fp) {
    MAXBODIES = NuFParGetInt(Fp);
}

void SceneManager::xMaxBoxes(NUFPAR *Fp) {
    MAXBOXES = NuFParGetInt(Fp);
}

void SceneManager::xMaxSpheres(NUFPAR *Fp) {
    MAXSPHERES = NuFParGetInt(Fp);
}

void SceneManager::xMaxEllipses(NUFPAR *Fp) {
    MAXELLIPSES = NuFParGetInt(Fp);
}

void SceneManager::Render(int Param) {
    Scene->RenderInstances();
    if (Game.GenFlags[0x34] != 0) {
        Scene->RenderTerrain();
    }
    if (Game.GenFlags[0x35] != 0) {
        Scene->RenderColliders();
    }
    if (Game.GenFlags[0x36] != 0) {
        Scene->RenderGeoms();
    }
    if (Game.GenFlags[0x37] != 0) {
        Scene->RenderContactPoints();
    }
    if (Game.GenFlags[0x38] != 0) {
        Scene->RenderIslands();
    }
}

void SceneManager::xMaxShockWaves(NUFPAR *Fp) {
    m_MaxShockWaveDescs = NuFParGetInt(Fp);
    m_ShockWaveDescs = (ShockWaveDesc **)((ParseBufferPtr->intaddr + 3) & 0xfffffffc);
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 3) & 0xfffffffc;
    ParseBufferPtr->intaddr += m_MaxShockWaveDescs * 4;
}

void SceneManager::xShockWave(NUFPAR *Fp) {
    ShockWaveDesc *desc;

    desc = (ShockWaveDesc *)ParseBufferPtr->intaddr;
    ParseBufferPtr->intaddr += sizeof(ShockWaveDesc);
    *desc = ShockWaveDefault;
    NuFParGetWord(Fp);
    desc->Name = readcfgStringAlloc(Fp->wbuff);
    desc->Time = NuFParGetFloat(Fp);
    desc->InnerRadius = NuFParGetFloat(Fp);
    desc->OuterRadius = NuFParGetFloat(Fp);
    desc->Velocity = NuFParGetFloat(Fp);
    desc->Deviation = (float)(int)(NuFParGetFloat(Fp) * 182.04445f);
    desc->CameraShake = NuFParGetFloat(Fp);
    desc->Damage = NuFParGetFloat(Fp);
    desc->DamageFlags = GetDamageType(Fp);
    m_ShockWaveDescs[m_NumShockWaveDescs] = desc;
    m_NumShockWaveDescs++;
}

void SceneManager::Reset() {
    Scene->Reset();
    theRigidHelper.Reset();
}

int SceneManager::RemoveDependancies(int DepType, int Id) {
    ShockWave *wave;

    if (DepType == 1) {
        for (wave = m_ShockWaves.head; wave != NULL; wave = wave->next) {
            if ((int)wave->Owner == Id) {
                wave->Owner = NULL;
            }
        }
    }
    return 1;
}

void SceneManager::ClearShockWaves() {
    ShockWave *wave;
    ShockWave *next;

    wave = m_ShockWaves.head;
    while (wave != NULL) {
        next = wave->next;
        if (next != NULL) {
            next->prev = wave->prev;
        } else {
            m_ShockWaves.tail = wave->prev;
        }
        if (wave->prev != NULL) {
            wave->prev->next = wave->next;
        } else {
            m_ShockWaves.head = wave->next;
        }
        wave->next = NULL;
        wave->prev = NULL;
        m_ShockWaves.m_count--;
        NuMemBlkFree(ShockWave::memblk, wave);
        wave = next;
    }
}

void SceneManager::ExitLevel(leveldata_s *Lev, int Completed) {
    theRigidHelper.ClearAll();
    ClearShockWaves();
}

void SceneManager::Process(gamepad_s *GamePad, NUPAD **Pad) {
    float dt;
    float t;

    ProcessShockWaves();
    ProcessBodies();
    Scene->UseFancyCast(Game.GenFlags[0x59] == 0);
    dt = Scene->GetTimeStep();
    t = FRAMETIME + TimeLeft;
    if (t >= 0.1f) {
        t = 0.1f;
    }
    while (t >= dt) {
        Scene->Evolve();
        t -= dt;
    }
    TimeLeft = t;
}

void SceneManager::LoadLevelData(leveldata_s *Lev, VARIPTR *Pntr, VARIPTR *End) {
    Initialise();
}

int SceneManager::GetShockWaveId(char *Name) {
    int i;

    for (i = 0; i < m_NumShockWaveDescs; i++) {
        if (NuStrICmp(Name, m_ShockWaveDescs[i]->Name) == 0) {
            return i;
        }
    }
    return -1;
}

void SceneManager::AddShockWave(int Id, VuVec &Pos, TargetInfo *Owner, int DamageFlags) {
    ShockWave *wave;

    wave = (ShockWave *)NuMemBlkAlloc(ShockWave::memblk);
    if (wave != NULL) {
        memset(wave, 0, sizeof(ShockWave));
        wave->next = NULL;
        wave->prev = NULL;
        wave->Pos = Pos;
        wave->T = 0.0f;
        wave->R = 0.0f;
        wave->Desc = m_ShockWaveDescs[Id];
        wave->Owner = Owner;
        wave->DamageFlags = DamageGetSourceFlags(Owner) | wave->Desc->DamageFlags | DamageFlags;
        wave->next = NULL;
        wave->prev = m_ShockWaves.tail;
        if (m_ShockWaves.tail != NULL) {
            m_ShockWaves.tail->next = wave;
        }
        m_ShockWaves.tail = wave;
        if (m_ShockWaves.head == NULL) {
            m_ShockWaves.head = wave;
        }
        m_ShockWaves.m_count++;
    }
}

void SceneManager::AddShockWave(char *name, VuVec &Pos, TargetInfo *Owner, int DamageFlags) {
    int id;

    id = GetShockWaveId(name);
    if (id != -1) {
        AddShockWave(id, Pos, Owner, 0);
    }
}

int ShockWave::Process(int NumBodies, RigidBody **BodyList) {
    RigidBodyData *BodyData;
    VuVec dv;
    VuVec im_vec;
    float dist2;
    float oldR;
    float oldR2;
    float R2;
    float InnerRadius2;
    float l;
    float im;
    int done;
    int i;
    RigidBody *Body;
    VuMtx *T;
    Creature *cr;

    oldR = R;
    oldR2 = oldR * oldR;
    R = FRAMETIME / Desc->Time * Desc->OuterRadius + R;
    if (R > Desc->OuterRadius) {
        R = Desc->OuterRadius;
    }
    R2 = R * R;
    InnerRadius2 = Desc->InnerRadius * Desc->InnerRadius;
    for (i = 0; i < NumBodies; i++) {
        Body = BodyList[i];
        BodyData = (RigidBodyData *)Body->AppData;
        if (BodyData != NULL && (BodyData->Flags & 2) != 0 &&
            (BodyData->Owner == NULL || ((Creature *)BodyData->Owner)->NoShockwaveImpulse == 0)) {
            T = &Body->GetTransform();
            dist2 = VuVecDistSqr(&Pos, (VuVec *)&T->m[3][0], &dv);
            if (dist2 >= oldR2 && dist2 < R2 && (Desc->DamageFlags & 0xc00000) != 0) {
                if (dist2 < InnerRadius2) {
                    im = Desc->Velocity;
                } else {
                    l = NuFsqrt(dist2);
                    im = (1.0f - (l - Desc->InnerRadius) / (Desc->OuterRadius - Desc->InnerRadius)) * Desc->Velocity;
                }
                Body->WakeUp();
                if ((Desc->DamageFlags & 0x400000) != 0) {
                    im_vec = BodyData->ContactNormal;
                    if (Desc->Deviation > 0.0f) {
                        NuVecRotateX((NUVEC *)&im_vec, (NUVEC *)&im_vec, (NUANG)(NuRandFloat() * Desc->Deviation));
                        NuVecRotateY((NUVEC *)&im_vec, (NUVEC *)&im_vec, (NUANG)(NuRandFloat() * Desc->Deviation));
                        NuVecRotateZ((NUVEC *)&im_vec, (NUVEC *)&im_vec, (NUANG)(NuRandFloat() * Desc->Deviation));
                    }
                    im_vec.x = im_vec.x * im;
                    im_vec.y = im_vec.y * im;
                    im_vec.z = im_vec.z * im;
                    T = &Body->GetTransform();
                    Body->MyRigidMass->ApplyContactImpulse(*(VuVec *)&T->m[3][0], BodyData->ContactNormal, im_vec, 0.0f, Desc->Restitution);
                }
                if ((Desc->DamageFlags & 0x800000) != 0) {
                    im_vec = dv;
                    NuVecNorm((NUVEC *)&im_vec, (NUVEC *)&im_vec);
                    im_vec.x = im_vec.x * im;
                    im_vec.w = 1.0f;
                    im_vec.y = im_vec.y * im;
                    im_vec.z = im_vec.z * im;
                    T = &Body->GetTransform();
                    Body->MyRigidMass->ApplyImpulseForce(im_vec, *(VuVec *)&T->m[3][0]);
                }
            }
        }
    }
    if ((Desc->DamageFlags & 0x400000) != 0) {
        for (cr = theCreatureManager->m_Creatures.head; cr != NULL; cr = cr->next) {
            if (cr->cdata->PUSHPRIORITY < 300) {
                dist2 = VuVecDistSqr(&Pos, &cr->GetPos(), &dv);
                if (dist2 >= oldR2 && dist2 < R2 && TERRCHAR(cr).OnGround != 0) {
                    if (dist2 < InnerRadius2) {
                        im = Desc->Velocity;
                    } else {
                        l = NuFsqrt(dist2);
                        im = (1.0f - (l - Desc->InnerRadius) / (Desc->OuterRadius - Desc->InnerRadius)) * Desc->Velocity;
                    }
                    im = NuRandFloat() * Desc->Velocity * 0.1f + im;
                    im_vec = TERRCHAR(cr).Upwards;
                    if (Desc->Deviation > 0.0f) {
                        NuVecRotateX((NUVEC *)&im_vec, (NUVEC *)&im_vec, (NUANG)(NuRandFloat() * Desc->Deviation));
                        NuVecRotateY((NUVEC *)&im_vec, (NUVEC *)&im_vec, (NUANG)(NuRandFloat() * Desc->Deviation));
                        NuVecRotateZ((NUVEC *)&im_vec, (NUVEC *)&im_vec, (NUANG)(NuRandFloat() * Desc->Deviation));
                    }
                    im_vec.x = im_vec.x * im;
                    im_vec.y = im_vec.y * im;
                    im_vec.z = im_vec.z * im;
                    TERRCHAR(cr).Velocity.x = im_vec.x + TERRCHAR(cr).Velocity.x;
                    TERRCHAR(cr).Velocity.y = im_vec.y + TERRCHAR(cr).Velocity.y;
                    TERRCHAR(cr).Velocity.z = im_vec.z + TERRCHAR(cr).Velocity.z;
                }
            }
        }
    }
    TheTargetManager->SplashDamage(Pos, Desc->InnerRadius, Desc->OuterRadius, oldR, R, Desc->Damage, DamageFlags, Owner);
    if (SceneMgr != NULL) {
        VuVec campos(global_camera.mtx._30, global_camera.mtx._31, global_camera.mtx._32);

        dist2 = VuVecDistSqr(&Pos, &campos);
        if (dist2 >= oldR2 && dist2 < R2) {
            SceneMgr->AddTremor(Desc->CameraShake, Desc->InnerRadius, Desc->OuterRadius, Pos);
        }
    }
    done = 0;
    if (R >= Desc->OuterRadius) {
        done = 1;
    }
    return done;
}

void SceneManager::ProcessShockWaves() {
    RigidBody *bodies[500];
    int n;
    ShockWave *wave;
    ShockWave *next;

    n = Scene->GetAllBodies(500, bodies);
    for (wave = m_ShockWaves.head; wave != NULL; wave = next) {
        next = wave->next;
        if (wave->Process(n, bodies) != 0) {
            if (wave->next != NULL) {
                wave->next->prev = wave->prev;
            } else {
                m_ShockWaves.tail = wave->prev;
            }
            if (wave->prev != NULL) {
                wave->prev->next = wave->next;
            } else {
                m_ShockWaves.head = wave->next;
            }
            wave->next = NULL;
            wave->prev = NULL;
            m_ShockWaves.m_count--;
            NuMemBlkFree(ShockWave::memblk, wave);
        }
    }
}

void SceneManager::AddTremor(float strength, float inner, float outer, VuVec &Pos) {
    VuVec campos(global_camera.mtx._30, global_camera.mtx._31, global_camera.mtx._32);

    if (VuVecDist(&Pos, &campos) <= outer && strength > Game.CameraShake) {
        Game.CameraShake = strength;
    }
}

void SceneManager::ProcessBodies() {
    RigidBody *bodies[500];
    int n;
    int i;
    RigidBodyData *data;

    n = Scene->GetAllBodies(500, bodies);
    for (i = 0; i < n; i++) {
        if (!bodies[i]->Sleeping) {
            data = (RigidBodyData *)bodies[i]->AppData;
            if (data != NULL) {
                data->Flags &= ~2;
            }
        }
    }
}

// DynoMem<DynoScene>::operator delete

/* The Dyno SDK's pool (0x2a800 bytes) and the two bump pointers handed to Memory::Initialise. */
static DynoVariPtr PoolEnd;
static char PhysicsPool[0x2a800];
static DynoVariPtr PoolBegin;

/* The game's Dyno scene (SceneMgr->Scene). */
DynoScene *DAT_0069a830;

void SceneManager::SetCollisioGroups() {
    KdTerrain *Terrain;
    RigidBody *BodyList[500];
    int NumBodies;
    int i;

    Terrain = Scene->GetTerrain();
    if (Terrain != NULL) {
        Terrain->SetGroup(1);
    }
    Scene->SetPlatformGroup(2);
    Scene->SetGroupPriority(4, 0);
    NumBodies = Scene->GetAllBodies(500, BodyList);
    for (i = 0; i < NumBodies; i++) {
        BodyList[i]->Geometry->SetGroup(2);
    }
}

void SceneManager::AttachRigidBodyData() {
    RigidBody *Body;
    RigidBodyData *BodyData;
    RigidBody *BodyList[500];
    int NumBodies;
    int i;

    NumBodies = Scene->GetAllBodies(500, BodyList);
    for (i = 0; i < NumBodies; i++) {
        Body = BodyList[i];
        BodyData = (RigidBodyData *)((DAT_0064ecd0->intaddr + 0xf) & 0xfffffff0);
        DAT_0064ecd0->intaddr = (DAT_0064ecd0->intaddr + 0xf) & 0xfffffff0;
        DAT_0064ecd0->intaddr += sizeof(RigidBodyData);
        BodyData->Type = 0;
        BodyData->Owner = NULL;
        BodyData->Damage = 0;
        BodyData->DamageType = 0;
        BodyData->Flags = (BodyData->Flags & 0xfc) | 4;
        Body->SetUserData((DynoUserData *)BodyData);
    }
}

SceneManager::SceneManager() {
    Scene = NULL;
    Type = TT_SCENEMANAGER;
    SceneMgr = this;
}

void SceneManager::Initialise() {
    KdTerrain *terrain;
    VARIPTR *Buffer;
    int size;

    PoolBegin.addr = (unsigned int)PhysicsPool;
    PoolEnd.addr = PoolBegin.addr + sizeof(PhysicsPool);
    Memory::Initialise(PoolBegin, PoolEnd);
    Scene = new DynoScene(MAXBODIES, MAXPAIRS);
    DAT_0069a830 = Scene;
    theRigidHelper.Scene = Scene;
    Scene->SetTimeStep(1.0f / 30.0f);
    Scene->SetSolverAccuracy(4);
    Scene->LoadFromGscene(((leveldata_s *)DAT_006509e8)->Scene);
    edbitsRegisterBaseTerrain(Scene->GetTerrain());
    terrain = Scene->GetTerrain();
    if (terrain != NULL) {
        terrain->SetFilterMask(1);
    }
    PlayerMaterial.Friction = 0.0f;
    SetCollisioGroups();
    AttachRigidBodyData();
    if (PARTTERRAIN != 0) {
        PartTerrInit(Scene, 2);
    }
    terrain = Scene->GetTerrain();
    EdTerrainSetRayTerrain(terrain);
    EdTerrainSetTerrain(terrain);
    Buffer = DAT_0064ecd0;
    size = NuMemBlkSize(0x40, 8, 0xf);
    Buffer->intaddr = (Buffer->intaddr + 15) & ~15;
    ShockWave::memblk = NuMemBlkCreateEx(0x40, 8, 0xf, Buffer->voidptr);
    Buffer->intaddr += size;
}
