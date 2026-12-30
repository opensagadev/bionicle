// from matohero src/gameapi/DynoSDK/Contact/ContactTerrainBox.cpp
#include "gameapi/DynoSDK/Contact/Manifold.h"
#include "gameapi/DynoSDK/Contact/ContactPoint.h"
#include "gameapi/DynoSDK/Geoms/KdTerrain.h"
#include "gameapi/DynoSDK/Geoms/TriangleGeom.h"

/* Which of a quad's two triangles is being tested (written, never read). */
int TriIndex;

static __inline float Dot(const VuVec &a, const VuVec &b) {
    return (a.x * b.x) + (a.y * b.y) + (a.z * b.z);
}

VuVec TriangleGeom::SupportPoint(const VuVec &v) {
    VuVec Dots;
    Dots[0] = Dot(v, Verts[0]);
    Dots[1] = Dot(v, Verts[1]);
    Dots[2] = Dot(v, Verts[2]);
    int MaxAxis = 0;
    if (Dots[1] > Dots[0]) {
        MaxAxis = 1;
    }
    if (Dots.z > Dots[MaxAxis]) {
        MaxAxis = 2;
    }
    return Verts[MaxAxis];
}

void TriangleGeom::SupportFeature(VuVec &Normal, GjkFeature &Feature) {
    Feature.Radius = 0.0f;
    Feature.NumPoints = 3;
    Feature.Normal = FaceNorm;
    Feature.ReverseWinding = true;
    Feature.Points[0] = Verts[0];
    Feature.Points[1] = Verts[1];
    Feature.Points[2] = Verts[2];
}

ContactPoint2 *GetManifoldTerrainBox(Geom *terrain, Geom *box) {
    VuVec Min;
    VuVec Max;
    int QuadList[500];

    box->GetMinMax(Min, Max);
    int NumQuads = ((KdTerrain *)terrain)->GetQuadsInAABB(Min, Max, 500, QuadList);
    VuVec *Verts = ((KdTerrain *)terrain)->Verts;
    ContactPoint2 *Manifold = 0;
    TriangleGeom Tri;
    for (int i = 0; i < NumQuads; i++) {
        int PolyIndex = QuadList[i];
        KdQuad *Quad = &((KdTerrain *)terrain)->Quads[PolyIndex];
        VuVec *A = &Verts[Quad->Indeces[0]];
        VuVec *B = &Verts[Quad->Indeces[1]];
        VuVec *C = &Verts[Quad->Indeces[2]];
        VuVec *D = &Verts[Quad->Indeces[3]];
        TriIndex = 0;
        GetManifoldTriangleBox(Manifold, *C, *B, *A, box, Quad->Material, PolyIndex);
        TriIndex = 1;
        if (Quad->Indeces[2] != Quad->Indeces[3]) {
            GetManifoldTriangleBox(Manifold, *A, *D, *C, box, Quad->Material, PolyIndex | 0x20000);
        }
    }
    for (ContactPoint2 *Cp = Manifold; Cp; Cp = Cp->Next) {
        Cp->MaterialA = 0;
        Cp->MaterialB = box->GetMaterial();
    }
    return Manifold;
}
