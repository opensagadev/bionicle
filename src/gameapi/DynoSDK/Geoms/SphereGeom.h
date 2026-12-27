// from matohero src/gameapi/DynoSDK/Geoms/SphereGeom.h
#ifndef DYNO_SPHEREGEOM_H
#define DYNO_SPHEREGEOM_H

#include "gameapi/DynoSDK/Geoms/Geom.h"

#ifndef DYNO_CTOR_ATTR
#define DYNO_CTOR_ATTR
#endif

/* gameapi/DynoSDK/Geoms/SphereGeom.cpp: a sphere about the transform's position. */
struct SphereGeom : GjkConvex, DynoMem<SphereGeom> {
    float Radius;
    float SqrRadius;

    DYNO_CTOR_ATTR SphereGeom(float SphereRadius) {
        Radius = SphereRadius;
        SqrRadius = SphereRadius * SphereRadius;
        Type = SPHERE;
    }

    void InitSphere(float SphereRadius);
    virtual float GetRadius();
    virtual void UpdateMinMax();
    virtual void GetMinMax(VuVec &min, VuVec &max);
    virtual void Render();
    virtual bool RayCast(DynoRay &R, RayResult &Result, RayFlags Flags);
    virtual bool SphereCast(DynoRay &R, RayResult &Result, RayFlags Flags);
    virtual bool EllipseCast(DynoRay &R, RayResult &Result, RayFlags Flags);
    virtual Geom *Clone();
    virtual VuVec SupportPoint(VuVec &v);
    virtual void SupportFeature(VuVec &Normal, GjkFeature &Feature);
};

#endif
