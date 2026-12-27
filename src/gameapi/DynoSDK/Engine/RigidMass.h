// from matohero src/gameapi/DynoSDK/Engine/RigidMass.h
#ifndef DYNO_RIGIDMASS_H
#define DYNO_RIGIDMASS_H

#include "gameapi/DynoSDK/VuVec.h"
#include "gameapi/DynoSDK/Toolkit/Memory.h"

/* gameapi/DynoSDK/Engine/RigidMass.cpp: a body's mass and motion state. PS2 layout; the
 * members are public here (the PS2 has them private with RigidBody a friend). */
struct RigidMass : DynoMem<RigidMass> {
    VuVec WorldCom;
    VuVec Rotation;
    VuVec LinearVelocity;
    VuVec AngularVelocity;
    VuVec LocalCom;
    VuVec NetForce;
    VuVec NetTorque;
    float Mass;
    float InverseMass;
    float InverseInertia[6];
    int Damped : 1;
    VuMtx *WorldInertia;

    RigidMass();                           /* the default: Initialise */
    RigidMass(float Mass, VuVec &Extents); /* a box's mass and inertia */
    RigidMass(float Mass, float Radius);   /* a sphere's */
    RigidMass(float Mass, VuMtx &Inertia); /* from an inertia tensor */
    float GetMass();
    void SetMass(float kgmass);
    void SetCentreOfMass(VuVec &Com);
    void SetInertia(float iXX, float iYY, float iZZ);
    void SetInertia(VuMtx &LocalInertia);
    void SetBoxInertia(float mass, VuVec &Extents);
    void SetSphereInertia(float mass, float Radius);
    void ApplyImpulseForce(VuVec &Force);
    void ApplyImpulseForce(VuVec &Force, VuVec &WorldPoint);
    void ApplyContactImpulse(VuVec &WorldPoint, VuVec &Normal, VuVec &Velocity, float PMass, float Restitution);
    void IntegrateVelocity(float dt);
    void IntegratePosition(float dt);
    void SetTransform(VuMtx *T);
    void GetTransform(VuMtx *T);
    void Reset();
    void Initialise();
    void CalculateWorldInertia(VuMtx &WorldInertia);
    void BodgeVelocities(VuMtx &OldT, VuMtx &NewT, float invdt);
};

void InertiaParallelAxis(VuMtx &I, float Mass, VuVec &Offset);

#endif
