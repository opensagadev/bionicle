// from matohero src/nu2api/nu3d/pc/nurndrstencil.cpp
#include "nu2api/nucore/nutypes.h"
#include <math.h>
#include <string.h>

#include "nu2api/nuwin32/d3dCalls.h"
extern "C" {
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvec4.h"
#include "nu2api/numath/nuvu0.h"
}
#include "nu2api/nu3d/nurndrstencil.h"
#include "nu2api/nucore/pcdisplay.h"

/* A vertex of a shadow volume. */
typedef struct pcstencilvtx_s {
    float x, y, z;
    unsigned int diffuse;
} PCSTENCILVTX;

/* A vertex of the screen quad (the PC's pre-transformed lit vertex plus two floats). */
typedef struct pcquadvtx_s {
    float x, y, z, rhw;
    unsigned int diffuse;
    float u, v;
} PCQUADVTX;

extern "C" int pc_hw_feature_8; /* pcapi.cpp */

extern "C" {
    extern unsigned int curlightcol;
    void PCSetVertexDeclaration(int type);
    void PCStencilQuadCreate(void);
    void NuDlistReleaseVertexBuffer(void);
    void NuDlistCreateVertexBuffer(void);
    void PCStencilDrawVolumes(void);
    void PCStencilDrawQuad(void);
    void PCStencilVolumePasses(void);
    void PCStencilBuild(unsigned int mask, unsigned int state);
    void PCSetWorldIdentity(void);
    void PCStencilCylinder(NUCYLINDER *cylinder, NUMTX *mtx, NUVEC *ext);
    void PCStencilEllipsoid(NUELLIPSOID *e, NUMTX *mtx, NUVEC *ext, float y, float y2);
    void PCStencilPols(NUMTX *mtx, NUVEC4 *norms, NUVEC4 *verts, NUVEC *ext);
    void PCStencilSetup(NUVEC *dir);
}

/* The screen quad's vertex buffer (4 vertices), the volumes' vertex and index buffers, and
 * whether the vertex buffer holds the volumes already (set after the first, small, upload). */
IDirect3DVertexBuffer9 *pc_stencil_quad_vb;

IDirect3DVertexBuffer9 *pc_stencil_vb;

void *pc_stencil_ib;

int pc_stencil_uploaded;

/* The number of vertices collected. */
int pc_stencil_vertex_count;

PCSTENCILVTX pc_stencil_vertices[14000];

/* The stencil test the screen quad is drawn with: the function, the pass operation and the
 * reference value. */
int pc_stencil_func = 2;

int pc_stencil_pass = 1;

int pc_stencil_ref = 0x60;

/* The queued casters, the numbers of vertices where each volume starts (up to 250), the
 * ring of 8 unit vectors the volumes are cut with, and a count of what was built (names
 * ours). */
extern "C" {
    shadstoretype pc_shadstore[0x118];

    int pc_nshadstore;
}

unsigned int pc_stencil_nstarts;

int pc_stencil_starts[250];

NUVEC pc_stencil_ring[8];

int pc_stencil_stat;

/* Adds the volume of a cylinder: the caster's matrix moves its centre and its three axes;
 * the volume is the extrusion of the outline seen from the light, a ring of 4 quads (when
 * the low bit of the centre's x is clear) or 10 (the PS2 has NuRndrShadowCylinderCap). */
