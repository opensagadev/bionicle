// from matohero src/gameapi/DynoSDK/Contact/ContactEllipseMesh.cpp
#include "gameapi/DynoSDK/Contact/Manifold.h"
#include "gameapi/DynoSDK/Contact/ContactPoint.h"
#include "gameapi/DynoSDK/Geoms/MeshGeom.h"

ContactPoint2 *GetManifoldEllipseMesh(Geom *mesh, Geom *ellipse) {
    ContactPoint2 *Manifold = 0;
    for (int i = 0; i < ((MeshGeom *)mesh)->NumTris; i++) {
        VuVec A;
        VuVec B;
        VuVec C;
        ((MeshGeom *)mesh)->GetWorldTri(i, A, B, C);
        GetManifoldTriangleEllipse(Manifold, C, B, A, ellipse, i, 0);
    }
    return Manifold;
}
