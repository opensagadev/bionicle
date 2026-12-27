// from matohero src/gameapi/DynoSDK/Joints/BallJoint.h
#ifndef DYNO_BALLJOINT_H
#define DYNO_BALLJOINT_H

#include "gameapi/DynoSDK/Entities/RigidBody.h"
#include "gameapi/DynoSDK/Engine/Island.h"
#include "gameapi/DynoSDK/Joints/Constraint.h"

/* gameapi/DynoSDK/Joints/BallJoint.cpp: a point joint (PS2 names). r1 and r2 are the
 * anchor in each body's space, Wp1 and Wp2 the same points in the world. */
struct BallJoint : Joint, DynoMem<BallJoint> {
    VuVec r1;
    VuVec r2;
    VuVec Wp1;
    VuVec Wp2;
    float Erp;
    VuVec Lamdas;

    BallJoint(RigidBody *A, RigidBody *B, VuVec &Point);
    void ConnectBodies(RigidBody *A, RigidBody *B, VuVec &Point);
    virtual void Render();
    virtual void AddConstraints(Constraint *C);
    virtual void GetLamdas(Constraint *C);
};

#endif