extern "C" void PCStencilCylinder(NUCYLINDER *cylinder, NUMTX *mtx, NUVEC *ext) {
    NUVEC4 t[32];
    NUVEC4 c;
    NUVEC v[8];
    NUVEC n;
    float la;
    float m;
    float s;
    float t0;
    float f;
    float t1;
    NUVEC u;
    int i;

    if (*(unsigned char *)&cylinder->centre.x & 1) {
        t[4].x = cylinder->centre.x;
        t[4].y = cylinder->centre.y;
        t[4].z = cylinder->centre.z;
        t[4].w = 1.0f;

        NuVec4MtxTransformH(&c, &t[4], mtx);
        t[0].x = cylinder->y_axis.x + cylinder->centre.x;
        t[0].y = cylinder->y_axis.y + cylinder->centre.y;
        t[0].w = 1.0f;
        t[0].z = cylinder->y_axis.z + cylinder->centre.z;
        NuVec4MtxTransformH(&t[0], &t[0], mtx);
        v[0].x = t[0].x - c.x;
        t[1].w = 1.0f;
        v[0].y = t[0].y - c.y;
        v[0].z = t[0].z - c.z;
        t[1].x = cylinder->x_axis.x + cylinder->centre.x;
        t[1].y = cylinder->x_axis.y + cylinder->centre.y;
        t[1].z = cylinder->x_axis.z + cylinder->centre.z;
        NuVec4MtxTransformH(&t[1], &t[1], mtx);
        v[1].x = t[1].x - c.x;
        t[2].w = 1.0f;
        v[1].y = t[1].y - c.y;
        v[1].z = t[1].z - c.z;
        t[2].x = cylinder->z_axis.x + cylinder->centre.x;
        t[2].y = cylinder->z_axis.y + cylinder->centre.y;
        t[2].z = cylinder->z_axis.z + cylinder->centre.z;
        NuVec4MtxTransformH(&t[2], &t[2], mtx);
        v[2].x = t[2].x - c.x;
        v[2].y = t[2].y - c.y;
        v[2].z = t[2].z - c.z;
        u.x = v[0].x;
        u.y = v[0].y;
        u.z = v[0].z;
        NuVecCross(&n, &v[0], ext);
        m = n.x * n.x + n.y * n.y + n.z * n.z;
        if (m > 0.0f) {
            m = NuFsqrt(m);
            if (m != 0.0f) {
                m = 1.0f / m;
            } else {
                m = 0.0f;
            }
        }
        n.x = n.x * m;
        n.y = n.y * m;
        n.z = n.z * m;
        la = u.x * u.x + u.y * u.y + u.z * u.z;
        la = (la > 0.0f && (s = NuFsqrt(la)) != 0.0f) ? 1.0f / s : 0.0f;
        t0 = n.x * v[1].x + n.y * v[1].y + n.z * v[1].z;
        t1 = n.x * v[2].x + n.y * v[2].y + n.z * v[2].z;
        m = NuFsqrt(t0 * t0 + t1 * t1);

        for (i = 0; i < 10; i++) {
            pc_stencil_stat += 2;
            switch (i) {
                case 0:
                    t[0].x = n.x * m + u.x;
                    t[0].y = n.y * m + u.y;
                    t[0].z = n.z * m + u.z;
                    t[1].x = n.x * m - u.x;
                    t[1].y = n.y * m - u.y;
                    t[1].z = n.z * m - u.z;
                    break;
                case 1:
                    t[0].x = n.x * m - u.x;
                    t[0].y = n.y * m - u.y;
                    t[0].z = n.z * m - u.z;
                    s = la * m;
                    t[1].x = (n.x * m * 0.707107 - u.x) - s * u.x * 0.707107;
                    t[1].y = (n.y * m * 0.707107 - u.y) - s * u.y * 0.707107;
                    t[1].z = (n.z * m * 0.707107 - u.z) - s * u.z * 0.707107;
                    break;
                case 2:
                    s = la * m;
                    t[0].x = (n.x * m * 0.707107 - u.x) - s * u.x * 0.707107;
                    t[0].y = (n.y * m * 0.707107 - u.y) - s * u.y * 0.707107;
                    t[0].z = (n.z * m * 0.707107 - u.z) - s * u.z * 0.707107;
                    t[1].x = -u.x - m * u.x;
                    t[1].y = -u.y - m * u.y;
                    t[1].z = -u.z - m * u.z;
                    break;
                case 3:
                    t[0].x = -u.x - m * u.x;
                    t[0].y = -u.y - m * u.y;
                    t[0].z = -u.z - m * u.z;
                    s = la * m;
                    t[1].x = (-u.x - n.x * m * 0.707107) - s * u.x * 0.707107;
                    t[1].y = (-u.y - n.y * m * 0.707107) - s * u.y * 0.707107;
                    t[1].z = (-u.z - n.z * m * 0.707107) - s * u.z * 0.707107;
                    break;
                case 4:
                    t[0].x = (-u.x - n.x * m * 0.707107) - (la * m) * u.x * 0.707107;
                    t[0].y = (-u.y - n.y * m * 0.707107) - (la * m) * u.y * 0.707107;
                    t[0].z = (-u.z - n.z * m * 0.707107) - (la * m) * u.z * 0.707107;
                    t[1].x = -u.x - n.x * m;
                    t[1].y = -u.y - n.y * m;
                    t[1].z = -u.z - n.z * m;
                    break;
                case 5:
                    t[0].x = -u.x - n.x * m;
                    t[0].y = -u.y - n.y * m;
                    t[0].z = -u.z - n.z * m;
                    t[1].x = u.x - n.x * m;
                    t[1].y = u.y - n.y * m;
                    t[1].z = u.z - n.z * m;
                    break;
                case 6:
                    t[0].x = u.x - n.x * m;
                    t[0].y = u.y - n.y * m;
                    t[0].z = u.z - n.z * m;
                    s = la * m;
                    t[1].x = s * u.x * 0.707107 + (u.x - n.x * m * 0.707107);
                    t[1].y = s * u.y * 0.707107 + (u.y - n.y * m * 0.707107);
                    t[1].z = s * u.z * 0.707107 + (u.z - n.z * m * 0.707107);
                    break;
                case 7:
                    s = la * m;
                    t[0].x = s * u.x * 0.707107 + (u.x - n.x * m * 0.707107);
                    t[0].y = s * u.y * 0.707107 + (u.y - n.y * m * 0.707107);
                    t[0].z = s * u.z * 0.707107 + (u.z - n.z * m * 0.707107);
                    f = m + 1.0f;
                    t[1].x = f * u.x;
                    t[1].y = f * u.y;
                    t[1].z = f * u.z;
                    break;
                case 8:
                    f = m + 1.0f;
                    t[0].x = f * u.x;
                    t[0].y = f * u.y;
                    t[0].z = f * u.z;
                    s = la * m;
                    t[1].x = s * u.x * 0.707107 + (u.x - n.x * m * -0.707107);
                    t[1].y = s * u.y * 0.707107 + (u.y - n.y * m * -0.707107);
                    t[1].z = s * u.z * 0.707107 + (u.z - n.z * m * -0.707107);
                    break;
                case 9:
                    t[0].x = (la * m) * u.x * 0.707107 + (u.x - n.x * m * -0.707107);
                    t[0].y = (la * m) * u.y * 0.707107 + (u.y - n.y * m * -0.707107);
                    t[0].z = (la * m) * u.z * 0.707107 + (u.z - n.z * m * -0.707107);
                    t[1].x = n.x * m + u.x;
                    t[1].y = n.y * m + u.y;
                    t[1].z = n.z * m + u.z;
                    break;
            }
            t[0].x = c.x + t[0].x;
            t[0].y = c.y + t[0].y;
            t[0].z = c.z + t[0].z;
            t[1].x = t[1].x + c.x;
            t[1].y = t[1].y + c.y;
            t[1].z = t[1].z + c.z;
            t[2].x = ext->x * 5.0f + t[0].x;
            t[2].y = ext->y * 5.0f + t[0].y;
            t[2].z = ext->z * 5.0f + t[0].z;
            t[3].x = ext->x * 5.0f + t[1].x;
            t[3].y = ext->y * 5.0f + t[1].y;
            t[3].z = ext->z * 5.0f + t[1].z;
            pc_stencil_vertices[pc_stencil_vertex_count].x = t[0].x;
            pc_stencil_vertices[pc_stencil_vertex_count].y = t[0].y;
            pc_stencil_vertices[pc_stencil_vertex_count].z = t[0].z;
            pc_stencil_vertices[pc_stencil_vertex_count + 1].x = t[2].x;
            pc_stencil_vertices[pc_stencil_vertex_count + 1].y = t[2].y;
            pc_stencil_vertices[pc_stencil_vertex_count + 1].z = t[2].z;
            pc_stencil_vertices[pc_stencil_vertex_count + 2].x = t[3].x;
            pc_stencil_vertices[pc_stencil_vertex_count + 2].y = t[3].y;
            pc_stencil_vertices[pc_stencil_vertex_count + 2].z = t[3].z;
            pc_stencil_vertices[pc_stencil_vertex_count + 3].x = t[1].x;
            pc_stencil_vertices[pc_stencil_vertex_count + 3].y = t[1].y;
            pc_stencil_vertices[pc_stencil_vertex_count + 3].z = t[1].z;
            pc_stencil_vertices[pc_stencil_vertex_count].diffuse = 0xffffffff;
            pc_stencil_vertices[pc_stencil_vertex_count + 1].diffuse = 0xffffffff;
            pc_stencil_vertices[pc_stencil_vertex_count + 2].diffuse = 0xffffffff;
            pc_stencil_vertices[pc_stencil_vertex_count + 3].diffuse = 0xffffffff;
            pc_stencil_vertex_count += 4;
        }
    } else {
        t[4].x = cylinder->centre.x;
        t[4].y = cylinder->centre.y;
        t[4].z = cylinder->centre.z;
        t[4].w = 1.0f;
        NuVec4MtxTransformH(&c, &t[4], mtx);
        t[0].x = cylinder->y_axis.x + cylinder->centre.x;
        t[0].y = cylinder->y_axis.y + cylinder->centre.y;
        t[0].w = 1.0f;
        t[0].z = cylinder->y_axis.z + cylinder->centre.z;
        NuVec4MtxTransformH(&t[0], &t[0], mtx);
        v[0].x = t[0].x - c.x;
        t[1].w = 1.0f;
        v[0].y = t[0].y - c.y;
        v[0].z = t[0].z - c.z;
        t[1].x = cylinder->x_axis.x + cylinder->centre.x;
        t[1].y = cylinder->x_axis.y + cylinder->centre.y;
        t[1].z = cylinder->x_axis.z + cylinder->centre.z;
        NuVec4MtxTransformH(&t[1], &t[1], mtx);
        v[1].x = t[1].x - c.x;
        t[2].w = 1.0f;
        v[1].y = t[1].y - c.y;
        v[1].z = t[1].z - c.z;
        t[2].x = cylinder->z_axis.x + cylinder->centre.x;
        t[2].y = cylinder->z_axis.y + cylinder->centre.y;
        t[2].z = cylinder->z_axis.z + cylinder->centre.z;
        NuVec4MtxTransformH(&t[2], &t[2], mtx);
        v[2].x = t[2].x - c.x;
        v[2].y = t[2].y - c.y;
        v[2].z = t[2].z - c.z;
        u.x = v[0].x;
        u.y = v[0].y;
        u.z = v[0].z;
        NuVecCross(&n, &v[0], ext);
        m = n.x * n.x + n.y * n.y + n.z * n.z;
        if (m > 0.0f) {
            m = NuFsqrt(m);
            if (m != 0.0f) {
                m = 1.0f / m;
            } else {
                m = 0.0f;
            }
        }
        n.x = n.x * m;
        n.y = n.y * m;
        n.z = n.z * m;
        la = u.x * u.x + u.y * u.y + u.z * u.z;
        if (la > 0.0f) {
            la = NuFsqrt(la);
            if (la != 0.0f) {
                la = 1.0f / la;
            } else {
                la = 0.0f;
            }
        }
        t0 = n.x * v[1].x + n.y * v[1].y + n.z * v[1].z;
        t1 = n.x * v[2].x + n.y * v[2].y + n.z * v[2].z;
        m = NuFsqrt(t0 * t0 + t1 * t1);
        n.x *= m;
        n.y *= m;
        n.z *= m;
        for (i = 0; i < 4; i++) {
            switch (i) {
                case 0:
                    t[0].x = u.x + n.x;
                    t[0].y = u.y + n.y;
                    t[0].z = u.z + n.z;
                    t[1].x = n.x - u.x;
                    t[1].y = n.y - u.y;
                    t[1].z = n.z - u.z;
                    break;
                case 1:
                    t[0].x = n.x - u.x;
                    t[0].y = n.y - u.y;
                    t[0].z = n.z - u.z;
                    t[1].x = -u.x - n.x;
                    t[1].y = -u.y - n.y;
                    t[1].z = -u.z - n.z;
                    break;
                case 2:
                    t[0].x = -u.x - n.x;
                    t[0].y = -u.y - n.y;
                    t[0].z = -u.z - n.z;
                    t[1].x = u.x - n.x;
                    t[1].y = u.y - n.y;
                    t[1].z = u.z - n.z;
                    break;
                case 3:
                    t[0].x = u.x - n.x;
                    t[0].y = u.y - n.y;
                    t[0].z = u.z - n.z;
                    t[1].x = u.x + n.x;
                    t[1].y = u.y + n.y;
                    t[1].z = u.z + n.z;
                    break;
            }
            t[0].x = c.x + t[0].x;
            t[0].y = c.y + t[0].y;
            t[0].z = c.z + t[0].z;
            t[1].x = t[1].x + c.x;
            t[1].y = t[1].y + c.y;
            t[1].z = t[1].z + c.z;
            t[2].x = ext->x * 5.0f + t[0].x;
            t[2].y = ext->y * 5.0f + t[0].y;
            t[2].z = ext->z * 5.0f + t[0].z;
            t[3].x = ext->x * 5.0f + t[1].x;
            t[3].y = ext->y * 5.0f + t[1].y;
            t[3].z = ext->z * 5.0f + t[1].z;
            pc_stencil_vertices[pc_stencil_vertex_count].x = t[0].x;
            pc_stencil_vertices[pc_stencil_vertex_count].y = t[0].y;
            pc_stencil_vertices[pc_stencil_vertex_count].z = t[0].z;
            pc_stencil_vertices[pc_stencil_vertex_count + 1].x = t[2].x;
            pc_stencil_vertices[pc_stencil_vertex_count + 1].y = t[2].y;
            pc_stencil_vertices[pc_stencil_vertex_count + 1].z = t[2].z;
            pc_stencil_vertices[pc_stencil_vertex_count + 2].x = t[3].x;
            pc_stencil_vertices[pc_stencil_vertex_count + 2].y = t[3].y;
            pc_stencil_vertices[pc_stencil_vertex_count + 2].z = t[3].z;
            pc_stencil_vertices[pc_stencil_vertex_count + 3].x = t[1].x;
            pc_stencil_vertices[pc_stencil_vertex_count + 3].y = t[1].y;
            pc_stencil_vertices[pc_stencil_vertex_count + 3].z = t[1].z;
            pc_stencil_vertices[pc_stencil_vertex_count].diffuse = 0xffffffff;
            pc_stencil_vertices[pc_stencil_vertex_count + 1].diffuse = 0xffffffff;
            pc_stencil_vertices[pc_stencil_vertex_count + 2].diffuse = 0xffffffff;
            pc_stencil_vertices[pc_stencil_vertex_count + 3].diffuse = 0xffffffff;
            pc_stencil_vertex_count += 4;
        }
    }
}

