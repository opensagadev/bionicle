// from matohero src/gameapi/DynoSDK/Geoms/BoxGeom.h
#ifndef DYNO_BOXGEOM_H
#define DYNO_BOXGEOM_H

#include "gameapi/DynoSDK/Geoms/Geom.h"

/* gameapi/DynoSDK/Geoms/BoxGeom.cpp: a box about the transform's position. Extents are the
 * half-sizes; Radius is the world-space half-size (the extents rotated and made positive)
 * that UpdateMinMax keeps. PS2 names; the PC layout is 0x10 shorter. */
struct BoxGeom : GjkConvex, DynoMem<BoxGeom> {
    VuVec Extents;
    VuVec Radius;
    float extents[3];

    BoxGeom(const VuVec &e);

    void InitBox(const VuVec &e);

    void GetExtents(VuVec &e) {
        e.x = Extents.x;
        e.y = Extents.y;
        e.z = Extents.z;
    }

    virtual ~BoxGeom();
    virtual void UpdateMinMax();
    virtual void GetMinMax(VuVec &min, VuVec &max);
    virtual void Render();
    virtual float SqrDistance(VuVec &Point, VuVec &ClosestPoint, float MaxSqrDist);
    virtual bool RayCast(DynoRay &R, RayResult &Result, RayFlags Flags);
    virtual bool SphereCast(DynoRay &R, RayResult &Result, RayFlags Flags);
    virtual bool EllipseCast(DynoRay &R, RayResult &Result, RayFlags Flags);
    virtual Geom *Clone();
    virtual float Volume();
    virtual void GetInertiaTensor(float Mass, VuMtx &I);
    virtual VuVec SupportPoint(const VuVec &v);
    virtual void SupportFeature(VuVec &Normal, GjkFeature &Feature);
};

#endif
