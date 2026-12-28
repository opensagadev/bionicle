// from matohero src/gameapi/DynoSDK/Gjk/GjkConvex.cpp
#include <math.h>
#include "gameapi/DynoSDK/Gjk/GjkSimplex.h"
#include "gameapi/DynoSDK/Gjk/GjkConvex.h"

#define FLOAT_MAX 3.402823466e+38f

/* A constant of this file: the original has the same value again elsewhere. Its name is ours. */
static const float EPS = 1.1920929e-7f;

// GjkConvex::`scalar deleting destructor'

/* The implicit destructor: no vptr store, which an explicit one would have (the class is
 * abstract). */
// GjkConvex::~GjkConvex

GjkSimplex Simplex;

GjkConvex::GjkConvex() {
    Convex = 1;
}

void GjkSimplex::AddVertex(VuVec &v) {
    LastPointIndex = 0;
    LastPoint = 1;
    while (SimplexMap & LastPoint) {
        LastPointIndex++;
        LastPoint <<= 1;
    }
    Simplex[LastPointIndex] = v;
    Simplex[LastPointIndex].w = v.Dot(v);
    PointMap = SimplexMap | LastPoint;
    UpdateEdgeCache();
    ComputeDeterminants();
}

bool GjkSimplex::ContainsPoint(VuVec &v) {
    char i;
    char bit;

    for (i = 0, bit = 1; i < 4; i++, bit <<= 1) {
        if (PointMap & bit) {
            if (Simplex[i] == v) {
                return true;
            }
        }
    }
    return false;
}

bool GjkSimplex::ValidSet(char s) {
    char i;
    char bit;

    for (i = 0, bit = 1; i < 4; i++, bit <<= 1) {
        if (PointMap & bit) {
            if (s & bit) {
                if (DetCache[s][i] <= 0.0f) {
                    return false;
                }
            } else {
                if (DetCache[bit | s][i] > 0.0f) {
                    return false;
                }
            }
        }
    }
    return true;
}

void GjkSimplex::ComputeVector(char s, VuVec &v) {
    char i;
    char bit;
    float sum;

    sum = 0.0f;
    v.Set(0.0f, 0.0f, 0.0f);
    MaxLengthSqr = 0.0f;
    for (i = 0, bit = 1; i < 4; i++, bit <<= 1) {
        if (s & bit) {
            sum += DetCache[s][i];
            MaxLengthSqr = MaxLengthSqr > Simplex[i].w ? MaxLengthSqr : Simplex[i].w;
            v += Simplex[i] * DetCache[s][i];
        }
    }
    v *= 1.0f / sum;
}

void GjkSimplex::GetClosestPoints(VuVec &Pa, VuVec &Pb) {
    char i;
    char bit;
    float sum;

    sum = 0.0f;
    Pa.Set(0.0f, 0.0f, 0.0f);
    Pb.Set(0.0f, 0.0f, 0.0f);
    for (i = 0, bit = 1; i < 4; i++, bit <<= 1) {
        if (SimplexMap & bit) {
            sum += DetCache[SimplexMap][i];
            Pa += SupportA[i] * DetCache[SimplexMap][i];
            Pb += SupportB[i] * DetCache[SimplexMap][i];
        }
    }
    sum = 1.0f / sum;
    Pa *= sum;
    Pb *= sum;
}

/* Johnson's distance subalgorithm: the determinants DetCache[set][i] of every subset of the
 * simplex that contains the newest vertex, from the edge and norm caches. */
