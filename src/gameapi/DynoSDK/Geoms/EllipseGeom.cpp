// from matohero src/gameapi/DynoSDK/Geoms/EllipseGeom.cpp
#include <math.h>
#include "gameapi/DynoSDK/Geoms/EllipseGeom.h"
#include "gameapi/DynoSDK/Engine/Collider.h"
#include "gameapi/DynoSDK/Toolkit/DynoDraw.h"

/* An ellipsoid shape, a sphere squashed along Y (PS2: gameapi/DynoSDK/Geoms/EllipseGeom.cpp). */

EllipseGeom::EllipseGeom(float SphereRadius, float Yscale) {
    Transform = 0;
    SqrRadius = SphereRadius * SphereRadius;
    Smoothing = 0;
    Type = ELLIPSE;
    Radius = SphereRadius;
    YScale = Yscale;
    MyMaterial = 0;
}

void EllipseGeom::GetMinMax(VuVec &min, VuVec &max) {
    if (Transform) {
        VuVec Rad;
        Rad.x = Radius;
        Rad.y = Radius * YScale;
        Rad.z = Radius;
        min = Position() - Rad;
        max = Position() + Rad;
    }
}

void EllipseGeom::Render() {
    RenderEllipse(Position(), Radius, YScale, 0xffff0000);
}

bool EllipseGeom::RayCast(DynoRay &R, RayResult &Result, RayFlags Flags) {
    VuVec PminusC;
    VuVec Origin = R.Origin;
    VuVec Normal = R.Normal;
    VuVec SpherePos = Position();
    Origin.y *= 1.0f / YScale;
    Normal[1] *= 1.0f / YScale;
    SpherePos.y *= 1.0f / YScale;
    PminusC = Origin - SpherePos;

    float c = PminusC.x * Normal.x + Normal[2] * PminusC.z + Normal[1] * PminusC.y;
    float d = c * c - (PminusC.z * PminusC.z + PminusC.y * PminusC.y + PminusC.x * PminusC.x - SqrRadius);
    if (d < 0.0f) {
        return false;
    }
    d = (float)sqrt(d);
    float maxt = d - c;
    float mint = -c - d;
    if (maxt < 0.0f) {
        return false;
    }
    if (mint > R.Length) {
        return false;
    }
    if (Flags & RAY_NOEMBED) {
        if (mint < 0.0f) {
            return false;
        }
    }
    Result.Tofi = mint;
    if (Flags & RAY_NOEMBED) {
        if (mint < 0.0f) {
            return false;
        }
    }
    if (Flags & RAY_NORMAL) {
        VuVec Hit;
        Hit = R.Normal * mint;
        Result.HitPoint = Hit;
        Result.HitNormal = Result.HitPoint - Position();
    }
    return true;
}

bool EllipseGeom::SphereCast(DynoRay &R, RayResult &Result, RayFlags Flags) {
    VuVec Direction = R.Normal * R.Length;
    float oldRadius = Radius;
    float oldSqrRadius = SqrRadius;
    float r = R.Radius + Radius;
    Radius = r;
    SqrRadius = r * r;
    bool hit = RayCast(R, Result, Flags);
    Radius = oldRadius;
    SqrRadius = oldSqrRadius;
    if (!hit) {
        return false;
    }
    Direction = Direction * Result.Tofi;
    Result.HitPoint = Direction + R.Origin;
    Result.HitNormal = Result.HitPoint - Position();
    return true;
}

VuVec EllipseGeom::SupportPoint(const VuVec &v) {
    float f = Radius / v.Magnitude();
    VuVec Pos;
    Pos = v * f;
    Pos.y = Pos.y * YScale;
    Pos += Position();
    return Pos;
}

void EllipseGeom::SupportFeature(VuVec &Normal, GjkFeature &Feature) {
    Feature.Points[0] = Feature.Cp;
    Feature.Radius = 0.0f;
    Feature.NumPoints = 1;
}

void EllipseGeom::UpdateMinMax() {
    if (Proxy) {
        VuVec Min;
        VuVec Max;
        GetMinMax(Min, Max);
        Proxy->SetMinMax(Min, Max);
    }
}
