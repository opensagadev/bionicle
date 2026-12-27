// from matohero src/gameapi/DynoSDK/Engine/BroadPhase.h
#ifndef DYNO_BROADPHASE_H
#define DYNO_BROADPHASE_H

#include "gameapi/DynoSDK/DynoTerrain.h"
#include "gameapi/DynoSDK/Toolkit/Memory.h"
#include "gameapi/DynoSDK/Engine/Collider.h"
#include "gameapi/DynoSDK/Engine/EndPointList.h"

/* gameapi/DynoSDK/Engine/BroadPhase.cpp: sweep and prune over the colliders' boxes. PS2
 * names; the PC layout has no padding after the empty DynoMem base. */
struct Encounter {
    Collider *C0;
    Collider *C1;
    int Type; /* 0: the boxes began to overlap, 1: they stopped */
};

struct BroadPhase : DynoMem<BroadPhase> {
    int NumColliders;
    int MaxColliders;
    EndPointList PointList[3];
    int NumEncounters;
    int MaxEncounters;
    Encounter *EncounterList;

    BroadPhase(int MaxColliders, int MaxEncounters);
    void RenderColliders();
    bool AddCollider(Collider *C, VuVec &Min, VuVec &Max);
    void RemoveCollider(Collider *C);
    int AABBCastColliders2D(DynoRay &Ray, VuVec &Extents, Collider **List, int MaxColliders);
    bool Overlap(int Axis, Collider *A, Collider *B);
};

#endif
