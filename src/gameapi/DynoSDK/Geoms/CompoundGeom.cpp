// from matohero src/gameapi/DynoSDK/Geoms/CompoundGeom.cpp
extern "C" {
#include "nu2api/numath/numtx.h"
}
#include "gameapi/DynoSDK/Geoms/CompoundGeom.h"
#include "gameapi/DynoSDK/Engine/DynoScene.h"
#include "gameapi/DynoSDK/Engine/RigidMass.h"

/* A compound shape (PS2: gameapi/DynoSDK/Geoms/CompoundGeom.cpp). */

/* The product of two rigid transforms (a rotation and a translation each). */
static void MtxMul4(VuMtx *Out, VuMtx *A, VuMtx *B) {
    VuMtx r;

    r.m[0][0] = (A->m[0][0] * B->m[0][0]) + (A->m[0][1] * B->m[1][0]) + (A->m[0][2] * B->m[2][0]);
    r.m[0][1] = (A->m[0][0] * B->m[0][1]) + (A->m[0][1] * B->m[1][1]) + (A->m[0][2] * B->m[2][1]);
    r.m[0][2] = (A->m[0][0] * B->m[0][2]) + (A->m[0][1] * B->m[1][2]) + (A->m[0][2] * B->m[2][2]);
    r.m[0][3] = 0.0f;
    r.m[1][0] = (A->m[1][0] * B->m[0][0]) + (A->m[1][1] * B->m[1][0]) + (A->m[1][2] * B->m[2][0]);
    r.m[1][1] = (A->m[1][0] * B->m[0][1]) + (A->m[1][1] * B->m[1][1]) + (A->m[1][2] * B->m[2][1]);
    r.m[1][2] = (A->m[1][0] * B->m[0][2]) + (A->m[1][1] * B->m[1][2]) + (A->m[1][2] * B->m[2][2]);
    r.m[1][3] = 0.0f;
    r.m[2][0] = (A->m[2][0] * B->m[0][0]) + (A->m[2][1] * B->m[1][0]) + (A->m[2][2] * B->m[2][0]);
    r.m[2][1] = (A->m[2][0] * B->m[0][1]) + (A->m[2][1] * B->m[1][1]) + (A->m[2][2] * B->m[2][1]);
    r.m[2][2] = (A->m[2][0] * B->m[0][2]) + (A->m[2][1] * B->m[1][2]) + (A->m[2][2] * B->m[2][2]);
    r.m[2][3] = 0.0f;
    r.m[3][0] = (A->m[3][0] * B->m[0][0]) + (A->m[3][1] * B->m[1][0]) + (A->m[3][2] * B->m[2][0]) + B->m[3][0];
    r.m[3][1] = (A->m[3][0] * B->m[0][1]) + (A->m[3][1] * B->m[1][1]) + (A->m[3][2] * B->m[2][1]) + B->m[3][1];
    r.m[3][2] = (A->m[3][0] * B->m[0][2]) + (A->m[3][1] * B->m[1][2]) + (A->m[3][2] * B->m[2][2]) + B->m[3][2];
    r.m[3][3] = 1.0f;
    *Out = r;
}

// CompoundGeom::`scalar deleting destructor'

static void MtxInvertRigid(VuMtx *M, VuMtx *Out) {
    float tx = -M->m[3][0];
    float ty = -M->m[3][1];
    float tz = -M->m[3][2];
    float t = M->m[0][1];
    Out->m[0][1] = M->m[1][0];
    Out->m[1][0] = t;
    t = M->m[0][2];
    Out->m[0][2] = M->m[2][0];
    Out->m[2][0] = t;
    t = M->m[1][2];
    Out->m[1][2] = M->m[2][1];
    Out->m[2][1] = t;
    Out->m[0][0] = M->m[0][0];
    Out->m[1][1] = M->m[1][1];
    Out->m[2][2] = M->m[2][2];
    Out->m[2][3] = 0.0f;
    Out->m[1][3] = 0.0f;
    Out->m[0][3] = 0.0f;
    Out->m[3][3] = 1.0f;
    Out->m[3][0] = ty * Out->m[1][0] + tx * Out->m[0][0] + tz * Out->m[2][0];
    Out->m[3][1] = tx * Out->m[0][1] + t * tz + ty * Out->m[1][1];
    Out->m[3][2] = ty * Out->m[1][2] + tx * Out->m[0][2] + tz * Out->m[2][2];
}