/* Adds the volume of an ellipsoid: for the 8 steps round a ring, the quad from the edge of
 * the transformed ellipsoid's silhouette, extruded by the vector (PS2: NuRndrShadowEllipse;
 * the PC takes one ellipsoid at a time, and ignores its last two arguments). */
extern "C" void PCStencilEllipsoid(NUELLIPSOID *e, NUMTX *mtx, NUVEC *ext, float y, float y2) {
    NUVEC4 c;
    NUVEC4 t[32];
    NUVEC v[8];
    int i;

    t[4].x = e->centre.x;
    t[4].y = e->centre.y;
    t[4].z = e->centre.z;
    t[4].w = 1.0f;
    NuVec4MtxTransformH(&c, &t[4], mtx);
    t[0].x = e->x_axis.x + e->centre.x;
    t[0].y = e->x_axis.y + e->centre.y;
    t[0].z = e->x_axis.z + e->centre.z;
    t[0].w = 1.0f;
    NuVec4MtxTransformH(&t[0], &t[0], mtx);
    v[0].x = t[0].x - c.x;
    v[0].y = t[0].y - c.y;
    v[0].z = t[0].z - c.z;

    t[1].x = e->y_axis.x + e->centre.x;
    t[1].y = e->y_axis.y + e->centre.y;
    t[1].z = e->y_axis.z + e->centre.z;
    t[1].w = 1.0f;
    NuVec4MtxTransformH(&t[1], &t[1], mtx);
    v[1].x = t[1].x - c.x;
    v[1].y = t[1].y - c.y;
    v[1].z = t[1].z - c.z;
    t[2].x = e->z_axis.x + e->centre.x;
    t[2].y = e->z_axis.y + e->centre.y;
    t[2].z = e->z_axis.z + e->centre.z;
    t[2].w = 1.0f;
    NuVec4MtxTransformH(&t[2], &t[2], mtx);
    v[2].x = t[2].x - c.x;
    v[2].y = t[2].y - c.y;
    v[2].z = t[2].z - c.z;
    v[4].x = NuFsqrt(v[0].x * v[0].x + v[0].y * v[0].y + v[0].z * v[0].z);
    v[4].x = v[4].x != 0.0f ? 1.0f / v[4].x : 0.0f;
    v[4].y = NuFsqrt(v[1].x * v[1].x + v[1].y * v[1].y + v[1].z * v[1].z);
    v[4].y = v[4].y != 0.0f ? 1.0f / v[4].y : 0.0f;
    v[4].z = NuFsqrt(v[2].x * v[2].x + v[2].y * v[2].y + v[2].z * v[2].z);
    v[4].z = v[4].z != 0.0f ? 1.0f / v[4].z : 0.0f;
    if (pc_stencil_nstarts < 250) {
        pc_stencil_starts[pc_stencil_nstarts] = pc_stencil_vertex_count;
        pc_stencil_nstarts++;
    }
    for (i = 0; i < 8; i++) {
        float pa;
        float pb;
        float pc;
        float qa;
        float qb;
        float qc;

        pc_stencil_stat += 2;
        pa = (pc_stencil_ring[i].x * v[0].x + pc_stencil_ring[i].y * v[0].y + pc_stencil_ring[i].z * v[0].z) * v[4].x;
        pb = (pc_stencil_ring[i].x * v[1].x + pc_stencil_ring[i].y * v[1].y + pc_stencil_ring[i].z * v[1].z) * v[4].y;
        pc = (pc_stencil_ring[i].x * v[2].x + pc_stencil_ring[i].y * v[2].y + pc_stencil_ring[i].z * v[2].z) * v[4].z;
        t[0].x = pa * v[0].x + pb * v[1].x + pc * v[2].x;
        t[0].y = pa * v[0].y + pb * v[1].y + pc * v[2].y;
        t[0].z = pa * v[0].z + pb * v[1].z + pc * v[2].z;
        qa = (pc_stencil_ring[(i + 1) & 7].x * v[0].x + pc_stencil_ring[(i + 1) & 7].y * v[0].y + pc_stencil_ring[(i + 1) & 7].z * v[0].z) *
             v[4].x;
        qb = (pc_stencil_ring[(i + 1) & 7].x * v[1].x + pc_stencil_ring[(i + 1) & 7].y * v[1].y + pc_stencil_ring[(i + 1) & 7].z * v[1].z) *
             v[4].y;
        qc = (pc_stencil_ring[(i + 1) & 7].x * v[2].x + pc_stencil_ring[(i + 1) & 7].y * v[2].y + pc_stencil_ring[(i + 1) & 7].z * v[2].z) *
             v[4].z;
        t[1].x = qa * v[0].x + qb * v[1].x + qc * v[2].x;
        t[1].y = qa * v[0].y + qb * v[1].y + qc * v[2].y;
        t[1].z = qa * v[0].z + qb * v[1].z + qc * v[2].z;
        t[0].x += c.x;
        t[0].y += c.y;
        t[0].z += c.z;
        t[1].x += c.x;
        t[1].y += c.y;
        t[1].z += c.z;
        t[2].x = t[0].x + ext->x;
        t[2].y = t[0].y + ext->y;
        t[2].z = t[0].z + ext->z;
        t[3].x = t[1].x + ext->x;
        t[3].y = t[1].y + ext->y;
        t[3].z = t[1].z + ext->z;
        pc_stencil_vertices[pc_stencil_vertex_count].diffuse = curlightcol;
        pc_stencil_vertices[pc_stencil_vertex_count].x = t[0].x;
        pc_stencil_vertices[pc_stencil_vertex_count].y = t[0].y;
        pc_stencil_vertices[pc_stencil_vertex_count].z = t[0].z;
        pc_stencil_vertex_count++;
        pc_stencil_vertices[pc_stencil_vertex_count].diffuse = curlightcol;
        pc_stencil_vertices[pc_stencil_vertex_count].x = t[2].x;
        pc_stencil_vertices[pc_stencil_vertex_count].y = t[2].y;
        pc_stencil_vertices[pc_stencil_vertex_count].z = t[2].z;
        pc_stencil_vertex_count++;
        pc_stencil_vertices[pc_stencil_vertex_count].diffuse = curlightcol;
        pc_stencil_vertices[pc_stencil_vertex_count].x = t[3].x;
        pc_stencil_vertices[pc_stencil_vertex_count].y = t[3].y;
        pc_stencil_vertices[pc_stencil_vertex_count].z = t[3].z;
        pc_stencil_vertex_count++;
        pc_stencil_vertices[pc_stencil_vertex_count].diffuse = curlightcol;
        pc_stencil_vertices[pc_stencil_vertex_count].x = t[1].x;
        pc_stencil_vertices[pc_stencil_vertex_count].y = t[1].y;
        pc_stencil_vertices[pc_stencil_vertex_count].z = t[1].z;
        pc_stencil_vertex_count++;
    }
}

