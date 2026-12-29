// from matohero src/gameapi/DynoSDK/Contact/ContactBoxBox.cpp
#include <float.h>
#include <math.h>
#include <string.h>
#include <new>
extern "C" {
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nuvec.h"
}
#include "gameapi/DynoSDK/Contact/Manifold.h"
#include "gameapi/DynoSDK/Contact/ContactPoint.h"
#include "gameapi/DynoSDK/Geoms/BoxGeom.h"

/* gameapi/DynoSDK/Contact/ContactBoxBox.cpp: box against box by the separating axis test;
 * the face of least penetration is the reference, the other box's most opposed face is
 * clipped to it. */

/* The PS2's inline fabs: the sign bit masked off through a result local. Name ours. */
static float FabsBits(float f) {
    float result;
    *(int *)&result = *(int *)&f & 0x7fffffff;
    return result;
}

/* The 15 separating axes of two boxes (Gottschalk's OBB test). MinAxis is the face axis of
 * least penetration: 0-2 are A's, 3-5 are B's. Returns whether the boxes overlap. */
bool IntersectBoxBox(BoxGeom &A, BoxGeom &B, int &MinAxis) {
    VuMtx R;
    VuMtx AbsR;
    float Depths[15];

    VuVec V = SubFwd((*B.Transform)[3], (*A.Transform)[3]);
    VuVec T;
    NuVecInvMtxRotate((NUVEC *)&T, (NUVEC *)&V, (NUMTX *)A.Transform);
    float fMagSqr = V.x * V.x + (V.y * V.y + V.z * V.z);
    if (!(fMagSqr > 0.0f)) {
        return false;
    }
    for (int i = 0; i < 3; i++) {
        NuVecInvMtxRotate((NUVEC *)&R[i], (NUVEC *)&(*A.Transform)[i], (NUMTX *)B.Transform);
        float absValue = FabsBits((&R[0][0])[i * 4]);
        (&AbsR[0][0])[i * 4] = absValue + 0.1f;
        (&AbsR[0][0])[i * 4 + 1] = FabsBits(R[i][1]) + 0.1f;
        (&AbsR[0][0])[i * 4 + 2] = FabsBits(R[i][2]) + 0.1f;
        Depths[i] = (((&AbsR[0][0])[i * 4 + 2] * B.Extents[2] + AbsR[i].y * B.Extents[1]) + (AbsR[i].x * B.Extents[0]) + A.Extents[i]) -
                    FabsBits(T[i]);
        if (Depths[i] < 0.0f) {
            return false;
        }
    }
    for (int i = 0; i < 3; i++) {
        float t = FabsBits(T.z * R[2][i] + T.y * R[1][i] + T.x * R[0][i]);
        Depths[3 + i] = (A.Extents[1] * AbsR[1][i] + A.Extents[0] * AbsR[0][i] + A.Extents[2] * AbsR[2][i] + B.Extents[i]) - t;
        if (Depths[3 + i] < 0.0f) {
            return false;
        }
    }
    float RadiusA = A.Extents[1] * AbsR[2][0] + A.Extents[2] * AbsR[1][0];
    float RadiusB = B.Extents[1] * AbsR[0][2] + (B.Extents[2] * AbsR[0][1]);
    if (RadiusA + RadiusB - FabsBits(R[1][0] * T.z - R[2][0] * T.y) < 0.0f) {
        return false;
    }
    RadiusA = A.Extents[1] * AbsR[2][1] + A.Extents[2] * AbsR[1][1];
    RadiusB = (B.Extents[2] * AbsR[0][0]) + B.Extents[0] * AbsR[0][2];
    if (RadiusA + RadiusB - FabsBits(R[1][1] * T.z - R[2][1] * T.y) < 0.0f) {
        return false;
    }
    RadiusA = (A.Extents[1] * AbsR[2][2]) + (A.Extents[2] * AbsR[1][2]);
    RadiusB = (B.Extents[0] * AbsR[0][1]) + B.Extents[1] * AbsR[0][0];
    if (RadiusA + RadiusB - FabsBits(R[1][2] * T.z - R[2][2] * T.y) < 0.0f) {
        return false;
    }
    RadiusA = A.Extents[0] * AbsR[2][0] + A.Extents[2] * AbsR[0][0];
    RadiusB = B.Extents[1] * AbsR[1][2] + B.Extents[2] * AbsR[1][1];
    if (RadiusA + RadiusB - FabsBits(R[2][0] * T.x - R[0][0] * T.z) < 0.0f) {
        return false;
    }
    RadiusA = A.Extents[0] * AbsR[2][1] + A.Extents[2] * AbsR[0][1];
    RadiusB = B.Extents[2] * AbsR[1][0] + B.Extents[0] * AbsR[1][2];
    if (RadiusA + RadiusB - FabsBits(R[2][1] * T.x - R[0][1] * T.z) < 0.0f) {
        return false;
    }
    RadiusA = A.Extents[0] * AbsR[2][2] + A.Extents[2] * AbsR[0][2];
    RadiusB = B.Extents[0] * AbsR[1][1] + B.Extents[1] * AbsR[1][0];
    if (RadiusA + RadiusB - FabsBits(R[2][2] * T.x - R[0][2] * T.z) < 0.0f) {
        return false;
    }
    RadiusA = A.Extents[1] * AbsR[0][0] + A.Extents[0] * AbsR[1][0];
    RadiusB = (B.Extents[2] * AbsR[2][1]) + B.Extents[1] * AbsR[2][2];
    if ((RadiusA + RadiusB) - FabsBits((R[0][0] * T.y) - R[1][0] * T.x) < 0.0f) {
        return false;
    }
    RadiusA = A.Extents[0] * AbsR[1][1] + A.Extents[1] * AbsR[0][1];
    RadiusB = B.Extents[0] * AbsR[2][2] + B.Extents[2] * AbsR[2][0];
    if (RadiusA + RadiusB - FabsBits(R[0][1] * T.y - R[1][1] * T.x) < 0.0f) {
        return false;
    }
    RadiusA = A.Extents[0] * AbsR[1][2] + A.Extents[1] * AbsR[0][2];
    RadiusB = B.Extents[0] * AbsR[2][1] + B.Extents[1] * AbsR[2][0];
    if (RadiusA + RadiusB - FabsBits(R[0][2] * T.y - R[1][2] * T.x) < 0.0f) {
        return false;
    }

    float MinDepth = FLT_MAX;
    int Axis = 0;
    if (Depths[0] < MinDepth) {
        MinDepth = Depths[0];
    }
    if (Depths[1] < MinDepth) {
        MinDepth = Depths[1];
        Axis = 1;
    }
    if (Depths[2] < MinDepth) {
        MinDepth = Depths[2];
        Axis = 2;
    }
    if (Depths[3] < MinDepth) {
        MinDepth = Depths[3];
        Axis = 3;
    }
    if (Depths[4] < MinDepth) {
        MinDepth = Depths[4];
        Axis = 4;
    }
    if (Depths[5] < MinDepth) {
        Axis = 5;
    }
    MinAxis = Axis;
    return true;
}

