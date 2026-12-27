// from matohero src/gameapi/charsys/cstbr.c
#include "gameapi/charsys/cstbr.h"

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
