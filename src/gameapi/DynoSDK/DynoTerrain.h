// from matohero src/gameapi/DynoSDK/DynoTerrain.h
#ifndef DYNOTERRAIN_H
#define DYNOTERRAIN_H

#include "nu2api/nucore/nutypes.h"

/* The parts of TT's Dyno physics SDK (gameapi/DynoSDK on the PS2) that NewTerrain.cpp
 * uses; PS2 names and layouts, C++ only. This header's name is ours. */

#include "gameapi/DynoSDK/VuVec.h"
#include "gameapi/DynoSDK/Toolkit/Memory.h"

enum RayFlags {
    RAY_DEFAULT = 0,
    RAY_NORMAL = 1,
    RAY_HITPOINT = 2,
    RAY_NOBACKFACE = 4,
    RAY_NOEMBED = 8,
    RAY_PENDEPTH = 16,
    RAY_NORMAL_AND_NOEMBED = 9
};

struct DynoRay {
    VuVec Origin;
    VuVec Normal;
    float Length;
    float MinTime;
    float MaxTime;
    float Radius;
    float YScale;

    DynoRay() {
    }

    DynoRay(VuVec &origin, VuVec &vel);
};

struct RayResult {
    float Tofi;
    VuVec HitPoint;
    VuVec HitNormal;
    int FaceIndex;
    i16 TerrainType;
    i16 FilterType;
    float EmbeddedDist;
    float MinDist;
    VuVec EPoint;
    bool Errored;
    bool Embedded;

    RayResult &operator=(const RayResult &r);
};

/* A terrain triangle: its normal and three corners. The corners' w words hold the
 * terrain type and filter. */
struct DynoTri {
    VuVec Normal;
    VuVec Verts[3];

    i16 GetTerrainType() {
        return *(i16 *)&Verts[0].w;
    }

    i16 GetTerrainFilter() {
        return *(i16 *)&Verts[1].w;
    }

    void CalculateNormal();

    void Init(VuVec &A, VuVec &B, VuVec &C) {
        Verts[0] = A;
        Verts[1] = B;
        Verts[2] = C;
        CalculateNormal();
    }

    void Init(VuVec &A, VuVec &B, VuVec &C, i16 Type, i16 Filter);
    float SqrDistance(VuVec &P, VuVec &ClosestPoint);
    bool RayCast(DynoRay &ray, RayResult &result, RayFlags flags);
    bool SphereCast(DynoRay &Ray, RayResult &Result, RayFlags Flags);
};

struct KdTerrain;

#endif
