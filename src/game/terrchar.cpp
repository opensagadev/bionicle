// from matohero src/game/terrchar.cpp
#include "game/terrchar.h"
#include "game/support.h"
#include "game/gamesys.h"
#include "game/creature.h"
#include "game/creaturemgr.h"

extern "C" {
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvu0.h"
#include "nu2api/nucore/folded.h"
}

#include "gameapi/DynoSDK/Engine/DynoScene.h"
#include <math.h>

struct VuVecData;
extern VuVecData v010;
#define V010 (*(VuVec *)&v010)
#define V000 (*(VuVec *)&v000)
extern VuVecData vp2p2p2;
#define VP2 vp2p2p2
#define MTXPOS(mx) (*(VuVec *)&(mx).m[3][0])

extern float FRAMETIME;
extern LevelManager *DAT_006517c0;
extern float CALCPOW_0_3f;

#include "game/scenemgr.h"
#include "game/scenemgr_raycast.h"
#include "game/scenemgr_spherecast.h"
#include "gameapi/DynoSDK/VuVecInline.h"

#define DrawDebugSphere3 ((void (*)(VuVec *, float, int, int, int, float))NuEmptyFolded)
#define DrawDebugLine ((void (*)(VuVec *, VuVec *, int, int, int, float))NuEmptyFolded)
#define DrawDebugSphere ((void (*)(VuVec *, float, float, int, int, int, float))NuEmptyFolded)
#define DrawDebugSphere2 ((void (*)(VuMtx *, float, int, int, int, float))NuEmptyFolded)

/* A segment of a collision spline near the player (PS2: TERRSEGMENT). */
struct TERRSEGMENT {
    VuVec A;
    VuVec B;
    VuVec AB;
    VuVec Tan;
    int EndTypeA;
    int EndTypeB;
    int Indx;
    COLLSPLINE *Spline;
    TERRSEGMENT *EndLinkA;
    TERRSEGMENT *EndLinkB;
};

struct TERRCOLLIDER {
    Creature *Owner;
    COLLIDERDATA *Data;
    int Active;
    int Enabled;
    VuVec Pos;
};

static int NumTerrSegs;
static int NumTerrColliders;
static TERRCOLLIDER TerrColliders[4];
static TERRSEGMENT TerrSegs[16];

/* The floor-sensing triangle's corners, in the character's space (ProcessBegin). */
static VuVec FloorSenseDir[3] = {VuVec(0.0f, 0.0f, 1.0f), VuVec(-0.866f, 0.0f, -0.5f), VuVec(0.866f, 0.0f, -0.5f)};

/* ProcessBegin's cast distances and scale. */
static float FloorHeightCast = 1000.0f;
static float FloorSenseScale = 1.0f;
static float FloorSenseRayLen = 3.0f;
static int TESTDDD = 1;
static float WALLHITTIMER = 0.1f;
static int WALLBIT = 1;
static float STEPLOOKAHEADDIST = 0.5f;
static int FIXUPFLOOR = 1;

/* Draws the floor-sensing debug lines. */
static int DrawSenseStuff;

static __forceinline Geom *InlineRayCastNoOut(SceneManager *Manager, VuVec &Origin, VuVec &Dir, float Tofi, int Flags, RayResult &Result) {
    DynoRay ray;

    ray.Origin = Origin;
    ray.Normal = Dir;
    ray.Length = Tofi;
    ray.MinTime = 0.0f;
    ray.MaxTime = Tofi;
    return Manager->Scene->RayCast(ray, Result, (RayFlags)0, (u16)Flags);
}

static __forceinline Geom *InlineRayCast(SceneManager *Manager, VuVec &Origin, VuVec &Dir, float &Tofi, int Flags, RayResult &Result) {
    DynoRay ray;

    ray.Origin = Origin;
    ray.Normal = Dir;
    ray.Length = Tofi;
    ray.MinTime = 0.0f;
    ray.MaxTime = Tofi;
    Geom *g = Manager->Scene->RayCast(ray, Result, (RayFlags)0, (u16)Flags);
    Tofi = Result.Tofi;
    return g;
}

/* Draws SimpleTerrCast's debug lines (the PS2's DEBUGSIMPLETTERRCAST). */
static int DebugSimpleTerrCastOn;

/* Set when a cast starts embedded and errored in a slide mode 2 cast. */
int TerrCastEmbedError;

/* A hit surface steeper than this (dot with Upwards) counts as a wall. */
static float SteepDot = 0.7f;
static int WALLBIT2 = 1;

/* The debug cast's colours. */
int NormalCols[4] = {0xffffff, 0xff, 0xff00, 0xff0000};
int NormalColsB[4] = {0xff00ff, 0xffff00, 0xff00ff, 0xffff};

static int ALLOWHACKS = 1;
/* The segment index to draw while debugging (-1: none). */
static int DebugTerrSegIndx = -1;
static int TTA = 1;
static int TTB = 1;
int Cols[4] = {0xff0000, 0xff00, 0xff, 0xffffff};
static float STEEPY = 0.5f;

/* True if the box a (min amin, max amax) overlaps the box b (register arguments: the
 * original passes them in ecx, edx, edi and esi). */
static __inline int BoxesOverlap(VuVec *bmin, VuVec *amax, VuVec *bmax, VuVec *amin) {
    if (amax->x < bmin->x || amax->y < bmin->y || amax->z < bmin->z || bmax->x < amin->x || bmax->y < amin->y || bmax->z < amin->z) {
        return 0;
    }
    return 1;
}

void ClearTerrColliders() {
    NumTerrColliders = 0;
}

void AddTerrCollider(TERRCOLLIDER *Collider) {
    if (NumTerrColliders < 4) {
        TerrColliders[NumTerrColliders++] = *Collider;
    }
}

void TerrainCharacter::Render() {
    int col = 0xffffff;
    if (OnGround != 0) {
        col = 0xff00ff;
    }
    DrawDebugSphere(&MTXPOS(Mtx), Radius, ScaleY, col, 1, 2, 2500.0f);
    DrawDebugSphere2(&Mtx, Radius, col, 1, 2, 2500.0f);
}

