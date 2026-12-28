// from matohero src/gameapi/DynoSDK/Contact/ContactTerrainBox.cpp
#include "gameapi/DynoSDK/Contact/Manifold.h"
#include "gameapi/DynoSDK/Contact/ContactPoint.h"
#include "gameapi/DynoSDK/Geoms/KdTerrain.h"
#include "gameapi/DynoSDK/Geoms/TriangleGeom.h"

/* Which of a quad's two triangles is being tested (written, never read). */
int TriIndex;

VuVec TriangleGeom::SupportPoint(const VuVec &v) {
    VuVec Dots;
    Dots.x = (Verts[0].z * v.z + Verts[0].y * v.y) + Verts[0].x * v.x;
    Dots.y = (Verts[1].z * v.z + Verts[1].y * v.y) + v.x * Verts[1].x;
    Dots.z = Verts[2].x * v.x + (Verts[2].y * v.y + Verts[2].z * v.z);
    int MaxAxis;
    MaxAxis = 0;
    if (Dots.y > Dots.x) {
        MaxAxis = 1;
    }
    if (Dots.z > (&Dots.x)[MaxAxis]) {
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
