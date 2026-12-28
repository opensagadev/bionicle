// from matohero src/nu2api/gamelib/pc/nuwind.c
#include "nu2api/gamelib/nuwind.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuanim.h"
#include "nu2api/numath/nutrig.h"

/* The PC version of gamelib/ps2/nuwind.c. */

extern float nurndr_alpha;

/* The PS2 sizes a pool by this; the PC only stores it (PS2 name; static there). */
static int maxwindmats;

static int maxgroups;

NuWindGType *NuWindGroup;

NuWindGType *NuWindCurGrp;

int NuWindWave;

int NuWindDir2;

int NuWindDir;

/* Empty in the PC build. */
static void NuError(char *msg) {
}

/* Resets the sway counters and frees every group. */
void NuWindInit(void) {
    int lp;

    NuWindDir = 0;
    NuWindDir2 = 0;
    NuWindWave = 0;
    for (lp = 0; lp < maxgroups; lp++) {
        NuWindGroup[lp].allocated = 0;
    }
}

/* Returns the first free group, marked allocated, or NULL. */
NuWindGType *NuWindAllocateGrp(void) {
    int lp;

    for (lp = 0; lp < maxgroups; lp++) {
        if (NuWindGroup[lp].allocated == 0) {
            NuWindGroup[lp].allocated = 1;
            return &NuWindGroup[lp];
        }
    }
    return NULL;
}

/* Makes a group of count copies of the special's object at mtxin's matrices, swaying
 * by wind and bending over height, fading out from nearfade to farfade. Its bounds
 * come from the positions (heights over 2000000 are ignored for the top). */
NuWindGType *NuWindCreateMtx(NUHSPECIAL *special, NUMTX *mtxin, short count, float wind, float height, int collide, float nearfade,
                             float farfade) {
    NuWindGType *grp;
    NUMTX *mtx;
    int lp;
    float minx;
    float maxx;
    float miny;
    float maxy;
    float minz;
    float maxz;

    grp = NuWindAllocateGrp();
    mtx = mtxin;
    if (grp != NULL) {
        if (mtx != NULL) {
            grp->mtx = mtx;
            grp->ginstance = special->scene->gobjs[special->special->instance->objid];
            grp->objcount = count;
            grp->wind = wind;
            grp->height = height;
            grp->collide = collide;
            grp->fadefarrad2 = farfade * farfade;
            grp->fadedist = farfade - nearfade;
            grp->give = 0.2f;
            grp->movespeed = 0.025f;
            grp->movespeed2 = 0.025f * 0.025f;
            grp->fadenear = nearfade;
            grp->fadefar = farfade;
            minx = miny = minz = 10000000.0f;
            maxx = maxy = maxz = -10000000.0f;
            for (lp = 0; lp < count; lp++, mtx++) {
                if (mtx->_30 < minx) {
                    minx = mtx->_30;
                }
                if (mtx->_31 < miny) {
                    miny = mtx->_31;
                }
                if (mtx->_32 < minz) {
                    minz = mtx->_32;
                }
                if (mtx->_30 > maxx) {
                    maxx = mtx->_30;
                }
                if (mtx->_31 > maxy && mtx->_31 < 2000000.0f) {
                    maxy = mtx->_31;
                }
                if (mtx->_32 > maxz) {
                    maxz = mtx->_32;
                }
            }
            grp->center.x = (maxx + minx) * 0.5f;
            grp->center.y = (maxy + miny) * 0.5f;
            grp->center.z = (maxz + minz) * 0.5f;
            grp->radius = ((maxx - minx) * 0.5f) * ((maxx - minx) * 0.5f) + ((maxy - miny) * 0.5f) * ((maxy - miny) * 0.5f) +
                          ((maxz - minz) * 0.5f) * ((maxz - minz) * 0.5f) + 1.5f;
            grp->fadefarrad2 = grp->radius + farfade * farfade;
            grp->radiusroot = NuFsqrt(grp->radius);
            return grp;
        }
        grp->allocated = 0;
    }
    return NULL;
}

