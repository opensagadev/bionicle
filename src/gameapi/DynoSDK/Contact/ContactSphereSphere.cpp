// from matohero src/gameapi/DynoSDK/Contact/ContactSphereSphere.cpp
#include "gameapi/DynoSDK/Contact/Manifold.h"
#include "gameapi/DynoSDK/Contact/ContactPoint.h"
#include "gameapi/DynoSDK/Geoms/SphereGeom.h"

ContactPoint2 *GetManifoldSphereSphere(Geom *SphereA, Geom *SphereB) {
    VuVec Normal = SphereA->Position() - SphereB->Position();
    float fMag;
    fMag = VuVecMagnitude(&Normal);
    float SumRad = ((SphereGeom *)SphereB)->Radius + ((SphereGeom *)SphereA)->Radius;
    if (fMag > 0.0f && fMag <= SumRad) {
        Normal *= 1.0f / fMag;
        VuVec v = Normal * ((SphereGeom *)SphereA)->Radius;
        VuVec PointA = SphereA->Position() - v;
        return new ContactPoint2(PointA, Normal, SumRad - fMag, 1, 0, 0, 0);
    }
    return 0;
}
