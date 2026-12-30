/* The ray cast that takes its length by value. It has a header of its own because target.cpp sees only this one. */
#ifndef SCENEMGR_RAYLENGTH_H
#define SCENEMGR_RAYLENGTH_H

#include "game/scenemgr.h"
#include "gameapi/DynoSDK/Engine/DynoScene.h"
#include "gameapi/DynoSDK/Geoms/Geom.h"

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
