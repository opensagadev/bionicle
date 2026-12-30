// from matohero src/gameapi/DynoSDK/Engine/Island.h
#ifndef DYNO_ISLAND_H
#define DYNO_ISLAND_H

#include <math.h>
#include "nu2api/nucore/nutypes.h"
#include "gameapi/DynoSDK/Toolkit/ListNode.h"
#include "gameapi/DynoSDK/Toolkit/Memory.h"
#include "gameapi/DynoSDK/Joints/ContactJoint.h"

struct RigidBody;
struct Geom;
struct DynoScene;
struct Island;

/* gameapi/DynoSDK/Agents/Agent.cpp: a pair of geoms in contact. */
struct Constraint;

struct Agent : ListNode<Agent>, DynoMem<Agent> {
    Geom *GeomA;
    Geom *GeomB;
    Island *MyIsland;
    LinkedList<ContactJoint> Joints;

    Agent(Geom *a, Geom *b);
    void RenderManifold();
    bool UpdateManifold(DynoScene *Scene);
    void AddConstraints(DynoScene *Scene);
    void GetConstraints(DynoScene *Scene);
};

/* A constraint between two bodies (PS2 names; the PC has
 * the vtable first). AddConstraints fills in NumConstraints rows of the scene's constraint
 * array and GetLamdas reads the solved multipliers back. */
struct Joint : ListNode<Joint> {
    bool Enabled;
    RigidBody *Body1;
    RigidBody *Body2;
    int NumConstraints;
    int ConstraintIndex;
    virtual void Render() = 0;
    virtual void AddConstraints(Constraint *C) = 0;
    virtual void GetLamdas(Constraint *C) = 0;

    static void PlaneSpace(VuVec &N, VuVec &P, VuVec &Q);
};

/* |f| through the integer bits. */
static __inline float JointAbs(float f) {
    float r;

    *(int *)&r = *(int *)&f & 0x7fffffff;
    return r;
}

/* Two unit vectors P and Q at right angles to N and to each other. */
inline void Joint::PlaneSpace(VuVec &N, VuVec &P, VuVec &Q) {
    if (JointAbs(N[2]) > 0.70710677f) {
        float a = N[1] * N[1] + N[2] * N[2];
        float k = 1.0f / sqrtf(a);
        P.Set(0.0f, -N[2] * k, N[1] * k);
        Q.Set(a * k, -N[0] * P[2], N[0] * P[1]);
    } else {
        float a = N[0] * N[0] + N[1] * N[1];
        float k = 1.0f / sqrtf(a);
        P.Set(-N[1] * k, N[0] * k, 0.0f);
        Q.Set(-N[2] * P[1], N[2] * P[0], a * k);
    }
}

/* gameapi/DynoSDK/Engine/Island.cpp: a group of touching bodies that sleep and wake
 * together. Layout so far as RigidBody needs it. */
struct Island : ListNode<Island>, DynoMem<Island> {
    i16 Active : 1;
    i16 Subdivide : 1;
    i16 HasSweptAgents : 1;
    LinkedList<RigidBody> BodyList;
    LinkedList<Joint> JointList;
    LinkedList<Agent> AgentList;

    __forceinline Island() {
        Active = 0;
        Subdivide = 0;
        HasSweptAgents = 0;
    }

    void Render();
    void Evolve(DynoScene *Scene);
    void Sweep(DynoScene *Scene);
    void MergeIsland(Island *Other, DynoScene *Scene);
    void AddBody(RigidBody *B);
    void ReleaseBody(RigidBody *B);
    void AddJoint(Joint *J);
    void ReleaseAgent(Agent *A);
    void AddAgent(Agent *A);
};

#endif