void TerrainCharacter::SetRadius(float _Radius, float _ScaleY, float _Radius2D) {
    VuVec *ro = &RadiusOffset;
    VuVec OldOffset = *ro;

    if (_Radius2D != 0.0f) {
        Radius2D = _Radius2D;
    } else {
        Radius2D = _Radius;
    }
    Radius = _Radius;
    ScaleY = _ScaleY;
    VuVec *rv = &RadiusVec;
    rv->y = _Radius * _ScaleY;
    rv->x = _Radius;
    rv->z = rv->x;
    rv->w = 0.0f;
    ro->y = _Radius * ScaleY;
    ro->x = 0.0f;
    ro->z = 0.0f;
    ro->w = 0.0f;
    float negr = -Radius;
    VuVec *fo = &FloorOffset;
    fo->x = negr * Upwards.x;
    fo->y = negr * Upwards.y;
    fo->z = negr * Upwards.z;
    RigidBody *body = Body;
    fo->y = ScaleY * fo->y;
    if (body == NULL) {
        return;
    }
    EllipseGeom *G = (EllipseGeom *)body->Geometry;
    G->Radius = Radius;
    G->SqrRadius = Radius * Radius;
    G->YScale = ScaleY;
    VuVec dv = RadiusOffset - OldOffset;
    if (dv.y < 0.0f) {
        dv.y = 0.0f;
    }
    MTXPOS(Body->GetTransform()) += dv;
    Body->GetTransform().m[3][3] = 1.0f;
    Body->UpdateTransforms();
}

void TerrainCharacter::Initialise(Creature *Parent, float _Mass, float _Radius, float _ScaleY, int _TerrMode) {
    Mass = _Mass;
    Active = 1;
    SomeContact = 0;
    Velocity.Set(0.0f, 0.0f, 0.0f);
    InputVelocity.Set(0.0f, 0.0f, 0.0f);
    TargetMove.Set(0.0f, 0.0f, 0.0f);
    Upwards = V010;
    ClimbWallMode = 0;
    WalkWaterMode = 0;
    WalkFireMode = 0;
    OkToUnembedBigStyle = 0;
    OnGround = 0;
    WasOnGround = 0;
    ShouldBeOnGround = 0;
    TerrainMode = _TerrMode;
    SetRadius(_Radius, _ScaleY, 0.0f);
}

void TerrainCharacter::Activate() {
    if (Body != NULL && Active == 0) {
        SceneMgr->Scene->AddBody(Body);
        Active = 1;
    }
}

void TerrainCharacter::Deactivate() {
    if (Body != NULL && Active != 0) {
        if (SceneMgr != NULL) {
            SceneMgr->Scene->RemoveBody(Body);
        }
        Body->Next = NULL;
        Active = 0;
    }
}

void TerrainCharacter::SetPos(const VuVec &pos) {
    MTXPOS(Mtx) = pos;
    OldPos = MTXPOS(Mtx);
    if (Body != NULL) {
        MTXPOS(Body->GetTransform()) = pos;
        Body->GetTransform().m[3][3] = 1.0f;
        Body->UpdateTransforms();
    }
}

static void SetRow(float *r, float x, float y, float z, float w) {
    r[0] = x;
    r[1] = y;
    r[2] = z;
    r[3] = w;
}

/* Sets a Y rotation, leaving the matrix's last column alone (register arguments: the
 * matrix in eax, the angle in ecx). */
static void VuMtxSetRotY(VuMtx *M, int a) {
    float c = NU_COS_LUT(a);
    float s = NU_SIN_LUT(a);
    M->m[0][1] = 0.0f;
    M->m[0][0] = c;
    M->m[0][2] = -s;
    SetRow(M->m[1], 0.0f, 1.0f, 0.0f, M->m[1][3]);
    SetRow(M->m[2], s, 0.0f, c, M->m[2][3]);
}

void TerrainCharacter::SetPos(VuVec &pos, int rot) {
    VuMtx *m = &Mtx;
    VuMtxSetRotY(m, rot);
    MTXPOS(*m) = pos;
    MTXPOS(*m).w = 1.0f;
    OldPos = MTXPOS(Mtx);
    if (Body != NULL) {
        NuMtxCopy((NUMTX *)&Body->GetTransform(), (NUMTX *)m);
        Body->GetTransform().m[3][3] = 1.0f;
        Body->UpdateTransforms();
    }
}

void TerrainCharacter::SetMtx(VuMtx &mtx, int SmallMove) {
    OldPos = MTXPOS(Mtx);
    NuMtxCopy((NUMTX *)&Mtx, (NUMTX *)&mtx);
    if (SmallMove == 0) {
        OldPos = MTXPOS(Mtx);
        OkToUnembedBigStyle = 1;
    }
    if (Body != NULL) {
        NuMtxCopy((NUMTX *)&Body->GetTransform(), (NUMTX *)&mtx);
        Body->GetTransform().m[3][3] = 1.0f;
        Body->UpdateTransforms();
    }
}

void TerrainCharacter::Reset(int FullReset) {
    float KeepA = MaxStepUp;
    float KeepB = ExtraStepDown;
    FPSPlayer *KeepPlayer = ParentPlayer;

    if (Body != NULL) {
        Body->MyRigidMass->LinearVelocity.Set(0.0f, 0.0f, 0.0f);
    }
    Active = 0;
    Upwards = V010;
    if (FullReset == 0) {
        MaxStepUp = KeepA;
        ExtraStepDown = KeepB;
        ParentPlayer = KeepPlayer;
    }
    OldPos = MTXPOS(Mtx);
    OnGround = 0;
    WasOnGround = 0;
    ShouldBeOnGround = 0;
}

TerrainCharacter::TerrainCharacter() {
    Reset(1);
    MaxStepUp = 0.3f;
    ExtraStepDown = 0.3f;
    ParentPlayer = NULL;
    EdgeCollision = 0;
    SetRadius(1.0f, 1.0f, 0.0f);
    RequiresHeight = 1;
    JumpClearanceTimer = 0.0f;
    UpSeekSpeed = CALCPOW_0_3f;
}

void TerrainCharacter::Destroy() {
    if (Body != NULL) {
        if (Active != 0) {
            if (SceneMgr != NULL) {
                SceneMgr->Scene->RemoveBody(Body);
            }
            Body->Next = NULL;
            Active = 0;
        }
        if (SceneMgr != NULL && Body != NULL) {
            delete Body;
        }
    }
}