/* Adds the volume of a mesh (PS2: NuRndrShadowPols): for each face (a normal and a vertex
 * count at 0x0c, vertices four floats apart) facing away from the light, the quads from its
 * edges extruded by the vector. */
extern "C" void PCStencilPols(NUMTX *mtx, NUVEC4 *norms, NUVEC4 *verts, NUVEC *ext) {
    int buf[0x100];
    _VUMTX *m;
    _VUVEC *p;
    int nfaces;
    int nv;
    NUVEC4 *vp;
    NUVEC4 *last;

    p = (_VUVEC *)(((INT_PTR)buf + 15) & ~15);
    m = (_VUMTX *)p;
    p += 4;
    NuCameraGetVPCSMtx();
    nfaces = *(int *)&verts->w;
    m->m = *mtx;
    for (; nfaces > 0; nfaces--) {
        p[0].v4 = *norms;
        p[0].w = 1.0f;
        NuVec4MtxRotateVU0(&p[0].v4, &p[0].v4, &m->m);
        if (!((p[0].x * ext->x) + p[0].y * ext->y + p[0].z * ext->z > 0.0f)) {
            nv = *(int *)&norms->w;
            vp = verts;
            if (nv > 0) {
                do {
                    pc_stencil_stat += 6;
                    p[0].v4 = *vp;
                    p[0].w = 1.0f;
                    NuVec4MtxTransformH(&p[0].v4, &p[0].v4, &m->m);
                    if (nv == 1) {
                        p[1].v4 = *verts;
                    } else {
                        p[1].v4 = vp[1];
                    }
                    p[1].w = 1.0f;
                    NuVec4MtxTransformH(&p[1].v4, &p[1].v4, &m->m);
                    p[2].x = p[0].x + ext->x;
                    p[2].w = 1.0f;
                    p[3].w = 1.0f;
                    p[2].y = p[0].y + ext->y;
                    p[2].z = ext->z + p[0].z;
                    p[3].x = p[1].x + ext->x;
                    p[3].y = p[1].y + ext->y;
                    p[3].z = p[1].z + ext->z;
                    pc_stencil_vertices[pc_stencil_vertex_count].diffuse = 0xffffffff;
                    pc_stencil_vertices[pc_stencil_vertex_count].x = p[0].x;
                    pc_stencil_vertices[pc_stencil_vertex_count].y = p[0].y;
                    pc_stencil_vertices[pc_stencil_vertex_count].z = p[0].z;
                    pc_stencil_vertex_count++;
                    pc_stencil_vertices[pc_stencil_vertex_count].diffuse = 0xffffffff;
                    pc_stencil_vertices[pc_stencil_vertex_count].x = p[2].x;
                    pc_stencil_vertices[pc_stencil_vertex_count].y = p[2].y;
                    pc_stencil_vertices[pc_stencil_vertex_count].z = p[2].z;
                    pc_stencil_vertex_count++;
                    pc_stencil_vertices[pc_stencil_vertex_count].diffuse = 0xffffffff;
                    pc_stencil_vertices[pc_stencil_vertex_count].x = p[3].x;
                    pc_stencil_vertices[pc_stencil_vertex_count].y = p[3].y;
                    pc_stencil_vertices[pc_stencil_vertex_count].z = p[3].z;
                    pc_stencil_vertex_count++;
                    pc_stencil_vertices[pc_stencil_vertex_count].diffuse = 0xffffffff;
                    pc_stencil_vertices[pc_stencil_vertex_count].x = p[1].x;
                    pc_stencil_vertices[pc_stencil_vertex_count].y = p[1].y;
                    pc_stencil_vertices[pc_stencil_vertex_count].z = p[1].z;
                    pc_stencil_vertex_count++;
                    nv--;
                    vp += 1;
                } while (nv > 0);
            }
            last = &p[1].v4;
            p[8].v4 = *last;
        }
        verts += *(int *)&norms->w;
        norms += 1;
    }
}

