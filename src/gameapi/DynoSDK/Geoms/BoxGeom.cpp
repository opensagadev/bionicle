// from matohero src/gameapi/DynoSDK/Geoms/BoxGeom.cpp
extern "C" {
#include "nu2api/numath/nuvec.h"
}
#include "gameapi/DynoSDK/Geoms/BoxGeom.h"
#include "gameapi/DynoSDK/Engine/Collider.h"
#include "gameapi/DynoSDK/Toolkit/DynoDraw.h"

/* A box shape (PS2: gameapi/DynoSDK/Geoms/BoxGeom.cpp). */

// BoxGeom::`scalar deleting destructor'

static __inline float AbsF(float f) {
    float r;

    *(int *)&r = *(int *)&f & 0x7fffffff;
    return r;
}

/* The same for a vector's lanes, through an integer register. */
static __inline float FabsLane(float f) {
    int i = *(int *)&f;
    float r;

    *(int *)&r = i & 0x7fffffff;
    return r;
}

static __inline void VuVecFabs(VuVec &r, const VuVec &v) {
    r.x = FabsLane(v.x);
    float y = FabsLane(v.y);
    float z = FabsLane(v.z);
    r.y = y;
    r.z = z;
}

/* v turned by the matrix's upper three rows. */
static __inline void VuVecRotate(VuVec &r, const VuVec &v, const VuMtx &m) {
    float x = (v.x * m.m[0][0]) + (v.y * m.m[1][0]) + (v.z * m.m[2][0]);
    float y = (v.x * m.m[0][1]) + (v.y * m.m[1][1]) + (v.z * m.m[2][1]);
    float z = (v.x * m.m[0][2]) + (v.y * m.m[1][2]) + (v.z * m.m[2][2]);
    r.z = z;
    r.x = x;
    r.y = y;
}

BoxGeom::~BoxGeom() {
}

BoxGeom::BoxGeom(const VuVec &e) {
    VuVec &v = Extents;

    Type = BOX;
    v.x = e.x;
    v.y = e.y;
    v.z = e.z;
}

bool BoxGeom::EllipseCast(DynoRay &R, RayResult &Result, RayFlags Flags) {
    return SphereCast(R, Result, Flags);
}

void BoxGeom::InitBox(const VuVec &e) {
    Extents.x = e.x;
    Extents.y = e.y;
    Extents.z = e.z;
}

void BoxGeom::GetMinMax(VuVec &min, VuVec &max) {
    min = SubFwd(Position(), Radius);
    max = Radius + Position();
}

void BoxGeom::Render() {
    Transform->m[0][3] = 0.0f;
    Transform->m[1][3] = 0.0f;
    Transform->m[2][3] = 0.0f;
    Transform->m[3][3] = 1.0f;
    VuVec e(Extents.x, Extents.y, Extents.z);
    RenderBox(*Transform, e, 0xff00ffff);
}

float BoxGeom::Volume() {
    return Extents.z * Extents.y * Extents.x * 8.0f;
}

void BoxGeom::GetInertiaTensor(float Mass, VuMtx &I) {
    float a = Extents.x + Extents.x;
    float b = Extents.y + Extents.y;
    float c = Extents.z + Extents.z;
    I.Zero();
    float c2 = c * c;
    float b2 = b * b;
    float k = Mass * (1.0f / 12.0f);
    I[0].x = (b2 + c2) * k;
    float a2 = a * a;
    I[1].y = (c2 + a2) * k;
    I[2].z = (a2 + b2) * k;
}

Geom *BoxGeom::Clone() {
    VuVec MyExtents(Extents.x, Extents.y, Extents.z);
    return new BoxGeom(MyExtents);
}

void BoxGeom::UpdateMinMax() {
    VuMtx FabsTransform;

    VuVecFabs(FabsTransform[0], (*Transform)[0]);
    VuVecFabs(FabsTransform[1], (*Transform)[1]);
    VuVecFabs(FabsTransform[2], (*Transform)[2]);
    VuVecRotate(Radius, Extents, FabsTransform);
    VuVec Min = Position() - Radius;
    VuVec Max = Radius + Position();
    if (Proxy) {
        Proxy->SetMinMax(Min, Max);
    }
}

VuVec BoxGeom::SupportPoint(const VuVec &v) {
    VuMtx *T = Transform;
    VuVec V;
    NuVecInvMtxRotate((NUVEC *)&V, (NUVEC *)&v, (NUMTX *)T);
    float ez = V.z < 0.0f ? -Extents.z : Extents.z;
    float ey = V.y < 0.0f ? -Extents.y : Extents.y;
    float ex = V.x < 0.0f ? -Extents.x : Extents.x;
    float px = ey * T->m[1][0] + ez * T->m[2][0] + ex * T->m[0][0];
    float py = ex * T->m[0][1] + ey * T->m[1][1] + ez * T->m[2][1];
    V.z = ex * T->m[0][2] + ey * T->m[1][2] + ez * T->m[2][2];
    V.x = px;
    V.y = py;
    return V.AddFwd(*(VuVec *)&T->m[3][0]);
}

