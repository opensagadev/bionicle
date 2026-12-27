// from matohero src/gameapi/DynoSDK/Contact/ContactPoint.h
#ifndef DYNO_CONTACTPOINT_H
#define DYNO_CONTACTPOINT_H

#include "gameapi/DynoSDK/VuVec.h"
#include "gameapi/DynoSDK/Toolkit/Memory.h"

struct Material;

/* A contact point, a node in a manifold's list (PS2: gameapi/DynoSDK/Engine; the PC has no
 * vtable, so Next is at 0). */
struct ContactPoint2 : DynoMem<ContactPoint2> {
    /* Placement new, for the builders that have the pool's allocation inline. */
    static void *operator new(size_t, void *p) {
        return p;
    }

    using DynoMemBase::operator new;

    ContactPoint2 *Next;
    VuVec Point;
    VuVec Normal;
    VuVec Lamda;
    float Depth;
    unsigned int Hash;
    Material *MaterialA;
    Material *MaterialB;
    int TerrainType;

    ContactPoint2(VuVec &P, VuVec &N, float D, unsigned int H, Material *A, Material *B, int Unused);
};

inline ContactPoint2::ContactPoint2(VuVec &P, VuVec &N, float D, unsigned int H, Material *A, Material *B, int Unused) {
    Point = P;
    Normal = N;
    Depth = D;
    Hash = H;
    Next = 0;
    MaterialA = A;
    MaterialB = B;
    TerrainType = 0;
}

#endif
