// from matohero src/nu2api/nu3d/pc/numtl.c
#include "nu2api/nu3d/numtl.h"

#include "nu2api/nucore/folded.h"
#include "nu2api/gamelib/listman.h"
#include "nu2api/nu3d/nuanim.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nutex.h"
#include "nu2api/numath/nutrig.h"

#include <string.h>

/* PC materials (PS2: nu3d/ps2/numtl.c): a static store of materials, one list per render
 * plane sorted by sort priority and texture, the PC's variants of a material (copies made
 * for each set of shader flags it is drawn with, for a forced material over scene
 * geometry of another vertex format), destruction, which takes the variants along, and
 * the frame's render passes and UV animation. Mostly in PC order. */

/* The PC layer (nucore/pc/pcapi_stubs.c, names ours). */
extern int pc_app_active;
extern int pc_unknown_3513db0;
extern int pc_render_flags;
void PCFrameLock(void);
void PCFrameUnlock(void);

/* A material's shader description (kept as ints in NUMTL, see numtl.h). */
#define MTLDESC(mtl) ((NUSHADERMTLDESC *)(mtl)->desc)

#define NUMTL_STORE 1800
#define NUMTL_RENDERPLANES 24
#define NUMTL_SORTPRIS 257

/* An entry of the per-frame render lists: something to draw with a material, sorted by
 * render plane and sort priority (PC; layout and name ours). */
typedef struct numtlrenderitem_s {
    struct numtlrenderitem_s *next;
    NURNDRITEM *item;
    float dist;
    NUMTL *mtl;
} NUMTLRENDERITEM;

static NUMTL mtl_store[NUMTL_STORE];

static NUMTL *smlist[NUMTL_RENDERPLANES];

static unsigned char render_plane_order[NUMTL_RENDERPLANES];

static unsigned char render_plane_ix[NUMTL_RENDERPLANES];

static float smtime[NUMTL_RENDERPLANES];

/* Blend states of the materials' alpha modes: source, destination and operation as
 * Direct3D numbers them (unused, name ours). */
static const int DAT_005e00f4[4][3] = {{5, 6, 1}, {5, 2, 1}, {1, 6, 3}, {9, 5, 1}};

static int initialised;

/* PC state NuMtlInit resets; nothing else references them directly (names ours). */
static int unknown_348c894;

static int unknown_348c898;

static int unknown_348c89c;

static int unknown_348c8a0;

int numtl_renderplane;

/* Materials in use (two counts on PC; names ours). */
int numtl_count;

int numtl_nmtls;

/* The default materials (the third is PC only; name ours). */
NUMTL *numtl_defaultmtl3d;

NUMTL *numtl_defaultmtl2d;

NUMTL *numtl_defaultmtl2dblend;

/* The highest store index used so far. */
static int mtl_allocmax;

static int mtl_animation_mask = 0xffffff;

static float mtl_animation_speed_scale = 1.0f;
static int NuMtlListAnim = 1;
static int DAT_00616c1c = -1;
static int DAT_00616c20 = -1;
static int DAT_00616c24 = -1;
static int DAT_00616c28 = 1;

/* The time UV animations run on, and whether the next NuMtlAnimate clears the shader
 * layers' offsets instead (PC; names ours). */
static float mtl_animation_time;

static int mtl_animation_reset = 1;
int (*NuMtlReadEvent)() = NuZeroFolded;

/* Sine and cosine of a time in turns through NuTrigTable (65536 units a turn). */
#define ANIM_SIN(x) NuTrigTable[((int)((x) * 65536.0f) >> 1) & 0x7fff]
#define ANIM_COS(x) NuTrigTable[((0x4000 - (int)((x) * -65536.0f)) >> 1) & 0x7fff]

/* The render lists: first and last entry for each render plane and sort priority (the
 * sort priority clamped to -1..255, offset by one). */
static NUMTLRENDERITEM *rlist_head[NUMTL_RENDERPLANES][NUMTL_SORTPRIS];

static NUMTLRENDERITEM *rlist_tail[NUMTL_RENDERPLANES][NUMTL_SORTPRIS];

/* Render list entries left in the pool, refilled each frame (names ours). */
int numtl_rlist_nfree = 3000;

/* Set to 0x400 each frame and otherwise unused. */
static int unknown_616bc8 = 0x400;
int DAT_00616bcc = 1;
int DAT_00616bd0 = 1;
int DAT_00616bd4 = 1;

/* Whether materials with the top bit of context set get their own passes (never
 * cleared). */
static int mtl_context_passes = 1;

/* Cleared each frame and otherwise unused. */
static int unknown_348c8b0[NUMTL_RENDERPLANES];

/* Set by the item renderer once it has done its once-a-frame setup for an item with a
 * positive sort priority, and for one without; cleared each frame. */
int numtl_rndr_once_hi;

int numtl_rndr_once_lo;

/* Debug text queued for render plane 16: its print calls are empty on PC, and nothing
 * queues any (PC; layout and names ours). */
typedef struct numtldebugtext_s {
    int x;
    int y;
    int colour;
    int colour2;
    int unknown_10;
    int scale;
    char text[64];
    int font;
} NUMTLDEBUGTEXT;

static NUMTLDEBUGTEXT debug_text[1]; /* size unknown */

static int debug_ntext;

/* The render list entry pool (PC). */
static NUMTLRENDERITEM rlist_pool[3000];

/* Items of materials with fxid 0x90, kept for a later pass (PC; names ours). */
static NUMTLRENDERITEM fx_items[1000];

