// from matohero src/game/scenemgr_spherecast.h
#ifndef SCENEMGR_SPHERECAST_H
#define SCENEMGR_SPHERECAST_H

#include "game/scenemgr.h"
#include "gameapi/DynoSDK/Engine/DynoScene.h"
#include "gameapi/DynoSDK/Geoms/Geom.h"

inline Geom *SceneManager::SphereCast(VuVec &Origin, VuVec &Dir, float Radius, float YScale, float &Tofi, RayResult *Result) {
    DynoRay Ray;
    RayResult Local;

    if (Result == NULL) {
        Result = &Local;
    }
    Ray.Origin = Origin;
    Ray.Length = Tofi;
    Ray.Normal = Dir;
    Ray.MinTime = 0.0f;
    Ray.MaxTime = Ray.Length;
    Ray.Radius = Radius;
    Ray.YScale = YScale;
    Geom *C = Scene->BionicleCast(Ray, *Result, RAY_PENDEPTH, 0xffff);
    if (Result->Tofi < 0.0f) {
        Result->Tofi = 0.0f;
    }
    Tofi = Result->Tofi;
    return C;
}

#endif
