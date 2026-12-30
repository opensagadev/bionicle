// from matohero src/nu2api/nu3d/nurndr_gen.c
#include "nu2api/nu3d/nurndr.h"

#include "nu2api/nucore/folded.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/gamelib/debris.h"
#include "nu2api/nu3d/nucamera.h"

/* Generic renderer helpers (PS2: nu3d/nurndr_gen.c): the post-effect parameters, the
 * render-pass flags and the wind shear of specials so far; in PC order. The PC has no
 * reflection pass setters (nothing writes global_GobjIsReflectedGeometry). */

int NuRndr_ShadowScene;

int global_GobjIsReflectedGeometry;

int global_GobjIsShadowReceive;

NUCAMERAMOTIONBLURPARAMETERS NuRndr_cameraMotionBlur;

NUDOFPARAMETERS NuRndr_depthOfField;

float global_windscale = 1.0f;

float global_windspeed = 1.0f;

unsigned int global_frame_count;

/* A box the particles repeat in: its corner and its size. */
NUVEC debris_box_origin;

NUVEC debris_box_size;

/* Set once the box has its own view of the camera: until then NuPartSetRepeatBox takes the
 * camera's matrix (name ours). */
int debris_box_fixed;

/* The reciprocal of the box's size. */
NUVEC debris_box_invsize;

/* The camera's matrix as the box was last set up with it. */
NUMTX debris_cam_mtx;

/* The corners of the volume in front of the camera that the box has to cover (a small
 * rectangle near it, a larger one far off). */
NUVEC debris_view_corners[8] = {
    {-0.2f, -0.2f, -0.05f}, {0.2f, -0.2f, -0.05f}, {-0.2f, 0.2f, -0.05f}, {0.2f, 0.2f, -0.05f},
    {-0.5f, -0.5f, 0.8f},   {0.5f, -0.5f, 0.8f},   {-0.5f, 0.5f, 0.8f},   {0.5f, 0.5f, 0.8f},
};
static int hgobj_enabled = 1;

/* Sets the box particles repeat within, the size given: the box is placed so it covers the
 * volume in front of the camera. */
void NuPartSetRepeatBox(NUVEC *box) {
    NUVEC size;
    NUVEC min;
    NUVEC max;
    NUVEC origin;
    NUVEC pts[8];
    int i;

    if (debris_box_fixed == 0) {
        debris_cam_mtx = global_camera.mtx;
    }
    size = *box;
    min.x = debris_cam_mtx._00 * debris_view_corners[0].x * size.x + debris_cam_mtx._10 * debris_view_corners[0].y * size.y +
            debris_cam_mtx._20 * debris_view_corners[0].z * size.z + debris_cam_mtx._30;
    max.x = min.x;
    min.y = debris_cam_mtx._01 * debris_view_corners[0].x * size.x + debris_cam_mtx._11 * debris_view_corners[0].y * size.y +
            debris_cam_mtx._21 * debris_view_corners[0].z * size.z + debris_cam_mtx._31;
    max.y = min.y;
    min.z = debris_cam_mtx._02 * debris_view_corners[0].x * size.x + debris_cam_mtx._12 * debris_view_corners[0].y * size.y +
            debris_cam_mtx._22 * debris_view_corners[0].z * size.z + debris_cam_mtx._32;
    max.z = min.z;
    for (i = 1; i < 8; i++) {
        pts[i].x = debris_cam_mtx._00 * debris_view_corners[i].x * size.x + debris_cam_mtx._10 * debris_view_corners[i].y * size.y +
                   debris_cam_mtx._20 * debris_view_corners[i].z * size.z + debris_cam_mtx._30;
        pts[i].y = debris_cam_mtx._01 * debris_view_corners[i].x * size.x + debris_cam_mtx._11 * debris_view_corners[i].y * size.y +
                   debris_cam_mtx._21 * debris_view_corners[i].z * size.z + debris_cam_mtx._31;
        pts[i].z = debris_cam_mtx._02 * debris_view_corners[i].x * size.x + debris_cam_mtx._12 * debris_view_corners[i].y * size.y +
                   debris_cam_mtx._22 * debris_view_corners[i].z * size.z + debris_cam_mtx._32;
        if (pts[i].x < min.x) {
            min.x = pts[i].x;
        }
        if (pts[i].y < min.y) {
            min.y = pts[i].y;
        }
        if (pts[i].z < min.z) {
            min.z = pts[i].z;
        }
        if (pts[i].x > max.x) {
            max.x = pts[i].x;
        }
        if (pts[i].y > max.y) {
            max.y = pts[i].y;
        }
        if (pts[i].z > max.z) {
            max.z = pts[i].z;
        }
    }
    origin.x = (max.x + min.x) * 0.5f - size.x * 0.5f;
    origin.y = (max.y + min.y) * 0.5f - size.y * 0.5f;
    origin.z = (max.z + min.z) * 0.5f - size.z * 0.5f;
    debris_box_origin = origin;
    debris_box_size = size;
    debris_box_invsize.x = 1.0f / debris_box_size.x;
    debris_box_invsize.y = 1.0f / debris_box_size.y;
    debris_box_invsize.z = 1.0f / debris_box_size.z;
}

