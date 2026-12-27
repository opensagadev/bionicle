// from matohero src/gameapi/DynoSDK/Contact/ContactTerrainConvex.cpp
#include "gameapi/DynoSDK/Contact/Manifold.h"
#include "gameapi/DynoSDK/Contact/ContactPoint.h"
#include "gameapi/DynoSDK/Geoms/KdTerrain.h"
#include "gameapi/DynoSDK/Geoms/TriangleGeom.h"

void GetManifoldConvex(ContactPoint2 *&Manifold, GjkConvex &A, GjkConvex &B);

ContactPoint2 *GetManifoldTerrainConvex(Geom *terrain, Geom *convex) {
    VuVec Min;
    VuVec Max;
    int QuadList[500];

    convex->GetMinMax(Min, Max);
    int NumQuads = ((KdTerrain *)terrain)->GetQuadsInAABB(Min, Max, 500, QuadList);
    VuVec *Verts = ((KdTerrain *)terrain)->Verts;
    ContactPoint2 *Manifold = 0;
    TriangleGeom Tri;
    for (int i = 0; i < NumQuads; i++) {
        KdQuad *Quad = &((KdTerrain *)terrain)->Quads[QuadList[i]];
        VuVec *A = &Verts[Quad->Indeces[0]];
        VuVec *B = &Verts[Quad->Indeces[1]];
        VuVec *C = &Verts[Quad->Indeces[2]];
        VuVec *D = &Verts[Quad->Indeces[3]];
        Tri.Initialise(*C, *B, *A);
        GetManifoldConvex(Manifold, Tri, *(GjkConvex *)convex);
        if (Quad->Indeces[2] != Quad->Indeces[3]) {
            Tri.Initialise(*A, *D, *C);
            GetManifoldConvex(Manifold, Tri, *(GjkConvex *)convex);
        }
    }
    return Manifold;
}
