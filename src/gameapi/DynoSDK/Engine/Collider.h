// from matohero src/gameapi/DynoSDK/Engine/Collider.h
#ifndef DYNO_COLLIDER_H
#define DYNO_COLLIDER_H

#include "nu2api/nucore/nutypes.h"
#include "gameapi/DynoSDK/VuVec.h"
#include "gameapi/DynoSDK/Toolkit/Memory.h"

/* gameapi/DynoSDK/Engine/Collider.cpp: a geom's entry in the broad phase. */
struct Geom;

struct Collider : DynoMem<Collider> {
    Geom *Shape;
    struct BroadPhase *Scene;
    i16 PointIndex[3][2];
    i16 Counter;

    Collider(Geom *Shape);
    void SetMinMax(VuVec &Min, VuVec &Max);
    void GetMinMax(VuVec &Min, VuVec &Max);
    void Render();
};

#endif
