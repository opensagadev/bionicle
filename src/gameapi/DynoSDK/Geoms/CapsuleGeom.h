// from matohero src/gameapi/DynoSDK/Geoms/CapsuleGeom.h
#ifndef DYNO_CAPSULEGEOM_H
#define DYNO_CAPSULEGEOM_H

#include "gameapi/DynoSDK/Geoms/Geom.h"

/* gameapi/DynoSDK/Geoms/CapsuleGeom.cpp: a capsule along the transform's Y axis. HalfLength
 * is the distance from the centre to each end sphere's centre. PS2 names; the PC layout is
 * 0x4 shorter than the PS2's (no padding word before HalfLength). */
struct CapsuleGeom : GjkConvex, DynoMem<CapsuleGeom> {
    float HalfLength;
    float Radius;
    float SqrRadius;
    float radius;
    float sqrradius;

    CapsuleGeom(float SphereRadius, float Length);

    virtual void UpdateMinMax();
    virtual void GetMinMax(VuVec &min, VuVec &max);
    virtual void Render();
    virtual bool RayCast(DynoRay &R, RayResult &Result, RayFlags Flags);

    virtual Geom *Clone() {
        return new CapsuleGeom(Radius, HalfLength + HalfLength);
    }

    virtual float Volume();
    virtual void GetInertiaTensor(float Mass, VuMtx &I);
    virtual float GetRadius();
    virtual VuVec SupportPoint(const VuVec &v);
    virtual void SupportFeature(VuVec &Normal, GjkFeature &Feature);
};

#endif