static void MtxMul3(VuMtx *Out, VuMtx *A, VuMtx *B) {
    VuMtx r;

    r.m[0][0] = (A->m[0][0] * B->m[0][0]) + (A->m[0][1] * B->m[1][0]) + (A->m[0][2] * B->m[2][0]);
    r.m[0][1] = (A->m[0][0] * B->m[0][1]) + (A->m[0][1] * B->m[1][1]) + (A->m[0][2] * B->m[2][1]);
    r.m[0][2] = (A->m[0][0] * B->m[0][2]) + (A->m[0][1] * B->m[1][2]) + (A->m[0][2] * B->m[2][2]);
    r.m[0][3] = 0.0f;
    r.m[1][0] = (A->m[1][0] * B->m[0][0]) + (A->m[1][1] * B->m[1][0]) + (A->m[1][2] * B->m[2][0]);
    r.m[1][1] = (A->m[1][0] * B->m[0][1]) + (A->m[1][1] * B->m[1][1]) + (A->m[1][2] * B->m[2][1]);
    r.m[1][2] = (A->m[1][0] * B->m[0][2]) + (A->m[1][1] * B->m[1][2]) + (A->m[1][2] * B->m[2][2]);
    r.m[1][3] = 0.0f;
    r.m[2][0] = (A->m[2][0] * B->m[0][0]) + (A->m[2][1] * B->m[1][0]) + (A->m[2][2] * B->m[2][0]);
    r.m[2][1] = (A->m[2][0] * B->m[0][1]) + (A->m[2][1] * B->m[1][1]) + (A->m[2][2] * B->m[2][1]);
    r.m[2][2] = (A->m[2][0] * B->m[0][2]) + (A->m[2][1] * B->m[1][2]) + (A->m[2][2] * B->m[2][2]);
    r.m[2][3] = 0.0f;
    r.m[3][0] = r.m[3][1] = r.m[3][2] = 0.0f;
    r.m[3][3] = 1.0f;
    *Out = r;
}

/* The sum of two matrices. */
static void MtxAdd(VuMtx *Out, VuMtx *A, VuMtx *B) {
    Out->m[0][0] = A->m[0][0] + B->m[0][0];
    Out->m[0][1] = A->m[0][1] + B->m[0][1];
    Out->m[0][2] = A->m[0][2] + B->m[0][2];
    Out->m[0][3] = A->m[0][3] + B->m[0][3];
    Out->m[1][0] = A->m[1][0] + B->m[1][0];
    Out->m[1][1] = A->m[1][1] + B->m[1][1];
    Out->m[1][2] = A->m[1][2] + B->m[1][2];
    Out->m[1][3] = A->m[1][3] + B->m[1][3];
    Out->m[2][0] = A->m[2][0] + B->m[2][0];
    Out->m[2][1] = A->m[2][1] + B->m[2][1];
    Out->m[2][2] = A->m[2][2] + B->m[2][2];
    Out->m[2][3] = A->m[2][3] + B->m[2][3];
    Out->m[3][0] = A->m[3][0] + B->m[3][0];
    Out->m[3][1] = A->m[3][1] + B->m[3][1];
    Out->m[3][2] = A->m[3][2] + B->m[3][2];
    Out->m[3][3] = A->m[3][3] + B->m[3][3];
}

/* The PS2 lists an inlined VuMtx member here (`this`, then MtxAdd's `pm1` and `pm0`). The call
 * has to come through an inline: called straight from a function whose frame is aligned for
 * a VuMtx local, MSVC gives MtxAdd two register parameters, not the original's three. */
