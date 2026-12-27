// from matohero src/gameapi/DynoSDK/Geoms/TriangleGeom.h
#ifndef DYNO_TRIANGLEGEOM_H
#define DYNO_TRIANGLEGEOM_H

#include "gameapi/DynoSDK/Geoms/Geom.h"

/* gameapi/DynoSDK/Geoms/TriangleGeom.cpp: one triangle of a mesh, as a convex shape. PS2
 * names; the PC layout is 4 bytes shorter than the PS2's. The vertices are in world space. */
struct TriangleGeom : GjkConvex {
    VuVec FaceNorm;
    VuVec VeroniNorms[3];
    VuVec Verts[3];
    VuVec Min;
    VuVec Max;
    int PolyIndex;
    int MaterialIndex;
    int ReferenceCount;
    TriangleGeom **Owner;

    void Initialise(VuVec &A, VuVec &B, VuVec &C);
    virtual void UpdateMinMax();
    virtual void Render();
    virtual VuVec SupportPoint(const VuVec &v);
    virtual void SupportFeature(VuVec &Normal, GjkFeature &Feature);
};

#endif