/* Quad (four corners in the box's space) clipped to the box face's slab along the other
 * two axes; returns the number of corners left, in Result. */
int ClipQuadToBoxFace(BoxGeom &Box, char BoxFace, VuVec *Quad, VuVec *Result) {
    VuVec Buffer[16];
    int InSetSize = 4;
    VuVec *InSet = Quad;
    int OutSetSize = 0;
    VuVec *OutSet = Result;

    char AxisUV[2];
    AxisUV[0] = (BoxFace + 1) % 3;
    AxisUV[1] = (BoxFace + 2) % 3;
    char *AxisP = AxisUV;
    for (int n = 2; n != 0; n--, AxisP++) {
        int A = *AxisP;
        float E;
        E = Box.Extents[A];
        for (float sign = 1.0f; sign >= -1.0f; sign -= 2.0f) {
            for (int i = 0; i < InSetSize; i++) {
                VuVec &P = InSet[i];
                VuVec &Q = (i + 1 != InSetSize) ? InSet[i + 1] : InSet[0];
                if (sign * P[A] < E) {
                    OutSet[OutSetSize++] = P;
                }
                if ((sign * P[A] < E) ^ (sign * Q[A] < E)) {
                    float lamda = ((E * sign) - P[A]) / (Q[A] - P[A]);
                    OutSet[OutSetSize++] = P + (Q - P) * lamda;
                }
            }
            if (OutSet == Result) {
                OutSet = Buffer;
                InSet = Result;
            } else {
                InSet = Buffer;
                OutSet = Result;
            }
            InSetSize = OutSetSize;
            OutSetSize = 0;
        }
    }
    if (OutSet == Result) {
        memcpy(Result, Buffer, InSetSize * sizeof(VuVec));
    }
    return InSetSize;
}

