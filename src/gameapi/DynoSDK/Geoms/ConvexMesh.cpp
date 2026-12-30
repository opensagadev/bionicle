// from matohero src/gameapi/DynoSDK/Geoms/ConvexMesh.cpp
extern "C" {
#include "nu2api/nucore/nutypes.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvu0.h"
}
#include "gameapi/DynoSDK/Geoms/ConvexMesh.h"
#include "gameapi/DynoSDK/Engine/Collider.h"
#include "gameapi/DynoSDK/Toolkit/DynoDraw.h"

/* A convex mesh shape (PS2: gameapi/DynoSDK/Geoms/ConvexMesh.cpp). */

// ConvexMesh::`scalar deleting destructor'

static __inline float AbsF(float f) {
    float r;

    *(int *)&r = *(int *)&f & 0x7fffffff;
    return r;
}

/* What both constructors do with the mesh's data (name ours). */
inline void ConvexMesh::Set(u16 nv, VuVec *v, dynoPolygon *po, u16 *ix, int ni, int np) {
    NumVerts = nv;
    NumTris = np;
    NumPolys = np;
    Verts = v;
    NumIndecies = ni;
    Indeces = ix;
    Polys = po;
    CalculateExtents();
    ComputeNormals();
    Initialise();
    UpdateMinMax();
}

ConvexMesh::ConvexMesh(dynoConvexMesh &Mesh) {
    Type = CONVEXMESH;
    Extents.Set(0.0f, 0.0f, 0.0f);
    Set(Mesh.NumVerts, Mesh.Verts, Mesh.Polys, Mesh.Indecies, Mesh.NumIndecies, Mesh.NumPolys);
}

ConvexMesh::ConvexMesh(ConvexMesh &Other) { // NOLINT(bugprone-copy-constructor-init)
    Type = CONVEXMESH;
    Extents.Set(0.0f, 0.0f, 0.0f);
    Set(Other.NumVerts, Other.Verts, Other.Polys, Other.Indeces, Other.NumIndecies, Other.NumPolys);
}

Geom *ConvexMesh::Clone() {
    return new ConvexMesh(*this);
}

void ConvexMesh::GetPosition(VuVec &Pos) {
    Pos = Position();
}

void ConvexMesh::CalculateExtents() {
    int i;
    int j;

    Extents.Set(0.0f, 0.0f, 0.0f);
    for (i = 0; i < NumVerts; i++) {
        for (j = 0; j < 3; j++) {
            float f = AbsF(((float *)&Verts[i])[j]);
            if (f > ((float *)&Extents)[j]) {
                ((float *)&Extents)[j] = f;
            }
        }
    }
    Radius = -3.4028235e38f;
    for (int i = 0; i < NumVerts; i++) {
        float m = Verts[i].Magnitude();
        if (Radius < m) {
            Radius = m;
        }
    }
}

void ConvexMesh::UpdateMinMax() {
    if (Proxy) {
        VuVec Min;
        VuVec Max;
        GetMinMax(Min, Max);
        Proxy->SetMinMax(Min, Max);
    }
}

void ConvexMesh::GetMinMax(VuVec &min, VuVec &max) {
    VuMtx FabsTransform;
    double a01;
    double a02;
    float a11;
    float a12;
    float a21;
    float a22;
    VuVec Rad;
    FabsTransform[0][0] = AbsF((*Transform)[0][0]);
    a01 = AbsF(Transform->m[0][1]);
    a02 = AbsF(Transform->m[0][2]);
    float *Row = FabsTransform.m[1];
    Row[0] = AbsF(Transform->m[1][0]);
    a11 = AbsF(Transform->m[1][1]);
    a12 = AbsF(Transform->m[1][2]);
    FabsTransform.m[2][0] = AbsF(Transform->m[2][0]);
    a21 = AbsF(Transform->m[2][1]);
    a22 = AbsF(Transform->m[2][2]);
    Rad.x = ((FabsTransform.m[0][0] * Extents.x) + (Row[0] * Extents.y)) + (FabsTransform.m[2][0] * Extents.z);
    Rad.y = (a11 * Extents.y) + (a01 * Extents.x + a21 * Extents.z);
    Rad.z = (a02 * Extents.x + a22 * Extents.z) + a12 * Extents.y;
    min = Position() - Rad;
    max = Rad + Position();
}

/* The PS2 checks each polygon's vertices against its plane here (a Validate with no
 * effect in release); the exe still runs the loops, whose results nothing reads. */
void ConvexMesh::Initialise() {
    for (int p = 0; p < NumPolys; p++) {
        float max = -3.4028235e38f;
        float min = 3.4028235e38f;
        int NumPoints = Polys[p].NumPoints;
        int first = Polys[p].IndeciesIndex;
        for (int i = 0; i < NumPoints; i++) {
            int Index = Indeces[first + i];
            VuVec &V = Verts[Index];
            float fDot = Normals[p].Dot(V);
            if (!(max > fDot)) {
                max = fDot;
            }
            if (!(min < fDot)) {
                min = fDot;
            }
        }
    }
}

