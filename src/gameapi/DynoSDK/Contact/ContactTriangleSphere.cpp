// from matohero src/gameapi/DynoSDK/Contact/ContactTriangleSphere.cpp
#include <new>
extern "C" {
#include "nu2api/numath/nuvec.h"
}
#include "gameapi/DynoSDK/Contact/Manifold.h"
#include "gameapi/DynoSDK/Contact/ContactPoint.h"
#include "gameapi/DynoSDK/Geoms/SphereGeom.h"
#include "gameapi/DynoSDK/DynoTerrain.h"

void GetManifoldTriangleSphere(ContactPoint2 *&Manifold, VuVec &A, VuVec &B, VuVec &C, Geom *Sphere, int Index, int Terrain) {
    DynoTri Tri;
    VuVec ClosestPoint;

    Tri.Init(A, B, C);
    float SqrDist = Tri.SqrDistance(Sphere->Position(), ClosestPoint);
    if (SqrDist <= ((SphereGeom *)Sphere)->SqrRadius) {
        VuVec Norm = ClosestPoint - Sphere->Position();
        NuVecNorm((NUVEC *)&Norm, (NUVEC *)&Norm);
        Norm.w = 1.0f;
        float Depth = ((SphereGeom *)Sphere)->SqrRadius - SqrDist;
        void *mem = Memory::Alloc(sizeof(ContactPoint2));
        if (mem) {
            Material *SphereMaterial = Sphere->MyMaterial;
            ContactPoint2 *Cp = new (mem) ContactPoint2(ClosestPoint, Norm, Depth, Index, SphereMaterial, 0, Terrain);
            if (Cp) {
                Cp->Next = Manifold;
                Manifold = Cp;
            }
        }
    }
}