inline void GjkSimplex::ComputeDeterminants() {
    DetCache[LastPoint][LastPointIndex] = 1.0f;
    char i;
    char b;
    for (i = 0, b = 1; i < 4; i++, b <<= 1) {
        if (SimplexMap & b) {
            char si = LastPoint | b;
            DetCache[si][i] = EdgeCache[LastPointIndex][i].Dot(Simplex[LastPointIndex]);
            DetCache[si][LastPointIndex] = (Simplex[i].x * EdgeCache[i][LastPointIndex].x + Simplex[i].y * EdgeCache[i][LastPointIndex].y +
                                            Simplex[i].z * EdgeCache[i][LastPointIndex].z);
            char j;
            char bj;
            for (j = 0, bj = 1; j < i; bj <<= 1, j++) {
                if (SimplexMap & bj) {
                    char k = i;
                    char s2 = bj | si;
                    if (!(NormCache[i][j] < NormCache[LastPointIndex][j])) {
                        k = LastPointIndex;
                    }
                    DetCache[s2][j] = Simplex[i].Dot(EdgeCache[k][j]) * DetCache[si][i] +
                                      Simplex[LastPointIndex].Dot(EdgeCache[k][j]) * DetCache[si][LastPointIndex];
                    char s3 = LastPoint | bj;
                    char k2 = LastPointIndex;
                    if (NormCache[j][i] < NormCache[LastPointIndex][i]) {
                        k2 = j;
                    }
                    DetCache[s2][i] = Simplex[j].Dot(EdgeCache[k2][i]) * DetCache[s3][j] +
                                      Simplex[LastPointIndex].Dot(EdgeCache[k2][i]) * DetCache[s3][LastPointIndex];
                    char sj = b | bj;
                    char k3 = i;
                    if (!(NormCache[i][LastPointIndex] < NormCache[j][LastPointIndex])) {
                        k3 = j;
                    }
                    DetCache[s2][LastPointIndex] = Simplex[j].Dot(EdgeCache[k3][LastPointIndex]) * DetCache[sj][j] +
                                                   EdgeCache[k3][LastPointIndex].Dot(Simplex[i]) * DetCache[sj][i];
                }
            }
        }
    }
    if (PointMap == 0xf) {
        char k;
        if (NormCache[1][0] < NormCache[2][0]) {
            if (NormCache[1][0] < NormCache[3][0]) {
                k = 1;
            } else {
                k = 3;
            }
        } else {
            k = 2;
            if (!(NormCache[2][0] < NormCache[3][0])) {
                k = 3;
            }
        }
        DetCache[15][0] = (Simplex[3].Dot(EdgeCache[k][0]) * DetCache[14][3] + Simplex[2].Dot(EdgeCache[k][0]) * DetCache[14][2]) +
                          Simplex[1].Dot(EdgeCache[k][0]) * DetCache[14][1];
        if (NormCache[0][1] < NormCache[2][1]) {
            if (NormCache[0][1] < NormCache[3][1]) {
                k = 0;
            } else {
                k = 3;
            }
        } else {
            k = 2;
            if (!(NormCache[2][1] < NormCache[3][1])) {
                k = 3;
            }
        }
        DetCache[15][1] = Simplex[0].Dot(EdgeCache[k][1]) * DetCache[13][0] + Simplex[2].Dot(EdgeCache[k][1]) * DetCache[13][2] +
                          Simplex[3].Dot(EdgeCache[k][1]) * DetCache[13][3];
        if (NormCache[0][2] < NormCache[1][2]) {
            if (NormCache[0][2] < NormCache[3][2]) {
                k = 0;
            } else {
                k = 3;
            }
        } else {
            k = 1;
            if (!(NormCache[1][2] < NormCache[3][2])) {
                k = 3;
            }
        }
        DetCache[15][2] = (Simplex[1].Dot(EdgeCache[k][2]) * DetCache[11][1] + Simplex[3].Dot(EdgeCache[k][2]) * DetCache[11][3]) +
                          Simplex[0].Dot(EdgeCache[k][2]) * DetCache[11][0];
        if (NormCache[0][3] < NormCache[1][3]) {
            if (NormCache[0][3] < NormCache[2][3]) {
                k = 0;
            } else {
                k = 2;
            }
        } else {
            k = 1;
            if (!(NormCache[1][3] < NormCache[2][3])) {
                k = 2;
            }
        }
        DetCache[15][3] = Simplex[0].Dot(EdgeCache[k][3]) * DetCache[7][0] + Simplex[1].Dot(EdgeCache[k][3]) * DetCache[7][1] +
                          Simplex[2].Dot(EdgeCache[k][3]) * DetCache[7][2];
    }
}

bool GjkSimplex::GetClosestPoint(VuVec &v) {
    char s;

    s = SimplexMap;
    while (s != 0) {
        if ((s & SimplexMap) == s && ValidSet(LastPoint | s)) {
            SimplexMap = LastPoint | s;
            ComputeVector(SimplexMap, v);
            return true;
        }
        s--;
    }
    if (ValidSet(LastPoint)) {
        SimplexMap = LastPoint;
        MaxLengthSqr = Simplex[LastPointIndex].w;
        v = Simplex[LastPointIndex];
        return true;
    }
    return false;
}

VuVec MinkowskiDiff::SupportPoint(const VuVec &v) {
    return ConvexA->SupportPoint(v) - ConvexB->SupportPoint(-v);
}

float GjkConvex::SqrDistance(VuVec &P, VuVec &v) {
    float SqrDistance;
    float fDot;

    Simplex.SimplexMap = 0;
    Simplex.PointMap = 0;
    SqrDistance = FLOAT_MAX;
    do {
        VuVec w = P - SupportPoint(v);
        fDot = (v.y * w.y) + v.z * w.z + w.x * v.x;
        if (fDot > 0.0f && fDot * fDot > SqrDistance * FLOAT_MAX) {
            return FLOAT_MAX;
        }
        if (Simplex.ContainsPoint(w) || SqrDistance - fDot <= SqrDistance * 1.0000001e-6f) {
            break;
        }
        Simplex.AddVertex(w);
        if (!Simplex.GetClosestPoint(v)) {
            break;
        }
        SqrDistance = v.Dot(v);
    } while (Simplex.SimplexMap != 0xf && Simplex.MaxLengthSqr * EPS < SqrDistance);
    return SqrDistance;
}

