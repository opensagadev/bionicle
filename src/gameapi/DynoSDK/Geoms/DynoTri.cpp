// from matohero src/gameapi/DynoSDK/Geoms/DynoTri.cpp
extern "C" {
#include "nu2api/numath/nuvec.h"
}
#include "gameapi/DynoSDK/DynoTerrain.h"
#include "gameapi/DynoSDK/Toolkit/GeometryFuncs.h"

/* A terrain triangle's distance and sphere-cast tests (PS2: gameapi/DynoSDK/Geoms/DynoTri.cpp). */

float DynoTri::SqrDistance(VuVec &P, VuVec &ClosestPoint) {
    float va;
    float vb;
    VuVec &A = Verts[0];
    VuVec &B = Verts[1];
    VuVec &C = Verts[2];
    VuVec ab = SubFwd(B, A);
    VuVec ac = SubFwd(C, A);
    VuVec ap = SubFwd(P, A);
    float d1 = ab[0] * ap[0] + ab[1] * ap[1] + ab[2] * ap[2];
    float d2 = ac[0] * ap[0] + (ac[1] * ap[1] + ac[2] * ap[2]);
    if (d1 <= 0.0f && d2 <= 0.0f) {
        ClosestPoint[0] = A[0];
        ClosestPoint[1] = A[1];
        ClosestPoint[2] = A[2];
        ClosestPoint[3] = A[3];
        return ap[0] * ap[0] + ap[2] * ap[2] + ap[1] * ap[1];
    }
    VuVec bp = SubFwd(P, B);
    float d3 = bp[0] * ab[0] + bp[1] * ab[1] + ab[2] * bp[2];
    float d4 = bp[0] * ac[0] + bp[1] * ac[1] + bp[2] * ac[2];
    if (d3 >= 0.0f && d4 <= d3) {
        ClosestPoint[0] = B[0];
        ClosestPoint[1] = B[1];
        ClosestPoint[2] = B[2];
        ClosestPoint[3] = B[3];
        return bp[0] * bp[0] + bp[2] * bp[2] + bp[1] * bp[1];
    }
    VuVec cp = SubFwd(P, C);
    float d5 = cp[0] * ab[0] + ab[1] * cp[1] + cp[2] * ab[2];
    float d6 = cp[0] * ac[0] + cp[1] * ac[1] + ac[2] * cp[2];
    if (d6 >= 0.0f && d5 <= d6) {
        ClosestPoint[0] = C[0];
        ClosestPoint[1] = C[1];
        ClosestPoint[2] = C[2];
        ClosestPoint[3] = C[3];
        return cp[0] * cp[0] + cp[1] * cp[1] + cp[2] * cp[2];
    }

    float vc = d4 * d1 - d3 * d2;
    if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) {
        float v = d1 / (d1 - d3);
        ClosestPoint = A + ab * v;
        VuVec D = P - ClosestPoint;
        return D[0] * D[0] + D[1] * D[1] + D[2] * D[2];
    }
    vb = d5 * d2 - d6 * d1;
    if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) {
        float w = d2 / (d2 - d6);
        ClosestPoint = A + ac * w;
        VuVec D = P - ClosestPoint;
        return D[0] * D[0] + D[1] * D[1] + D[2] * D[2];
    }
    va = d3 * d6 - d4 * d5;
    VuVec bc = SubFwd(C, B);
    if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f) {
        float w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        ClosestPoint = B + bc * w;
        VuVec D = P - ClosestPoint;
        return D[0] * D[0] + D[1] * D[1] + D[2] * D[2];
    }
    float denom = 1.0f / (va + vb + vc);
    float v = vb * denom;
    float w = vc * denom;

    VuVec Q = (A + ab * v).AddFwd(ac * w);
    ClosestPoint = Q;
    VuVec D = P - ClosestPoint;
    return D[1] * D[1] + D[2] * D[2] + D[0] * D[0];
}