int numtl_fx_nitems;

/* A record of the items added while capture_tag is set, linked in order: debug code,
 * nothing sets the tag on PC (names and layout ours). */
typedef struct numtlcapture_s {
    struct numtlcapture_s *next;
    NURNDRITEM *item;
    NUMTL *mtl;
    int tag;
} NUMTLCAPTURE;

static NUMTLCAPTURE capture[1]; /* size unknown */

static int capture_count;

static int capture_tag;

static int mtl_cull_option;

/* Forced z states over the material's, each with its own switch; nothing turns them on
 * (PC; names ours). */
static int mtl_force_zenable;

static int mtl_force_zwrite;

static int mtl_force_zfunc;

static int mtl_forced_zenable = 1;

static int mtl_forced_zwrite = 1;

static int mtl_forced_zfunc = 4; /* D3DCMP_LESSEQUAL */

/* The last material's alpha test, reference value (0-255) and fail mode; nothing reads
 * them on PC (names ours). */
int numtl_atst;

int numtl_aref;

int numtl_afail;

void NuMtlCountRelease(void) {
    numtl_nmtls--;
    numtl_count--;
}

/* Destroys every material in the render plane lists. */
void NuMtlRelease(void) {
    NUMTL *next;
    NUMTL *sm;
    int n;

    for (n = 0; n < NUMTL_RENDERPLANES; n++) {
        sm = smlist[n];
        smlist[n] = NULL;
        while (sm != NULL) {
            next = sm->snext;
            NuMtlDestroy(sm);
            sm = next;
        }
    }
}

/* Puts a material into a render plane's list, before the first one with a higher sort
 * priority and texture. */
void NuMtlInsert(NUMTL *sm, int renderplane) {
    NUMTL *list;
    NUMTL *last;
    int sid;
    int lsid;

    list = smlist[renderplane];
    last = NULL;
    sm->renderplane = renderplane;
    sm->snext = NULL;
    sm->slast = NULL;
    sid = (sm->sort_pri << 16) + (sm->tid & 0x7fff);
    if (list != NULL) {
        do {
            lsid = (list->sort_pri << 16) + (list->tid & 0x7fff);
            if (lsid >= sid) {
                break;
            }
            last = list;
            list = list->snext;
        } while (list != NULL);
        if (last != NULL) {
            sm->slast = last;
            sm->snext = last->snext;
            last->snext = sm;
            goto linked;
        }
    }
    sm->snext = smlist[renderplane];
    smlist[renderplane] = sm;
linked:
    if (sm->snext != NULL) {
        sm->snext->slast = sm;
    }
}

/* Takes a material out of its render plane's list. */
void NuMtlRemove(NUMTL *mtl) {
    int i;

    if (mtl->slast != NULL) {
        mtl->slast->snext = mtl->snext;
        if (mtl->snext != NULL) {
            mtl->snext->slast = mtl->slast;
        }
    } else {
        for (i = 0; i < NUMTL_RENDERPLANES; i++) {
            if (smlist[i] == mtl) {
                smlist[i] = smlist[i]->snext;
                if (smlist[i] != NULL) {
                    smlist[i]->slast = NULL;
                }
            }
        }
    }
}

/* Keeps an item for the fx pass, unless that is off (name ours). */
void NuMtlAddFxItem(NUMTL *mtl, NURNDRITEM *item) {
    if (numtl_fx_nitems != 1000 && !NuRndrFxItemsDisabled()) {
        fx_items[numtl_fx_nitems].item = item;
        fx_items[numtl_fx_nitems].mtl = mtl;
        numtl_fx_nitems++;
    }
}

/* Adds a material to render plane 0 (the PS2 uses numtl_renderplane). */
void NuMtlAdd(NUMTL *mtl) {
    mtl->next = NULL;
    NuMtlInsert(mtl, 0);
}

void NuMtlAddEx(NUMTL *mtl, int renderplane) {
    mtl->next = NULL;
    mtl->fb_mask = mtl->attrib.fill ? 0 : 0xff000000;
    NuMtlInsert(mtl, renderplane);
}

/* Appends an entry to its material's render list (name ours). */
void NuMtlRenderListAdd(NUMTLRENDERITEM *item) {
    NUMTL *mtl;
    int pri;

    mtl = item->mtl;
    pri = mtl->sort_pri + 1;
    if (pri >= NUMTL_SORTPRIS) {
        pri = NUMTL_SORTPRIS - 1;
    } else if (pri < 0) {
        pri = 0;
    }
    if (rlist_head[mtl->renderplane][pri] != NULL) {
        rlist_tail[mtl->renderplane][pri]->next = item;
    } else {
        rlist_head[mtl->renderplane][pri] = item;
    }
    rlist_tail[mtl->renderplane][pri] = item;
    item->next = NULL;
}

/* Prints the queued debug text after render plane 16 (name ours). */
static void NuMtlRenderDebugText(int renderplane) {
    NUMTLDEBUGTEXT *t;
    int i;

    if (renderplane == 16) {
        for (i = 0; i < debug_ntext; i++) {
            t = &debug_text[i];
            NuEmptyFolded(t->font);
            NuEmptyFolded(t->colour, t->colour2);
            NuEmptyFolded(t->scale);
            NuEmptyFolded(t->x << 4, t->y << 3, t->unknown_10, t->text);
        }
        debug_ntext = 0;
    }
}

/* Animates the UV offsets of every material in the render plane lists: a shader
 * description's four layers, or the PS2-style fields of a material without one.
 * Effective: the loop's end, &smlist[24], names whichever global follows smlist. */
