// from matohero src/gameapi/charsys/charvfx.cpp
#include <string.h>
#include "gameapi/charsys/charvfx.h"

extern "C" {
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/nucore/nufpar.h"
#include "nu2api/nucore/nustring.h"
#include "gameapi/vfx/vfx_sys.h"
}

/* The id charvfxInit was given for this module (what char_modules[] is indexed by). */
static int charvfx_id;

void charvfxInit(int id, VARIPTR *ptr, VARIPTR end);
void charvfxProcess(CHARINST *i, void *data);

/* How many tracking effects a character can have (the module's parameter). */
int numTrackingVFX = 8;

/* The module: each character holds numTrackingVFX CHARVFXHNDLs (0x48 bytes each); no create or
 * destroy on the PC (the PS2 had both). */
CHARMODULE CharModuleVfx = {"vfx", 8 * sizeof(CHARVFXHNDL), 15, charvfxInit, NULL, NULL, charvfxProcess, NULL};

/* Once a frame: a tracking effect no point of interest kept wanted this frame is released. */
void charvfxProcess(CHARINST *i, void *data) {
    CHARVFXHNDL *h;
    int n;

    h = (CHARVFXHNDL *)data;
    for (n = 0; n < numTrackingVFX; n++, h++) {
        if (h->active) {
            h->active = 0;
        } else {
            if (h->key >= 0) {
                VFX_Release(h->key);
                h->key = -1;
            }
            h->used = 0;
        }
    }
}

/* Starts a tracking effect at a point of interest, or marks the one already running for the
 * same effect and point as still wanted; its matrix follows the point. */
void charvfxAddTrackingEffect(CHARVFXHNDL *hndls, int vfx_id, int poi_id, NUMTX *mtx, int once) {
    int i;
    CHARVFXHNDL *h;

    i = 0;
    if (0 < numTrackingVFX) {
        do {
            if (hndls[i].vfx_id == vfx_id && hndls[i].poi_id == poi_id) {
                h = &hndls[i];
                h->active = 1;
                if (i < numTrackingVFX) {
                    goto found;
                }
                break;
            }
            i++;
        } while (i < numTrackingVFX);
    }
    i = 0;
    if (0 < numTrackingVFX) {
        do {
            if (!hndls[i].used) {
                goto assign;
            }
            i++;
        } while (i < numTrackingVFX);
        return;
    assign:
        h = &hndls[i];
        h->poi_id = poi_id;
        h->key = -1;
        h->vfx_id = vfx_id;
        h->once = once;
        h->used = 1;
        h->active = 1;
        if (i < numTrackingVFX) {
        found:
            if (h->once) {
                if (h->key == -1) {
                    VFX_Trigger(h->vfx_id, mtx);
                }
            } else if (h->key == -1) {
                h->key = VFX_Trigger(h->vfx_id, mtx);
            }
            if (h->key >= 0) {
                VFX_UpdateMtx(h->key, mtx);
            }
        }
    }
}

void charvfxPoiCB(CHARINST *i, NUMTX *lmtx, void *Data, struct charanimpoiinfo_s *poi) {
    CHARVFXPOI *vp;
    __declspec(align(16)) NUMTX mtx;

    vp = (CHARVFXPOI *)poi->data;
    if (vp->id >= 0) {
        NuMtxMul(&mtx, lmtx, &i->mtx);
        if (vp->attached) {
            charvfxAddTrackingEffect((CHARVFXHNDL *)((char *)i + char_modules[charvfx_id].offset + sizeof(CHARINST)), vp->id, poi->id, &mtx,
                                     vp->once);
        } else {
            VFX_Trigger(vp->id, &mtx);
        }
    }
}

/* Reads a VFX point of interest's data: the effect's name, and the words ATTACHED (it follows
 * the point) and ONCE. */
void xcharvfxPoiCB(NUFPAR *fp, struct charanimpoiinfo_s *poi) {
    CHARVFXPOI *vp;

    vp = (CHARVFXPOI *)charbaseAlloc(sizeof(CHARVFXPOI), 4);
    poi->data = vp;
    NuFParGetWord(fp);
    while (fp->wbuff[0] != 0 && fp->wbuff[0] != ';') {
        if (NuStrICmp(fp->wbuff, "ATTACHED") == 0) {
            vp->attached = 1;
        } else if (NuStrICmp(fp->wbuff, "ONCE") == 0) {
            vp->once = 1;
        } else {
            vp->name = charbaseStringAlloc(fp->wbuff);
        }
        NuFParGetWord(fp);
    }
}

void charvfxFixup(void) {
    CHARDEF *cd;
    __declspec(align(8)) int it[2];
    CHARVFXPOI *vp;

    for (cd = charbaseGetCharDef(0); cd; cd = charbaseGetCharDef(cd)) {
        memset(it, 0, sizeof(it));
        while (charbaseIteratePOIData(cd, (charpoifn *)charvfxPoiCB, (CHARITERATOR *)it, (void **)&vp)) {
            vp->id = VFX_GetByName(vp->name);
        }
    }
}

/* The module's initialiser: keeps its id and registers the "VFX" point of interest data. */
void charvfxInit(int id, VARIPTR *ptr, VARIPTR end) {
    charvfx_id = id;
    charbaseAddPOIDataHandler("VFX", xcharvfxPoiCB, charvfxPoiCB);
}

/* Sets how many tracking effects each character holds (PS2: charvfxParams). */
void CharModuleVfxSetMax(int n) {
    numTrackingVFX = n;
    CharModuleVfx.datasize = n * 0x48;
}
