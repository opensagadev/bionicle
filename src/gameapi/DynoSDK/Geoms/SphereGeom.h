// from matohero src/gameapi/DynoSDK/Geoms/SphereGeom.h
#ifndef DYNO_SPHEREGEOM_H
#define DYNO_SPHEREGEOM_H

#include "gameapi/DynoSDK/Geoms/Geom.h"

/* gameapi/DynoSDK/Geoms/SphereGeom.cpp: a sphere about the transform's position. */
struct SphereGeom : GjkConvex, DynoMem<SphereGeom> {
    float Radius;
    float SqrRadius;

    SphereGeom(float SphereRadius);

    void InitSphere(float SphereRadius);
    virtual float GetRadius();
    virtual void UpdateMinMax();
    virtual void GetMinMax(VuVec &min, VuVec &max);
    virtual void Render();
    virtual bool RayCast(DynoRay &R, RayResult &Result, RayFlags Flags);
    virtual bool SphereCast(DynoRay &R, RayResult &Result, RayFlags Flags);
    virtual bool EllipseCast(DynoRay &R, RayResult &Result, RayFlags Flags);
    virtual Geom *Clone();
    virtual VuVec SupportPoint(const VuVec &v);
    virtual void SupportFeature(VuVec &Normal, GjkFeature &Feature);
};

#endif