void NuMtlAnimate(float timestep) {
    NUSHADERLAYERANIM *anim;
    NUMTL *mtl;
    float t;
    float ou;
    float ov;
    int rp;
    int i;

    if (NuIsPaused()) {
        timestep = 0.0f;
    }
    mtl_animation_time += timestep;
    for (rp = 0; rp < NUMTL_RENDERPLANES; rp++) {
        for (mtl = smlist[rp]; mtl != NULL; mtl = mtl->snext) {
            if (mtl->unknown_b4) {
                if (mtl_animation_reset) {
                    for (i = 0; i < 4; i++) {
                        MTLDESC(mtl)->layer_uv[i][0] = 0.0f;
                        MTLDESC(mtl)->layer_uv[i][1] = 0.0f;
                    }
                } else {
                    for (i = 0; i < 4; i++) {
                        if (MTLDESC(mtl)->layer_tid[i] == -1) {
                            continue;
                        }
                        anim = &MTLDESC(mtl)->anim.layer[i];
                        switch (anim->uanmmode) {
                            case 2:
                                t = MTLDESC(mtl)->layer_uv[i][0] + timestep * anim->su;
                                MTLDESC(mtl)->layer_uv[i][0] = t;
                                MTLDESC(mtl)->layer_uv[i][0] = t - NuFloor(t);
                                break;
                            case 3:
                                MTLDESC(mtl)->layer_uv[i][0] = -(ANIM_SIN(mtl_animation_time * anim->su) * anim->du);
                                break;
                            case 4:
                                MTLDESC(mtl)->layer_uv[i][0] = -(ANIM_COS(mtl_animation_time * anim->su) * anim->du);
                                break;
                            case 1:
                                MTLDESC(mtl)->layer_uv[i][0] = anim->du;
                                break;
                            default:
                                MTLDESC(mtl)->layer_uv[i][0] = 0.0f;
                                break;
                        }
                        switch (anim->vanmmode) {
                            case 2:
                                t = MTLDESC(mtl)->layer_uv[i][1] + timestep * anim->sv;
                                MTLDESC(mtl)->layer_uv[i][1] = t;
                                MTLDESC(mtl)->layer_uv[i][1] = t - NuFloor(t);
                                break;
                            case 3:
                                MTLDESC(mtl)->layer_uv[i][1] = ANIM_SIN(mtl_animation_time * anim->sv) * anim->dv;
                                break;
                            case 4:
                                MTLDESC(mtl)->layer_uv[i][1] = ANIM_COS(mtl_animation_time * anim->sv) * anim->dv;
                                break;
                            case 1:
                                MTLDESC(mtl)->layer_uv[i][1] = anim->dv;
                                break;
                            default:
                                MTLDESC(mtl)->layer_uv[i][1] = 0.0f;
                                break;
                        }
                    }
                }
            } else {
                switch (mtl->uanmmode) {
                    case 1:
                        mtl->uoffset = mtl->du;
                        break;
                    case 2:
                        ou = mtl->du + timestep * mtl->su;
                        mtl->du = ou;
                        mtl->uoffset = mtl->du = ou - NuFloor(ou);
                        break;
                    case 3:
                        mtl->uoffset = ANIM_SIN(mtl_animation_time * mtl->su) * mtl->du;
                        break;
                    case 4:
                        mtl->uoffset = ANIM_COS(mtl_animation_time * mtl->su) * mtl->du;
                        break;
                    default:
                        mtl->uoffset = mtl->du = 0.0f;
                        break;
                }
                switch (mtl->vanmmode) {
                    case 1:
                        mtl->voffset = mtl->dv;
                        break;
                    case 2:
                        ov = mtl->dv + timestep * mtl->sv;
                        mtl->dv = ov;
                        mtl->voffset = mtl->dv = ov - NuFloor(ov);
                        break;
                    case 3:
                        mtl->voffset = ANIM_SIN(mtl_animation_time * mtl->sv) * mtl->dv;
                        break;
                    case 4:
                        mtl->voffset = ANIM_COS(mtl_animation_time * mtl->sv) * mtl->dv;
                        break;
                    default:
                        mtl->voffset = mtl->dv = 0.0f;
                        break;
                }
            }
        }
    }
    mtl_animation_reset = 0;
}

void NuMtlAnimateSetMask(int mask) {
    mtl_animation_mask = mask;
}

void NuMtlAnimateSetSpeedScale(float scale) {
    mtl_animation_speed_scale = scale;
}

/* Unhooks the material chained after host (the PC doesn't free it). */
void NuMtlDetachMtl(NUMTL *host) {
    host->next = host->next->next;
}

/* Sets the render plane new materials go to; returns the old one. */
int NuMtlSetCurrentRenderPlane(int renderplane) {
    int rv;

    rv = numtl_renderplane;
    numtl_renderplane = renderplane;
    return rv;
}

/* Sets Direct3D's alpha test from the material's PS2 test (attrib.atst: never, always,
 * less, less-equal, equal, greater-equal, greater, not-equal) and reference value
 * (name ours). */