void TerrainCharacter::ProcessEnd() {
    UpdateWallNorms();
    WasOnGround = OnGround;
    SomeContact = 0;
}

void TerrainCharacter::UpdateWallNorms() {
    int i;

    WallNormActive = 0;
    if (OnGround != 0) {
        for (i = 0; i < 4; i++) {
            WallNormTimer[i] = 0.0f;
        }
        return;
    }
    for (i = 0; i < 4; i++) {
        if (WallNormTimer[i] != 0.0f) {
            WallNormTimer[i] -= FRAMETIME;
            if (WallNormTimer[i] <= 0.0f) {
                WallNormTimer[i] = 0.0f;
            } else {
                WallNormActive = 1;
            }
        }
    }
}

/* VuVec::operator= inlined (the original inlines it here and calls it elsewhere). */
static void VuVecCopyInl(VuVec &d, const VuVec &s) {
    d.x = s.x;
    d.y = s.y;
    d.z = s.z;
    d.w = s.w;
}

static void VuVecSubInl(VuVec *v0, VuVec *v1, VuVec *v2) {
    v0->x = v1->x - v2->x;
    v0->y = v1->y - v2->y;
    v0->z = v1->z - v2->z;
}

void AddTerrSegmentsFromSpline(COLLSPLINE *Spline, VuVec *Min, VuVec *Max) {
    TERRSEGMENT *TerrSeg = &TerrSegs[NumTerrSegs];
    TERRSEGMENT *LastSeg = NULL;
    int i;

    if (Spline != NULL && BoxesOverlap(Min, &Spline->Max, Max, &Spline->Min)) {
        for (i = 0; i < Spline->NumPoints - 1; i++) {
            if (DebugTerrSegIndx == i) {
                DrawDebugLine(&Spline->SegMin[i], &Spline->SegMax[i], NuRandInt() & 0xffffff, 0, 3, 2500.0f);
            }
            if (BoxesOverlap(Min, &Spline->SegMax[i], Max, &Spline->SegMin[i]) && NumTerrSegs < 16) {
                TerrSeg->Spline = Spline;
                VuVecCopyInl(TerrSeg->A, Spline->Points[i]);
                VuVecCopyInl(TerrSeg->B, Spline->Points[i + 1]);
                VuVecCopyInl(TerrSeg->Tan, Spline->SegTan[i]);
                VuVecSubInl(&TerrSeg->AB, &TerrSeg->B, &TerrSeg->A);
                if (Spline->TwoD) {
                    TerrSeg->AB.y = 0.0f;
                }
                TerrSeg->EndTypeA = Spline->EndFlags[i] & 3;
                TerrSeg->EndTypeB = (Spline->EndFlags[i] & 0xc) >> 2;
                TerrSeg->Indx = i;
                TerrSeg->EndLinkB = NULL;
                if (LastSeg != NULL && LastSeg->Indx == i - 1) {
                    TerrSeg->EndLinkA = LastSeg;
                    LastSeg->EndLinkB = TerrSeg;
                } else {
                    TerrSeg->EndLinkA = NULL;
                }
                LastSeg = TerrSeg;
                TerrSeg++;
                NumTerrSegs++;
            }
        }
    }
}

static float DotYXZ(VuVec *v1, VuVec *v2) {
    float fDot;

    fDot = (v1->y * v2->y + v1->x * v2->x) + v1->z * v2->z;
    return fDot;
}

static float DotZXY(VuVec *v1, VuVec *v2) {
    float fDot;

    fDot = (v1->z * v2->z) + v1->x * v2->x + v1->y * v2->y;
    return fDot;
}

int CollideTerrSegmentCache(VuVec *Pos, VuVec *Move, VuVec *EdgeNormals, float *EdgeHitTimers, FPSPlayer *Player) {
    TERRSEGMENT *TerrSeg;
    VuVec End;
    VuVec AQ;
    float DotP;
    int Hit;
    int Reject;
    float MaxEmbed;
    int CouldWalkFire;
    int CouldWalkWater;
    int i;

    Hit = 0;
    CouldWalkFire = Player != NULL && Player->CurrentCharacterSlot == 0;
    CouldWalkWater = Player != NULL && Player->CurrentCharacterSlot == 1;
    if (NumTerrSegs == 0) {
        return 0;
    }
    MaxEmbed = VuVecMagnitude(Move) + 0.5f;
    End.x = Pos->x + Move->x;
    End.y = Move->y + Pos->y;
    End.z = Move->z + Pos->z;
    if (*(char *)(Game.GenFlags + 0x1e) != 0 && GameDebug.DrawEnabled != 0) {
        DrawDebugSphere3(Pos, 0.5f, 0xff0000, 0, 3, 2500.0f);
        DrawDebugLine(Pos, &End, 0xffff00, 0, 3, 2500.0f);
    }
    TerrSeg = TerrSegs;
    for (i = 0; i < NumTerrSegs; i++, TerrSeg++) {
        AQ.x = End.x - TerrSeg->A.x;
        AQ.y = End.y - TerrSeg->A.y;
        AQ.z = End.z - TerrSeg->A.z;
        DotP = DotYXZ(&AQ, &TerrSeg->Tan);
        if (DotP < 0.0f && -MaxEmbed < DotP) {
            Reject = 0;
            if ((TerrSeg->EndTypeA & 1) == 0 || !(DotZXY(&AQ, &TerrSeg->AB) < 0.0f)) {
                if ((TerrSeg->EndTypeB & 1) != 0) {
                    if (VuVecDotRel(&TerrSeg->AB, &End, &TerrSeg->B) >= 0.0f) {
                        continue;
                    }
                }
                if (((TerrSeg->EndTypeB | TerrSeg->EndTypeA) & 2) != 0) {
                    float fDot = VuVecDotRel(&TerrSeg->Tan, Pos, &TerrSeg->A);
                    if (fDot < 0.0f) {
                        if ((TerrSeg->EndTypeA & 2) != 0 && TerrSeg->EndLinkA != NULL) {
                            if (fDot < VuVecDotRel(&TerrSeg->EndLinkA->Tan, Pos, &TerrSeg->EndLinkA->A)) {
                                continue;
                            }
                        }
                        if ((TerrSeg->EndTypeB & 2) != 0 && TerrSeg->EndLinkB != NULL) {
                            if (fDot < VuVecDotRel(&TerrSeg->EndLinkB->Tan, Pos, &TerrSeg->EndLinkB->A)) {
                                continue;
                            }
                        }
                    }
                }
                Hit |= 1;
                if (TerrSeg->Spline != NULL && TerrSeg->Spline->NotWater) {
                    Hit |= 4;
                    if (EdgeNormals != NULL) {
                        VuVec tan2;
                        tan2 = TerrSeg->Tan;
                        EdgeNormals[2] = tan2;
                        EdgeHitTimers[2] = 0.0f;
                    }
                    if (CouldWalkWater) {
                        Reject = 1;
                    }
                }
                if (TerrSeg->Spline != NULL && TerrSeg->Spline->NotFire) {
                    Hit |= 2;
                    if (EdgeNormals != NULL) {
                        VuVec tan1;
                        tan1 = TerrSeg->Tan;
                        EdgeNormals[1] = tan1;
                        EdgeHitTimers[1] = 0.0f;
                    }
                    if (CouldWalkFire) {
                        Reject = 1;
                    }
                }
                if (TerrSeg->Spline != NULL && TerrSeg->Spline->NotClimb) {
                    Hit |= 8;
                    if (EdgeNormals != NULL) {
                        VuVec tan6;
                        tan6 = TerrSeg->Tan;
                        EdgeNormals[6] = tan6;
                        EdgeHitTimers[6] = 0.0f;
                    }
                }
                if (!Reject) {
                    if (Player != NULL) {
                        if (TerrSeg->Spline->Damage) {
                            Player->TakeEdgeCollisionDamage();
                        }
                        if (DAT_006517c0 != NULL) {
                            DAT_006517c0->DebugEdgeCollisionSpline = TerrSeg->Spline;
                            DAT_006517c0->DebugEdgeCollisionSplineTimer = 2.0f;
                        }
                    }
                    VuVecScaleAccum(Move, &TerrSeg->Tan, -DotP);
                    End.x = Pos->x + Move->x;
                    End.y = Move->y + Pos->y;
                    End.z = Move->z + Pos->z;
                }
            }
        }
    }
    return Hit;
}