static void MtxAddTo(VuMtx *This, VuMtx &M) {
    MtxAdd(This, This, &M);
}

CompoundGeom::CompoundGeom(int maxchildren) {
    MaxChildren = maxchildren;
    NumChildren = 0;
    Type = COMPOUND;
    LocalTransforms = (VuMtx *)Memory::Alloc(MaxChildren * sizeof(VuMtx));
    WorldTransforms = (VuMtx *)Memory::Alloc(MaxChildren * sizeof(VuMtx));
    Children = (Geom **)Memory::Alloc(MaxChildren * sizeof(Geom *));
}

CompoundGeom::~CompoundGeom() {
    for (int i = 0; i < NumChildren; i++) {
        if (Children[i]) {
            delete Children[i];
        }
    }
    if (Children) {
        Memory::Free(Children, MaxChildren * sizeof(Geom *));
    }
    if (LocalTransforms) {
        Memory::Free(LocalTransforms, MaxChildren * sizeof(VuMtx));
    }
    if (WorldTransforms) {
        Memory::Free(WorldTransforms, MaxChildren * sizeof(VuMtx));
    }
}

void CompoundGeom::AddChild(Geom *Child, VuMtx &Offset) {
    AddChild(Child);
    int Index = NumChildren - 1;
    if (Index >= 0 && Index < NumChildren) {
        LocalTransforms[Index] = Offset;
    }
}

void CompoundGeom::UpdateMinMax() {
    for (int i = 0; i < NumChildren; i++) {
        MtxMul4(&WorldTransforms[i], &LocalTransforms[i], Transform);
        Children[i]->UpdateMinMax();
    }
}

bool CompoundGeom::AddToScene(DynoScene *Scene) {
    for (int i = 0; i < NumChildren; i++) {
        Scene->AddShape(Children[i]);
    }
    return true;
}

void CompoundGeom::RemoveFromScene(DynoScene *Scene) {
    for (int i = 0; i < NumChildren; i++) {
        Scene->RemoveShape(Children[i]);
    }
}

void CompoundGeom::SetBody(RigidBody *b) {
    Body = b;
    for (int i = 0; i < NumChildren; i++) {
        Children[i]->SetBody(Body);
    }
}

void CompoundGeom::SetGroup(char g) {
    Geom::SetGroup(g);
    for (int i = 0; i < NumChildren; i++) {
        Children[i]->SetGroup(g);
    }
}

void CompoundGeom::Render() {
    for (int i = 0; i < NumChildren; i++) {
        Children[i]->Render();
    }
}

void CompoundGeom::GetMinMax(VuVec &min, VuVec &max) {
    VuVec cmax;
    VuVec cmin;
    min.x = 3.4028235e38f;
    min.y = 3.4028235e38f;
    min.z = 3.4028235e38f;
    VuVec t;
    t.x = -3.4028235e38f;
    t.y = -3.4028235e38f;
    t.z = -3.4028235e38f;
    min.w = 1.0f;
    VuVec Low = t;
    max = Low;
    for (int i = 0; i < NumChildren; i++) {
        Children[i]->GetMinMax(cmin, cmax);
        min.x = cmin.x < min.x ? cmin.x : min.x;
        max.x = cmax.x > max.x ? cmax.x : max.x;
        min.y = cmin.y < min.y ? cmin.y : min.y;
        max.y = cmax.y > max.y ? cmax.y : max.y;
        min.z = cmin.z < min.z ? cmin.z : min.z;
        max.z = cmax.z > max.z ? cmax.z : max.z;
    }
}

