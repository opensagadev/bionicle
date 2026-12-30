// from matohero src/gameapi/edlevel/eddraw.cpp
#include "gameapi/edlevel/edcontrol.h"

extern "C" {
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nuvu0.h"
#include "nu2api/nucore/folded.h"
}

/* Debug drawing for the level editor (PS2: edlevel/eddraw.cpp): lines, crosses, circles and
 * spheres in world space. The PS2's EdDrawArrow/EdDrawCube are not here yet. */

__inline void EdDrawLine(VuVec &P0, VuVec &P1, int Colour) {
    NuRndr3dLine(P0.x, P0.y, P0.z, P1.x, P1.y, P1.z, Colour);
}

void EdDrawCross(VuVec &pos, float radius, int colour) {
    VuVec p0;
    VuVec p1;

    p0.x = pos.x - radius;
    p0.y = p1.y = pos.y;
    p0.z = p1.z = pos.z;
    p1.x = radius + pos.x;
    EdDrawLine(p0, p1, colour);
    p0.x = p1.x = pos.x;
    p0.y = pos.y - radius;
    p1.y = radius + pos.y;
    EdDrawLine(p0, p1, colour);
    p0.y = p1.y = pos.y;
    p0.z = pos.z - radius;
    p1.z = radius + pos.z;
    EdDrawLine(p0, p1, colour);
}

void EdDrawCircle(VuVec &Pos, float Radius, int Colour) {
    int i;
    VuVec p0;
    VuVec p1;
    VuVec p2;
    VuVec v;

    v.x = 0.0f;
    v.y = 0.0f;
    v.z = Radius;
    p2 = v.AddFwd(Pos);
    for (i = 0x2000; i <= 0x10000; i += 0x2000) {
        p0 = p2;
        NuVecRotateY((NUVEC *)&p2, (NUVEC *)&v, i);
        p2 = p2.AddFwd(Pos);
        p1 = p2;
        NuRndr3dLine(p0.x, p0.y, p0.z, p1.x, p1.y, p1.z, Colour);
    }
}

/* A box (and a forward marker) about the matrix: half-size Radius, eight corners and the
 * point ahead of the +Z face, transformed and joined with lines. */
void EdDrawCube(VuMtx &Mtx, float Radius, int Colour) {
    VuVec Points[9];
    int i;

    Points[0] = VuVec(Radius, Radius, -Radius, 0.0f);
    Points[1] = VuVec(Radius, Radius, Radius, 0.0f);
    Points[2] = VuVec(-Radius, Radius, Radius, 0.0f);
    Points[3] = VuVec(-Radius, Radius, -Radius, 0.0f);
    Points[4] = VuVec(Radius, -Radius, -Radius, 0.0f);
    Points[5] = VuVec(Radius, -Radius, Radius, 0.0f);
    Points[6] = VuVec(-Radius, -Radius, Radius, 0.0f);
    Points[7] = VuVec(-Radius, -Radius, -Radius, 0.0f);
    Points[8] = VuVec(0.0f, 0.0f, Radius, 0.0f);
    for (i = 0; i < 9; i++) {
        NuVecMtxTransform((NUVEC *)&Points[i], (NUVEC *)&Points[i], (NUMTX *)&Mtx);
    }
    NuRndr3dLine(Points[0].x, Points[0].y, Points[0].z, Points[1].x, Points[1].y, Points[1].z, Colour);
    NuRndr3dLine(Points[1].x, Points[1].y, Points[1].z, Points[2].x, Points[2].y, Points[2].z, Colour);
    NuRndr3dLine(Points[2].x, Points[2].y, Points[2].z, Points[3].x, Points[3].y, Points[3].z, Colour);
    NuRndr3dLine(Points[3].x, Points[3].y, Points[3].z, Points[0].x, Points[0].y, Points[0].z, Colour);
    NuRndr3dLine(Points[0].x, Points[0].y, Points[0].z, Points[2].x, Points[2].y, Points[2].z, Colour);
    NuRndr3dLine(Points[1].x, Points[1].y, Points[1].z, Points[3].x, Points[3].y, Points[3].z, Colour);
    NuRndr3dLine(Points[4].x, Points[4].y, Points[4].z, Points[5].x, Points[5].y, Points[5].z, Colour);
    NuRndr3dLine(Points[5].x, Points[5].y, Points[5].z, Points[6].x, Points[6].y, Points[6].z, Colour);
    NuRndr3dLine(Points[6].x, Points[6].y, Points[6].z, Points[7].x, Points[7].y, Points[7].z, Colour);
    NuRndr3dLine(Points[7].x, Points[7].y, Points[7].z, Points[4].x, Points[4].y, Points[4].z, Colour);
    NuRndr3dLine(Points[0].x, Points[0].y, Points[0].z, Points[4].x, Points[4].y, Points[4].z, Colour);
    NuRndr3dLine(Points[1].x, Points[1].y, Points[1].z, Points[5].x, Points[5].y, Points[5].z, Colour);
    NuRndr3dLine(Points[2].x, Points[2].y, Points[2].z, Points[6].x, Points[6].y, Points[6].z, Colour);
    NuRndr3dLine(Points[3].x, Points[3].y, Points[3].z, Points[7].x, Points[7].y, Points[7].z, Colour);
    NuRndr3dLine(Points[5].x, Points[5].y, Points[5].z, Points[8].x, Points[8].y, Points[8].z, Colour);
    NuRndr3dLine(Points[6].x, Points[6].y, Points[6].z, Points[8].x, Points[8].y, Points[8].z, Colour);
}

void EdDrawSphere(VuVec &pos, float radius, float f, int colour) {
    typedef void (*linefn)(float, float, float, float, float, float, int);
    int i;
    int xrot;
    float r0;
    float r1;
    float y0;
    float y1;
    VuVec P0;
    VuVec P1;

    for (i = 0; i < 8; i++) {
        r0 = i < 4 ? NU_SIN_LUT(i * 0x1000) * radius : NU_SIN_LUT(0x8000 - i * 0x1000) * radius;
        r1 = i < 3 ? NU_SIN_LUT((i + 1) * 0x1000) * radius : NU_SIN_LUT(0x8000 - (i + 1) * 0x1000) * radius;
        y0 = NuFsqrt(radius * radius - r0 * r0) * f;
        y1 = NuFsqrt(radius * radius - r1 * r1) * f;
        if (i > 4) {
            y0 = -y0;
        }
        if (i > 3) {
            y1 = -y1;
        }
        y0 += pos.y;
        y1 += pos.y;
        for (xrot = 0; xrot < 0x10000; xrot += 0x2000) {
            float CosXRot = NU_COS_LUT(xrot);
            float SinXRot = NU_SIN_LUT(xrot);
            P0 = VuVec(CosXRot * r0 + pos.x, y0, SinXRot * r0 + pos.z);
            P1 = VuVec(CosXRot * r1 + pos.x, y1, SinXRot * r1 + pos.z);
            ((linefn)NuEmptyFolded)(P0.x, P0.y, P0.z, P1.x, P1.y, P1.z, colour);
            if (i != 0) {
                CosXRot = NU_COS_LUT(xrot + 0x2000);
                SinXRot = NU_SIN_LUT(xrot + 0x2000);
                P1 = VuVec(CosXRot * r0 + pos.x, y0, SinXRot * r0 + pos.z);
                ((linefn)NuEmptyFolded)(P0.x, P0.y, P0.z, P1.x, P1.y, P1.z, colour);
            }
        }
    }
}