/* Dest = Source * Scale, as ProcessBegin has it: expanded in place. */
static __inline void ScaleVecInl(VuVec *Dest, const VuVec *Source, float Scale) {
    Dest->x = Scale * Source->x;
    Dest->y = Scale * Source->y;
    Dest->z = Scale * Source->z;
}

void TerrainCharacter::ProcessBegin() {
    VuVec BC;
    VuVec Delta;
    VuVec Down;
    VuVec Point[3];
    VuVec AB;
    VuVec Norm;
    VuVec Dir;
    int i;
    VuMtx *pm0;
    RayResult Result;
    RayResult Result2;

    if (OnGround != 0 && JumpClearanceTimer == 0.0f) {
        ShouldBeOnGround = 1;
    }
    if (MTXPOS(Mtx).x != MTXPOS(Mtx).x) {
        return;
    }
    if (ClimbWallMode) {
        int AnyHit = 0;
        pm0 = &Mtx;
        Down.x = -Upwards.x;
        Down.y = -Upwards.y;
        Down.z = -Upwards.z;
        for (i = 0; 3 > i; i++) {
            ScaleVecInl(&Delta, &FloorSenseDir[i], FloorSenseScale);
            NuVecMtxTransform((NUVEC *)&Delta, (NUVEC *)&Delta, (NUMTX *)pm0);
            if (InlineRayCastNoOut(SceneMgr, Delta, Down, FloorSenseRayLen, 6, Result) != NULL) {
                AnyHit = 1;
                Point[i] = Delta + (Down * Result.Tofi);
            } else {
                float ToFi = FloorSenseScale;
                Dir.z = (pm0->m[0][2] * FloorSenseDir[i].x) + (pm0->m[1][2] * FloorSenseDir[i].y) + (pm0->m[2][2] * FloorSenseDir[i].z);
                Dir.x =
                    (float)((pm0->m[1][0] * FloorSenseDir[i].y) + (pm0->m[2][0] * FloorSenseDir[i].z) + pm0->m[0][0] * FloorSenseDir[i].x);
                Dir.y =
                    (float)((pm0->m[2][1] * FloorSenseDir[i].z) + (pm0->m[0][1] * FloorSenseDir[i].x + pm0->m[1][1] * FloorSenseDir[i].y));
                Delta = MTXPOS(Mtx);
                if (InlineRayCast(SceneMgr, Delta, Dir, ToFi, 6, Result2) == NULL) {
                    VuVecScaleAccum(&Delta, &Down, FloorSenseRayLen);
                    Dir.x = -Dir.x;
                    Dir.y = -Dir.y;
                    Dir.z = -Dir.z;
                    ToFi = FloorSenseScale;
                    if (SceneMgr->RayCast(Delta, Dir, ToFi, 6, NULL) == NULL && SomeContact != 0) {
                        break;
                    }
                    Point[i] = Delta + (Dir * ToFi);
                }
                Point[i] = Delta + (Dir * ToFi);
                if (0 != DrawSenseStuff) {
                    DrawDebugSphere3(&Point[i], 0.3f, 0xff0000, 0, 2, 2500.0f);
                    DrawDebugLine(&MTXPOS(Mtx), &Point[i], 0xffff00, 0, 2, 2500.0f);
                }
            }
        }
        if (AnyHit != 0) {
            AB.x = Point[1].x - Point[0].x;
            AB.y = Point[1].y - Point[0].y;
            AB.z = Point[1].z - Point[0].z;
            BC.x = Point[2].x - Point[1].x;
            BC.y = Point[2].y - Point[1].y;
            BC.z = Point[2].z - Point[1].z;
            NuVecCross((NUVEC *)&Norm, (NUVEC *)&BC, (NUVEC *)&AB);
            NuVecNorm((NUVEC *)&Norm, (NUVEC *)&Norm);
            Norm.w = 1.0f;
            if (DrawSenseStuff != 0) {
                for (i = 0; i < 3; i++) {
                    DrawDebugSphere3(&Point[i], 0.3f, 0xff0000, 0, 2, 2500.0f);
                    DrawDebugLine(&Point[i], &Norm, 0xffff00, 0, 2, 2500.0f);
                }
            }
        } else {
            Norm = V010;
        }
        NewSeekHalfLife(&Upwards, &Norm, UpSeekSpeed);
        Upwards.NormaliseFwd();
        if (DrawSenseStuff != 0) {
            DrawDebugLine(&MTXPOS(Mtx), &Upwards, 0xff00, 0, 2, 2500.0f);
            DrawDebugLine(&MTXPOS(Mtx), &Norm, 0xff0000, 0, 2, 2500.0f);
        }
    } else if (Upwards.y <= 0.99f) {
        NewSeekHalfLife(&Upwards, &V010, UpSeekSpeed);
        Upwards.NormaliseFwd();
    } else {
        Upwards = V010;
    }
    if (RequiresHeight && OnGround == 0 && SceneMgr != NULL) {
        VuVec Down;
        Down.x = -Upwards.x;
        Down.y = -Upwards.y;
        Down.z = -Upwards.z;
        float ToFi = FloorHeightCast;
        SceneMgr->RayCast(MTXPOS(Mtx), Down, ToFi, 6, NULL);
        Height = ToFi - RadiusOffset.y;
        if (!(Height < 0.0f)) {
            return;
        }
    }
    Height = 0.0f;
}

