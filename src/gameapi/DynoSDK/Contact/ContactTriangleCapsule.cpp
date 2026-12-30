// from matohero src/gameapi/DynoSDK/Contact/ContactTriangleCapsule.cpp
#include "gameapi/DynoSDK/Contact/Manifold.h"
#include "gameapi/DynoSDK/Contact/ContactPoint.h"

#include "gameapi/DynoSDK/Geoms/TriangleGeom.h"

void TriangleGeom::UpdateMinMax() {
    Min.Set(3.4028235e38f, 3.4028235e38f, 3.4028235e38f);
    Max.x = -3.4028235e38f;
    Max.y = -3.4028235e38f;
    Max.z = -3.4028235e38f;
    Max.w = 1.0f;
    for (int i = 0; i < 3; i++) {
        Min.x = Min.x < Verts[i].x ? Min.x : Verts[i].x;
        Max.x = Max.x > Verts[i].x ? Max.x : Verts[i].x;
        Min.y = Min.y < Verts[i].y ? Min.y : Verts[i].y;
        Max.y = Max.y > Verts[i].y ? Max.y : Verts[i].y;
        Min.z = Min.z < Verts[i].z ? Min.z : Verts[i].z;
        Max.z = Max.z > Verts[i].z ? Max.z : Verts[i].z;
    }
}

static __forceinline float DotNamed(const VuVec &a, const VuVec &b) {
    float fDot = b.x * a.x + a.y * b.y + a.z * b.z;
    return fDot;
}

float ClosestPointOnTriangle(VuVec *P, VuVec *Out, VuVec *A, VuVec *B, VuVec *C) {
    VuVec ab = *B - *A;
    VuVec ac = *C - *A;
    VuVec ap = *P - *A;
    float d1 = DotNamed(ab, ap);
    float d2 = DotNamed(ac, ap);
    if (d1 <= 0.0f && d2 <= 0.0f) {
        *Out = *A;
        return ap.Dot(ap);
    }
    VuVec bp = *P - *B;
    float d3 = DotNamed(ab, bp);
    float d4 = DotNamed(ac, bp);
    if (d3 >= 0.0f && d4 <= d3) {
        *Out = *B;
        return bp.Dot(bp);
    }
    VuVec cp = *P - *C;
    float d5 = DotNamed(ab, cp);
    float d6 = DotNamed(ac, cp);
    if (d6 >= 0.0f && d5 <= d6) {
        *Out = *C;
        return cp.Dot(cp);
    }

    float vc = d4 * d1 - d3 * d2;
    if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) {
        *Out = *A + ab * (d1 / (d1 - d3));
        VuVec D = *P - *Out;
        return D.Dot(D);
    }
    float vb = d5 * d2 - d6 * d1;
    if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) {
        *Out = *A + ac * (d2 / (d2 - d6));
        VuVec D = *P - *Out;
        return D.Dot(D);
    }
    float va = d6 * d3 - d5 * d4;
    VuVec bc = *C - *B;
    if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f) {
        *Out = *B + bc * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));
        VuVec D = *P - *Out;
        return D.Dot(D);
    }
    float denom = 1.0f / (va + vb + vc);
    float vv = vb * denom;
    float ww = denom * vc;
    VuVec W = ac * ww;
    VuVec Q = ab * vv + *A;
    *Out = W + Q;
    VuVec D = *P - *Out;
    return D.Dot(D);
}
