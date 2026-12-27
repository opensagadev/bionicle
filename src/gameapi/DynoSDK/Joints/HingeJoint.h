// from matohero src/gameapi/DynoSDK/Joints/HingeJoint.h
#ifndef DYNO_HINGEJOINT_H
#define DYNO_HINGEJOINT_H

#include "gameapi/DynoSDK/Entities/RigidBody.h"
#include "gameapi/DynoSDK/Engine/Island.h"
#include "gameapi/DynoSDK/Joints/Constraint.h"

/* gameapi/DynoSDK/Joints/HingeJoint.cpp: an axis joint (PS2 names). The axes are in each
 * body's space, the levers are the anchor's offsets from each body. */
struct HingeJoint : Joint, DynoMem<HingeJoint> {
    VuVec HingeAxisA;
    VuVec HingeAxisB;
    VuVec HingeLeverA;
    VuVec HingeLeverB;
    float Lamdas[5];
    float LinearErp;
    float AngularErp;

    HingeJoint(RigidBody *A, RigidBody *B, VuVec &Point, VuVec &Axis);
    void ConnectBodies(RigidBody *A, RigidBody *B, VuVec &Point, VuVec &Axis);
    virtual void Render();
    virtual void AddConstraints(Constraint *C);
    virtual void GetLamdas(Constraint *C);
};

#endif
