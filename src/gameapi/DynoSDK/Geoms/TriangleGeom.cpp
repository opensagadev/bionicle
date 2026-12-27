// from matohero src/gameapi/DynoSDK/Geoms/TriangleGeom.cpp
extern "C" {
#include "nu2api/numath/nuvec.h"
}
#include "gameapi/DynoSDK/Geoms/TriangleGeom.h"
#include "gameapi/DynoSDK/Toolkit/DynoDraw.h"

/* A triangle shape (PS2: gameapi/DynoSDK/Geoms/TriangleGeom.cpp). */

void TriangleGeom::Render() {
    RenderLine(Verts[0], Verts[1], -1);
    RenderLine(Verts[1], Verts[2], -1);
    RenderLine(Verts[2], Verts[0], -1);
}

void TriangleGeom::Initialise(VuVec &A, VuVec &B, VuVec &C) {
    Verts[0] = A;
    Verts[1] = B;
    Verts[2] = C;
    VuVec Edges[3];
    Edges[0].x = Verts[1].x - Verts[0].x;
    Edges[0].y = Verts[1].y - Verts[0].y;
    Edges[0].z = Verts[1].z - Verts[0].z;
    Edges[1].x = Verts[2].x - Verts[0].x;
    Edges[1].y = Verts[2].y - Verts[0].y;
    Edges[1].z = Verts[2].z - Verts[0].z;
    Edges[2].x = Verts[2].x - Verts[1].x;
    Edges[2].y = Verts[2].y - Verts[1].y;
    Edges[2].z = Verts[2].z - Verts[1].z;
    VuVec *N = &FaceNorm;
    NuVecCross((NUVEC *)N, (NUVEC *)&Edges[1], (NUVEC *)&Edges[0]);
    NuVecNorm((NUVEC *)N, (NUVEC *)N);
    N->w = 1.0f;
}
