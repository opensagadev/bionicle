// from matohero src/gameapi/DynoSDK/Joints/HingeJoint.cpp
extern "C" {
#include "nu2api/numath/nuvec.h"
}
#include <float.h>
#include "gameapi/DynoSDK/Joints/HingeJoint.h"
#include "gameapi/DynoSDK/Entities/RigidBody.h"
#include "gameapi/DynoSDK/Engine/RigidMass.h"

/* An axis joint: a ball joint at the anchor that also keeps the two bodies' axes together
 * (PS2: gameapi/DynoSDK/Joints/HingeJoint.cpp). */

HingeJoint::HingeJoint(RigidBody *A, RigidBody *B, VuVec &Point, VuVec &Axis) {
    LinearErp = 1.5f;
    AngularErp = 0.8f;
    NumConstraints = 5;
    for (int i = 0; i < 5; i++) {
        Lamdas[i] = 0.0f;
    }
    ConnectBodies(A, B, Point, Axis);
}

void HingeJoint::ConnectBodies(RigidBody *A, RigidBody *B, VuVec &Point, VuVec &Axis) {
    Body1 = A;
    Body2 = B;
    VuVec N = Axis;
    NuVecNorm((NUVEC *)&N, (NUVEC *)&N);
    HingeAxisA.Set(N.x, N.y, N.z);
    HingeAxisB.Set(N.x, N.y, N.z);
    HingeLeverA = Point;
    HingeLeverB = Point;
    N.w = 1.0f;
    if (A) {
        NuVecInvMtxRotate((NUVEC *)&HingeAxisA, (NUVEC *)&N, (NUMTX *)&Body1->GetTransform());
        HingeLeverA = Point - *(VuVec *)Body1->MyRigidMass;
        NuVecInvMtxRotate((NUVEC *)&HingeLeverA, (NUVEC *)&HingeLeverA, (NUMTX *)&Body1->GetTransform());
    }
    if (B) {
        NuVecInvMtxRotate((NUVEC *)&HingeAxisB, (NUVEC *)&N, (NUMTX *)&Body2->GetTransform());
        HingeLeverB = Point - *(VuVec *)Body2->MyRigidMass;
        NuVecInvMtxRotate((NUVEC *)&HingeLeverB, (NUVEC *)&HingeLeverB, (NUMTX *)&Body2->GetTransform());
    }
    for (int i = 0; i < 5; i++) {
        Lamdas[i] = 0.0f;
    }
    Enabled = true;
}

void HingeJoint::Render() {
}

void HingeJoint::GetLamdas(Constraint *C) {
    Constraint *Base = &C[ConstraintIndex];
    Lamdas[0] = Base[0].Lamda;
    Lamdas[1] = Base[1].Lamda;
    Lamdas[2] = Base[2].Lamda;
    Lamdas[3] = Base[3].Lamda * 0.5f;
    Lamdas[4] = Base[4].Lamda * 0.5f;
}

/* D = V rotated by W (as a row vector). */
static __inline void Rotate(VuVec &D, const VuMtx &W, const VuVec &V) {
    D.z = (W.m[0][2] * V.x) + (W.m[1][2] * V.y) + (W.m[2][2] * V.z);
    D.x = (W.m[0][0] * V.x) + (W.m[1][0] * V.y) + (W.m[2][0] * V.z);
    D.y = (W.m[0][1] * V.x) + (W.m[1][1] * V.y) + (W.m[2][1] * V.z);
}

/* The same, worked out before D is written. */
static __inline void RotateAxis(VuVec &D, const VuMtx &W, const VuVec &V) {
    float x = (W.m[0][0] * V.x) + (W.m[1][0] * V.y) + (W.m[2][0] * V.z);
    float y = (W.m[0][1] * V.x) + (W.m[1][1] * V.y) + (W.m[2][1] * V.z);
    float z = (W.m[0][2] * V.x) + (W.m[1][2] * V.y) + (W.m[2][2] * V.z);
    D.z = z;
    D.x = x;
    D.y = y;
}

