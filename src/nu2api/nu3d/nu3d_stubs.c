// from matohero src/nu2api/nu3d/nu3d_stubs.c
#include "nu2api/nu3d/nuanimbuffer.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nuhgobj.h"
#include "nu2api/nu3d/nudlist.h"
#include "nu2api/nu3d/nulight.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nu3d/nuportal.h"
#include "nu2api/nu3d/nuqfnt.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nutex.h"
#include "nu2api/nu3d/nuvport.h"

NUDYNAMICLIGHT *NuRndr_shadowLight;

int nurndr_force_lod;

NUMTL *nurndr_forced_mtl;

NUMTL **nurndr_forced_mtl_table;

int nurndr_nforced_mtls;

int nurndr_pixel_width;

int nurndr_pixel_height;

/* nurndr state the scene renderer uses (names ours): flags (bit 0: skip scene
 * instances), the instance count and a counter it resets. */
unsigned char nurndr_unknown_3513d58;

int nurndr_unknown_3513d5c;

int nurndr_unknown_3513d60;

int PS2_VCNTR_X = 320;

int PS2_VCNTR_Y = 240;

int PS2_VREZ_W = 640;

int PS2_VREZ_H = 224;

int PS2_SREZ_W = 4096;

int PS2_SREZ_H = 4096;
int DAT_00616be8[10] = {255, 255, 1024, 1039, 1536, 1664, 1664, 1792, 1920, 2048};

/* A render item's distance for the render lists: always 0.0f, from a constant (name
 * ours). */
float NuRndrItemDistance(NURNDRITEM *item) {
    return 0.0f;
}
