// from matohero src/gameapi/DynoSDK/Geoms/EllipseGeom.h
#ifndef DYNO_ELLIPSEGEOM_H
#define DYNO_ELLIPSEGEOM_H

#include "gameapi/DynoSDK/Geoms/Geom.h"
#include "gameapi/DynoSDK/Geoms/SphereGeom.h"

/* gameapi/DynoSDK/Geoms/EllipseGeom.cpp: an ellipsoid squashed along Y. PS2 names; the PC
 * layout is 0x10 shorter than the PS2's. */

struct EllipseGeom : GjkConvex, DynoMem<SphereGeom> {
    float Radius;
    float SqrRadius;
    int Smoothing;
    float YScale;

    EllipseGeom(float SphereRadius, float Yscale);
    virtual void UpdateMinMax();
    virtual void GetMinMax(VuVec &min, VuVec &max);
    virtual void Render();
    virtual bool RayCast(DynoRay &R, RayResult &Result, RayFlags Flags);
    virtual bool SphereCast(DynoRay &R, RayResult &Result, RayFlags Flags);
    virtual VuVec SupportPoint(const VuVec &v);
    virtual void SupportFeature(VuVec &Normal, GjkFeature &Feature);
};

#endif