/* Both with the vector first. */
static __inline void RotateBy(VuVec &D, const VuVec &V, const VuMtx &W) {
    Rotate(D, W, V);
}

static __inline void RotateAxisBy(VuVec &D, const VuVec &V, const VuMtx &W) {
    RotateAxis(D, W, V);
}

static __inline void Assign(VuVec &D, const VuVec &V) {
    D = V;
}

static __inline float Dot(const VuVec &a, const VuVec &b) {
    return (a.x * b.x) + (a.y * b.y) + (a.z * b.z);
}

void HingeJoint::AddConstraints(Constraint *C) {
    VuVec LeverA;
    VuVec LeverB;
    VuVec AxisA = HingeAxisA;
    VuVec AxisB = HingeAxisB;
    VuVec PointA = HingeLeverA;
    VuVec PointB = HingeLeverB;
    VuVec HingeError;
    VuVec d;
    VuVec u1;
    VuVec u2;
    if (Body1) {
        RotateBy(LeverA, HingeLeverA, Body1->GetTransform());
        RotateAxisBy(AxisA, HingeAxisA, Body1->GetTransform());
        PointA = LeverA + Body1->MyRigidMass->WorldCom;
    }
    if (Body2) {
        VuMtx &T = Body2->GetTransform();
        Rotate(LeverB, T, HingeLeverB);
        RotateAxis(AxisB, Body2->GetTransform(), HingeAxisB);
        PointB = LeverB + Body2->MyRigidMass->WorldCom;
    }
    HingeError = PointB - PointA;
    NuVecCross((NUVEC *)&d, (NUVEC *)&AxisA, (NUVEC *)&AxisB);
    LinearErp = 0.3f;
    AngularErp = 0.5f;
    Joint::PlaneSpace(AxisA, u1, u2);

    C[0].J1l.Set(1.0f, 0.0f, 0.0f);
    C[0].J1a.Set(0.0f, -LeverA.z, LeverA.y);
    C[0].J2l.Set(-1.0f, 0.0f, 0.0f);
    C[0].J2a.Set(0.0f, LeverB.z, -LeverB.y);
    C[0].c = LinearErp * HingeError.x;

    C[1].J1l.Set(0.0f, 1.0f, 0.0f);
    C[1].J1a.Set(LeverA.z, 0.0f, -LeverA.x);
    C[1].J2l.Set(0.0f, -1.0f, 0.0f);
    C[1].J2a.Set(-LeverB.z, 0.0f, LeverB.x);
    C[1].c = HingeError.y * LinearErp;

    C[2].J1l.Set(0.0f, 0.0f, 1.0f);
    C[2].J1a.Set(-LeverA.y, LeverA.x, 0.0f);
    C[2].J2l.Set(0.0f, 0.0f, -1.0f);
    C[2].J2a.Set(LeverB.y, -LeverB.x, 0.0f);
    C[2].c = HingeError.z * LinearErp;

    C[3].J1l.Set(0.0f, 0.0f, 0.0f);
    Assign(C[3].J1a, u1);
    C[3].J2l.Set(0.0f, 0.0f, 0.0f);
    C[3].J2a = -u1;
    C[3].c = -(Dot(u1, d) * AngularErp);

    C[4].J1l.Set(0.0f, 0.0f, 0.0f);
    Assign(C[4].J1a, u2);
    C[4].J2l.Set(0.0f, 0.0f, 0.0f);
    C[4].J2a = -u2;
    C[4].c = -(Dot(u2, d) * AngularErp);

    RigidMass *M1 = Body1 ? Body1->MyRigidMass : 0;
    RigidMass *M2 = Body2 ? Body2->MyRigidMass : 0;
    for (int i = 0; i < 5; i++) {
        C[i].Body1 = M1;
        C[i].Body2 = M2;
        C[i].hi() = FLT_MAX;
        C[i].lo() = -FLT_MAX;
        C[i].Dependency = 0;
        C[i].Lamda = Lamdas[i];
    }
    NumConstraints = 5;
}