/* The angles of a direction: the heading about Y (written to the third argument) and the
 * pitch (written to the second). */
extern "C" void PCStencilDirAngles(NUVEC *dir, float *pitch, float *yaw) {
    *yaw = (float)NuAtan2D(dir->x, dir->z);
    *pitch = (float)NuAtan2D(-dir->y, NuFsqrt(dir->x * dir->x + dir->z * dir->z));
}

/* Rotates a vector by the angle about X, then about Y (angles in NUANG units). */
extern "C" void PCStencilRotate(NUVEC *v, float pitch, float yaw) {
    float sx = NU_SIN_LUT((int)pitch);
    float cx = NU_SIN_LUT((int)(pitch + 16384.0f));
    float sy = NU_SIN_LUT((int)yaw);
    float cy = NU_SIN_LUT((int)(yaw + 16384.0f));
    float t = cx * v->z + sx * v->y;

    v->y = cx * v->y - sx * v->z;
    v->z = t * cy - sy * v->x;
    v->x = t * sy + cy * v->x;
}

/* Turns the light direction into the extrusion vector (in place: (0, 0, its length), turned
 * back by the angles) and fills the ring of 8 unit vectors turned the same way. */
extern "C" void PCStencilSetup(NUVEC *dir) {
    float ang[3];
    int i;
    NUVEC *r;

    PCStencilDirAngles(dir, &ang[0], &ang[1]);
    if (ang[0] < 8192.0f) {
        ang[0] = 8192.0f;
    }
    dir->z = NuFsqrt(dir->z * dir->z + dir->y * dir->y + dir->x * dir->x);
    dir->x = 0.0f;
    dir->y = 0.0f;
    PCStencilRotate(dir, ang[0], ang[1]);
    r = pc_stencil_ring;
    i = 0;
    do {
        r->x = NU_COS_LUT(i / 8);
        r->y = -NU_SIN_LUT(i / 8);
        r->z = 0.0f;
        PCStencilRotate(r, ang[0], ang[1]);
        r++;
        i += 0x10000;
    } while ((INT_PTR)r < (INT_PTR)&pc_stencil_ring[8]);
}