static VuVec NegFwd(const VuVec &v) {
    VuVec r;
    r.x = -v.x;
    r.y = -v.y;
    r.z = -v.z;
    return r;
}

ContactPoint2 *GetManifoldBoxBox(Geom *Box0, Geom *Box1) {
    ContactPoint2 *Manifold = 0;
    int SepAxis;

    if (IntersectBoxBox(*(BoxGeom *)Box0, *(BoxGeom *)Box1, SepAxis) && SepAxis < 6) {
        BoxGeom *BoxA;
        BoxGeom *BoxB;
        VuVec NormalA;
        VuVec NormalB;
        if (SepAxis < 3) {
            BoxA = (BoxGeom *)Box0;
            NormalA = (*BoxA->Transform)[SepAxis];
            BoxB = (BoxGeom *)Box1;
        } else {
            BoxA = (BoxGeom *)Box1;
            NormalA = (*BoxA->Transform)[SepAxis - 3];
            BoxB = (BoxGeom *)Box0;
        }
        int FaceB = 0;
        float MaxCosTheta = -FLT_MAX;
        for (int i = 0; i < 3; i++) {
            float FabsCosTheta = fabsf(NormalA.Dot((*BoxB->Transform)[i]));
            if (FabsCosTheta > MaxCosTheta) {
                FaceB = i;
                MaxCosTheta = FabsCosTheta;
            }
        }
        VuVec T;
        T = (*BoxB->Transform)[3] - (*BoxA->Transform)[3];
        NormalB = (*BoxB->Transform)[FaceB];
        if (T.Dot(NormalA) < 0.0f) {
            NormalA = -NormalA;
        }
        if (NormalA.Dot(NormalB) > 0.0f) {
            NormalB = -NormalB;
        }
        int U = (FaceB + 1) % 3;
        int V = (FaceB + 2) % 3;
        VuVec QuadB[4];
        VuVec UV = (*BoxB->Transform)[U] * BoxB->Extents[U];
        VuVec VV = (*BoxB->Transform)[V] * BoxB->Extents[V];
        VuVec FaceBCentre = NormalB * BoxB->Extents[FaceB] + (*BoxB->Transform)[3];
        VuVec &EdgeV = VV;
        QuadB[0] = EdgeV + (UV + FaceBCentre);
        QuadB[1] = FaceBCentre + UV - EdgeV;
        QuadB[2] = FaceBCentre - UV - EdgeV;
        QuadB[3] = FaceBCentre - UV + EdgeV;
        for (int j = 0; j < 4; j++) {
            QuadB[j] -= (*BoxA->Transform)[3];
            NuVecInvMtxRotate((NUVEC *)&QuadB[j], (NUVEC *)&QuadB[j], (NUMTX *)BoxA->Transform);
        }
        VuVec Buffer[16];
        int NumPoints = ClipQuadToBoxFace(*BoxA, SepAxis % 3, QuadB, Buffer);
        for (int k = 0; k < NumPoints; k++) {
            float Depth = BoxA->Extents[SepAxis % 3] - FabsBits(Buffer[k][SepAxis % 3]);
            if (Depth >= 0.0f) {
                VuMtx *MA = BoxA->Transform;
                VuVec P;
                P.z = (MA->m[2][2] * Buffer[k].z + MA->m[1][2] * Buffer[k].y) + MA->m[0][2] * Buffer[k].x;
                P.x = (MA->m[2][0] * Buffer[k].z + MA->m[1][0] * Buffer[k].y) + MA->m[0][0] * Buffer[k].x;
                P.y = (MA->m[2][1] * Buffer[k].z + MA->m[1][1] * Buffer[k].y) + MA->m[0][1] * Buffer[k].x;
                P += *(VuVec *)MA->m[3];
                VuVec Norm = NormalA;
                if (SepAxis < 3) {
                    Norm = -NormalA;
                    P -= Norm * Depth;
                }
                ContactPoint2 *Cp = new ContactPoint2(P, Norm, Depth, k, Box0->GetMaterial(), Box1->GetMaterial(), 0);
                if (Cp) {
                    Cp->Next = Manifold;
                    Manifold = Cp;
                }
            }
        }
        return Manifold;
    }
    return 0;
}