void NuMtlSetAlphaTest(NUMTL *mtl) {
    if (mtl->attrib.atst != 1) {
        d3dSetRenderState(15, 1); /* D3DRS_ALPHATESTENABLE */
        if (mtl->attrib.atst == 1) {
            d3dSetRenderState(25, 8); /* D3DRS_ALPHAFUNC, D3DCMP_ALWAYS */
        } else if (mtl->attrib.atst == 0) {
            d3dSetRenderState(25, 1);
        } else if (mtl->attrib.atst == 3) {
            d3dSetRenderState(25, 4);
        } else if (mtl->attrib.atst == 4) {
            d3dSetRenderState(25, 3);
        } else if (mtl->attrib.atst == 5) {
            d3dSetRenderState(25, 7);
        } else if (mtl->attrib.atst == 6) {
            d3dSetRenderState(25, 5);
        } else if (mtl->attrib.atst == 7) {
            d3dSetRenderState(25, 6);
        } else if (mtl->attrib.atst == 2) {
            d3dSetRenderState(25, 2);
        }
        d3dSetRenderState(24, mtl->attrib.aref * 2); /* D3DRS_ALPHAREF */
    } else {
        d3dSetRenderState(15, 0);
    }
}

/* Sets up the pass for the pixels that fail the alpha test: the inverse comparison, and
 * which buffers they still write (attrib.afail: keep, frame buffer only, z only, colour
 * only; name ours). */
void NuMtlSetAlphaFail(NUMTL *mtl) {
    if (mtl->attrib.atst == 1) {
        return;
    }
    if (mtl->attrib.atst == 0) {
        d3dSetRenderState(25, 8);
    } else if (mtl->attrib.atst == 3) {
        d3dSetRenderState(25, 5);
    } else if (mtl->attrib.atst == 4) {
        d3dSetRenderState(25, 6);
    } else if (mtl->attrib.atst == 5) {
        d3dSetRenderState(25, 2);
    } else if (mtl->attrib.atst == 6) {
        d3dSetRenderState(25, 4);
    } else if (mtl->attrib.atst == 7) {
        d3dSetRenderState(25, 3);
    } else if (mtl->attrib.atst == 2) {
        d3dSetRenderState(25, 7);
    }
    if (mtl->attrib.afail == 0) {
        d3dSetRenderState(168, 0); /* D3DRS_COLORWRITEENABLE */
        d3dSetRenderState(14, 0);  /* D3DRS_ZWRITEENABLE */
    } else if (mtl->attrib.afail == 1) {
        d3dSetRenderState(14, 0);
    } else if (mtl->attrib.afail == 2) {
        d3dSetRenderState(168, 0);
        d3dSetRenderState(14, 1);
    } else if (mtl->attrib.afail == 3) {
        d3dSetRenderState(168, 7);
        d3dSetRenderState(14, 0);
    }
}

/* Sets the Direct3D render states for drawing with a material: blending from
 * attrib.alpha (fog goes black for the additive modes), culling, the z test and the
 * alpha test values. NULL sets plain opaque drawing (name ours). */
void NuMtlSetRenderStates(NUMTL *mtl) {
    if (mtl == NULL) {
        d3dSetRenderState(27, 0); /* D3DRS_ALPHABLENDENABLE */
        d3dSetRenderState(15, 0); /* D3DRS_ALPHATESTENABLE */
        d3dSetRenderState(7, 1);  /* D3DRS_ZENABLE */
        d3dSetRenderState(14, 1); /* D3DRS_ZWRITEENABLE */
        d3dSetRenderState(23, 4); /* D3DRS_ZFUNC, D3DCMP_LESSEQUAL */
        return;
    }
    /* D3DRS_SRCBLEND (19), D3DRS_DESTBLEND (20) and D3DRS_BLENDOP (171) */
    if (mtl->attrib.alpha == 0) {
        d3dSetRenderState(27, 0);
        d3dSetRenderState(19, 2); /* D3DBLEND_ONE */
        d3dSetRenderState(20, 1); /* D3DBLEND_ZERO */
        NuRndrFogRestore();
    } else if (mtl->attrib.alpha == 1) {
        d3dSetRenderState(27, 1);
        d3dSetRenderState(171, 1); /* D3DBLENDOP_ADD */
        d3dSetRenderState(19, 5);  /* D3DBLEND_SRCALPHA */
        d3dSetRenderState(20, 6);  /* D3DBLEND_INVSRCALPHA */
        NuRndrFogRestore();
    } else if (mtl->attrib.alpha == 2) {
        d3dSetRenderState(27, 1);
        d3dSetRenderState(171, 1);
        d3dSetRenderState(19, 5);
        d3dSetRenderState(20, 2);
        NuRndrFogBlack();
    } else if (mtl->attrib.alpha == 3) {
        d3dSetRenderState(27, 1);
        d3dSetRenderState(171, 3); /* D3DBLENDOP_REVSUBTRACT */
        d3dSetRenderState(19, 5);
        d3dSetRenderState(20, 2);
        NuRndrFogBlack();
    } else if (mtl->attrib.alpha == 6) {
        d3dSetRenderState(27, 1);
        d3dSetRenderState(171, 1);
        d3dSetRenderState(19, 9); /* D3DBLEND_DESTCOLOR */
        d3dSetRenderState(20, 5);
        NuRndrFogBlack();
    } else if (mtl->attrib.alpha == 5) {
        d3dSetRenderState(27, 1);
        d3dSetRenderState(171, 3);
        d3dSetRenderState(19, 1);
        d3dSetRenderState(20, 6);
        NuRndrFogBlack();
    } else if (mtl->attrib.alpha == 4) {
        d3dSetRenderState(27, 1);
        d3dSetRenderState(171, 1);
        d3dSetRenderState(19, 5);
        d3dSetRenderState(20, 2);
        NuRndrFogBlack();
    } else if (mtl->attrib.alpha == 10) {
        d3dSetRenderState(27, 0);
        d3dSetRenderState(19, 2);
        d3dSetRenderState(20, 1);
        NuRndrFogRestore();
    } else if (mtl->attrib.alpha == 13) {
        d3dSetRenderState(27, 1);
        d3dSetRenderState(171, 1);
        d3dSetRenderState(19, 2);
        d3dSetRenderState(20, 2);
        NuRndrFogBlack();
    }
    d3dSetRenderState(15, 0);
    /* D3DRS_CULLMODE (22): D3DCULL_NONE, CW, CCW */
    if (mtl_cull_option) {
        if (mtl->attrib.cull != 2 && (pc_render_flags & 8)) {
            if (mtl->attrib.cull == 1) {
                d3dSetRenderState(22, 2);
            } else {
                d3dSetRenderState(22, 3);
            }
        } else {
            d3dSetRenderState(22, 1);
        }
    } else if (mtl->attrib.cull == 0) {
        d3dSetRenderState(22, 3);
    } else if (mtl->attrib.cull == 1) {
        d3dSetRenderState(22, 2);
    } else {
        d3dSetRenderState(22, 1);
    }
    if (mtl->attrib.zmode == 0) {
        d3dSetRenderState(7, 1);
        d3dSetRenderState(14, 1);
        d3dSetRenderState(23, 4);
    } else if (mtl->attrib.zmode == 1) {
        d3dSetRenderState(7, 1);
        d3dSetRenderState(14, 0);
        d3dSetRenderState(23, 4);
    } else if (mtl->attrib.zmode == 2) {
        d3dSetRenderState(7, 1);
        d3dSetRenderState(14, 1);
        d3dSetRenderState(23, 8); /* D3DCMP_ALWAYS */
    } else if (mtl->attrib.zmode == 3) {
        d3dSetRenderState(7, 0);
        d3dSetRenderState(14, 0);
        d3dSetRenderState(23, 8);
    }
    if (mtl_force_zenable) {
        d3dSetRenderState(7, mtl_forced_zenable);
    }
    if (mtl_force_zwrite) {
        d3dSetRenderState(14, mtl_forced_zwrite);
    }
    if (mtl_force_zfunc) {
        d3dSetRenderState(23, mtl_forced_zfunc);
    }
    numtl_atst = mtl->attrib.atst;
    numtl_aref = mtl->attrib.aref * 2;
    numtl_afail = mtl->attrib.afail;
}