/* Builds the volumes of the queued casters whose flags under the mask equal the state, and
 * only of the ones near enough to count (PS2: NuRndrShadowStack): each caster is turned
 * into its extrusion vector, then its cylinders, ellipsoids and mesh get volumes. */
extern "C" void PCStencilBuild(unsigned int mask, unsigned int state) {
    NUVEC ext;
    int i;
    float y;
    float y2;
    float d2;
    float fade;
    int last;
    int active;
    int type;
    int j;
    unsigned int id;
    shadstoretype *e;
    float far_;

    id = 0xffffffff;
    active = 0;
    pc_stencil_stat = 0;
    e = pc_shadstore;
    for (i = pc_nshadstore; i > 0; i--) {
        if (e->shadowid != id) {
            id = e->shadowid;
        }
        e++;
    }
    last = -1;
    type = 1;
    for (i = 0; i < pc_nshadstore; i++) {
        if (pc_shadstore[i].shadowid != last) {
            last = pc_shadstore[i].shadowid;
            if ((pc_shadstore[i].shade & mask) != state) {
                goto inactive;
            }
            far_ = pc_shadstore[i].fadefar;
            y = 1e7f;
            y2 = -1e7f;
            fade = pc_shadstore[i].fade;

            d2 = (pc_shadstore[i].mtx._30 - global_camera.mtx._30) * (pc_shadstore[i].mtx._30 - global_camera.mtx._30) +
                 (pc_shadstore[i].mtx._31 - global_camera.mtx._31) * (pc_shadstore[i].mtx._31 - global_camera.mtx._31) +
                 (pc_shadstore[i].mtx._32 - global_camera.mtx._32) * (pc_shadstore[i].mtx._32 - global_camera.mtx._32);
            if (d2 >= far_ * far_) {
            inactive:
                active = 0;
                continue;
            }
            active = 1;
            if (pc_shadstore[i].ldir.x >= 65536.0f) {
                ext.x = 0.0f;
                ext.y = -1.0f;
                ext.z = 0.0f;
                PCStencilSetup(&ext);
                ext.y = -4.0f;
                if (type != 5 && pc_shadstore[i].ldir.z == 0.0f) {
                    type = 5;
                }
                y = pc_shadstore[i].ldir.y;
                y2 = pc_shadstore[i].ldir.z;
            } else {
                ext.x = pc_shadstore[i].ldir.x;
                ext.y = pc_shadstore[i].ldir.y;
                ext.z = pc_shadstore[i].ldir.z;
                if (type != 1) {
                    type = 1;
                }
                PCStencilSetup(&ext);
                ext.x = ext.x * 4.0f;
                ext.y = ext.y * 4.0f;
                ext.z = ext.z * 4.0f;
            }
            if (fade * fade < d2) {
                NuFsqrt(d2);
            }
        } else {
            if (!active) {
                continue;
            }
        }
        if (pc_shadstore[i].cylinders != NULL) {
            for (j = 0; j < pc_shadstore[i].ncylinders; j++) {
                PCStencilCylinder(pc_shadstore[i].cylinders + j, &pc_shadstore[i].mtx, &ext);
            }
        }
        if (pc_shadstore[i].ellipsoids != NULL) {
            for (j = 0; j < pc_shadstore[i].nellipsoids; j++) {
                PCStencilEllipsoid(pc_shadstore[i].ellipsoids + j, &pc_shadstore[i].mtx, &ext, y, y2);
            }
        }
        if (pc_shadstore[i].shadow_meshes != NULL) {
            for (j = 0; j < pc_shadstore[i].nshadow_meshes; j++) {
                PCStencilPols(&pc_shadstore[i].mtx, pc_shadstore[i].shadow_meshes->normals, pc_shadstore[i].shadow_meshes->verts, &ext);
            }
        }
    }
}