/* Sways each group in range from the wind (two slowly turning directions read from the
 * sine table) and a per-object wave, through its matrix's _10/_12 lean. A colliding
 * group with one of the 8 players near it instead bends each object away from its
 * nearest player and back. The lean also shortens _11 and sets _23 for NuWindDraw.
 * Nothing moves while paused (PC only). */
void NuWindUpdateArray(NUVEC **pos) {
    int lp;
    int i;
    int j;
    int plrinrange[8];
    int anyplrinrange;
    int closest;
    float d;
    float t10;
    float t12;
    float tx;
    float nx;
    float nz;
    float tz;
    NUMTX *mtx;
    NUMTX *mtxs;
    NUVEC WindVec;
    NuWindGType *grp;
    float closestdist2;
    float dist2;
    float f;

    if (!(NuIsPaused())) {
        grp = NuWindGroup;
        NuWindWave += 0x1f5;
        NuWindDir += 0x85;
        NuWindDir2 += 0x179;
        t12 = (NU_SIN_LUT(NuWindDir) * 8192.0f) + 16384.0f;
        WindVec.x = NU_SIN_LUT((int)t12) * 0.75f + NU_COS_LUT(NuWindDir2) * 0.15f;
        WindVec.z = NU_SIN_LUT((int)(NU_SIN_LUT(NuWindDir) * 8192.0f)) * 0.75f - NU_SIN_LUT(NuWindDir2) * 0.15f;
        anyplrinrange = 0;
        for (lp = 0; lp < maxgroups; lp++, grp++) {
            if (grp->allocated) {
                float cdz = grp->center.z - global_camera.mtx._32;
                float cdy;
                float cdx;
                cdy = grp->center.y - global_camera.mtx._31;
                cdx = grp->center.x - global_camera.mtx._30;
                if (cdx * cdx + cdy * cdy + cdz * cdz < grp->fadefarrad2) {
                    grp->inrange = 1;
                    if (grp->onscreen && grp->wind > 0.0f) {
                        mtxs = grp->mtx;
                        if (grp->collide) {
                            for (j = 0; j < 8; j++) {
                                if (pos[j] != NULL && (grp->center.x - pos[j]->x) * (grp->center.x - pos[j]->x) +
                                                              (grp->center.y - pos[j]->y) * (grp->center.y - pos[j]->y) +
                                                              (grp->center.z - pos[j]->z) * (grp->center.z - pos[j]->z) <
                                                          grp->radius) {
                                    plrinrange[j] = 1;
                                    anyplrinrange = 1;
                                } else {
                                    plrinrange[j] = 0;
                                }
                            }
                        }
                        if (grp->collide && anyplrinrange) {
                            for (i = 0; i < grp->objcount; i++) {
                                mtx = &mtxs[i];
                                closestdist2 = 1000000.0f;
                                closest = -1;
                                for (j = 0; j < 8; j++) {
                                    if (pos[j] != NULL) {
                                        dist2 = (mtx->_30 - pos[j]->x) * (mtx->_30 - pos[j]->x) +
                                                (mtx->_32 - pos[j]->z) * (mtx->_32 - pos[j]->z);
                                        if (dist2 < closestdist2) {
                                            closest = j;
                                            closestdist2 = dist2;
                                        }
                                    }
                                }
                                if (closest == -1) {
                                    break;
                                }
                                if (pos[closest]->y - mtx->_31 > grp->height * mtx->_33 / grp->wind) {
                                    f = 0.0f;
                                    d = mtx->_33 * 0.2f / grp->wind;
                                } else {
                                    f = 0.45f;
                                    if (pos[closest]->y - mtx->_31 < 0.0f) {
                                        d = mtx->_33 * 0.2f / grp->wind;
                                    } else {
                                        d = ((pos[closest]->y - mtx->_31) * 0.5f + 0.2f) * mtx->_33 / grp->wind;
                                    }
                                }
                                mtx->_10 *= mtx->_23;
                                mtx->_12 *= mtx->_23;
                                tx = mtx->_10 * d + mtx->_30 - pos[closest]->x;
                                tz = d * mtx->_12 + mtx->_32 - pos[closest]->z;
                                closestdist2 = tx * tx + tz * tz;
                                if (f * f <= closestdist2) {
                                    t10 = (mtx->_32 + mtx->_30) * 8192.0f + NuWindWave;
                                    tx = (((NU_SIN_LUT((int)t10) * 0.5f + 1.0f) * WindVec.x) * mtx->_33 - mtx->_10) * 0.2f;
                                    t12 = t10 + 16384.0f;
                                    tz = (((NU_SIN_LUT((int)t12) * 0.5f + 1.0f) * WindVec.z) * mtx->_33 - mtx->_12) * 0.2f;
                                    closestdist2 = tx * tx + tz * tz;
                                    if (closestdist2 > 0.000144f) {
                                        closestdist2 = 0.012f / NuFsqrt(closestdist2);
                                        tx *= closestdist2;
                                        tz *= closestdist2;
                                    }
                                    mtx->_10 += tx;
                                    mtx->_12 += tz;
                                } else {
                                    if (closestdist2 == 0.0f) {
                                        tx = f;
                                        tz = 0.0f;
                                    } else {
                                        closestdist2 = f / NuFsqrt(closestdist2);
                                        tx *= closestdist2;
                                        tz *= closestdist2;
                                    }
                                    tx = 0.3f * (pos[closest]->x + tx - mtx->_30) / d;
                                    tz = 0.3f * (pos[closest]->z + tz - mtx->_32) / d;
                                    closestdist2 = tx * tx + tz * tz;
                                    if (closestdist2 > 0.25f) {
                                        closestdist2 = 0.5f / NuFsqrt(closestdist2);
                                        tx *= closestdist2;
                                        tz *= closestdist2;
                                    }
                                    tx = (tx - mtx->_10) * grp->give;
                                    tz = (tz - mtx->_12) * grp->give;
                                    closestdist2 = tx * tx + tz * tz;
                                    if (closestdist2 > grp->movespeed2) {
                                        closestdist2 = grp->movespeed / NuFsqrt(closestdist2);
                                        tx *= closestdist2;
                                        tz *= closestdist2;
                                    }
                                    mtx->_10 += tx;
                                    mtx->_12 += tz;
                                    t10 = (mtx->_32 + mtx->_30) * 8192.0f + NuWindWave;
                                    t12 = t10 + 16384.0f;
                                    nz = (NU_SIN_LUT((int)t12) * 0.5f + 1.0f) * WindVec.z * mtx->_33;
                                    nx = (NU_SIN_LUT((int)t10) * 0.5f + 1.0f) * mtx->_33 * WindVec.x;
                                    mtx->_10 += (nx - mtx->_10) * 0.05f;
                                    mtx->_12 += (nz - mtx->_12) * 0.05f;
                                }
                                d = 1.0f - NuFsqrt(mtx->_10 * mtx->_10 + mtx->_12 * mtx->_12) * 0.35f;
                                if (d < 0.05f) {
                                    d = 0.05f;
                                }
                                mtx->_10 *= d;
                                mtx->_12 *= d;
                                mtx->_23 = 1.0f / d;
                                if (d < 0.19f) {
                                    d = 0.19f;
                                }
                                mtx->_11 = (mtx->_33 / grp->wind) * d;
                            }
                        } else {
                            for (i = 0; i < grp->objcount; i++) {
                                mtx = &mtxs[i];
                                t10 = (mtx->_32 + mtx->_30) * 8192.0f + NuWindWave;
                                t12 = t10 + 16384.0f;
                                nz = (NU_SIN_LUT((int)t12) * 0.5f + 1.0f) * mtx->_33 * WindVec.z;
                                nx = (NU_SIN_LUT((int)t10) * 0.5f + 1.0f) * mtx->_33 * WindVec.x;
                                mtx->_10 += (nx - mtx->_10) * 0.2f;
                                mtx->_12 += (nz - mtx->_12) * 0.2f;
                                d = 1.0f - NuFsqrt(mtx->_10 * mtx->_10 + mtx->_12 * mtx->_12) * 0.35f;
                                if (d < 0.05f) {
                                    d = 0.05f;
                                }
                                mtx->_10 *= d;
                                mtx->_12 *= d;
                                mtx->_23 = 1.0f / d;
                                if (d < 0.19f) {
                                    d = 0.19f;
                                }
                                mtx->_11 = mtx->_33 / grp->wind * d;
                            }
                        }
                    }
                } else {
                    grp->inrange = 0;
                }
            }
        }
    }
}

