// from matohero src/gameapi/DynoSDK/Geoms/ConvexMesh.h
#ifndef DYNO_CONVEXMESH_H
#define DYNO_CONVEXMESH_H

#include "nu2api/nucore/nutypes.h"
#include "gameapi/DynoSDK/Geoms/Geom.h"
#include "gameapi/DynoSDK/Engine/DynoSetData.h"

/* gameapi/DynoSDK/Geoms/ConvexMesh.cpp: a convex hull from the level's physics data. PS2
 * names; the PC layout is 0x10 shorter than the PS2's. The polygons index the vertices
 * through Indeces; each has a normal. */
struct ConvexMesh : GjkConvex, DynoMem<ConvexMesh> {
    VuVec Extents;
    float Radius;
    u16 NumTris;
    u16 NumVerts;
    u16 NumPolys;
    u16 NumIndecies;
    VuVec *Verts;
    VuVec *Normals;
    dynoPolygon *Polys;
    u16 *Indeces;
    u16 *PolyIndeces;
    bool Convex;

    ConvexMesh(dynoConvexMesh &Mesh);
    ConvexMesh(ConvexMesh &Other);
    void Set(u16 nv, VuVec *v, dynoPolygon *po, u16 *ix, int ni, int np);
    void CalculateExtents();
    void ComputeNormals();
    void Initialise();
    virtual void UpdateMinMax();
    virtual void GetMinMax(VuVec &min, VuVec &max);
    virtual void Render();
    virtual bool EllipseCast(DynoRay &R, RayResult &Result, RayFlags Flags);
    virtual Geom *Clone();
    virtual VuVec SupportPoint(const VuVec &v);
    virtual void SupportFeature(VuVec &Normal, GjkFeature &Feature);
    virtual void GetPosition(VuVec &Pos);
};

#endif