void NuMtlRenderSorted(int first, int last) {
    NUMTLRENDERITEM *item;
    int saved;
    int saved2;
    int pass;
    int i;

    if (pc_app_active) {
        for (i = first; i <= last; i++) {
            for (item = rlist_head[0][i]; item != NULL; item = item->next) {
                if (mtl_context_passes && (item->mtl->context & 0x80)) {
                    pass = item->mtl->context & 3;
                } else {
                    pass = -1;
                }
                if (pass == 0) {
                    NuMtlSetRenderStates(item->mtl);
                    NuTexSetMtl(item->mtl);
                    d3dSetRenderState(15, 0);      /* D3DRS_ALPHATESTENABLE */
                    d3dGetRenderState(14, &saved); /* D3DRS_ZWRITEENABLE */
                    d3dSetRenderState(14, (item->mtl->context & 4) != 0);
                    NuRndrItem(item->item);
                    d3dSetRenderState(14, saved);
                    continue;
                }
                if (pass == 1) {
                    NuMtlSetRenderStates(item->mtl);
                    NuTexSetMtl(item->mtl);
                    NuMtlSetAlphaTest(item->mtl);
                    d3dSetRenderState(24, item->mtl->attrib.aref); /* D3DRS_ALPHAREF */
                    d3dGetRenderState(14, &saved);
                    d3dSetRenderState(14, 1);
                    NuRndrItem(item->item);
                    d3dSetRenderState(14, saved);
                    continue;
                }
                NuMtlSetRenderStates(item->mtl);
                NuTexSetMtl(item->mtl);
                if (item->mtl->attrib.atst != 1 && item->item->type != 4) {
                    NuMtlSetAlphaTest(item->mtl);
                }
                if (item->mtl->attrib.alpha == 10) {
                    if (item->mtl->attrib.atst == 1) {
                        d3dSetRenderState(15, 1);
                        d3dSetRenderState(25, 7); /* D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL */
                        d3dSetRenderState(24, 0x80);
                    }
                    d3dGetRenderState(14, &saved);
                    d3dSetRenderState(14, 1);
                    NuRndrItem(item->item);
                    d3dSetRenderState(14, saved);
                } else {
                    NuRndrItem(item->item);
                    if (item->mtl->attrib.atst != 1 && item->item->type != 4) {
                        d3dGetRenderState(168, &saved); /* D3DRS_COLORWRITEENABLE */
                        d3dGetRenderState(14, &saved2);
                        NuMtlSetAlphaFail(item->mtl);
                        NuRndrItem(item->item);
                        d3dSetRenderState(168, saved);
                        d3dSetRenderState(14, saved2);
                    }
                }
            }
        }
    }
    for (i = first; i < last; i++) {
        rlist_head[0][i] = NULL;
    }
}

/* Draws the render items each material of a render plane holds itself, and empties
 * their lists (name ours). */