/* Sine and cosine of an angle in radians through NuTrigTable (65536 units a turn). */
#define WIND_SIN(x) NuTrigTable[((int)((x) * 10430.378f) >> 1) & 0x7fff]
#define WIND_COS(x) NuTrigTable[((0x4000 - (int)((x) * -10430.378f)) >> 1) & 0x7fff]

/* A debug sphere: rings at eight latitudes, drawn with NuRndrLine3dDbg, which is empty on
 * PC, so it draws nothing there. */
void NuRndrSphere(NUVEC *pos, float radius, unsigned int col, float yscale) {
    int lp;
    int lp2;
    int step = 0x800;
    float tr;
    float tr2;
    float ty;
    float ty2;

    for (lp = 0; lp < 8; lp++) {
        if (lp < 4) {
            tr = radius * NU_SIN_LUT(lp * 0x1000);
        } else {
            tr = radius * NU_SIN_LUT((8 - lp) * 0x1000);
        }
        if (lp < 3) {
            ty = radius * NU_SIN_LUT((lp + 1) * 0x1000);
        } else {
            ty = radius * NU_SIN_LUT((7 - lp) * 0x1000);
        }
        tr2 = NuFsqrt(radius * radius - tr * tr) * yscale;
        ty2 = NuFsqrt(radius * radius - ty * ty) * yscale;
        if (lp > 4) {
            tr2 = -tr2;
        }
        if (lp > 3) {
            ty2 = -ty2;
        }
        tr2 += pos->y;
        ty2 += pos->y;
        for (lp2 = 0; lp2 < 0x10000; lp2 += step) {
            NuRndrLine3dDbg(tr * NU_COS_LUT(lp2) + pos->x, tr2, tr * NU_SIN_LUT(lp2) + pos->z, ty * NU_COS_LUT(lp2) + pos->x, ty2,
                            ty * NU_SIN_LUT(lp2) + pos->z, col);
            NuRndrLine3dDbg(tr * NU_COS_LUT(lp2) + pos->x, tr2, tr * NU_SIN_LUT(lp2) + pos->z, tr * NU_COS_LUT(lp2 + step) + pos->x, tr2,
                            tr * NU_SIN_LUT(lp2 + step) + pos->z, col);
        }
    }
}

/* NuRndrSphere with step angle units between ring points. */
void NuRndrSphereEx(NUVEC *pos, float radius, unsigned int col, float yscale, int step) {
    int lp;
    int lp2;
    float tr;
    float tr2;
    float ty;
    float ty2;

    for (lp = 0; lp < 8; lp++) {
        if (lp < 4) {
            tr = radius * NU_SIN_LUT(lp * 0x1000);
        } else {
            tr = radius * NU_SIN_LUT((8 - lp) * 0x1000);
        }
        if (lp < 3) {
            ty = radius * NU_SIN_LUT((lp + 1) * 0x1000);
        } else {
            ty = radius * NU_SIN_LUT((7 - lp) * 0x1000);
        }
        tr2 = NuFsqrt(radius * radius - tr * tr) * yscale;
        ty2 = NuFsqrt(radius * radius - ty * ty) * yscale;
        if (lp > 4) {
            tr2 = -tr2;
        }
        if (lp > 3) {
            ty2 = -ty2;
        }
        tr2 += pos->y;
        ty2 += pos->y;
        for (lp2 = 0; lp2 < 0x10000; lp2 += step) {
            NuRndrLine3dDbg(tr * NU_COS_LUT(lp2) + pos->x, tr2, tr * NU_SIN_LUT(lp2) + pos->z, ty * NU_COS_LUT(lp2) + pos->x, ty2,
                            ty * NU_SIN_LUT(lp2) + pos->z, col);
            NuRndrLine3dDbg(tr * NU_COS_LUT(lp2) + pos->x, tr2, tr * NU_SIN_LUT(lp2) + pos->z, tr * NU_COS_LUT(lp2 + step) + pos->x, tr2,
                            tr * NU_SIN_LUT(lp2 + step) + pos->z, col);
        }
    }
}