void ConvexMesh::ComputeNormals() {
    Normals = (VuVec *)Memory::Alloc16(NumPolys * sizeof(VuVec));
    for (int p = 0; p < NumPolys; p++) {
        VuVec E0;
        VuVec E1;
        VuVec &a = Verts[Indeces[Polys[p].IndeciesIndex]];
        VuVec &b = Verts[Indeces[Polys[p].IndeciesIndex + 1]];
        E0.x = b.x - a.x;
        E0.y = b.y - a.y;
        E0.z = b.z - a.z;
        VuVec e0 = E0;
        dynoPolygon *poly = &Polys[p];
        VuVec &c = Verts[Indeces[poly->IndeciesIndex]];
        VuVec &d = Verts[Indeces[poly->IndeciesIndex + 2]];
        E1.x = d.x - c.x;
        E1.y = d.y - c.y;
        E1.z = d.z - c.z;
        VuVec e1 = E1;
        VuVec *n = &Normals[p];
        NuVecCross((NUVEC *)n, (NUVEC *)&e1, (NUVEC *)&e0);
        n = &Normals[p];
        NuVecNorm((NUVEC *)n, (NUVEC *)n);
        n->w = 1.0f;
    }
}

static void InlineMtxRotate(VuVec &r, VuVec &v, VuMtx &m) {
    r.z = (m.m[0][2] * v.x) + m.m[2][2] * v.z + m.m[1][2] * v.y;
    r.x = ((m.m[2][0] * v.z) + (m.m[1][0] * v.y)) + (v.x * m.m[0][0]);
    r.y = ((m.m[0][1] * v.x) + (m.m[2][1] * v.z)) + (m.m[1][1] * v.y);
}

void ConvexMesh::Render() {
    for (int p = 0; p < NumPolys; p++) {
        int n = Polys[p].NumPoints;
        int first = Polys[p].IndeciesIndex;
        VuVec Mid;
        Mid.x = 0.0f;
        Mid.y = 0.0f;
        Mid.z = 0.0f;
        for (int i = 0; i < n; i++) {
            VuVec B;
            VuVec A;
            VuVec *vb = &Verts[Indeces[first + (i + 1) % n]];
            NuVecMtxTransform((NUVEC *)&A, (NUVEC *)&Verts[Indeces[first + i]], (NUMTX *)Transform);
            NuVecMtxTransform((NUVEC *)&B, (NUVEC *)vb, (NUMTX *)Transform);
            VuVec N;
            InlineMtxRotate(N, Normals[p], *Transform);
            A += N * GetRadius();
            B += N * GetRadius();
            RenderLine(A, B, -1);
            Mid += A;
        }
    }
}

static __forceinline VuVec InlineMtxTransform(VuVec &v, VuMtx &m) {
    VuVec r;

    r.z = ((m.m[0][2] * v.x) + m.m[2][2] * v.z) + m.m[1][2] * v.y;
    r.x = m.m[2][0] * v.z + m.m[1][0] * v.y + m.m[0][0] * v.x;
    r.y = ((m.m[0][1] * v.x) + m.m[2][1] * v.z) + m.m[1][1] * v.y;
    r += *(VuVec *)m.m[3];
    return r;
}