/* Builds and draws the stencil shadows at the end of the scene, if the device does them and
 * any casters were queued (flags 0x80 = state 0), then empties the queue. */
extern "C" void NuRndrStencilShadows(void) {
    if (pc_hw_feature_8 != 0 && pc_nshadstore != 0) {
        d3dSetVertexShader(NULL);
        d3dSetPixelShader(NULL);
        d3dSetRenderState(0xf, 0);
        d3dSetRenderState(0x17, 4);
        d3dSetTexture(0, NULL);
        PCSetWorldIdentity();
        PCStencilBuild(0x80, 0);
        PCStencilVolumePasses();
        PCStencilDrawQuad();
        d3dSetRenderState(7, 1);
        d3dSetRenderState(0x34, 0);
        d3dSetRenderState(0xe, 1);
        d3dSetRenderState(0x1b, 0);
        d3dSetRenderState(0x16, 3);
        pc_stencil_vertex_count = 0;
        pc_nshadstore = 0;
        return;
    }
    pc_nshadstore = 0;
}

extern "C" void NuDlistReleaseVertexBuffer(void) {
    d3dRelease((IUnknown **)&pc_stencil_vb);
}

extern "C" void NuDlistCreateVertexBuffer(void) {
    d3dRelease((IUnknown **)&pc_stencil_vb);
    d3dCreateVertexBuffer(0x40000, 0x208, 0, 0, (void **)&pc_stencil_vb);
    PCStencilQuadCreate();
}

/* Makes the screen-sized quad (the back buffer's size, in the screen's pre-transformed
 * coordinates, black with alpha 0x4b). */
extern "C" void PCStencilQuadCreate(void) {
    PCQUADVTX *v;

    if (pc_stencil_quad_vb != NULL) {
        pc_stencil_quad_vb->Release();
        pc_stencil_quad_vb = NULL;
    }
    d3dCreateVertexBuffer(0x70, 0, 0, 1, (void **)&pc_stencil_quad_vb);
    if (pc_stencil_quad_vb->Lock(0, 0, (void **)&v, 0) >= 0) {
        v[0].x = 0.0f;
        v[0].y = 0.0f;
        v[0].z = 0.5f;
        v[1].x = (float)pc_display.pp.BackBufferWidth;
        v[1].y = 0.0f;
        v[1].z = 0.5f;
        v[2].x = (float)pc_display.pp.BackBufferWidth;
        v[2].y = (float)pc_display.pp.BackBufferHeight;
        v[2].z = 0.5f;
        v[3].x = 0.0f;
        v[3].y = (float)pc_display.pp.BackBufferHeight;
        v[3].z = 0.5f;
        v[3].diffuse = 0x4b000000;
        v[2].diffuse = 0x4b000000;
        v[1].diffuse = 0x4b000000;
        v[0].diffuse = 0x4b000000;
        v[3].rhw = 1.0f;
        v[2].rhw = 1.0f;
        v[1].rhw = 1.0f;
        v[0].rhw = 1.0f;
        pc_stencil_quad_vb->Unlock();
    }
}

/* Makes the volumes' vertex buffer and index buffer (4 vertices a quad, 0x1000 quads: the
 * indices of two triangles each), after releasing the old ones (name ours). */
extern "C" void PCStencilBuffersCreate(void) {
    u16 *indices;
    int base;
    int n;

    if (pc_stencil_vb != NULL) {
        pc_stencil_vb->Release();
        pc_stencil_vb = NULL;
    }
    if (pc_stencil_ib != NULL) {
        ((IDirect3DVertexBuffer9 *)pc_stencil_ib)->Release();
        pc_stencil_ib = NULL;
    }
    d3dRelease((IUnknown **)&pc_stencil_vb);
    d3dCreateVertexBuffer(0x40000, 0x208, 0, 0, (void **)&pc_stencil_vb);
    PCStencilQuadCreate();
    d3dCreateIndexBuffer(0xc000, 0, 0x65, 1, &pc_stencil_ib, NULL);
    if (((IDirect3DVertexBuffer9 *)pc_stencil_ib)->Lock(0, 0, (void **)&indices, 0) >= 0) {
        base = 0;
        for (n = 0x1000; n > 0; n--) {
            *indices++ = base;
            *indices++ = base + 1;
            *indices++ = base + 2;
            *indices++ = base;
            *indices++ = base + 2;
            *indices++ = base + 3;
            base += 4;
        }
        ((IDirect3DVertexBuffer9 *)pc_stencil_ib)->Unlock();
    }
}

