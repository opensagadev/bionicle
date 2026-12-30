// from matohero src/gameapi/charsys/cstbr.c
#include "gameapi/charsys/cstbr.h"

float tbr_minz = 8.5f;
int tbr_filter = 1;
float tbr_zdist[3] = {8.0f, 16.0f, 32.0f};
float tbr_drawscale = 0.057f;
float fovscale = 1.0f;
int tex_w = 256;
int tex_h = 512;
int tex_type = 14;
float pxp[4] = {-1.0f, 1.0f, -1.0f, 1.0f};
float pyp[4] = {2.0f, 2.0f, -2.0f, -2.0f};
float pxl[4] = {-2.0f, -2.0f, 2.0f, 2.0f};
float pyl[4] = {-1.0f, 1.0f, -1.0f, 1.0f};
NUMTX tbr_cmtx = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
int tbrd_top = 8;
int tbrd_left = 16;

TBROBJ *cstbr_objs;

/* Gives a character's slot back (index 0 means none; slots are numbered from 1). */
void tbrRelease(int idx) {
    TBROBJ *obj;

    if (idx != 0) {
        obj = &cstbr_objs[idx - 1];
        obj->used = 0;
        obj->owner = 0;
        if (obj->dma != 0) {
            obj->dma->owner = 0;
            obj->dma->newowner = 0;
        }
    }
}