int TerrainCharacter::DebugSimpleTerrCast(VuVec *Pos, VuVec *FinalMove, VuVec *MoveDir, float MoveMag, int SlideFlags) {
    RayResult Result;
    float ToFi;
    float RemainingToMoveDist;
    int Depth;
    int Exit;
    int NewHitFlags;
    int TFlag;
    int Steep;
    float fDot;
    float fMag;

    VuVec TempPos = *Pos;
    VuVec TempDir = *MoveDir;
    RemainingToMoveDist = MoveMag;
    Depth = 3;
    Exit = 0;
    NewHitFlags = 0;
    FloorNormal = Upwards;
    TFlag = 0;
    TerrainType = 0;
    Geom *C;
    while (1) {
        ToFi = RemainingToMoveDist;
        C = SceneMgr->SphereCast(TempPos, TempDir, Radius, ScaleY, ToFi, &Result);
        RemainingToMoveDist -= ToFi;
        VuVecScaleAccum(&TempPos, &TempDir, ToFi);
        if (C != NULL) {
            fDot = Result.HitNormal.x * TempDir.x + Result.HitNormal.y * TempDir.y + Result.HitNormal.z * TempDir.z;
            if (TerrainType == 0) {
                TerrainType = Result.TerrainType;
            }
            if (Result.Embedded) {
                if (Result.Errored != 0 && SlideFlags == 2) {
                    TerrCastEmbedError = 1;
                    Result.Embedded = 0;
                }
                if (SlideFlags == 2) {
                    DrawDebugLine(&Result.HitPoint, &Result.HitNormal, NormalCols[Depth], 0, 2, 2500.0f);
                    DrawDebugSphere3(&Result.HitPoint, 0.2f, NormalCols[Depth], 0, 2, 2500.0f);
                }
                if (SlideFlags == 2 && fDot >= 0.0f) {
                    Result.Embedded = 0;
                    VuVecScaleAccum(&TempPos, &Result.HitNormal, Result.EmbeddedDist);
                } else {
                    VuVecScaleAccum(&TempPos, &Result.HitNormal, Result.EmbeddedDist + 0.01f);
                }
                if (TFlag != 0) {
                    Exit = 1;
                }
            }
            if (!Result.Embedded) {
                NewHitFlags |= 1;
                Steep = Result.HitNormal.x * Upwards.x + Upwards.y * Result.HitNormal.y + Upwards.z * Result.HitNormal.z < SteepDot;
                if (SlideFlags == 2) {
                    DrawDebugLine(&Result.HitPoint, &Result.HitNormal, NormalColsB[Depth], 0, 2, 2500.0f);
                    DrawDebugSphere3(&Result.HitPoint, 0.2f, NormalCols[Depth], 0, 2, 2500.0f);
                }
                if (0 == TFlag) {
                    FloorNormal = Result.HitNormal;
                    TFlag = !Steep + 1;
                }
                if (2 == SlideFlags || (SlideFlags == 1 && Steep)) {
                    VuVecScaleAccum(&TempPos, &Result.HitNormal, 0.01f);
                    if (fDot < 0.0f) {
                        VuVecScaleAccum(&TempDir, &Result.HitNormal, -fDot);
                        fMag = VuVecMagnitude(&TempDir);
                        if (fMag != 0.0f) {
                            fDot = 1.0f / fMag;
                            TempDir.x = TempDir.x * fDot;
                            TempDir.y = TempDir.y * fDot;
                            TempDir.z = TempDir.z * fDot;
                        }
                        RemainingToMoveDist = fMag * RemainingToMoveDist;
                    }
                } else {
                    Exit = 1;
                }
                if (Result.Errored) {
                    Exit = 1;
                    VuVecScaleAccum(&TempPos, &TempDir, RemainingToMoveDist);
                }
            }
        }
        Depth--;
        if (Depth == 0 || C == NULL || Exit) {
            HitFlags |= NewHitFlags;
            FinalMove->x = TempPos.x - Pos->x;
            FinalMove->y = TempPos.y - Pos->y;
            FinalMove->z = TempPos.z - Pos->z;
            return TFlag;
        }
    }
}

