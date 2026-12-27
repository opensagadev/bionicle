// from matohero src/gameapi/DynoSDK/Contact/ContactTriangleCapsule.cpp
#include "gameapi/DynoSDK/Contact/Manifold.h"
#include "gameapi/DynoSDK/Contact/ContactPoint.h"

#include "gameapi/DynoSDK/Geoms/TriangleGeom.h"

static __inline VuVec ScaleBackI(const VuVec &v, float s) {
    VuVec r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    return r;
}

void TriangleGeom::UpdateMinMax() {
    Min.x = 3.4028235e38f;
    Min.y = 3.4028235e38f;
    Min.z = 3.4028235e38f;
    Min.w = 1.0f;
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

float ClosestPointOnTriangle(VuVec *P, VuVec *Out, VuVec *A, VuVec *B, VuVec *C) {
    VuVec ab = SubFwd(*B, *A);
    VuVec ac = SubFwd(*C, *A);
    VuVec v = SubFwd(*P, *A);
    float d1 = v.x * ab.x + ab.y * v.y + ab.z * v.z;
    float d2 = v.x * ac.x + v.y * ac.y + v.z * ac.z;
    if (d1 <= 0.0f && d2 <= 0.0f) {
        *Out = *A;
        return v.x * v.x + v.y * v.y + v.z * v.z;
    }
    v = SubFwd(*P, *B);
    float d3;
    d3 = v.x * ab.x + v.y * ab.y + v.z * ab.z;
    float d4 = v.x * ac.x + v.y * ac.y + v.z * ac.z;
    if (d3 >= 0.0f && d4 <= d3) {
        *Out = *B;
        return v.x * v.x + v.z * v.z + v.y * v.y;
    }
    v = SubFwd(*P, *C);
    float d5 = v.x * ab.x + v.y * ab.y + v.z * ab.z;
    float d6 = v.x * ac.x + v.y * ac.y + v.z * ac.z;
    if (d6 >= 0.0f && d5 <= d6) {
        *Out = *C;
        return v.x * v.x + v.y * v.y + v.z * v.z;
    }

    float vc = d4 * d1 - d3 * d2;
    if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) {
        *Out = *A + ab * (d1 / (d1 - d3));
        VuVec D = *P - *Out;
        return D.x * D.x + D.y * D.y + D.z * D.z;
    }
    float vb = d5 * d2 - d6 * d1;
    if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) {
        *Out = *A + ac * (d2 / (d2 - d6));
        VuVec D = *P - *Out;
        return D.x * D.x + D.y * D.y + D.z * D.z;
    }
    float va;
    va = d6 * d3 - d5 * d4;
    VuVec bc = SubFwd(*C, *B);
    if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f) {
        *Out = *B + bc * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));
        VuVec D = *P - *Out;
        return D.x * D.x + D.y * D.y + D.z * D.z;
    }
    float denom = 1.0f / (va + vb + vc);
    float vv = vb * denom;
    float ww = denom * vc;
    ac = ScaleBackI(ac, ww);
    VuVec Q = ScaleBackI(ab, vv);
    Q = Q.AddFwd(*A);
    Q = ac.AddFwd(Q);
    *Out = Q;
    VuVec D = *P - *Out;
    return D.x * D.x + D.y * D.y + D.z * D.z;
}
