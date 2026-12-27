// from matohero src/gameapi/DynoSDK/Contact/ContactSphereEllipse.cpp
#include <new>
#include "gameapi/DynoSDK/Contact/Manifold.h"
#include "gameapi/DynoSDK/Contact/ContactPoint.h"
#include "gameapi/DynoSDK/Contact/ContactShapes.h"

ContactPoint2 *GetManifoldSphereEllipse(Geom *sphere, Geom *ellipse) {
    VuVec SP = sphere->Position();
    VuVec EP = ellipse->Position();
    SP.y *= 1.0f / ((EllipseView *)ellipse)->YScale;
    EP.y = 1.0f / ((EllipseView *)ellipse)->YScale * EP.y;
    VuVec Norm = EP - SP;
    ContactPoint2 *Manifold = 0;
    Norm.y = Norm.y / ((EllipseView *)ellipse)->YScale;
    float fMag;
    fMag = VuVecMagnitude(&Norm);
    float RadSum = ((EllipseView *)ellipse)->Radius + ((SphereGeom *)sphere)->Radius;
    if (fMag < RadSum) {
        Norm *= 1.0f / fMag;
        VuVec v = Norm * ((SphereGeom *)sphere)->Radius;
        VuVec Point = v + sphere->Position();
        float Depth = RadSum - fMag;
        Norm = -Norm;
        Manifold = (ContactPoint2 *)Memory::Alloc(sizeof(ContactPoint2));
        if (Manifold) {
            Material *SphereMaterial = sphere->MyMaterial;
            Manifold = new (Manifold) ContactPoint2(Point, Norm, Depth, 1, SphereMaterial, ellipse->MyMaterial, 0);
        }
    }
    return Manifold;
}