void NuMtlRenderItems(int renderplane) {
    NURNDRITEM *item;
    NUMTL *mtl;

    d3dSetRenderState(15, 0); /* D3DRS_ALPHATESTENABLE */
    d3dSetRenderState(7, 1);  /* D3DRS_ZENABLE */
    d3dSetRenderState(14, 1); /* D3DRS_ZWRITEENABLE */
    for (mtl = smlist[renderplane]; mtl != NULL; mtl = mtl->snext) {
        if (mtl->rs != NULL) {
            item = mtl->rs;
            NuTexSetMtl(mtl);
            NuMtlSetRenderStates(mtl);
            while (item != NULL) {
                NuRndrItem(item);
                item = item->next;
            }
            mtl->rs = NULL;
        }
    }
}

/* Draws the frame's materials, render planes 0 to 15, then the PC's end-of-scene passes,
 * and resets the render lists (name ours; PS2 NuRndrEndScene builds its render list with
 * NuMtlBuildRenderList instead). */
void NuMtlRender(void) {
    int fog;
    int rp;
    int i;

    for (i = 0; i < 8; i++) {
        d3dSetSamplerState(i, 1, 3); /* D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP */
        d3dSetSamplerState(i, 2, 3); /* D3DSAMP_ADDRESSV */
        d3dSetSamplerState(i, 5, 2); /* D3DSAMP_MAGFILTER, D3DTEXF_LINEAR */
        d3dSetSamplerState(i, 6, 2); /* D3DSAMP_MINFILTER */
        d3dSetSamplerState(i, 7, 2); /* D3DSAMP_MIPFILTER */
    }
    NuRndrFlushVerts();
    NuRndrUpdateEnvRotation();
    for (rp = 0; rp < 16; rp++) {
        NuMtlRenderItems(rp);
        NuMtlRenderSorted(rp * NUMTL_SORTPRIS, rp * NUMTL_SORTPRIS + NUMTL_SORTPRIS - 1);
        NuMtlRenderDebugText(rp);
    }
    fog = NuRndrFogEnable(0);
    PCFrameLock();
    NuRndrQueueDraw();
    NuRndrStencilShadows();
    NuRndrFogEnable(fog);
    NuRndrFlushPrims();
    fog = NuRndrFogEnable(0);
    NuEmptyFolded();
    NuRndrQueueDrawScreen();
    PCFrameUnlock();
    NuRndrFogEnable(fog);
    memset(unknown_348c8b0, 0, sizeof(unknown_348c8b0));
    memset(rlist_head, 0, sizeof(rlist_head));
    unknown_616bc8 = 0x400;
    numtl_rlist_nfree = 3000;
    numtl_rndr_once_hi = 0;
    numtl_rndr_once_lo = 0;
}

/* A material in a caller's buffer, outside the store (only one; cnt and buffend aren't
 * used on PC). */
NUMTL *NuMtlCreateBuff(int cnt, VARIPTR *buff, VARIPTR buffend) {
    NUMTL *mtl;

    mtl = (NUMTL *)((buff->intaddr + 15) & ~15);
    buff->intaddr = ((buff->intaddr + 15) & ~15) + sizeof(NUMTL);
    memset(mtl, 0, sizeof(NUMTL));
    mtl->intalloc = 0;
    mtl->attrib.afail = 3;
    mtl->attrib.shade = 1;
    mtl->attrib.fill = 0;
    mtl->attrib.atst = 5;
    mtl->attrib.aref = 127;
    mtl->alpha = 1.0f;
    mtl->K = -90;
    mtl->L = 0;
    mtl->du = 0.0f;
    mtl->dv = 0.0f;
    mtl->su = 0.0f;
    mtl->sv = 0.0f;
    mtl->sort_pri = 0x7fff;
    mtl->attrib.filter = 1;
    mtl->fb_mask = 0xff000000;
    mtl->fxid = 0;
    mtl->special_id = 0;
    mtl->next = NULL;
    NuMtlInsert(mtl, 0);
    NuMtlShaderDescInit(mtl, 0);
    return mtl;
}

void NuMtlInit(void) {
    int n;
    int i;

    if (initialised) {
        NuMtlRelease();
    }
    memset(mtl_store, 0, sizeof(mtl_store));
    numtl_nmtls = 0;
    n = 0;
    for (i = 0; i < NUMTL_RENDERPLANES; i++) {
        smlist[i] = NULL;
        smtime[i] = 0.0f;
    }
    for (; n < NUMTL_RENDERPLANES; n++) {
        render_plane_order[n] = n;
        render_plane_ix[n] = n;
    }
    initialised = 1;
    unknown_348c89c = 0;
    unknown_348c8a0 = 0;
    NuMtlCreateDefault();
    memset(rlist_head, 0, sizeof(rlist_head));
    unknown_348c894 = 0;
    unknown_348c898 = 0;
}

/* Sets up a material's shader description: from its texture, or from its diffuse colour
 * (PS2 scale, 128 = 1.0) when it has none (name ours). */
void NuMtlShaderDescInit(NUMTL *mtl, int flags) {
    if (mtl->unknown_b4) {
        NuShaderMtlDescInit(MTLDESC(mtl));
        if (mtl->tid != 0) {
            MTLDESC(mtl)->unknown_004 = 1;
            MTLDESC(mtl)->unknown_0a8 = 1;
            mtl->shader_flags = (mtl->shader_flags & ~0x3000) | 0x800;
        } else {
            MTLDESC(mtl)->unknown_014 =
                ((((0xffffff00 | (unsigned char)(int)(mtl->diffuse.b * 128.0f)) << 8) | (unsigned char)(int)(mtl->diffuse.g * 128.0f))
                 << 8) |
                (unsigned char)(int)(mtl->diffuse.r * 128.0f);
        }
        if (!flags) {
            mtl->shader_flags |= 0x40000;
        }
    }
}

