// from matohero src/gameapi/DynoSDK/Contact/ContactSphereMesh.cpp
#include "gameapi/DynoSDK/Contact/Manifold.h"
#include "gameapi/DynoSDK/Contact/ContactPoint.h"
#include "gameapi/DynoSDK/Geoms/MeshGeom.h"

ContactPoint2 *GetManifoldSphereMesh(Geom *mesh, Geom *sphere) {
    ContactPoint2 *Manifold = 0;
    for (int i = 0; i < ((MeshGeom *)mesh)->NumTris; i++) {
        VuVec C;
        VuVec B;
        VuVec A;
        ((MeshGeom *)mesh)->GetWorldTri(i, A, B, C);
        GetManifoldTriangleSphere(Manifold, A, B, C, sphere, i, 0);
    }
    return Manifold;
}
