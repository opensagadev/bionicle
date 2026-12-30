// from matohero src/gameapi/DynoSDK/Contact/ContactCapsuleCapsule.cpp
#include <math.h>
#include <new>
#include "gameapi/DynoSDK/Contact/Manifold.h"
#include "gameapi/DynoSDK/Contact/ContactPoint.h"
#include "gameapi/DynoSDK/Contact/ContactShapes.h"

/* x clamped to 0..1. */
inline float Clamp01(float x) {
    if (x > 1.0f) {
        return 1.0f;
    }
    if (x < 0.0f) {
        return 0.0f;
    }
    return x;
}

/* The closest points of two segments P1 + D1 s and P2 + D2 t (PS2: GeometryFuncs
 * ClosestPointsLineLine). Returns how many closest pairs there are, 2 when the segments
 * are parallel and overlap along their length (the second pair is s2, t2). */
int ClosestPointsLineLine(VuVec *P1, VuVec *D1, VuVec *P2, VuVec *D2, float *s, float *t, float *s2, float *t2) {
    VuVec BminusA = SubFwd(*P1, *P2);
    float a = (D1->z * D1->z) + (D1->y * D1->y) + (D1->x * D1->x);
    float e = (D2->y * D2->y) + (D2->z * D2->z) + (D2->x * D2->x);
    float f = (BminusA.y * D2->y) + (BminusA.x * D2->x) + (BminusA.z * D2->z);
    if (a <= 0.0001f && e <= 0.0001f) {
        *t = 0.0f;
        *s = 0.0f;
        return 1;
    }
    if (a <= 0.0001f) {
        f = f / e;
        *s = 0.0f;
        *t = Clamp01(f);
        return 1;
    }
    float c = (BminusA.y * D1->y) + (BminusA.z * D1->z) + (BminusA.x * D1->x);
    if (e <= 0.0001f) {
        *t = 0.0f;
        *s = Clamp01(-(c / a));
        return 1;
    }
    float b = ((D1->z * D2->z) + (D2->x * D1->x)) + (D1->y * D2->y);
    float denom = (e * a) - (b * b);
    if (denom != 0.0f) {
        *s = Clamp01(((b * f) - (c * e)) / denom);
    } else {
        *s = 0.0f;
    }
    float inve = 1.0f / e;
    float tt = ((b * *s) + f) * inve;
    *t = tt;
    if (tt < 0.0f) {
        *t = 0.0f;
        *s = Clamp01(-(c / a));
    } else if (tt > 1.0f) {
        *t = 1.0f;
        *s = Clamp01((b - c) / a);
    }
    if (fabsf(denom) <= 0.0001f) {
        *s2 = 1.0f;
        tt = ((b * *s2) + f) * inve;
        *t2 = tt;
        if (tt < 0.0f) {
            *t2 = 0.0f;
            *s2 = Clamp01(-(c / a));
        } else if (tt > 1.0f) {
            *t2 = 1.0f;
            *s2 = Clamp01((b - c) / a);
        }
        return 2;
    }
    return 1;
}

ContactPoint2 *GetManifoldCapsuleCapsule(Geom *CapsuleA, Geom *CapsuleB) {
    CapsuleView *A = (CapsuleView *)CapsuleA;
    CapsuleView *B = (CapsuleView *)CapsuleB;

    VuVec P0 = CapsuleA->Position() - (*(VuVec *)&CapsuleA->Transform->m[1][0]) * A->HalfLength;
    VuVec P1 = CapsuleA->Position() + (*(VuVec *)&CapsuleA->Transform->m[1][0]) * A->HalfLength;
    VuVec Q0 = CapsuleB->Position() - (*(VuVec *)&CapsuleB->Transform->m[1][0]) * B->HalfLength;
    VuVec Q1 = CapsuleB->Position() + (*(VuVec *)&CapsuleB->Transform->m[1][0]) * B->HalfLength;
    VuVec Pn = P1 - P0;
    VuVec Qn = Q1 - Q0;
    ContactPoint2 *Manifold = 0;
    float Alpha;
    float Beta;
    float Alpha2;
    float Beta2;
    int NumPoints = ClosestPointsLineLine(&P0, &Pn, &Q0, &Qn, &Alpha, &Beta, &Alpha2, &Beta2);
    VuVec Point0 = P0 + Pn * Alpha;
    VuVec Point1 = Q0 + Qn * Beta;
    VuVec Normal = Point0 - Point1;
    float SumRad = A->Radius + B->Radius;
    float SqrSumRad = SumRad * SumRad;
    float fMagSqr = Normal.Dot(Normal);
    if (fMagSqr != 0.0f && !(SqrSumRad < fMagSqr)) {
        float fMag = sqrtf(fMagSqr);
        float Depth = SumRad - fMag;
        float inv = 1.0f / fMag;
        Normal *= inv;
        VuVec Cp = Point0 - Normal * A->Radius;
        ContactPoint2 *Point = new ContactPoint2(Cp, Normal, Depth, 0, CapsuleA->GetMaterial(), CapsuleB->GetMaterial(), 0);
        if (Point) {
            Point->Next = 0;
            Manifold = Point;
        }
        if (NumPoints == 2) {
            VuVec Cp = P0 + Pn * Alpha2;
            Point = new ContactPoint2(Cp, Normal, Depth, 0, CapsuleA->GetMaterial(), CapsuleB->GetMaterial(), 0);
            if (Point) {
                Point->Next = Manifold;
                Manifold = Point;
            }
        }
        return Manifold;
    }
    return 0;
}
