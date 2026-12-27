// from matohero src/gameapi/DynoSDK/Contact/ContactSphereCapsule.cpp
#include <math.h>
#include <new>
#include "gameapi/DynoSDK/Contact/Manifold.h"
#include "gameapi/DynoSDK/Contact/ContactPoint.h"
#include "gameapi/DynoSDK/Contact/ContactShapes.h"
#include "gameapi/DynoSDK/Toolkit/GeometryFuncs.h"

ContactPoint2 *GetManifoldSphereCapsule(Geom *sphere, Geom *capsule) {
    VuVec &Axis = *(VuVec *)&capsule->Transform->m[1][0];
    VuVec P1 = SubFwd(capsule->Position(), ScaleFwd(((CapsuleView *)capsule)->HalfLength, Axis));
    VuVec P2 = ScaleFwd(((CapsuleView *)capsule)->HalfLength, Axis).AddFwd(capsule->Position());
    VuVec ClosestPoint;
    ClosestPointOnLine(sphere->Position(), P1, P2, ClosestPoint);
    VuVec Norm = SubFwd(sphere->Position(), ClosestPoint);
    float fMagSqr = Norm.x * Norm.x + Norm.y * Norm.y + Norm[2] * Norm[2];
    float RadSum = ((CapsuleView *)capsule)->Radius + ((SphereGeom *)sphere)->Radius;
    float RadSumSqr = RadSum * RadSum;
    if (fMagSqr <= RadSumSqr) {
        float fMag = sqrtf(fMagSqr);
        float Depth = RadSum - fMag;
        float inv = 1.0f / fMag;
        Norm[0] = Norm[0] * inv;
        Norm[1] = Norm[1] * inv;
        Norm[2] = Norm[2] * inv;
        VuVec r = Norm * ((SphereGeom *)sphere)->Radius;
        ClosestPoint = sphere->Position() - r;
        void *mem = Memory::Alloc(sizeof(ContactPoint2));
        if (mem) {
            Material *SphereMaterial = sphere->MyMaterial;
            Material *CapsuleMaterial = capsule->MyMaterial;
            return new (mem) ContactPoint2(ClosestPoint, Norm, Depth, 0, SphereMaterial, CapsuleMaterial, 0);
        }
    }
    return 0;
}
