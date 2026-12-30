// from matohero src/gameapi/DynoSDK/Contact/ContactTriangleBox.cpp
#include <float.h>
#include <math.h>
extern "C" {
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nuvec.h"
}
#include "gameapi/DynoSDK/Contact/Manifold.h"
#include "gameapi/DynoSDK/Contact/ContactPoint.h"
#include "gameapi/DynoSDK/Geoms/BoxGeom.h"

void ClipFeatures(ContactPoint2 *&Manifold, GjkFeature *Fa, GjkFeature *Fb, VuVec &Normal, float Depth);

/* The PS2's inline fabs: the sign bit masked off through a result local. */
static float FabsBits(float f) {
    float result;
    *(int *)&result = *(int *)&f & 0x7fffffff;
    return result;
}

/* -(x, y, z) with w left unset, as VuVec::operator- inlined. */
static VuVec NegXYZ(float x, float y, float z) {
    VuVec r;
    r.x = -x;
    r.y = -y;
    r.z = -z;
    return r;
}

/* The PS2's min and max of three, as macros: the inner ternary is written out twice. */
#define MAX2GT(a, b) ((a) > (b) ? (a) : (b))
#define MAX3GT(a, b, c) (MAX2GT(a, b) > (c) ? MAX2GT(a, b) : (c))
#define MIN2LT(a, b) ((a) < (b) ? (a) : (b))
#define MIN3LT(a, b, c) (MIN2LT(a, b) < (c) ? MIN2LT(a, b) : (c))

/* A triangle against a box: separating axis test in the box's space (its face normals, the
 * triangle's face normal and the nine edge crossings) for the axis of least penetration,
 * then the box's and the triangle's features along it are clipped (ClipFeatures). */
#define XF ((float *)Box->Transform)

/* The dot product with its three parts named. Name ours. */
static __inline float DotParts(const VuVec &a, const VuVec &b) {
    float x = a.x * b.x;
    float y = a.y * b.y;
    float z = a.z * b.z;
    return x + y + z;
}