float BoxGeom::SqrDistance(VuVec &Point, VuVec &ClosestPoint, float MaxSqrDist) {
    VuMtx *T = Transform;
    VuVec s = SubFwd(Point, *(VuVec *)&T->m[3][0]);
    VuVec D;
    NuVecInvMtxRotate((NUVEC *)&D, (NUVEC *)&s, (NUMTX *)T);
    VuVec *Axis = (VuVec *)Transform;

    VuVec (VuVec::*Mul)(float) const = &VuVec::operator*;
    if (D.x <= -Extents.x) {
        s += Axis[0] * Extents.x;
    } else {
        if (D.x < Extents.x) {
            s -= (Axis[0].*Mul)(D.x);
        } else {
            s -= (Axis[0].*Mul)(Extents.x);
        }
    }
    if (D.y <= -Extents.y) {
        s += Axis[1] * Extents.y;
    } else {
        if (D.y < Extents.y) {
            s -= (Axis[1].*Mul)(D.y);
        } else {
            s -= (Axis[1].*Mul)(Extents.y);
        }
    }
    if (D.z <= -Extents.z) {
        s += Axis[2] * Extents.z;
    } else {
        if (D.z < Extents.z) {
            s -= (Axis[2].*Mul)(D.z);
        } else {
            s -= (Axis[2].*Mul)(Extents.z);
        }
    }
    D = SubFwd(Point, s);
    ClosestPoint = D;
    return (s.x * s.x) + (s.y * s.y) + (s.z * s.z);
}

bool BoxGeom::RayCast(DynoRay &R, RayResult &Result, RayFlags Flags) {
    float tmax = R.Length;
    VuMtx *T = Transform;
    int axis = 0;
    float tmin = -3.4028235e38f;
    VuVec *N;
    {
        VuVec O = R.Origin - Position();
        VuVec D;
        NuVecInvMtxRotate((NUVEC *)&O, (NUVEC *)&O, (NUMTX *)T);
        N = &R.Normal;
        NuVecInvMtxRotate((NUVEC *)&D, (NUVEC *)N, (NUMTX *)Transform);
        for (int i = 0; i < 3; i++) {
            if (AbsF(D[i]) < 0.001f) {
                if (O[i] < -Extents[i]) {
                    return false;
                }
                if (O[i] > Extents[i]) {
                    return false;
                }
            } else {
                float invDir = 1.0f / D[i];
                float t0 = (-Extents[i] - O[i]) * invDir;
                float t1 = (Extents[i] - O[i]) * invDir;
                if (t0 > t1) {
                    float t = t0;
                    t0 = t1;
                    t1 = t;
                }
                if (t1 < tmax) {
                    tmax = t1;
                }
                if (t0 > tmin) {
                    axis = i;
                    tmin = t0;
                }
                if (tmin > tmax) {
                    return false;
                }
            }
        }
    }
    if (tmax < 0.0f) {
        return false;
    }
    if (Flags & RAY_NOEMBED) {
        if (tmin < 0.0f) {
            return false;
        }
    }
    if (Flags != 0) {
        VuVec *Row = (VuVec *)((char *)Transform + axis * 16);
        Result.HitNormal = *Row;
        if (R.Normal.Dot(Result.HitNormal) > 0.0f) {
            Result.HitNormal.x = Result.HitNormal.x * -1.0f;
            Result.HitNormal.y = Result.HitNormal.y * -1.0f;
            Result.HitNormal.z = Result.HitNormal.z * -1.0f;
        }
        Result.HitPoint = (*N * tmin).AddFwd(R.Origin);
    }
    Result.Tofi = tmin;
    return true;
}

bool BoxGeom::SphereCast(DynoRay &R, RayResult &Result, RayFlags Flags) {
    VuVec Rel = R.Origin - Position();
    if (Rel.x * R.Normal.x + Rel.y * R.Normal.y + Rel.z * R.Normal.z > 0.0f) {
        return false;
    }

    Extents[0] += R.Radius;
    Extents[1] += R.Radius;
    Extents[2] += R.Radius;
    bool hit = RayCast(R, Result, Flags);
    Extents[0] -= R.Radius;
    Extents[1] -= R.Radius;
    Extents[2] -= R.Radius;
    if (!hit) {
        return false;
    }
    Result.HitPoint = R.Origin + R.Normal * Result.Tofi;
    VuVec Closest;
    SqrDistance(Result.HitPoint, Closest, 3.4028235e38f);
    Result.HitNormal = Result.HitPoint - Closest;
    return true;
}

void BoxGeom::SupportFeature(VuVec &Normal, GjkFeature &Feature) {
    float Sign = 1.0f;
    float MaxCosAngle = -3.4028235e38f;
    Feature.ReverseWinding = false;
    int Face = 0;
    for (int i = 0; i < 3; i++) {
        float Cos = ((VuVec *)Transform)[i].Dot(Normal);
        float FabsCos = AbsF(Cos);
        if (FabsCos > MaxCosAngle) {
            Face = i;
            Sign = Cos < 0.0f ? -1.0f : 1.0f;
            MaxCosAngle = FabsCos;
            VuVec Norm = ((VuVec *)Transform)[i] * Sign;
            Feature.Normal = Norm;
            Feature.ReverseWinding = Sign < 0.0f;
        }
    }
    float *E = &Extents.x;
    int a = (Face + 1) % 3;
    int b = (Face + 2) % 3;
    VuVec Dir;
    Dir = ((VuVec *)Transform)[Face] * Sign;
    VuVec Ea = ((VuVec *)Transform)[a] * E[a];
    VuVec Eb = ((VuVec *)Transform)[b] * E[b];
    VuVec FaceNormal = Dir * E[Face];
    Feature.Radius = 0.0f;
    Feature.NumPoints = 4;
    Feature.Points[0] = Eb + (Ea + FaceNormal.AddFwd(*(VuVec *)Transform->m[3]));
    Feature.Points[1] = (Ea + FaceNormal.AddFwd(*(VuVec *)Transform->m[3])) - Eb;
    Feature.Points[2] = (FaceNormal.AddFwd(*(VuVec *)Transform->m[3]) - Ea) - Eb;
    Feature.Points[3] = Eb + (FaceNormal.AddFwd(*(VuVec *)Transform->m[3]) - Ea);
}
