// from matohero src/gameapi/DynoSDK/Contact/ContactEllipseEllipse.cpp
#include "gameapi/DynoSDK/Contact/Manifold.h"
#include "gameapi/DynoSDK/Contact/ContactPoint.h"
#include "gameapi/DynoSDK/Contact/ContactShapes.h"

ContactPoint2 *GetManifoldEllipseEllipse(Geom *EllipseA, Geom *EllipseB) {
    VuVec Normal = EllipseA->Position() - EllipseB->Position();
    float fMag;
    fMag = VuVecMagnitude(&Normal);
    if (fMag < 0.001f) {
        return 0;
    }
    float SumRad = ((EllipseView *)EllipseB)->Radius + ((EllipseView *)EllipseA)->Radius;
    if (fMag <= SumRad) {
        Normal *= 1.0f / fMag;
        VuVec v = Normal * ((EllipseView *)EllipseA)->Radius;
        VuVec PointA = EllipseA->Position() - v;
        return new ContactPoint2(PointA, Normal, SumRad - fMag, 0, EllipseA->GetMaterial(), EllipseB->GetMaterial(), 0);
    }
    return 0;
}