void GetManifoldTriangleBox(ContactPoint2 *&Manifold, VuVec &vA, VuVec &vB, VuVec &vC, Geom *Box, int TriMat, int PolyIndex) {
    VuVec Tri[3];
    VuVec FaceNorm;
    VuVec Axis[3];
    GjkFeature BoxF;
    VuVec FabsFaceNorm;
    GjkFeature TriF;
    BoxGeom *Db;
    Db = (BoxGeom *)Box;
    float MinDepth;

    NuVecInvMtxTransform((NUVEC *)&Tri[0], (NUVEC *)&vA, (NUMTX *)Box->Transform);
    NuVecInvMtxTransform((NUVEC *)&Tri[1], (NUVEC *)&vB, (NUMTX *)Box->Transform);
    NuVecInvMtxTransform((NUVEC *)&Tri[2], (NUVEC *)&vC, (NUMTX *)Box->Transform);
    MinDepth = FLT_MAX;
    VuVec TriEdge[3];
    TriEdge[0] = SubFwd(Tri[1], Tri[0]);
    TriEdge[1] = SubFwd(Tri[2], Tri[1]);
    TriEdge[2] = SubFwd(Tri[0], Tri[2]);
    NuVecCross((NUVEC *)&FaceNorm, (NUVEC *)&TriEdge[0], (NUVEC *)&TriEdge[1]);
    NuVecNorm((NUVEC *)&FaceNorm, (NUVEC *)&FaceNorm);
    FaceNorm.w = 1.0f;

    /* The box's face normals. */
    VuVec Normal;
    for (int i = 0; i < 3; i++) {
        float NegExt = -(&Db->Extents.x)[i];
        float PosExt = (&Db->Extents.x)[i];
        float TriMin;
        TriMin = MIN3LT((&Tri[0].x)[i], (&Tri[1].x)[i], (&Tri[2].x)[i]);
        float TriMax = MAX3GT((&Tri[0].x)[i], (&Tri[1].x)[i], (&Tri[2].x)[i]);
        float BoxMin;
        BoxMin = PosExt - TriMin;
        if (BoxMin <= 0.0f) {
            return;
        }
        if (BoxMin < MinDepth) {
            Normal = *(VuVec *)&XF[i * 4];
            MinDepth = BoxMin;
        }
        float DepthMax;
        DepthMax = TriMax - NegExt;
        if (DepthMax < 0.0f) {
            return;
        }
        if (!(DepthMax <= MinDepth)) {
            continue;
        }
        MinDepth = DepthMax;
        Normal = -*(VuVec *)&XF[i * 4];
    }

    /* The triangle's face normal. */
    FabsFaceNorm.x = FabsBits(FaceNorm[0]);
    FabsFaceNorm.y = FabsBits(FaceNorm[1]);
    FabsFaceNorm.z = FabsBits(FaceNorm[2]);
    float BoxRad;
    float BoxRadPart = FabsFaceNorm.z * (&Db->Extents.x)[2] + FabsFaceNorm.y * (&Db->Extents.x)[1];
    BoxRad = BoxRadPart + FabsFaceNorm.x * (&Db->Extents.x)[0];
    float TriD = Tri[0].y * FaceNorm.y + Tri[0].z * FaceNorm.z + Tri[0].x * FaceNorm.x;
    if (TriD < -BoxRad || TriD > BoxRad) {
        return;
    }
    if (TriD + BoxRad < MinDepth) {
        MinDepth = TriD + BoxRad;
        {
            float xr = ((FaceNorm.z * XF[8]) + (FaceNorm.y * XF[4])) + (FaceNorm.x * XF[0]);
            float yr = FaceNorm.x * XF[1] + FaceNorm.y * XF[5] + FaceNorm.z * XF[9];
            float zr = (FaceNorm.y * XF[6]) + ((FaceNorm.z * XF[10]) + (FaceNorm.x * XF[2]));
            Normal.z = zr;
            Normal.x = xr;
            Normal.y = yr;
        }
        Normal = -Normal;
    }
    if (BoxRad - TriD < MinDepth) {
        MinDepth = BoxRad - TriD;
        {
            float xr = ((FaceNorm.z * XF[8]) + (FaceNorm.y * XF[4])) + (FaceNorm.x * XF[0]);
            float yr = (FaceNorm.z * XF[9] + FaceNorm.x * XF[1]) + FaceNorm.y * XF[5];
            float zr = (FaceNorm.x * XF[2]) + (FaceNorm.y * XF[6]) + (FaceNorm.z * XF[10]);
            Normal.z = zr;
            Normal.y = yr;
            Normal.x = xr;
        }
        Normal = -Normal;
    }
    /* The edge crossings. */
    Axis[0].x = 1.0f;
    Axis[0].y = 0.0f;
    Axis[0].z = 0.0f;
    Axis[0].w = 1.0f;
    Axis[1].x = 0.0f;
    Axis[1].y = 1.0f;
    Axis[1].z = 0.0f;
    Axis[1].w = 1.0f;
    Axis[2].x = 0.0f;
    Axis[2].y = 0.0f;
    Axis[2].z = 1.0f;
    Axis[2].w = 1.0f;
    for (int te = 0; te < 3; te++) {
        for (int be = 0; be < 3; be++) {
            VuVec TestAxis;
            NuVecCross((NUVEC *)&TestAxis, (NUVEC *)&TriEdge[te], (NUVEC *)&Axis[be]);
            VuVec &Cross = TestAxis;
            float fMagSqr = Cross.y * Cross.y + Cross.z * Cross.z + (Cross.x * Cross.x);
            if (!(fMagSqr < 0.00001f)) {
                NuVecNorm((NUVEC *)&TestAxis, (NUVEC *)&TestAxis);

                TestAxis.w = 1.0f;
                VuVec FabsTestAxis;
                VuVec &Unit = TestAxis; /* normalised by now */
                FabsTestAxis.x = FabsBits(Unit.x);
                FabsTestAxis.y = FabsBits(Unit.y);
                FabsTestAxis.z = FabsBits(Unit.z);
                float d0;
                d0 = DotParts(Unit, Tri[0]);
                float d1 = Unit.z * Tri[1].z + Unit.y * Tri[1].y + Unit.x * Tri[1].x;
                float d2 = Unit.z * Tri[2].z + Unit.y * Tri[2].y + Unit.x * Tri[2].x;
                float TriMin = MIN3LT(d0, d1, d2);
                float TriMax = MAX3GT(d0, d1, d2);
                float BoxRPart = FabsTestAxis.z * (&Db->Extents.x)[2] + FabsTestAxis.y * (&Db->Extents.x)[1];
                float BoxR = BoxRPart + FabsTestAxis.x * (&Db->Extents.x)[0];
                float DepthFront = BoxR - TriMin;
                if (DepthFront <= 0.0f) {
                    return;
                }
                if (DepthFront < MinDepth) {
                    MinDepth = DepthFront;
                    {
                        float xr = TestAxis.y * XF[4] + TestAxis.x * XF[0] + TestAxis.z * XF[8];
                        float yr = TestAxis.y * XF[5] + TestAxis.z * XF[9] + (TestAxis.x * XF[1]);
                        float zr = (TestAxis.x * XF[2]) + TestAxis.y * XF[6] + TestAxis.z * XF[10];
                        Normal.z = zr;
                        Normal.x = xr;
                        Normal.y = yr;
                    }
                }
                float DepthBack = BoxR + TriMax;
                if (DepthBack < 0.0f) {
                    return;
                }
                if (DepthBack < MinDepth) {
                    MinDepth = DepthBack;
                    {
                        float xr = TestAxis.x * XF[0] + TestAxis.y * XF[4] + TestAxis.z * XF[8];
                        float yr = (TestAxis.x * XF[1]) + ((TestAxis.y * XF[5]) + (TestAxis.z * XF[9]));
                        float zr = (TestAxis.x * XF[2]) + ((TestAxis.y * XF[6]) + (TestAxis.z * XF[10]));
                        Normal.z = zr;
                        Normal.x = xr;
                        Normal.y = yr;
                    }
                    Normal = -Normal;
                }
            }
        }
    }

    ((BoxGeom *)Box)->SupportFeature(Normal, BoxF);
    BoxF.Radius = 0.0f;
    TriF.Points[0] = vA;
    TriF.Points[1] = vB;
    TriF.Points[2] = vC;
    TriF.NumPoints = 3;
    TriF.ReverseWinding = true;
    TriF.Radius = 0.0f;
    VuVec MinusNormal = -Normal;
    ClipFeatures(Manifold, &TriF, &BoxF, MinusNormal, MinDepth);
}

#undef XF
