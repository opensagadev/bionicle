// from matohero src/gameapi/DynoSDK/Geoms/Geom.cpp
extern "C" {
#include "nu2api/numath/numtx.h"
}
#include "gameapi/DynoSDK/Geoms/Geom.h"
#include "gameapi/DynoSDK/Engine/DynoScene.h"

// Geom::`scalar deleting destructor'

Geom::Geom() {
    Body = 0;
    Proxy = 0;
    MyMaterial = 0;
    Transform = 0;
    Group = 0;
    Convex = 0;
    Castable = 1;
    Terrainable = 1;
    Swept = 0;
    GroupMask = 1;
}

Geom::~Geom() {
}

void Geom::SetGroup(char g) {
    if (g >= 0 && g <= 15) {
        Group = g;
        GroupMask = 1 << g;
    }
}

bool Geom::AddToScene(DynoScene *Scene) {
    return Scene->AddShape(this);
}

void Geom::RemoveFromScene(DynoScene *Scene) {
    Scene->RemoveShape(this);
}

void Geom::GetCentreOfMass(VuVec &com) {
    com.x = 0.0f;
    com.y = 0.0f;
    com.z = 0.0f;
    com.w = 1.0f;
}

void Geom::GetInertiaTensor(float Mass, VuMtx &I) {
    I = *(VuMtx *)&numtx_identity;
}

void Geom::SetBody(RigidBody *b) {
    Body = b;
}

float Geom::SqrDistance(VuVec &Point, VuVec &ClosestPoint, float MaxSqrDist) {
    return 3.4028235e38f;
}

void Geom::UpdateMinMax() {
}

void Geom::Render() {
}

void Geom::GetMinMax(VuVec &min, VuVec &max) {
}

bool Geom::SphereCast(DynoRay &R, RayResult &Result, RayFlags Flags) {
    return false;
}

bool Geom::EllipseCast(DynoRay &R, RayResult &Result, RayFlags Flags) {
    return false;
}

bool Geom::BionicleCast(DynoRay &R, RayResult &Result, RayFlags Flags) {
    return false;
}

bool Geom::ShapeCast(DynoRay &R, RayResult &Result, RayFlags Flags) {
    return false;
}

Geom *Geom::Clone() {
    return 0;
}

float Geom::Volume() {
    return 1.0f;
}

float GjkConvex::GetRadius() {
    return 0.0f;
}

void GjkConvex::SupportFeature(VuVec &Normal, GjkFeature &Feature) {
}
