// from matohero src/gameapi/DynoSDK/Toolkit/DynoDraw.cpp
extern "C" {
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nufloat.h"
}
#include "gameapi/DynoSDK/Toolkit/DynoDraw.h"

/* Debug drawing for the physics (PS2: gameapi/DynoSDK/Toolkit/DynoDraw.cpp). */

void RenderLine(VuVec &A, VuVec &B, int Colour) {
    NUVTX_TC1 Vtx[2];
    Vtx[0].pnt = *(NUVEC *)&A;
    Vtx[1].pnt = *(NUVEC *)&B;
    Vtx[0].diffuse = Colour;
    Vtx[1].diffuse = Colour;
    NuRndrLine3d(Vtx, 0, 0);
}

void RenderTri(VuVec &A, VuVec &B, VuVec &C, int Colour) {
    NuRndrTriLines3d((NUVEC *)&A, (NUVEC *)&B, (NUVEC *)&C, Colour);
}

void RenderPoint(VuVec &P, float Size, int Colour) {
    VuVec Rad(Size, Size, Size);
    VuVec Min = P - Rad;
    VuVec Max = P + Rad;
    NuRndrWireBox((NUVEC *)&Min, (NUVEC *)&Max, 0, Colour);
}

void RenderBox(VuVec &Min, VuVec &Max, int Colour) {
    NuRndrWireBox((NUVEC *)&Min, (NUVEC *)&Max, 0, Colour);
}

void RenderBox(VuMtx &T, VuVec &Extents, int Colour) {
    VuVec Min = Extents * -1.0f;
    VuVec Max;
    Max = Extents;
    NuRndrWireBox((NUVEC *)&Min, (NUVEC *)&Max, (NUMTX *)&T, Colour);
}

void RenderSphere(VuMtx &T, float Radius, int Colour) {
    if (&T) { // NOLINT(clang-diagnostic-undefined-bool-conversion)
        NUMTX M = *(NUMTX *)&T;
        M._00 = M._00 * Radius;
        M._01 = M._01 * Radius;
        M._02 = M._02 * Radius;
        M._03 = 0.0f;
        M._10 = M._10 * Radius;
        M._11 = M._11 * Radius;
        M._12 = M._12 * Radius;
        M._13 = 0.0f;
        M._20 = M._20 * Radius;
        M._21 = M._21 * Radius;
        M._22 = M._22 * Radius;
        M._23 = 0.0f;
        M._33 = 1.0f;
        NuRndrSphereMtx(&M, Colour, 12, 0);
    }
}

void RenderEllipse(VuVec &Pos, float Radius, float YScale, int Colour) {
    int lp;
    int lp2;
    float tr;
    float tr2;
    float ty;
    float ty2;

    for (lp = 0; lp < 8; lp++) {
        if (lp < 4) {
            tr = NU_SIN_LUT(lp * 0x1000) * Radius;
        } else {
            tr = NU_SIN_LUT((8 - lp) * 0x1000) * Radius;
        }
        if (lp < 3) {
            tr2 = NU_SIN_LUT((lp + 1) * 0x1000) * Radius;
        } else {
            tr2 = NU_SIN_LUT((7 - lp) * 0x1000) * Radius;
        }
        ty = NuFsqrt(Radius * Radius - tr * tr) * YScale;
        ty2 = NuFsqrt(Radius * Radius - tr2 * tr2) * YScale;
        if (lp > 4) {
            ty = -ty;
        }
        if (lp > 3) {
            ty2 = -ty2;
        }
        ty += Pos.y;
        ty2 += Pos.y;
        for (lp2 = 0; lp2 < 0x10000; lp2 += 0x1000) {
            VuVec Pa(NU_COS_LUT(lp2) * tr + Pos.x, ty, NU_SIN_LUT(lp2) * tr + Pos.z);
            VuVec Pb(NU_COS_LUT(lp2) * tr2 + Pos.x, ty2, NU_SIN_LUT(lp2) * tr2 + Pos.z);
            RenderLine(Pa, Pb, Colour);
            VuVec Qa(NU_COS_LUT(lp2) * tr + Pos.x, ty, NU_SIN_LUT(lp2) * tr + Pos.z);
            VuVec Qb(NU_COS_LUT(lp2 + 0x1000) * tr + Pos.x, ty, NU_SIN_LUT(lp2 + 0x1000) * tr + Pos.z);
            RenderLine(Qa, Qb, Colour);
        }
    }
}

static void RenderLineMtx(VuVec &A, VuVec &B, int Colour, VuMtx *Mtx) {
    NUVTX_TC1 Vtx[2];
    Vtx[0].pnt = *(NUVEC *)&A;
    Vtx[1].pnt = *(NUVEC *)&B;
    Vtx[0].diffuse = Colour;
    Vtx[1].diffuse = Colour;
    NuRndrLine3d(Vtx, 0, (NUMTX *)Mtx);
}

void RenderCapsule(VuMtx &T, float HalfLength, float Radius, int Colour) {
    int lp;
    int lp2;
    float tr;
    float tr2;
    float ty;
    float ty2;
    VuVec Height(0.0f, HalfLength, 0.0f);
    for (lp = 0; lp < 8; lp++) {
        if (lp < 4) {
            tr = NU_SIN_LUT(lp * 0x1000) * Radius;
        } else {
            tr = NU_SIN_LUT((8 - lp) * 0x1000) * Radius;
        }
        if (lp < 3) {
            tr2 = NU_SIN_LUT((lp + 1) * 0x1000) * Radius;
        } else {
            tr2 = NU_SIN_LUT((7 - lp) * 0x1000) * Radius;
        }
        ty = NuFsqrt(Radius * Radius - tr * tr);
        ty2 = NuFsqrt(Radius * Radius - tr2 * tr2);
        if (lp > 4) {
            ty = -ty;
        }
        if (lp > 3) {
            ty2 = -ty2;
        }
        for (lp2 = 0; lp2 < 0x10000; lp2 += 0x2000) {
            VuVec Pa(NU_COS_LUT(lp2) * tr, ty, NU_SIN_LUT(lp2) * tr);
            VuVec Pb(NU_COS_LUT(lp2) * tr2, ty2, NU_SIN_LUT(lp2) * tr2);
            VuVec Qa(NU_COS_LUT(lp2) * tr, ty, NU_SIN_LUT(lp2) * tr);
            VuVec Qb(NU_COS_LUT(lp2 + 0x2000) * tr, ty, NU_SIN_LUT(lp2 + 0x2000) * tr);
            if (lp < 4) {
                Pa += Height;
                Pb += Height;
                Qa += Height;
                Qb += Height;
            } else {
                Pa -= Height;
                Pb -= Height;
                Qa -= Height;
                Qb -= Height;
            }
            if (lp == 4) {
                VuVec Ra = Qa + Height * 2.0f;
                VuVec Rb = Qb + Height * 2.0f;
                RenderLineMtx(Qa, Ra, Colour, &T);
                RenderLineMtx(Ra, Rb, Colour, &T);
            }
            RenderLineMtx(Pa, Pb, Colour, &T);
            RenderLineMtx(Qa, Qb, Colour, &T);
        }
    }
}
