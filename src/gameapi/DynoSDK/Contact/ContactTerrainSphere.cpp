// from matohero src/gameapi/DynoSDK/Contact/ContactTerrainSphere.cpp
#include "gameapi/DynoSDK/Contact/Manifold.h"
#include "gameapi/DynoSDK/Contact/ContactPoint.h"
#include "gameapi/DynoSDK/Geoms/KdTerrain.h"

ContactPoint2 *GetManifoldTerrainSphere(Geom *terrain, Geom *sphere) {
    VuVec Min;
    VuVec Max;
    int QuadList[500];

    sphere->GetMinMax(Min, Max);
    int NumQuads = ((KdTerrain *)terrain)->GetQuadsInAABB(Min, Max, 500, QuadList);
    VuVec *Verts = ((KdTerrain *)terrain)->Verts;
    ContactPoint2 *Manifold = 0;
    for (int i = 0; NumQuads > i; i++) {
        int PolyIndex = QuadList[i];
        KdQuad *Quad = &((KdTerrain *)terrain)->Quads[PolyIndex];
        VuVec *A = &Verts[Quad->Indeces[0]];
        VuVec *C = &Verts[Quad->Indeces[2]];
        VuVec *D = &Verts[Quad->Indeces[3]];
        GetManifoldTriangleSphere(Manifold, *C, Verts[Quad->Indeces[1]], *A, sphere, PolyIndex, Quad->Material);
        if (Quad->Indeces[2] != Quad->Indeces[3]) {
            GetManifoldTriangleSphere(Manifold, *A, *D, *C, sphere, PolyIndex | 0x20000, Quad->Material);
        }
    }
    return Manifold;
}
