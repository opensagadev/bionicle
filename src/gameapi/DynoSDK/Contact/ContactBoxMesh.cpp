// from matohero src/gameapi/DynoSDK/Contact/ContactBoxMesh.cpp
#include "gameapi/DynoSDK/Contact/Manifold.h"
#include "gameapi/DynoSDK/Contact/ContactPoint.h"
#include "gameapi/DynoSDK/Geoms/MeshGeom.h"

ContactPoint2 *GetManifoldBoxMesh(Geom *mesh, Geom *box) {
    ContactPoint2 *Manifold = 0;
    for (int i = 0; i < ((MeshGeom *)mesh)->NumTris; i++) {
        VuVec A;
        VuVec B;
        VuVec C;
        ((MeshGeom *)mesh)->GetWorldTri(i, A, B, C);
        GetManifoldTriangleBox(Manifold, C, B, A, box, 0, i);
    }
    return Manifold;
}