/* A PC renderer init step: the screen quad and the volume buffers (name ours). */
extern "C" void NuRndrInitUnknown558e30(void) {
    PCStencilQuadCreate();
    PCStencilBuffersCreate();
}

/* The environment map's rotation about the vertical from the camera's heading: the matrix
 * (initialised with the y and z axes swapped), the transposed environment matrix, the last
 * heading, the turns counted so far (half a turn each time the heading wraps) and a flag
 * (bit 0: the last heading is valid); names ours. */
extern "C" {
    NUMTX nurndr_envrot = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};

    NUMTX nurndr_envrot_t;

    float nurndr_envrot_turns;

    float nurndr_envrot_last;

    unsigned int nurndr_envrot_flags;

    extern NUMTX nurndr_unk_36071e0;
}

/* PC end-of-scene pass NuMtlRender calls: updates the environment rotation. */
extern "C" void NuRndrUpdateEnvRotation(void) {
    NUMTX *vm;
    float angle;
    float last;
    float t;
    float s;
    float c;

    vm = NuCameraGetViewMtx();
    angle = atan2(vm->_02, vm->_22) * 0.5f;
    if (!(nurndr_envrot_flags & 1)) {
        nurndr_envrot_flags |= 1;
        last = angle;
    } else {
        last = nurndr_envrot_last;
    }
    if (last > 1.2566371f && angle < -1.2566371f) {
        nurndr_envrot_turns += 3.1415927f;
    }
    if (last < -1.2566371f && angle > 1.2566371f) {
        nurndr_envrot_turns -= 3.1415927f;
    }
    nurndr_envrot_last = angle;
    t = nurndr_envrot_turns + angle;
    s = sin(t);
    c = cos(t);
    nurndr_envrot._00 = c;
    nurndr_envrot._01 = -s;
    nurndr_envrot._20 = s;
    nurndr_envrot._21 = c;
    NuMtxTranspose(&nurndr_envrot_t, &nurndr_unk_36071e0);
}

/* Draws the collected quads, a chunk of up to 0x1000 at a time (uploading each into the
 * vertex buffer unless it was uploaded already). */
extern "C" void PCStencilDrawVolumes(void) {
    int quads;
    int chunk;
    int start;
    int multi;
    int size;
    int nverts;
    void *data;

    quads = pc_stencil_vertex_count / 4;
    multi = quads > 0x1000;
    start = 0;
    for (; quads > 0; quads -= chunk, start += chunk) {
        chunk = quads;
        if (chunk >= 0x1000) {
            chunk = 0x1000;
        }
        if (multi != 0 || pc_stencil_uploaded == 0) {
            nverts = chunk * 4;
            data = NULL;
            if (pc_stencil_vb != NULL && nverts != 0) {
                size = nverts * 16;
                d3dVBLock(0, size, &data, 0x2000, pc_stencil_vb);
                if (data != NULL) {
                    memcpy(data, (char *)pc_stencil_vertices + start * 64, size);
                    d3dVBUnlock(pc_stencil_vb);
                }
            }
            if (multi == 0) {
                pc_stencil_uploaded = 1;
            }
        }
        if (pc_stencil_vb != NULL && pc_stencil_ib != NULL) {
            d3dSetStreamSource(0, pc_stencil_vb, 0, 0x10);
            d3dSetIndices(pc_stencil_ib);
            d3dDrawIndexedPrimitive(4, 0, 0, chunk * 6, 0, chunk * 6 / 3);
        }
    }
}

/* Draws the screen quad with the stencil test, to darken the shadowed parts. */
extern "C" void PCStencilDrawQuad(void) {
    d3dSetVertexShader(NULL);
    d3dSetPixelShader(NULL);
    d3dSetRenderState(0x1b, 1);
    d3dSetRenderState(0xe, 0);
    d3dSetRenderState(0x89, 0);
    d3dSetRenderState(0x1d, 0);
    d3dSetTexture(0, NULL);
    d3dSetTextureStageState(0, 1, 2);
    d3dSetTextureStageState(0, 2, 0);
    d3dSetTextureStageState(0, 4, 2);
    d3dSetTextureStageState(0, 5, 0);
    d3dSetTextureStageState(1, 1, 1);
    d3dSetTextureStageState(1, 4, 1);
    d3dSetRenderState(0x38, pc_stencil_func);
    d3dSetRenderState(0x37, pc_stencil_pass);
    d3dSetRenderState(0x39, pc_stencil_ref);
    d3dSetRenderState(7, 0);
    d3dSetRenderState(0x16, 1);
    d3dSetRenderState(0xab, 1);
    d3dSetRenderState(0x13, 5);
    d3dSetRenderState(0x14, 6);
    PCSetVertexDeclaration(0x13);
    d3dSetStreamSource(0, pc_stencil_quad_vb, 0, 0x1c);
    d3dDrawPrimitive(6, 0, 2);
}

/* Draws the volumes into the stencil buffer in two passes: one counting up where a front
 * face is behind the scene's depth, one counting down for the back faces. */
extern "C" void PCStencilVolumePasses(void) {
    PCSetVertexDeclaration(0x15);
    d3dSetRenderState(0xe, 0);
    d3dSetRenderState(0x1b, 1);
    d3dSetRenderState(0x13, 1);
    d3dSetRenderState(0x14, 2);
    d3dSetRenderState(7, 1);
    d3dSetRenderState(0x36, 1);
    d3dSetRenderState(0x34, 1);
    d3dSetRenderState(0x38, 8);
    d3dSetRenderState(0x37, 4);
    d3dSetRenderState(0x39, 1);
    d3dSetRenderState(0x16, 3);
    pc_stencil_uploaded = 0;
    PCStencilDrawVolumes();
    d3dSetRenderState(0x16, 2);
    d3dSetRenderState(0x37, 5);
    PCStencilDrawVolumes();
}
