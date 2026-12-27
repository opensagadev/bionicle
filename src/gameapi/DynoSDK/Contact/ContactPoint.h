// from matohero src/gameapi/DynoSDK/Contact/ContactPoint.h
#ifndef DYNO_CONTACTPOINT_H
#define DYNO_CONTACTPOINT_H

#include "gameapi/DynoSDK/VuVec.h"
#include "gameapi/DynoSDK/Toolkit/Memory.h"

struct Material;

#define VU_MAGNITUDE(vec, result)                                                                                                          \
    {                                                                                                                                      \
        VuVec *vp_ = &(vec);                                                                                                               \
        __asm mov eax, vp_ __asm movaps xmm0, [eax] __asm mulps xmm0, xmm0 __asm movaps xmm1, xmm0 __asm shufps xmm1, xmm1,                \
            0x55 __asm addss xmm0, xmm1 __asm movhlps xmm1, xmm0 __asm addss xmm0, xmm1 __asm sqrtss xmm0, xmm0 __asm movss result, xmm0   \
    }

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
