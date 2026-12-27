// from matohero src/gameapi/DynoSDK/Entities/RigidBody.h
#ifndef DYNO_RIGIDBODY_H
#define DYNO_RIGIDBODY_H

#include "nu2api/nucore/nutypes.h"

extern "C" {
#include "nu2api/nu3d/nugscn.h"
}
#include "gameapi/DynoSDK/VuVec.h"
#include "gameapi/DynoSDK/Toolkit/ListNode.h"
#include "gameapi/DynoSDK/Toolkit/Memory.h"

struct Geom;
struct Island;
struct RigidMass;
struct SpecialObj;
struct DynoUserData;

/* gameapi/DynoSDK/Entities/RigidBody.cpp: a body of the Dyno physics scene (the PS2's
 * layout; its members are private there, public here so the other Dyno files can reach
 * them without the friend declarations). */
struct RigidBody : ListNode<RigidBody>, DynoMem<RigidBody> {
    Geom *Geometry;
    Island *MyIsland;
    RigidMass *MyRigidMass;
    SpecialObj *MySpecial;
    DynoUserData *AppData;
    i16 SleepCounter;
    i16 Pinned : 1;
    i16 InScene : 1;
    i16 Sleeping : 1;
    i16 KeyFramed : 1;
    i16 Hibernating : 1;
    i16 OrigonalHState : 1;
    VuMtx Transform;

    RigidBody();
    RigidBody(RigidMass *Motion, Geom *Shape);
    ~RigidBody();
    void SetTransform(VuMtx &T);
    VuMtx &GetTransform();
    void UpdateTransforms();
    void SetShape(Geom *G);
    void SetRigidMass(RigidMass *Rm);
    void SetUserData(DynoUserData *Ud);
    void SetKeyFramed(bool KF);
    void Sleep();
    void WakeUp();
    void Hibernate();
    bool SetSpecial(NUHSPECIAL &Special, bool IsInstance);
    void RenderGeoms();
    void RenderSpecial();
    void Reset();
    void UpdateSpecial();
    void UpdateGeometry();
    void SleepTest(float invdt);
    void IntegrateKeyFramed(float invdt);
};

#endif