inline void GjkSimplex::UpdateEdgeCache() {
    char i;
    char bit;

    for (i = 0, bit = 1; i < 4; i++, bit <<= 1) {
        if (SimplexMap & bit) {
            EdgeCache[i][LastPointIndex] = Simplex[i] - Simplex[LastPointIndex];
            EdgeCache[LastPointIndex][i] = -EdgeCache[i][LastPointIndex];
            VuVec &e = EdgeCache[i][LastPointIndex];
            NormCache[LastPointIndex][i] = (e.x * e.x) + (e.y * e.y) + (e.z * e.z);
            NormCache[i][LastPointIndex] = NormCache[LastPointIndex][i];
        }
    }
}

float GjkConvex::Distance(GjkConvex &A, GjkConvex &B, VuVec &Pa, VuVec &Pb, float SqrMaxDist) {
    VuVec v;
    float SqrDist;
    float fDot;

    v.Set(1.0f, 0.0f, 0.0f);
    SqrDist = FLOAT_MAX;
    do {
        VuVec p = A.SupportPoint(-v);
        VuVec q = B.SupportPoint(v);
        VuVec w = p - q;
        fDot = w.x * v.x + v.y * w.y + v.z * w.z;
        if (fDot > 0.0f && fDot * fDot > SqrDist * SqrMaxDist) {
            return FLOAT_MAX;
        }
        if (Simplex.ContainsPoint(w) || SqrDist - fDot <= SqrDist * 1.0000001e-6f) {
            break;
        }
        Simplex.AddVertex(w);
        Simplex.SupportA[Simplex.LastPointIndex] = p;
        Simplex.SupportB[Simplex.LastPointIndex] = q;
        if (!Simplex.GetClosestPoint(v)) {
            break;
        }
        SqrDist = (v.z * v.z + v.y * v.y) + v.x * v.x;
    } while (Simplex.SimplexMap != 0xf && Simplex.MaxLengthSqr * EPS < SqrDist);
    if (SqrDist <= SqrMaxDist) {
        Simplex.GetClosestPoints(Pa, Pb);
    }
    return SqrDist;
}

float GjkConvex::PenDepth(GjkConvex &A, GjkConvex &B, VuVec &Pa, VuVec &Pb, VuVec &Norm) {
    float SqrDist;
    float rsum = A.GetRadius() + B.GetRadius();
    float mag;

    Simplex.SimplexMap = 0;
    Simplex.PointMap = 0;
    SqrDist = Distance(A, B, Pa, Pb, FLOAT_MAX);
    if (SqrDist != FLOAT_MAX) {
        if (SqrDist > 0.001f) {
            Norm = Pb - Pa;
            Norm *= 1.0f / (float)sqrt(SqrDist);
            return rsum - (float)sqrt(SqrDist);
        }
        if (Simplex.penDepth(A, B, Norm, Pa, Pb)) {
            mag = Norm.x * Norm.x + Norm.y * Norm.y + Norm.z * Norm.z;
            if (mag == 0.0f) {
                return -FLOAT_MAX;
            }
            mag = (float)sqrt(mag);
            Norm *= 1.0f / mag;
            return mag + rsum;
        }
    }
    return -FLOAT_MAX;
}

bool GjkConvex::GjkRayCast(const VuVec &Origin, const VuVec &Direction, float &Tofi) {
    float vd;
    VuVec a;
    VuVec w;
    float d;

    Tofi = 0.0f;
    VuVec x = Origin;
    float r = (Direction.x * Direction.x) + (Direction.y * Direction.y) + (Direction.z * Direction.z);
    VuVec v = Direction;

    while (Tofi < 1.0f) {
        d = SqrDistance(x, v);
        if (d <= 9.9999997e-05f) {
            return true;
        }
        if (d > r) {
            return false;
        }
        float vz = v.z;
        vd = ((v.y * Direction.y) + (v.x * Direction.x)) + (vz * Direction.z);
        if (vd > 0.0f) {
            return false;
        }
        a = x - v;
        w = a - Origin;
        Tofi = ((w.y * v.y + w.z * vz) + (w.x * v.x)) / vd;
        x = Origin + (Direction * Tofi);
    }
    return false;
}

bool GjkConvex::TimeOfImpact(GjkConvex &A, GjkConvex &B, VuVec &VelA, VuVec &VelB, float &Tofi) {
    VuVec Direction;
    Direction = VelA - VelB;
    MinkowskiDiff MDiff(&A, &B);

    return MDiff.GjkRayCast(VuVec(0.0f, 0.0f, 0.0f), -Direction, Tofi);
}

bool GjkConvex::RayCast(DynoRay &R, RayResult &Result, RayFlags Flags) {
    VuVec Direction = R.Normal * R.Length;
    bool Hit = GjkRayCast(R.Origin, Direction, Result.Tofi);

    if (Hit) {
        Result.Tofi = Result.Tofi * R.Length;
        Result.HitPoint = R.Origin + R.Normal * Result.Tofi;
    }
    return Hit;
}