int TerrainCharacter::SimpleTerrCast(VuVec *Pos, VuVec *FinalMove, VuVec *MoveDir, float MoveMag, int SlideFlags) {
    RayResult Result;
    float ToFi;
    float RemainingToMoveDist;
    int Exit;
    int Depth;
    int NewHitFlags;
    int TFlag;
    int Steep;
    Geom *C;
    float fDot;
    float fMag;

    VuVec TempPos = *Pos;
    VuVec TempDir = *MoveDir;
    RemainingToMoveDist = MoveMag;
    Depth = 3;
    Exit = 0;
    NewHitFlags = 0;
    TFlag = 0;
    if (DebugSimpleTerrCastOn != 0) {
        return DebugSimpleTerrCast(Pos, FinalMove, MoveDir, MoveMag, SlideFlags);
    }
    FloorNormal = Upwards;
    TerrainType = 0;
    while (1) {
        ToFi = RemainingToMoveDist;
        C = SceneMgr->SphereCast(TempPos, TempDir, Radius, ScaleY, ToFi, &Result);
        RemainingToMoveDist = RemainingToMoveDist - ToFi;
        VuVecScaleAccum(&TempPos, &TempDir, ToFi);
        HitNormal = Result.HitNormal;
        if (C != NULL) {
            fDot = Result.HitNormal.x * TempDir.x + Result.HitNormal.y * TempDir.y + Result.HitNormal.z * TempDir.z;
            if (TerrainType == 0) {
                TerrainType = Result.TerrainType;
            }
            if (Result.Embedded) {
                if (Result.Errored != 0 && SlideFlags == 2) {
                    TerrCastEmbedError = 1;
                    Result.Embedded = 0;
                }
                if (SlideFlags == 2 && fDot >= 0.0f) {
                    Result.Embedded = 0;
                    VuVecScaleAccum(&TempPos, &Result.HitNormal, Result.EmbeddedDist);
                } else {
                    VuVecScaleAccum(&TempPos, &Result.HitNormal, Result.EmbeddedDist + 0.01f);
                }
                if (TFlag != 0) {
                    Exit = 1;
                }
            }
            if (!Result.Embedded) {
                NewHitFlags |= 1;
                Steep = Result.HitNormal.x * Upwards.x + Result.HitNormal.y * Upwards.y + Result.HitNormal.z * Upwards.z < SteepDot;
                if (0 == TFlag) {
                    FloorNormal = Result.HitNormal;
                    TFlag = !Steep + 1;
                }
                if (SlideFlags == 2 || (SlideFlags == 1 && Steep)) {
                    VuVecScaleAccum(&TempPos, &Result.HitNormal, 0.01f);
                    if (fDot < 0.0f) {
                        VuVecScaleAccum(&TempDir, &Result.HitNormal, -fDot);
                        fMag = VuVecMagnitude(&TempDir);
                        if (fMag != 0.0f) {
                            fDot = 1.0f / fMag;
                            TempDir.x = TempDir.x * fDot;
                            TempDir.y = TempDir.y * fDot;
                            TempDir.z = TempDir.z * fDot;
                        }
                        RemainingToMoveDist = fMag * RemainingToMoveDist;
                    }
                } else {
                    Exit = 1;
                }
                if (Result.Errored) {
                    Exit = 1;
                    VuVecScaleAccum(&TempPos, &TempDir, RemainingToMoveDist);
                }
            }
        }
        Depth--;
        if (Depth == 0 || C == NULL || Exit) {
            HitFlags |= NewHitFlags;
            FinalMove->x = TempPos.x - Pos->x;
            FinalMove->y = TempPos.y - Pos->y;
            FinalMove->z = TempPos.z - Pos->z;
            return TFlag;
        }
    }
}

/* Creatures push each other apart (the master switch, 1 in the shipped data). */
static int TerrCreatureCollisions = 1;

static float MaxCreaturePush = 0.3f;

static float ConstractPushSpeed = 5.0f;

static int TerrEdgeCollisions = 1;

static float EdgeSeekDownLimit = -5.0f;

/* Debug: force the airborne path; skip the airborne cast. */
static int DebugForceAirborne;

static int DebugNoAirCast;

extern float DAT_0069a9e0;
extern FPSPlayer *DAT_00652cbc;
extern float CALCPOW_0_05f;
extern float CALCPOW_0_1f;

/* dst = (src.x, 0, src.z) */
static void SetXZ(VuVec &dst, const VuVec &src) {
    float x = src.x;
    float z = src.z;
    dst.x = x;
    dst.z = z;
    dst.y = 0.0f;
    dst.w = 1.0f;
}

static void CopyXZ(VuVec &dst, const VuVec &src) {
    dst.x = src.x;
    dst.z = src.z;
}

static __forceinline void SubTo(VuVec &Out, const VuVec &a, const VuVec &b) {
    Out.x = a.x - b.x;
    Out.y = a.y - b.y;
    Out.z = a.z - b.z;
}

/* The difference of two points on a spline. */
static __forceinline void PointDelta(VuVec &Out, const VuVec &a, const VuVec &b) {
    float x = a.x - b.x;
    float y = a.y - b.y;
    float z = a.z - b.z;
    Out.x = x;
    Out.y = y;
    Out.z = z;
}

static __forceinline void AddTo(VuVec &Out, const VuVec &a, const VuVec &b) {
    VuVec Sum;
    Sum.x = a.x + b.x;
    Sum.y = a.y + b.y;
    Sum.z = a.z + b.z;
    Out.x = Sum.x;
    Out.y = Sum.y;
    Out.z = Sum.z;
}

static __forceinline void ScaleTo(VuVec &Out, const VuVec &a, float s) {
    Out.x = a.x * s;
    Out.y = a.y * s;
    Out.z = a.z * s;
}

static __inline float MagSqrZ(const VuVec *a) {
    float x = a->x;
    float y = a->y;
    float z = a->z;
    return z * z + (x * x + y * y);
}

static __inline float DotOf(const VuVec *const a, const VuVec &b) {
    return (a->x * b.x) + (a->y * b.y) + (a->z * b.z);
}