bool DynoTri::SphereCast(DynoRay &Ray, RayResult &Result, RayFlags Flags) {
    VuVec P;
    float toi;
    VuVec &A = Verts[0];
    VuVec &B = Verts[1];
    VuVec &Dir = Ray.Normal;
    VuVec ab = SubFwd(B, A);
    VuVec &C = Verts[2];
    VuVec ac = SubFwd(C, A);
    float dn = Dir.z * Normal.z + Dir.y * Normal.y + Dir.x * Normal.x;
    if (dn >= -1e-6f) {
        return false;
    }
    VuVec d;
    d = SubFwd(Ray.Origin, A);
    float dist = (d.x * Normal.x + d.z * Normal.z) + d.y * Normal.y;
    if (dist >= Ray.Radius) {
        float t = (Ray.Radius - dist) / dn;
        Result.Tofi = t;
        P = Ray.Origin + Dir * t;
    } else if (dist >= 0.0f) {
        Result.Tofi = 0.0f;
        P = Ray.Origin;
    } else {
        return false;
    }
    VuVec ap = SubFwd(P, A);
    float d1 = (ap.x * ab.x + ap.y * ab.y + ap.z * ab.z);
    float d2 = ac.Dot(ap);
    if (!(d1 <= 0.0f && d2 <= 0.0f)) {
        VuVec bp = SubFwd(P, B);
        float d3 = bp.Dot(ab);
        float d4 = ac.Dot(bp);
        if (d3 >= 0.0f && d4 <= d3) {
            toi = RayCastSphere(Ray.Origin, Dir, B, Ray.Radius);
            Result.Tofi = toi;
        } else {
            float vc = d4 * d1 - d2 * d3;
            if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) {
                toi = RayCastCapsule(Ray.Origin, Dir, A, B, Ray.Radius);
                Result.Tofi = toi;
            } else {
                const VuVec &cp = P - C;
                float d5 = cp.Dot(ab);
                float d6 = cp.Dot(ac);
                if (d6 >= 0.0f && d5 <= d6) {
                    Result.Tofi = RayCastSphere(Ray.Origin, Dir, C, Ray.Radius);
                    return Result.Tofi <= Ray.Length;
                } else if (d5 * d2 - d6 * d1 <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) {
                    Result.Tofi = RayCastCapsule(Ray.Origin, Dir, A, C, Ray.Radius);
                    return Result.Tofi <= Ray.Length;
                } else {
                    float va = d6 * d3 - d5 * d4;
                    if (va <= 0.0f && d4 - d3 >= 0.0f && d5 - d6 >= 0.0f) {
                        toi = RayCastCapsule(Ray.Origin, Dir, B, C, Ray.Radius);
                        Result.Tofi = toi;
                    } else {
                        return true;
                    }
                }
            }
        }
    } else {
        /* The original passes Verts[1] here, not Verts[0] (the vertex-A region casts at B). */
        toi = RayCastSphere(Ray.Origin, Dir, B, Ray.Radius);
        Result.Tofi = toi;
    }
    return toi <= Ray.Length;
}

bool DynoTri::RayCast(DynoRay &ray, RayResult &result, RayFlags flags) {
    VuVec e1;
    e1.x = Verts[1].x - Verts[0].x;
    e1[1] = Verts[1].y - Verts[0].y;
    e1.z = Verts[1].z - Verts[0].z;
    VuVec e2;
    e2.x = Verts[2].x - Verts[0].x;
    e2.y = Verts[2].y - Verts[0].y;
    e2.z = Verts[2].z - Verts[0].z;
    if ((flags & RAY_NOBACKFACE) && 0.0f < ray.Normal.x * Normal.x + ray.Normal.y * Normal.y + Normal.z * ray.Normal.z) {
        return false;
    }
    VuVec p;
    NuVecCross((NUVEC *)&p, (NUVEC *)&ray.Normal, (NUVEC *)&e2);
    float det = (e1.y * p.y + e1.z * p.z) + p[0] * e1.x;
    if (!(det < 1e-7f)) {
        VuVec s;
        s.x = ray.Origin.x - Verts[0].x;
        s.y = ray.Origin.y - Verts[0].y;
        s.z = ray.Origin.z - Verts[0].z;
        float u = s.x * p.x + (s.y * p.y + s.z * p.z);
        if (!(u < 0.0f) && !(u > det)) {
            VuVec q;
            NuVecCross((NUVEC *)&q, (NUVEC *)&s, (NUVEC *)&e1);
            const VuVec *rn = &ray.Normal;
            float v = q.x * rn->x + q.y * rn->y + q.z * rn->z;
            if (!(v < 0.0f)) {
                if (u + v > det) {
                    return false;
                }
                float t = (1.0f / det) * (q.x * e2.x + q.y * e2.y + q.z * e2.z);
                result.Tofi = t;
                if (!(t > ray.MaxTime)) {
                    if (!(ray.MinTime > t)) {
                        result.HitNormal = Normal;
                        result.HitPoint = ray.Origin + ray.Normal * result.Tofi;
                        return true;
                    }
                    return false;
                }
            }
        }
    }
    return false;
}