void NuMtlSetCullOption(int enable) {
    mtl_cull_option = enable;
}

/* Rebuilds a material's PC shader from its description (name ours). */
void NuMtlShaderUpdate(NUMTL *mtl) {
    if (mtl->unknown_b4) {
        PCFrameLock();
        if (mtl->shader != 0) {
            NuPCShaderRelease(mtl->shader);
        }
        mtl->shader = NuPCShaderCreate(MTLDESC(mtl), mtl);
        mtl->unknown_210 = NuPCShaderLookup(mtl->shader_flags);
        PCFrameUnlock();
    }
}

/* Replaces the material's shader description, if it has one. */
void NuMtlSetShaderDescPS(NUMTL *mtl, NUSHADERMTLDESC *desc) {
    if (mtl->unknown_b4) {
        *MTLDESC(mtl) = *desc;
    }
}

/* Takes cnt materials from the store, each linked to the one made before it through
 * next, and returns the last. */
NUMTL *NuMtlCreateEx(int cnt, int renderplane) {
    NUMTL *sm;
    NUMTL *prev;
    int i;
    int ix;

    sm = NULL;
    prev = NULL;
    for (i = 0; i < cnt; i++) {
        for (ix = 0; ix < NUMTL_STORE; ix++) {
            if (!mtl_store[ix].used) {
                if (ix > mtl_allocmax) {
                    mtl_allocmax = ix;
                }
                goto init;
            }
        }
        ix = NUMTL_STORE;
    init:
        sm = &mtl_store[ix];
        memset(sm, 0, sizeof(NUMTL));
        sm->used = 1;
        sm->alpha = 1.0f;
        sm->attrib.filter = 2;
        sm->attrib.atst = 5;
        sm->attrib.aref = 127;
        sm->attrib.afail = 3;
        NuMtlInsert(sm, renderplane);
        sm->next = prev;
        prev = sm;
        numtl_count++;
        numtl_nmtls++;
        NuMtlShaderDescInit(sm, 0);
    }
    return sm;
}

NUMTL *NuMtlCreate(int cnt) {
    return NuMtlCreateEx(cnt, numtl_renderplane);
}

/* Re-sorts a material into its render plane's list and rebuilds its shader. */
void NuMtlUpdate(NUMTL *mtl) {
    NuMtlRemove(mtl);
    NuMtlInsert(mtl, mtl->renderplane);
    NuMtlShaderUpdate(mtl);
}

/* Queues an item to draw with a material: in the render list for its render plane and
 * sort priority, and in the fx list as well for fxid 0x90 (name ours). */
void NuMtlAddRndrItem(NUMTL *mtl, NURNDRITEM *item) {
    NUMTLRENDERITEM *entry;
    NUMTLCAPTURE *c;

    if (item->unknown_20 != NULL && item->unknown_20->mtl != mtl && item->unknown_34 != NULL) {
        item->unknown_34->mtl = mtl;
    } else {
        item->unknown_34->mtl = NULL;
    }
    if (pc_unknown_3513db0 && mtl->fxid == 0x90) {
        NuMtlAddFxItem(mtl, item);
    }
    if (capture_tag) {
        c = &capture[capture_count];
        c->item = item;
        c->mtl = mtl;
        c->tag = capture_tag;
        if (capture_count) {
            capture[capture_count - 1].next = c;
        }
        capture_count++;
    } else if (numtl_rlist_nfree) {
        numtl_rlist_nfree--;
        entry = &rlist_pool[numtl_rlist_nfree];
        entry->item = item;
        entry->mtl = mtl;
        entry->dist = NuRndrItemDistance(item);
        NuMtlRenderListAdd(entry);
    }
}

/* NuMtlAddRndrItem for items that take the material's two bytes at 0x24 (name ours). */
void NuMtlAddRndrItemEx(NUMTL *mtl, NURNDRITEM *item) {
    NUMTLRENDERITEM *entry;

    if (numtl_rlist_nfree) {
        item->unknown_18 = mtl->unknown_24;
        item->unknown_1a = mtl->unknown_25;
        numtl_rlist_nfree--;
        entry = &rlist_pool[numtl_rlist_nfree];
        entry->item = item;
        entry->mtl = mtl;
        entry->dist = NuRndrItemDistance(item);
        NuMtlRenderListAdd(entry);
    }
}

/* A variant (name and layout ours). */
typedef struct numtlvariant_s {
    NUMTL *mtl;
    NUMTL *forced;
    int shader;
} NUMTLVARIANT;

static NULSTHDR *mtl_variants;

void NuMtlVariantsInit(int count, VARIPTR *buff, VARIPTR *buffend) {
    mtl_variants = NuLstCreateBuff(count, sizeof(NUMTLVARIANT), buff, *buffend, 16);
}

/* The variant of forced for a vertex shader, or NULL. */
NUMTL *NuMtlFindVariant(NUMTL *forced, unsigned int shader) {
    NUMTLVARIANT *v;

    for (v = (NUMTLVARIANT *)NuLstGetNext(mtl_variants, NULL); v != NULL; v = (NUMTLVARIANT *)NuLstGetNext(mtl_variants, (NULNKHDR *)v)) {
        if (v->forced == forced && v->mtl->shader_flags == shader) {
            return v->mtl;
        }
    }
    return NULL;
}

