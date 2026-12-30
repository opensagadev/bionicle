// from matohero src/gameapi/DynoSDK/Joints/BallJoint.cpp
extern "C" {
#include "nu2api/numath/nuvec.h"
}
#include <float.h>
#include "gameapi/DynoSDK/Joints/BallJoint.h"
#include "gameapi/DynoSDK/Entities/RigidBody.h"
#include "gameapi/DynoSDK/Engine/RigidMass.h"
#include "gameapi/DynoSDK/Toolkit/DynoDraw.h"

/* A point joint: the two anchors are kept together (PS2: gameapi/DynoSDK/Joints/
 * BallJoint.cpp). */

BallJoint::BallJoint(RigidBody *A, RigidBody *B, VuVec &Point) {
    Enabled = false;
    Body1 = 0;
    Body2 = 0;
    Erp = 0.5f;
    Lamdas.Set(0.0f, 0.0f, 0.0f);
    ConnectBodies(A, B, Point);
}

void BallJoint::ConnectBodies(RigidBody *A, RigidBody *B, VuVec &Point) {
    Body1 = A;
    Body2 = B;
    if (A) {
        A->SleepCounter = -1;
    }
    if (B) {
        B->SleepCounter = -1;
    }
    Wp2 = Point;
    Wp1 = Wp2;
    r1.Set(0.0f, 0.0f, 0.0f);
    r2.Set(0.0f, 0.0f, 0.0f);
    if (Body1) {
        r1 = Point - *(VuVec *)Body1->MyRigidMass;
        NuVecInvMtxRotate((NUVEC *)&r1, (NUVEC *)&r1, (NUMTX *)&Body1->GetTransform());
    }
    if (Body2) {
        r2 = Point - *(VuVec *)Body2->MyRigidMass;
        NuVecInvMtxRotate((NUVEC *)&r2, (NUVEC *)&r2, (NUMTX *)&Body2->GetTransform());
    }
    Enabled = true;
}

void BallJoint::GetLamdas(Constraint *C) {
    float *L = &Lamdas.x;
    L[0] = C[ConstraintIndex].Lamda;
    L[1] = C[ConstraintIndex + 1].Lamda;
    L[2] = C[ConstraintIndex + 2].Lamda;
}

void BallJoint::Render() {
    RenderPoint(Wp1, 0.2f, 0xff0000ff);
    RenderPoint(Wp2, 0.2f, 0xff0000ff);
    RenderLine(Wp1, Wp2, 0xff0000ff);
    if (Body1) {
        RenderLine(Wp1, *(VuVec *)Body1->MyRigidMass, 0xffffffff);
    }
    if (Body2) {
        RenderLine(Wp2, *(VuVec *)Body2->MyRigidMass, 0xffffffff);
    }
}

/* D = V rotated by W (as a row vector). */
static __inline void Rotate(VuVec &D, const VuMtx &W, const VuVec &V) {
    D.z = (W.m[0][2] * V.x) + (W.m[1][2] * V.y) + (W.m[2][2] * V.z);
    D.x = (W.m[0][0] * V.x) + (W.m[1][0] * V.y) + (W.m[2][0] * V.z);
    D.y = (W.m[0][1] * V.x) + (W.m[1][1] * V.y) + (W.m[2][1] * V.z);
}

void BallJoint::AddConstraints(Constraint *C) {
    VuVec R2;
    VuVec R1;
    if (Body1) {
        const VuVec &Local = r1;
        Rotate(R1, Body1->GetTransform(), Local);
        Wp1 = R1 + Body1->MyRigidMass->WorldCom;
    }
    if (Body2) {
        Rotate(R2, Body2->GetTransform(), r2);
        Wp2 = R2 + Body2->MyRigidMass->WorldCom;
    }
    const VuVec &Arm2 = R2;
    const VuVec &Arm1 = R1;
    VuVec d = SubFwd(Wp2, Wp1);
    RigidMass *M1 = Body1 ? Body1->MyRigidMass : 0;
    RigidMass *M2 = Body2 ? Body2->MyRigidMass : 0;

    C->Body1 = M1;
    C->Body2 = M2;
    C->J1l = VuVec(1.0f, 0.0f, 0.0f);
    C->J1a = VuVec(0.0f, -Arm1.z, Arm1.y);
    C->J2l = VuVec(-1.0f, 0.0f, 0.0f);
    C->J2a = VuVec(0.0f, Arm2.z, -Arm2.y);
    C->c = d.x * Erp;
    C->Lamda = Lamdas.x;
    C->Dependency = 0;
    C->hi() = FLT_MAX;
    C->lo() = -FLT_MAX;

    C++;
    C->Body1 = M1;
    C->Body2 = M2;
    C->J1l = VuVec(0.0f, 1.0f, 0.0f);
    C->J1a = VuVec(Arm1.z, 0.0f, -Arm1.x);
    C->J2l = VuVec(0.0f, -1.0f, 0.0f);
    C->J2a = VuVec(-Arm2.z, 0.0f, Arm2.x);
    C->c = d.y * Erp;
    C->hi() = FLT_MAX;
    C->lo() = -FLT_MAX;
    C->Dependency = 0;
    C->Lamda = Lamdas.y;

    C++;
    C->Body1 = M1;
    C->Body2 = M2;
    C->J1l = VuVec(0.0f, 0.0f, 1.0f);
    C->J1a = VuVec(-Arm1.y, Arm1.x, 0.0f);
    C->J2l = VuVec(0.0f, 0.0f, -1.0f);
    C->J2a.Set(Arm2.y, -Arm2.x, 0.0f);
    C->c = d.z * Erp;
    C->Lamda = Lamdas.z;
    C->Dependency = 0;
    C->hi() = FLT_MAX;
    C->lo() = -FLT_MAX;
    NumConstraints = 3;
}