/* Shifts an inertia tensor to a centre of mass offset (the parallel axis theorem). */
void InertiaParallelAxis(VuMtx &I, float Mass, VuVec &Offset) {
    I[0][0] += ((Offset.y * Offset.y) + (Offset.z * Offset.z)) * Mass;
    I[1][1] += ((Offset.x * Offset.x) + (Offset.z * Offset.z)) * Mass;
    I[2][2] += ((Offset.x * Offset.x) + (Offset.y * Offset.y)) * Mass;
    I[0][1] += (Offset.y * Offset.x) * Mass;
    I[0][2] += (Offset.x * Offset.z) * Mass;
    I[1][2] += (Offset.y * Offset.z) * Mass;
    I[1][0] = I[0][1];
    I[2][0] = I[0][2];
    I[2][1] = I[1][2];
}

float CompoundGeom::Volume() {
    float v = 0.0f;
    for (int i = 0; i < NumChildren; i++) {
        v = Children[i]->Volume() + v;
    }
    return v;
}

void CompoundGeom::GetCentreOfMass(VuVec &com) {
    com.x = 0.0f;
    com.y = 0.0f;
    com.z = 0.0f;
    com.w = 1.0f;
    float invVol = 1.0f / Volume();
    for (int i = 0; i < NumChildren; i++) {
        double s = Children[i]->Volume() * invVol;
        VuVec t = *(VuVec *)&LocalTransforms[i].m[3][0] * s;
        com += t;
    }
}

void CompoundGeom::GetInertiaTensor(float Mass, VuMtx &I) {
    I[0] = VuVec(0.0f, 0.0f, 0.0f, 0.0f);
    I[1] = VuVec(0.0f, 0.0f, 0.0f, 0.0f);
    I[2] = VuVec(0.0f, 0.0f, 0.0f, 0.0f);
    I[3] = VuVec(0.0f, 0.0f, 0.0f, 0.0f);
    float invVol = Mass / Volume();
    for (int i = 0; i < NumChildren; i++) {
        float m = Children[i]->Volume() * invVol;
        VuMtx Ic;
        VuMtx Tinv;
        VuMtx Tmp;
        Children[i]->GetInertiaTensor(m, Ic);
        MtxInvertRigid(&LocalTransforms[i], &Tinv);
        MtxMul3(&Tmp, &Tinv, &Ic);
        MtxMul3(&Ic, &Tmp, &LocalTransforms[i]);
        Ic.m[1][0] = Ic.m[0][1];
        Ic.m[2][0] = Ic.m[0][2];
        Ic.m[2][1] = Ic.m[1][2];
        InertiaParallelAxis(Ic, m, *(VuVec *)&LocalTransforms[i].m[3][0]);
        MtxAddTo(&I, Ic);
    }
}

float CompoundGeom::SqrDistance(VuVec &Point, VuVec &ClosestPoint, float MaxSqrDist) {
    float best = MaxSqrDist + 0.001f;
    for (int i = 0; i < NumChildren; i++) {
        VuVec Closest;
        float d = Children[i]->SqrDistance(Point, Closest, best);
        if (d < best) {
            best = d;
            ClosestPoint = Closest;
        }
    }
    return best;
}

bool CompoundGeom::RayCast(DynoRay &R, RayResult &Result, RayFlags Flags) {
    Result.Tofi = R.Length;
    RayResult Temp;
    Temp.Tofi = R.Length;
    for (int i = 0; i < NumChildren; i++) {
        Children[i]->RayCast(R, Temp, Flags);
        if (Temp.Tofi < Result.Tofi) {
            Result = Temp;
        }
    }
    return Result.Tofi < R.Length;
}

void CompoundGeom::AddChild(Geom *Child) {
    if (Child) {
        Children[NumChildren] = Child;
        LocalTransforms[NumChildren] = *(VuMtx *)&numtx_identity;
        WorldTransforms[NumChildren] = *(VuMtx *)&numtx_identity;
        Child->SetTransform(&WorldTransforms[NumChildren]);
        NumChildren++;
    }
}

Geom *CompoundGeom::Clone() {
    CompoundGeom *c = new CompoundGeom(NumChildren);
    if (c == 0) {
        return 0;
    }
    for (int i = 0; i < NumChildren; i++) {
        Geom *g = Children[i]->Clone();
        c->AddChild(g, LocalTransforms[i]);
    }
    return c;
}