void NuMtlCreateVariants(NUMTL *forced, unsigned int *shaders, int n, ...) {
    NUMTLVARIANT *v;
    NUMTL *snext;
    NUMTL *slast;

    for (; n > 0; n--, shaders++) {
        if (NuMtlFindVariant(forced, *shaders) == NULL) {
            v = (NUMTLVARIANT *)NuLstAlloc(mtl_variants);
            v->mtl = NuMtlCreate(1);
            v->forced = forced;
            v->shader = *shaders;
            slast = v->mtl->slast;
            snext = v->mtl->snext;
            *v->mtl = *forced;
            v->mtl->shader = 0;
            v->mtl->slast = slast;
            v->mtl->snext = snext;
            v->mtl->used = 1;
            v->mtl->shader_flags = *shaders;
            v->mtl->unknown_210 = NuPCShaderLookup(v->mtl->shader_flags);
            NuMtlUpdate(v->mtl);
        }
    }
}

NUMTL *NuMtlGetForcedVariant(NUMTL *mtl, NUMTL *forced) {
    NUMTLVARIANT *v;

    for (v = (NUMTLVARIANT *)NuLstGetNext(mtl_variants, NULL); v != NULL; v = (NUMTLVARIANT *)NuLstGetNext(mtl_variants, (NULNKHDR *)v)) {
        if (v->forced == forced && v->mtl->shader_flags == mtl->shader_flags) {
            return v->mtl;
        }
    }
    NuMtlCreateVariants(forced, &mtl->shader_flags, 1, &v);
    return NuMtlFindVariant(forced, mtl->shader_flags);
}

/* The variant of forced for a vertex shader, or forced itself. */
NUMTL *NuMtlGetVariant(NUMTL *forced, unsigned int shader) {
    NUMTLVARIANT *v;

    for (v = (NUMTLVARIANT *)NuLstGetNext(mtl_variants, NULL); v != NULL; v = (NUMTLVARIANT *)NuLstGetNext(mtl_variants, (NULNKHDR *)v)) {
        if (v->forced == forced && v->mtl->shader_flags == shader) {
            return v->mtl;
        }
    }
    return forced;
}

/* Releases one material: its texture, its geometry and its place in the material list
 * (the PS2's NuMtlDestroy; name ours). */
static void MtlDestroy(NUMTL *mtl) {
    NUMTLGEOMREF *ref;

    if (mtl->tid != 0) {
        NuTexUnRef(mtl->tid);
    }
    if (mtl->unknown_08 != NULL) {
        NuPCGeomRelease(mtl->unknown_08->geom);
    }
    if (mtl->unknown_0c != NULL) {
        NuPCGeomRelease(mtl->unknown_0c->geom);
    }
    for (ref = mtl->unknown_10; ref != NULL; ref = ref->next) {
        NuPCGeomRelease(ref->geom);
    }
    NuMtlRemove(mtl);
    mtl->used = 0;
    NuMtlCountRelease();
}

/* Destroys a material and its variants. */
void NuMtlDestroy(NUMTL *mtl) {
    NUMTLVARIANT *v;
    NUMTLVARIANT *next;

    MtlDestroy(mtl);
    for (v = (NUMTLVARIANT *)NuLstGetNext(mtl_variants, NULL); v != NULL; v = next) {
        next = (NUMTLVARIANT *)NuLstGetNext(mtl_variants, (NULNKHDR *)v);
        if (v->forced == mtl) {
            MtlDestroy(v->mtl);
            NuLstFree((NULNKHDR *)v);
        }
    }
}

/* The default materials: 3D in white, 2D in black without culling or z writes, and a
 * blended 2D one that ignores z (PS2 colours and modes differ). The second block sets
 * the 3D material's K and L again rather than the 2D one's. */
void NuMtlCreateDefault(void) {
    numtl_defaultmtl3d = NuMtlCreateEx(1, numtl_renderplane);
    numtl_defaultmtl3d->diffuse.r = 1.0f;
    numtl_defaultmtl3d->diffuse.g = 1.0f;
    numtl_defaultmtl3d->diffuse.b = 1.0f;
    numtl_defaultmtl3d->attrib.zmode = 0;
    numtl_defaultmtl3d->alpha = 1.0f;
    numtl_defaultmtl3d->attrib.alpha = 0;
    numtl_defaultmtl3d->K = -100;
    numtl_defaultmtl3d->L = 0;
    numtl_defaultmtl2d = NuMtlCreateEx(1, numtl_renderplane);
    numtl_defaultmtl2d->diffuse.r = 0.0f;
    numtl_defaultmtl2d->diffuse.g = 0.0f;
    numtl_defaultmtl2d->diffuse.b = 0.0f;
    numtl_defaultmtl2d->attrib.cull = 2;
    numtl_defaultmtl2d->attrib.zmode = 1;
    numtl_defaultmtl2d->alpha = 1.0f;
    numtl_defaultmtl2d->attrib.alpha = 0;
    numtl_defaultmtl3d->K = -100;
    numtl_defaultmtl3d->L = 0;
    numtl_defaultmtl2dblend = NuMtlCreateEx(1, numtl_renderplane);
    numtl_defaultmtl2dblend->diffuse.r = 0.0f;
    numtl_defaultmtl2dblend->diffuse.g = 0.0f;
    numtl_defaultmtl2dblend->diffuse.b = 0.0f;
    numtl_defaultmtl2dblend->attrib.cull = 2;
    numtl_defaultmtl2dblend->attrib.zmode = 3;
    numtl_defaultmtl2dblend->alpha = 1.0f;
    numtl_defaultmtl2dblend->attrib.alpha = 1;
    numtl_defaultmtl2dblend->K = -100;
    numtl_defaultmtl2dblend->L = 0;
}