/* NuWindUpdateArray with one position. */
void NuWindUpdate(NUVEC *pos) {
    NUVEC *tpos[8];
    int i;

    for (i = 1; i < 8; i++) {
        tpos[i] = NULL;
    }
    tpos[0] = pos;
    NuWindUpdateArray(tpos);
}

/* Burst callback: full alpha up close (_23 is 0), else fading with the distance past
 * fadenear. */
void NuWindCallBack(RNDRSTREAM *rs, NUMTX *mtx, int outcode) {
    float result;

    if (mtx->_23 == 0.0f) {
        nurndr_alpha = 1.0f;
        return;
    }
    result = NuFsqrt((mtx->_30 - global_camera.mtx._30) * (mtx->_30 - global_camera.mtx._30) +
                     (mtx->_31 - global_camera.mtx._31) * (mtx->_31 - global_camera.mtx._31) +
                     (mtx->_32 - global_camera.mtx._32) * (mtx->_32 - global_camera.mtx._32));
    nurndr_alpha = (NuWindCurGrp->fadefar - result) / NuWindCurGrp->fadedist;
}

/* Draws each group in range as one burst. While an object is drawn its _33 is 1 and
 * its _23 flags fading (see NuWindCallBack); both are put back afterwards. */
void NuWindDraw(void) {
    int lp;
    int i;
    float t2;
    float t3;
    NUMTX *mtx;
    NuWindGType *grp;
    float d2;
    float n2;
    float f2;
    float oldalpha;

    oldalpha = nurndr_alpha;
    nurndr_alpha = 1.0f;
    grp = NuWindGroup;
    for (lp = 0; lp < maxgroups; lp++, grp++) {
        if (grp->allocated && grp->inrange) {
            NuWindCurGrp = grp;
            n2 = grp->fadenear * grp->fadenear;
            mtx = grp->mtx;
            grp->onscreen = 0;
            f2 = grp->fadefar * grp->fadefar;
            if (NuRndrBurstObjBegin(grp->ginstance, NuWindCallBack)) {
                for (i = 0; i < grp->objcount; i++, mtx++) {
                    t3 = mtx->_23;
                    t2 = mtx->_33;
                    mtx->_33 = 1.0f;
                    d2 = (mtx->_30 - global_camera.mtx._30) * (mtx->_30 - global_camera.mtx._30) +
                         (mtx->_31 - global_camera.mtx._31) * (mtx->_31 - global_camera.mtx._31) +
                         (mtx->_32 - global_camera.mtx._32) * (mtx->_32 - global_camera.mtx._32);
                    if (d2 < f2) {
                        if (d2 < n2) {
                            mtx->_23 = 0.0f;
                        } else {
                            mtx->_23 = 1e-11f;
                        }
                        if (NuRndrBurstObjAdd(mtx)) {
                            grp->onscreen = 1;
                        }
                    }
                    mtx->_23 = t3;
                    mtx->_33 = t2;
                }
                NuRndrBurstObjEnd();
            }
        }
    }
    nurndr_alpha = oldalpha;
}

/* Takes the group table from buffer. */
void NuWindSetup(VARIPTR *buffer, VARIPTR buffer_end, int mats, int groups) {
    maxwindmats = mats;
    maxgroups = groups;
    buffer->intaddr = (buffer->intaddr + 15) & ~15;
    NuWindGroup = buffer->voidptr;
    buffer->intaddr += groups * sizeof(NuWindGType);
    if (buffer->intaddr > buffer_end.intaddr) {
        NuError("NuWindSetup - Buffer is too small by %d bytes");
    }
}