static __inline float Dot(const VuVec &a, const VuVec &b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

VuVec ConvexMesh::SupportPoint(const VuVec &v) {
    VuVec Norm;
    int Maxi;
    float MaxV;
    int i;
    float fDot;

    NuVecInvMtxRotate((NUVEC *)&Norm, (NUVEC *)&v, (NUMTX *)Transform);
    Maxi = -1;
    MaxV = -3.4028235e38f;
    for (i = 0; i < NumVerts; i++) {
        VuVec &V = Verts[i];
        fDot = Dot(Norm, V);
        if (fDot > MaxV) {
            Maxi = i;
            MaxV = fDot;
        }
    }
    return InlineMtxTransform(Verts[Maxi], *Transform);
}

/* Turns a vector by the matrix's three axes (name ours). */
static __inline void VuVecRotate(VuVec *Out, VuVec *In, VuMtx *Mtx) {
    float x = Mtx->m[2][0] * In->z + Mtx->m[1][0] * In->y + In->x * Mtx->m[0][0];
    float y = Mtx->m[2][1] * In->z + Mtx->m[1][1] * In->y + In->x * Mtx->m[0][1];
    float z = Mtx->m[2][2] * In->z + Mtx->m[1][2] * In->y + In->x * Mtx->m[0][2];
    Out->z = z;
    Out->x = x;
    Out->y = y;
}

static __inline float DotParts(const VuVec &a, const VuVec &b) {
    float x = a.x * b.x;
    float y = a.y * b.y;
    float z = a.z * b.z;
    return y + z + x;
}

void ConvexMesh::SupportFeature(VuVec &Normal, GjkFeature &Feature) {
    VuVec Norm;
    NuVecInvMtxRotate((NUVEC *)&Norm, (NUVEC *)&Normal, (NUMTX *)Transform);
    float MaxDot = -3.4028235e38f;
    int BestFace = -1;
    for (int t = 0; t < NumTris; t++) {
        float fDot = DotParts(Norm, Normals[t]);
        if (fDot > MaxDot) {
            MaxDot = fDot;
            BestFace = t;
        }
    }
    Feature.Radius = GetRadius();
    Feature.NumPoints = 0;
    VuVecRotate((VuVec *)&Feature.Normal, &Normals[BestFace], Transform);
    Feature.ReverseWinding = false;
    dynoPolygon &P = Polys[BestFace];
    for (int i = 0; i < P.NumPoints; i++) {
        int Idx = Indeces[P.IndeciesIndex + i];
        VuVecRotate(&Feature.Points[Feature.NumPoints], &Verts[Idx], Transform);
        Feature.Points[Feature.NumPoints] += Position();
        Feature.NumPoints++;
    }
    if (Feature.NumPoints <= 1) {
        Feature.NumPoints = 1;
        Feature.Points[0] = Feature.Cp;
    }
}

bool ConvexMesh::EllipseCast(DynoRay &R, RayResult &Result, RayFlags Flags) {
    float MinTofi = -R.Radius;
    float InvScale = 1.0f / R.YScale;
    Result.Tofi = R.Length;
    int TriIndex = -1;
    DynoRay EllipseRay = R;
    EllipseRay.Origin.y = EllipseRay.Origin.y * InvScale;
    EllipseRay.Normal.y = EllipseRay.Normal.y * InvScale;
    for (int t = 0, i = 0; t < NumTris; t++, i += 3) {
        RayResult TempResult;
        DynoTri Tri;
        NuVecMtxTransform((NUVEC *)&Tri.Verts[0], (NUVEC *)&Verts[Indeces[i + 2]], (NUMTX *)Transform);
        NuVecMtxTransform((NUVEC *)&Tri.Verts[1], (NUVEC *)&Verts[Indeces[i + 1]], (NUMTX *)Transform);
        NuVecMtxTransform((NUVEC *)&Tri.Verts[2], (NUVEC *)&Verts[Indeces[i]], (NUMTX *)Transform);
        Tri.Verts[0].y = Tri.Verts[0].y * InvScale;
        Tri.Verts[1].y = Tri.Verts[1].y * InvScale;
        Tri.Verts[2].y = InvScale * Tri.Verts[2].y;
        Tri.CalculateNormal();
        bool Hit = Tri.SphereCast(EllipseRay, TempResult, Flags);
        if (Flags & RAY_PENDEPTH) {
            float SqrDist = Tri.SqrDistance(EllipseRay.Origin, TempResult.HitPoint);
            if (SqrDist < Result.MinDist) {
                Result.MinDist = SqrDist;
                Result.EPoint = TempResult.HitPoint;
            }
        }
        if (Hit && TempResult.Tofi > MinTofi && TempResult.Tofi <= Result.Tofi) {
            TriIndex = i;
            Result.Tofi = TempResult.Tofi;
        }
    }
    if (TriIndex != -1) {
        DynoTri Tri;
        NuVecMtxTransform((NUVEC *)&Tri.Verts[0], (NUVEC *)&Verts[Indeces[TriIndex]], (NUMTX *)Transform);
        NuVecMtxTransform((NUVEC *)&Tri.Verts[1], (NUVEC *)&Verts[Indeces[TriIndex + 1]], (NUMTX *)Transform);
        NuVecMtxTransform((NUVEC *)&Tri.Verts[2], (NUVEC *)&Verts[Indeces[TriIndex + 2]], (NUMTX *)Transform);
        Tri.Verts[0].y = InvScale * Tri.Verts[0].y;
        Tri.Verts[1].y = Tri.Verts[1].y * InvScale;
        Tri.Verts[2].y = Tri.Verts[2].y * InvScale;
        VuVec NewPos = EllipseRay.Origin.AddFwd(ScaleFwd(Result.Tofi, R.Normal));
        VuVec *V = &Result.HitPoint;
        Tri.SqrDistance(NewPos, *V);
        Result.HitNormal = SubFwd(NewPos, *V);
        V = &Result.HitNormal;
        Result.HitPoint.y = Result.HitPoint.y * R.YScale;
        Result.HitNormal.y = Result.HitNormal.y / R.YScale;
        NuVecNorm((NUVEC *)V, (NUVEC *)V);
        V->w = 1.0f;
        Result.TerrainType = 0;
        Result.FilterType = 0;
    }
    return TriIndex != -1;
}
