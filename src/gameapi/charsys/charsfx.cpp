// from matohero src/gameapi/charsys/charsfx.cpp
#include <string.h>
#include "gameapi/charsys/charsfx.h"
#include "gameapi/edtools/edui.h"

extern "C" {
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/nucore/nufpar.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nuvu0.h"
#include "gameapi/gamelib/audio.h"
}

/* The id charsfxInit was given for this module. */
static int charsfx_id;

/* The console the sounds are for (set by the game; unused on the PC). */
static int charsfx_console_id;

void charsfxInit(int id, VARIPTR *ptr, VARIPTR end);
void charsfxProcess(CHARINST *i, void *data);

/* How many looping sounds a character can have (the module's parameter). */
int numLoopingSFX = 1;

/* The module: each character holds numLoopingSFX CHARSFXHNDLs. */
CHARMODULE CharModuleC = {"sfx", 1 * sizeof(CHARSFXHNDL), 15, charsfxInit, NULL, NULL, charsfxProcess, NULL};
static EDUIATTR DAT_00608f00 = {{0x80000000, 0x80ff0000}, {0x80808080, 0x80404040}};

/* Once a frame: a looping sound no point of interest kept wanted this frame frees its slot. */
void charsfxProcess(CHARINST *i, void *data) {
    CHARSFXHNDL *h;
    int n;

    h = (CHARSFXHNDL *)data;
    for (n = 0; n < numLoopingSFX; n++, h++) {
        if (h->active) {
            h->active = 0;
        } else {
            h->used = 0;
        }
    }
}

/* Starts a looping sound at a point of interest, or marks the one already playing for the same
 * sound and point as still wanted; it plays at the position. */
void charsfxAdd(CHARSFXHNDL *hndls, int sfx_id, int poi_id, NUVEC *pos) {
    int i;
    CHARSFXHNDL *h;

    i = 0;
    if (0 < numLoopingSFX) {
        do {
            if (hndls[i].sfx_id == sfx_id && hndls[i].poi_id == poi_id) {
                hndls[i].pos = *pos;
                hndls[i].active = 1;
                h = &hndls[i];
                if (i < numLoopingSFX) {
                    goto found;
                }
                break;
            }
            i++;
        } while (i < numLoopingSFX);
    }
    i = 0;
    if (0 < numLoopingSFX) {
        do {
            if (!hndls[i].used) {
                goto assign;
            }
            i++;
        } while (i < numLoopingSFX);
        return;
    assign:
        h = &hndls[i];
        h->pos = *pos;
        h->sfx_id = sfx_id;
        h->poi_id = poi_id;
        h->used = 1;
        h->active = 1;
        if (i < numLoopingSFX) {
        found:
            PlaySfxById(h->sfx_id, &h->pos);
        }
    }
}

void charsfxPoiCB(CHARINST *i, NUMTX *lmtx, void *Data, struct charanimpoiinfo_s *poi) {
    CHARSFXPOI *sp;
    NUVEC pos;

    sp = (CHARSFXPOI *)poi->data;
    if (sp->id >= 0) {
        NuVecMtxTransform(&pos, (NUVEC *)&lmtx->_30, &i->mtx);
        if (IsSfxLooping(sp->id)) {
            charsfxAdd((CHARSFXHNDL *)((char *)i + char_modules[charsfx_id].offset + sizeof(CHARINST)), sp->id, poi->id, &pos);
        } else {
            PlaySfxById(sp->id, &pos);
        }
    }
}

/* Reads an SFX point of interest's data: the sound's name, looked up at once. */
void xcharsfxPoiCB(NUFPAR *fp, struct charanimpoiinfo_s *poi) {
    CHARSFXPOI *sp;

    sp = (CHARSFXPOI *)charbaseAlloc(sizeof(CHARSFXPOI), 4);
    poi->data = sp;
    NuFParGetWord(fp);
    sp->name = charbaseStringAlloc(fp->wbuff);
    sp->id = GetSfxId(sp->name);
}

void charsfxFixup(void) {
    CHARDEF *cd;
    __declspec(align(8)) int it[2];
    CHARSFXPOI *sp;

    for (cd = charbaseGetCharDef(0); cd; cd = charbaseGetCharDef(cd)) {
        memset(it, 0, sizeof(it));
        while (charbaseIteratePOIData(cd, (charpoifn *)charsfxPoiCB, (CHARITERATOR *)it, (void **)&sp)) {
            sp->id = GetSfxId(sp->name);
        }
    }
}

/* The module's initialiser: keeps its id and registers the "SFX" point of interest data. */
void charsfxInit(int id, VARIPTR *ptr, VARIPTR end) {
    charsfx_id = id;
    charbaseAddPOIDataHandler("SFX", xcharsfxPoiCB, charsfxPoiCB);
}

/* Sets how many looping sounds each character holds (PS2: charsfxParams). */
void CharModuleCSetMax(int n) {
    numLoopingSFX = n;
    CharModuleC.datasize = n << 4;
}

void charsfxSetConsoleId(int id) {
    charsfx_console_id = id;
}