void TerrainCharacter::Move(VuVec *EdgeNormals, float *EdgeHitTimers) {
    float ToFi;
    float RelMoveY;
    int Hit;
    VuVec RelMove;
    VuVec RelDir;
    VuVec Pos;
    VuVec Downwards;
    float NormalDown;
    int i;

    TerrCastEmbedError = 0;
    OldPos = Mtx[3];
    HitFlags = 0;

    if (CreatureCollision && TerrCreatureCollisions != 0 && ParentCreature != NULL && Game.NoAiCreatures == 0 &&
        (ParentPlayer == NULL || DAT_00652cbc->MegaJump == 0)) {
        Creature *OtherCreature;
        Creature *PlayerCreature;
        VuVec dv;
        VuVec terr_pos;

        terr_pos = Mtx[3] + TargetMove;
        if (ParentPlayer == NULL) {
            PlayerCreature = DAT_00652cbc != NULL ? (Creature *)((char *)DAT_00652cbc + 0x10) : NULL;
        } else {
            PlayerCreature = NULL;
        }
        if (PlayerCreature != NULL) {
            OtherCreature = PlayerCreature;
        } else {
            OtherCreature = theCreatureManager->m_Creatures.head;
        }
        while (OtherCreature != NULL) {
            if (OtherCreature != ParentCreature && (OtherCreature->ApiFlags & 0x1000) != 0 && OtherCreature->ApiDead == 0 &&
                OtherCreature->NoCollision == 0 &&
                (ParentCreature->ApiPushPriority < OtherCreature->ApiPushPriority || OtherCreature->m_IsPlayer != 0)) {
                float cr_height = CREATURE_TERRCHAR(OtherCreature)->RadiusVec.y;
                VuVec &cr_pos = CREATURE_TERRCHAR(OtherCreature)->Mtx[3];

                if (Game.GenFlags[0x9f] != 0 && ParentPlayer != NULL) {
                    DrawDebugSphere3(&cr_pos, CREATURE_TERRCHAR(OtherCreature)->Radius2D, 0xff0000, 0, 3, 2500.0f);
                }
                if (terr_pos.y + RadiusVec.y > cr_pos.y - cr_height && terr_pos.y - RadiusVec.y < cr_pos.y + cr_height) {
                    SetXZ(dv, terr_pos - cr_pos);
                    float mindist2 = VuVecMagnitudeSqr(&dv);
                    float mindist = CREATURE_TERRCHAR(OtherCreature)->Radius2D + Radius2D;
                    if (mindist2 < mindist * mindist) {
                        float dist = NuFsqrt(mindist2);
                        if (dist > 0.0f) {
                            dv *= 1.0f / dist;
                            float move = mindist - dist;
                            if (move > MaxCreaturePush) {
                                move = MaxCreaturePush;
                            }
                            dv *= move;
                            TargetMove += dv;
                        }
                        if (ParentCreature->ContactDamage != NULL) {
                            OtherCreature->ApplyContactDamage(ParentCreature, ParentCreature->ContactDamage);
                        }
                        if (OtherCreature->ContactDamage != NULL) {
                            ParentCreature->ApplyContactDamage(OtherCreature, OtherCreature->ContactDamage);
                        }
                        ParentCreature->LastTouched = OtherCreature;
                        OtherCreature->LastTouched = ParentCreature;
                        if (Game.GenFlags[0x97] == 0) {
                            if (!ParentCreature->Flying) {
                                CREATURE_TERRCHAR(ParentCreature)->EdgeCollision = 1;
                                CREATURE_TERRCHAR(ParentCreature)->EdgeCollisionTime = 2.0f;
                            }
                            if (!OtherCreature->Flying) {
                                CREATURE_TERRCHAR(OtherCreature)->EdgeCollision = 1;
                                CREATURE_TERRCHAR(OtherCreature)->EdgeCollisionTime = 2.0f;
                            }
                        }
                    }
                }
            }
            if (PlayerCreature != NULL) {
                OtherCreature = theCreatureManager->m_Creatures.head;
                PlayerCreature = NULL;
            } else {
                OtherCreature = OtherCreature->next;
            }
        }
    }
    if ((GoldCollision || ParentPlayer != NULL) && DAT_006517c0->ConstractionCollisionActive != 0 &&
        DAT_006517c0->ConstractionCollisionPos != NULL) {
        VuVec dv;
        VuVec terr_pos;
        VuVec &cr_pos = *DAT_006517c0->ConstractionCollisionPos;

        terr_pos = Mtx[3] + TargetMove;
        SetXZ(dv, terr_pos - cr_pos);
        float mindist2 = MagSqrZ(&dv);
        float mindist = Radius2D + DAT_006517c0->ConstractionCollisionRadius2D;
        float md2 = mindist * mindist;
        if (Game.GenFlags[0x9f] != 0) {
            DrawDebugSphere3(&cr_pos, DAT_006517c0->ConstractionCollisionRadius2D, 0xff00, 0, 3, 2500.0f);
        }
        if (mindist2 < md2) {
            float dist = NuFsqrt(mindist2);
            if (dist > 0.0f) {
                dv *= 1.0f / dist;
                float move = mindist - dist;
                if (move > MaxCreaturePush) {
                    move = MaxCreaturePush;
                }
                dv *= move;
                TargetMove += dv;
            }
        }
    }
    if (NumTerrColliders != 0 && ParentCreature != NULL && ParentCreature->m_IsPlayer != 0) {
        for (i = 0; i < NumTerrColliders; i++) {
            VuVec dv;
            VuVec terr_pos;
            VuVec cr_pos;
            TERRCOLLIDER &tc = TerrColliders[i];

            terr_pos = Mtx[3] + TargetMove;
            cr_pos = tc.Pos;
            if (Game.GenFlags[0x9f] != 0) {
                DrawDebugSphere3(&cr_pos, tc.Data->Radius, 0xff, 0, 3, 2500.0f);
            }
            SetXZ(dv, terr_pos - cr_pos);
            float mindist2 = MagSqrZ(&dv);
            float mindist = tc.Data->Radius + Radius2D;
            if (mindist2 < mindist * mindist) {
                float dist = NuFsqrt(mindist2);
                if (dist > 0.0f) {
                    dv *= 1.0f / dist;
                    float move = mindist - dist;
                    if (move > MaxCreaturePush) {
                        move = MaxCreaturePush;
                    }
                    dv *= move;
                    TargetMove += dv;
                    ParentCreature->ApplyContactDamage(tc.Owner, &tc.Data->Damage);
                }
            }
        }
    }
    if ((GoldCollision || ParentPlayer != NULL) && DAT_006517c0->ConstractionCollisionActive != 0 &&
        DAT_006517c0->ConstractionCollisionSpline != NULL) {
        VuVec ClosestPoint;
        VuVec Dir;
        VuVec A;
        VuVec B;
        float KVal;

        VuVec TerrPos = Mtx[3] + TargetMove;
        KVal = FindBestSplineKVal(DAT_006517c0->ConstractionCollisionSpline, &TerrPos, &Mtx, 50.0f, 1, 0);
        if (Game.GenFlags[0x9f] != 0) {
            DrawSpline(DAT_006517c0->ConstractionCollisionSpline, 0.1f, 0xff00, 0xff00, 0, 3, 2500.0f);
        }
        FindBestSplinePoint(DAT_006517c0->ConstractionCollisionSpline, KVal, &ClosestPoint, 0);
        VuVec Rel;
        PointDelta(Rel, ClosestPoint, TerrPos);
        Rel.y = 0.0f;
        FindBestSplinePoint(DAT_006517c0->ConstractionCollisionSpline, KVal - 0.1f, &A, 1);
        FindBestSplinePoint(DAT_006517c0->ConstractionCollisionSpline, KVal + 0.1f, &B, 1);
        VuVec TanDir;
        PointDelta(TanDir, B, A);
        TanDir.y = 0.0f;
        NuVecCross((NUVEC *)&Dir, (NUVEC *)&TanDir, (NUVEC *)&V010);
        float fDot = DotOf(&Dir, Rel);
        if (fDot < 0.0f) {
            Dir.NormaliseFwd();
            float Adjust = -(ConstractPushSpeed * FRAMETIME);
            float MoveDot = DotOf(&Dir, TargetMove);
            if (MoveDot > 0.0f) {
                Adjust = Adjust - MoveDot;
            }
            if (Adjust < fDot) {
                Adjust = fDot;
            }
            VuVecScaleAccum(&TargetMove, &Dir, Adjust);
            float VelDot = DotOf(&Dir, Velocity);
            if (VelDot < 0.0f) {
                VuVecScaleAccum(&Velocity, &Dir, ConstractPushSpeed - VelDot);
            }
        }
    }
    if (EdgeCollision != 0 && TerrEdgeCollisions != 0) {
        VuVec Min;
        VuVec Max;
        VuVec Norm;
        float Dot;

        VuVec Temp;
        VuVec Delta;
        AddTo(Temp, Mtx[3], FloorOffset);
        NuVecMin((NUVEC *)&Min, (NUVEC *)&v000, (NUVEC *)&TargetMove);
        NuVecMax((NUVEC *)&Max, (NUVEC *)&v000, (NUVEC *)&TargetMove);
        Min += Temp;
        Max += Temp;
        Min -= *(VuVec *)&VP2;
        Max += *(VuVec *)&VP2;
        NumTerrSegs = 0;
        DAT_006517c0->AddEdgeCollisionToTerrSeg(&Min, &Max, this);
        Delta = TargetMove;
        if (CollideTerrSegmentCache(&Mtx[3], &TargetMove, EdgeNormals, EdgeHitTimers, ParentPlayer) != 0) {
            SubTo(Delta, TargetMove, Delta);
            NuVecNorm((NUVEC *)&Norm, (NUVEC *)&Delta);
            Norm.w = 1.0f;
            Dot = DotOf(&Norm, Velocity);
            if (Dot < 0.0f) {
                VuVecScaleAccum(&Velocity, &Norm, -Dot);
            }
            if (OnGround == 0) {
                Dot = DotOf(&Velocity, Upwards);
                if (Dot > EdgeSeekDownLimit) {
                    float OldDot = Dot;
                    NewSeekHalfLife(&Dot, EdgeSeekDownLimit, CALCPOW_0_05f);
                    VuVecScaleAccum(&Velocity, &Upwards, Dot - OldDot);
                }
            }
        }
    }
    if (TerrainMode == 1 && DebugForceAirborne != 0) {
        OnGround = 0;
    }
    if (OnGround != 0) {
        Pos = Mtx[3];
        NormalDown = DotOf(&TargetMove, Upwards);
        SubTo(Downwards, V000, Upwards);
        RelMove.w = 0.0f;
        SimpleTerrCast(&Pos, &RelMove, &Upwards, MaxStepUp, 0);
        RelMove *= 0.9f;
        RelMoveY = DotOf(&Upwards, RelMove);
        Pos += RelMove;
        VuVecAddScale(&RelMove, &TargetMove, &Upwards, -NormalDown);
        ToFi = VuVecMagnitude(&RelMove);
        if (ToFi != 0.0f) {
            ScaleTo(RelDir, RelMove, 1.0f / ToFi);
        } else {
            RelDir = V000;
        }
        Hit = SimpleTerrCast(&Pos, &RelMove, &RelDir, ToFi, 2);
        Pos += RelMove;
        if (Hit != 0) {
            HitFlags |= 2;
        }
        float Step = NormalDown - RelMoveY;
        Hit = SimpleTerrCast(&Pos, &RelMove, &Downwards, ExtraStepDown - Step, 1);
        RelMoveY = DotOf(&RelMove, Upwards);
        if (RelMoveY == 0.0f) {
            RelMoveY = 1.0f;
        }
        if (Hit == 2 || (Hit != 0 && RelMoveY > Step)) {
            Pos += RelMove;
        } else {
            VuVecScaleAccum(&Pos, &RelMove, Step / RelMoveY);
        }
        switch (Hit) {
            case 0:
            case 1:
                OnGround = 0;
                break;
            case 2:
                OnGround = 1;
                break;
        }
        Mtx[3] = Pos;
    } else {
        Pos = Mtx[3];
        RelMove = TargetMove;
        ToFi = VuVecMagnitude(&TargetMove);
        if (ToFi != 0.0f) {
            ScaleTo(RelDir, TargetMove, 1.0f / ToFi);
        } else {
            RelDir = V000;
        }
        if (DebugNoAirCast != 0) {
            Hit = 0;
        } else {
            Hit = SimpleTerrCast(&Pos, &RelMove, &RelDir, ToFi, 2);
        }
        Pos += RelMove;
        if (Hit == 2) {
            OnGround = 1;
        }
        Mtx[3] = Pos;
    }
    SubTo(TargetMove, Mtx[3], OldPos);
    {
        float New;
        float fDot = DotOf(&Velocity, Upwards);
        if ((HitFlags & 2) != 0) {
            ScaleTo(Velocity, TargetMove, DAT_0069a9e0);
            VuVecScaleAccum(&Velocity, &Upwards, fDot - DotOf(&Velocity, Upwards));
        }
        if (OnGround != 0) {
            New = fDot;
            NewSeekHalfLife(&New, DotOf(&TargetMove, Upwards) * DAT_0069a9e0, CALCPOW_0_1f);
            VuVecScaleAccum(&Velocity, &Upwards, New - fDot);
        } else if (ShouldBeOnGround != 0 && fDot > 0.0f) {
            New = fDot;
            NewSeekHalfLife(&New, 0.0f, CALCPOW_0_1f);
            VuVecScaleAccum(&Velocity, &Upwards, New - fDot);
        }
    }
}