int NuRndIsReflectionGobj(void) {
    return global_GobjIsReflectedGeometry;
}

void NuRndrStartShadowReceiveRender(void) {
    global_GobjIsShadowReceive = 1;
}

void NuRndrEndShadowReceiveRender(void) {
    global_GobjIsShadowReceive = 0;
}

void NuDepthOfFieldEffect(float aperture, float focalLength, float planeInFocus) {
    NuRndr_depthOfField.hasDepthOfField = 1;
    NuRndr_depthOfField.aperture = aperture;
    NuRndr_depthOfField.focalLength = focalLength;
    NuRndr_depthOfField.focalPlane = planeInFocus;
}

void NuCameraMotionBlurEffect(NUMTX *viewProj, NUMTX *preViewProj, float timeElapsed, float shutterSpeed, float threshold) {
    NuRndr_cameraMotionBlur.applyMotion = 1;
    NuRndr_cameraMotionBlur.viewProj = *viewProj;
    NuRndr_cameraMotionBlur.preViewProj = *preViewProj;
    NuRndr_cameraMotionBlur.timeElapsed = timeElapsed;
    NuRndr_cameraMotionBlur.shutterSpeed = shutterSpeed;
    NuRndr_cameraMotionBlur.threshold = threshold;
}

void NuDynamicLightingRenderShadows(void) {
    NuRndr_ShadowScene = 1;
}

/* The wind's sideways push on an object: a sum of three waves per axis over the frame
 * count, phase-shifted by a random offset seeded with the object's wind speed. */
static void WindDirection(float *sx, float *sz, int wind_scale, int wind_speed) {
    unsigned int frame;
    float theta;
    float t1;
    float t2;
    float s1;
    float s2;
    float windscale;
    float windspeed;
    float offset;
    unsigned int seed;

    windscale = wind_scale * global_windscale * (1.0f / 65535.0f);
    windspeed = wind_speed * global_windspeed * (1.0f / 65535.0f);
    seed = wind_speed;
    offset = NuRandFloatSeeded(&seed) * 6.284f;
    frame = global_frame_count;
    theta = frame * windspeed + offset;
    t1 = WIND_COS(2.3f * theta) * 0.5f;
    t2 = WIND_COS(4.4f * theta) * 0.25f;
    s1 = WIND_SIN(theta * 2.1f) * 0.5f;
    s2 = WIND_SIN(4.2f * theta) * 0.25f;
    *sx = (WIND_SIN(theta) + s1 + s2) * windscale;
    *sz = (WIND_COS(theta * 1.1f) + t1 + t2) * windscale;
}

/* A special's draw matrix bent by the wind: its y axis leans along the x and z axes. */
void WindShear(NUMTX *windmtx, NUMTX *instmtx, int wind_scale, int wind_speed) {
    float sx;
    float sz;

    WindDirection(&sx, &sz, wind_scale, wind_speed);
    *windmtx = *instmtx;
    windmtx->_10 = instmtx->_10 + sx * instmtx->_00 + sz * instmtx->_20;
    windmtx->_11 = instmtx->_11 + sx * instmtx->_01 + sz * instmtx->_21;
    windmtx->_12 = instmtx->_12 + sx * instmtx->_02 + sz * instmtx->_22;
    windmtx->_13 = instmtx->_13 + sx * instmtx->_03 + sz * instmtx->_23;
}
