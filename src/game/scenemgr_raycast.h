// from matohero src/game/scenemgr_raycast.h
#ifndef SCENEMGR_RAYCAST_H
#define SCENEMGR_RAYCAST_H

#include "game/scenemgr.h"
#include "gameapi/DynoSDK/Engine/DynoScene.h"
#include "gameapi/DynoSDK/Geoms/Geom.h"

inline Geom *SceneManager::RayCast(VuVec &Origin, VuVec &Dir, float &Tofi, int Flags, RayResult *Result) {
    RayResult tmp;
    DynoRay ray;

    if (Result == NULL) {
        Result = &tmp;
    }
    ray.Origin = Origin;
    ray.Normal = Dir;
    ray.Length = Tofi;
    ray.MinTime = 0.0f;
    ray.MaxTime = ray.Length;
    Geom *g = Scene->RayCast(ray, *Result, (RayFlags)0, (u16)Flags);
    Tofi = Result->Tofi;
    return g;
}

__forceinline Geom *SceneManager::RayCast(VuVec &Origin, VuVec &Dir, float Length, int Flags) {
    DynoRay Ray;
    RayResult Result;

    Ray.Origin = Origin;
    Ray.Normal = Dir;
    Ray.Length = Length;
    Ray.MinTime = 0.0f;
    Ray.MaxTime = Length;
    return Scene->RayCast(Ray, Result, (RayFlags)0, (u16)Flags);
}

#endif
