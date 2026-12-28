// from matohero src/gameapi/vfx/vfx_ed.c
#include "gameapi/vfx/vfx_sys.h"
#include "gameapi/edtools/edui.h"
#include "gameapi/gamelib/edptl.h"
#include "gameapi/gamelib/edbits.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/gamelib/debris.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nu3d/nuqfnt.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/numtl.h"
#include "gameapi/effects/objects/part.h"
#include "gameapi/gamelib/audio.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/nucore/nupad.h"
#include "nu2api/numath/nuvu0.h"
#include <stdio.h>
#include <stdlib.h>

/* The level editor's popup closer (C++, edlevel/edcontrol.cpp; the same code serves this
 * editor's popups, folded by the linker). */
void cbEdLevelDestroyOnSelect(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons);

static short editing_key = -1;

static float timeline_zoom = 1.0f;

/* The timeline's colour for each key type (particle, PART, SFX, VFX, cutscene, special, param,
 * callback). */
static unsigned int type_col[8] = {0xff202080, 0xff004080, 0xff008000, 0xff806060, 0xff804000, 0xff804000, 0xff008080, 0xff800040};

static NURAND nurand = {3};

/* The level editor's debug drawing (C++, edlevel/eddraw.cpp; references there, pointers here). */
void EdDrawCross(_VUVEC *pos, float radius, int colour);
void EdDrawCube(_VUMTX *mtx, float radius, int colour);

/* The editor's colours: text (normal, highlighted) and background. */
static EDUIATTR vfx_attr = {{0x80000000, 0x80ff0000}, {0x80808080, 0x80404040}};

int editing_vfx_timeline;

int disable_level_draw;

NUMTL *numtl_vfx_alpha;

VFX_DESC *editing_vfx;

static short particle_editor_open;

static EDUIMENU *key_menu;

NUQFNT *vfx_qfont;

static float timeline_time;

static EDUIMENU *vfx_ed_parent;

static EDUIMENU *vfx_ed_menu;

/* Set to close the open menu at the end of the frame. */
static int vfx_ed_destroy;

static VFX_KEY clipboard_key;

/* The timeline's key-editing matrices (PS2: Rotate_*, Scale_up/down, the axes and v010, all
 * VuMtx/VuVec; names ours where the PC order doesn't say). EdEffectsEnter fills them: turns
 * of 364 (2 degrees) and 0x4000 (90 degrees) about each axis, scales of 1.05 and 0.95. */
static _VUMTX Rotate_RollLeft;

static _VUMTX Rotate_90_RollRight;

static _VUMTX Rotate_Left;

static _VUMTX Rotate_90_Back;

static _VUMTX Rotate_90_Right;

static _VUVEC local_VFX_axes_x;

static _VUMTX Rotate_Back;

static _VUMTX Rotate_90_Left;

static _VUMTX Rotate_RollRight;

static _VUMTX Scale_down;

static _VUVEC local_VFX_axes_z;

static _VUMTX Rotate_Forward;

static _VUVEC v010;

static _VUMTX Rotate_90_RollLeft;

static _VUMTX Scale_up;

static _VUMTX Rotate_Right;

static _VUMTX Rotate_90_Forward;

static NUCAMERA vfx_stored_cam;

/* The editor's menu is cancelled: remember where it was attached and take it off. */
static void cbEffectsMenuCancel(EDUIMENU *menu, EDUIMENU *parent) {
    vfx_ed_parent = menu->parent;
    eduiMenuDetach(menu);
}

static void cbEffectsReload(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    eduiCreateMessageMenu(vfx_ed_menu, "Reload no longer allowed", 0);
}

static void cbEffectsSave(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (VFX_SaveData("VFX.cfg")) {
        eduiCreateMessageMenu(vfx_ed_menu, "Saved OK", 1);
    } else {
        eduiCreateMessageMenu(vfx_ed_menu, "Save failed", 0);
    }
}

/* The Save item: a popup with Save VFX, and Save Particles when the particle editor is up. */
static void cbEffectsSaveMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;

    submenu = eduiMenuCreate(menu->x + 10, 30, 200, 400, menu->fnt, (eduimcb *)cbEdLevelDestroyOnSelect, "Save VFX data");
    edui_last_item->text_alignment = 2;
    if (submenu != NULL) {
        eduiMenuAddItem(submenu, eduiItemSelCreate(0, &vfx_attr, 0, 0, cbEffectsSave, "Save VFX"));
        if (particle_editor_open != 0) {
            eduiMenuAddItem(submenu, eduiItemSelCreate(0, &vfx_attr, 0, 0, cbFileSaveEffects, "Save Particles"));
        }
        eduiMenuAttach(menu, submenu);
    }
}

/* Makes a new VFX called NEWn (the first free n up to 10) and opens it. */
static void cbEffectsCreate(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    char nm[64];
    int attempt;

    attempt = 0;
    editing_vfx = NULL;
    do {
        attempt++;
        sprintf(nm, "NEW%d", attempt);
        editing_vfx = VFX_CreateEmpty(nm);
    } while (attempt < 10 && editing_vfx == NULL);
    if (attempt < 10) {
        eduiCreateMessageMenu(vfx_ed_menu, "Created OK", 1);
        editing_vfx_timeline = 1;
    } else {
        eduiCreateMessageMenu(vfx_ed_menu, "Unable to create", 0);
    }
}

/* A VFX picked from the list: open it in the timeline. */
static void cbEffectsSelectVfx(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    editing_vfx = VFX_GetByNum((int)(item->uval - 1));
    if (editing_vfx != NULL) {
        RequestCutscenes(editing_vfx, 0);
        timeline_zoom = editing_vfx->duration * 1.2f;
        if (timeline_zoom < 0.1f) {
            timeline_zoom = 0.1f;
        }
        editing_vfx_timeline = 1;
        key_menu = NULL;
    }
}

/* The Edit VFX item: a popup listing the VFX by name, with Create new VFX first. */
static void cbEffectsEdit(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;
    int i;

    submenu = eduiMenuCreate(menu->x + 10, 30, 200, 400, menu->fnt, (eduimcb *)cbEdLevelDestroyOnSelect, "Select VFX");
    edui_last_item->text_alignment = 2;
    if (submenu != NULL) {
        for (i = 0; i < VFX_GetCount(); i++) {
            eduiMenuAddItem(submenu, eduiItemSelCreate(i + 1, &vfx_attr, 0, 0, cbEffectsSelectVfx, VFX_GetName(i)));
        }
        eduiMenuSortItemsByTxt(submenu);
        eduiMenuAddItemFirst(submenu, eduiItemSelCreate(0, &vfx_attr, 0, 0, cbEffectsCreate, "Create new VFX"));
        eduiMenuAttach(menu, submenu);
    }
}

/* Builds the editor's main menu (Reload, Save, Edit VFX) if it isn't up. */
void CreateEffectsEdMenu(void) {
    if (vfx_ed_menu == NULL) {
        vfx_ed_menu = eduiMenuCreate(10, 10, 250, 400, ed_fnt, cbEffectsMenuCancel, "VFX Editor");
        if (vfx_ed_menu != NULL) {
            eduiMenuAddItem(vfx_ed_menu, eduiItemSelCreate(1, &vfx_attr, 0, 0, cbEffectsReload, "Reload"));
            eduiMenuAddItem(vfx_ed_menu, eduiItemSelCreate(1, &vfx_attr, 0, 0, cbEffectsSaveMenu, "Save"));
            eduiMenuAddItem(vfx_ed_menu, eduiItemSelCreate(1, &vfx_attr, 0, 0, cbEffectsEdit, "Edit VFX"));
        }
    }
}

/* The key's menu is cancelled (or answered): forget it and take it off. */
__inline void cbEffectKeyMenuCancel(EDUIMENU *menu) {
    if (menu == key_menu) {
        key_menu = NULL;
    }
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

/* Copies the selected key to the clipboard. */
void cbEffectCopyKey(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (editing_vfx != NULL && editing_key >= 0 && editing_key < editing_vfx->key_count) {
        NuMemMove(&clipboard_key, &editing_vfx->key[editing_key], sizeof(VFX_KEY));
        key_menu = NULL;
    }
}

/* Adds the clipboard's key at the timeline's current time and selects it. */
void cbEffectPasteKey(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (editing_vfx != NULL && editing_vfx->key_count < 32) {
        NuMemMove(&editing_vfx->key[editing_vfx->key_count], &clipboard_key, sizeof(VFX_KEY));
        editing_vfx->key[editing_vfx->key_count].time = timeline_time;
        editing_key = editing_vfx->key_count;
        editing_vfx->key_count++;
        if (timeline_time > editing_vfx->duration) {
            editing_vfx->duration = timeline_time;
        }
        key_menu = NULL;
    }
}

/* Deletes the selected key if the answer was Yes (the Are you sure? popup's items). */
static void cbEffectDelete(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    int i;

    if (item->uval != 0) {
        for (i = editing_key + 1; i < editing_vfx->key_count; i++) {
            NuMemMove(&editing_vfx->key[i - 1], &editing_vfx->key[i], sizeof(VFX_KEY));
        }
        memset(&editing_vfx->key[editing_vfx->key_count - 1], 0, sizeof(VFX_KEY));
        editing_vfx->key_count--;
        editing_key = -1;
        key_menu = NULL;
    }
    cbEffectKeyMenuCancel(menu);
}

/* The Delete item: an Are you sure? popup. */
void cbEffectDeleteMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;

    submenu = eduiMenuCreate(menu->x + 100, menu->y + 10, 200, 400, menu->fnt, (eduimcb *)cbEffectKeyMenuCancel, "Are you sure?");
    edui_last_item->text_alignment = 2;
    if (submenu != NULL) {
        eduiMenuAddItem(submenu, eduiItemSelCreate(0, &vfx_attr, 0, 0, cbEffectDelete, "No"));
        eduiMenuAddItem(submenu, eduiItemSelCreate(1, &vfx_attr, 0, 0, cbEffectDelete, "Yes"));
        eduiMenuAttach(menu, submenu);
    }
}

/* Toggles the selected key's Hide flag. */
void cbEffectToggleHide(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (editing_vfx != NULL && editing_key < editing_vfx->key_count) {
        editing_vfx->key[editing_key].flags ^= VFX_KEY_FLAG_HIDE;
        item->highlight = editing_vfx->key[editing_key].flags & VFX_KEY_FLAG_HIDE;
    }
}

/* Toggles the selected key's Face-on flag. */
void cbEffectToggleFaceOn(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (editing_vfx != NULL && editing_key < editing_vfx->key_count) {
        editing_vfx->key[editing_key].flags ^= VFX_KEY_FLAG_FACEON;
        item->highlight = 0;
    }
}

/* Toggles the selected key's Backwards flag. */
void cbEffectToggleBackwards(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (editing_vfx != NULL && editing_key < editing_vfx->key_count) {
        editing_vfx->key[editing_key].flags ^= VFX_KEY_FLAG_BACKWARDS;
        item->highlight = 0;
    }
}

static short spin_preview;

/* Flips the Spin preview switch. */
void cbEffectToggleSpin(void) {
    spin_preview = spin_preview == 0;
}

/* A particle, PART, sound or VFX picked from a list: set the key's handle to it. */
static void cbEffectSetKeyHandle(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    editing_vfx->key[editing_key].handle = (int)item->uval;
    editing_vfx->key[editing_key].notfound = NULL;
    cbEffectKeyMenuCancel(menu);
}

/* The Particle item: a popup of the particle effects. */
void cbEffectPickParticle(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;
    int i;
    int count;
    char *name;

    submenu = eduiMenuCreate(30, 10, 200, 400, menu->fnt, (eduimcb *)cbEffectKeyMenuCancel, "Pick Particle");
    edui_last_item->text_alignment = 0;
    count = 0;
    for (i = 1; i < EDPP_MAX_TYPES; i++) {
        name = DebrisGetName(i);
        if (name != NULL) {
            eduiMenuAddItem(submenu, eduiItemSelCreate(i, &vfx_attr, 0, 0, cbEffectSetKeyHandle, name));
            count++;
        }
    }
    if (count == 0) {
        eduiMenuAddItem(submenu, eduiItemSelCreate(0, &vfx_attr, 0, 0, cbEffectSetKeyHandle, "none"));
    }
    eduiMenuSortItemsByTxt(submenu);
    eduiMenuAttach(menu, submenu);
}

/* Sets the selected key's priority from the slider. */
void cbEffectChangePriority(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    editing_vfx->key[editing_key].priority = (int)((EDUIITEM_SLIDER *)item)->actval;
}

/* The PART item: a popup of the PART effects. */
void cbEffectPickPART(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;
    int i;
    int count;
    char *name;

    submenu = eduiMenuCreate(30, 10, 200, 400, menu->fnt, (eduimcb *)cbEffectKeyMenuCancel, "Pick PART");
    edui_last_item->text_alignment = 0;
    count = 0;
    for (i = 0; i < GetMaxPartTypes(); i++) {
        name = GetPartName(i);
        if (name != NULL) {
            eduiMenuAddItem(submenu, eduiItemSelCreate(i, &vfx_attr, 0, 0, cbEffectSetKeyHandle, name));
            count++;
        }
    }
    if (count == 0) {
        eduiMenuAddItem(submenu, eduiItemSelCreate(0, &vfx_attr, 0, 0, cbEffectSetKeyHandle, "none"));
    }
    eduiMenuSortItemsByTxt(submenu);
    eduiMenuAttach(menu, submenu);
}

/* The Sound Effect item: a popup of the sounds. */
void cbEffectPickSfx(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;
    int i;
    int count;
    char *name;

    submenu = eduiMenuCreate(30, 10, 200, 400, menu->fnt, (eduimcb *)cbEffectKeyMenuCancel, "Pick Sound Effect");
    edui_last_item->text_alignment = 0;
    count = 0;
    for (i = 0; i < GetLogicalSfxCount(); i++) {
        name = GetSfxName(i);
        if (name != NULL) {
            eduiMenuAddItem(submenu, eduiItemSelCreate(i, &vfx_attr, 0, 0, cbEffectSetKeyHandle, name));
            count++;
        }
    }
    if (count == 0) {
        eduiMenuAddItem(submenu, eduiItemSelCreate(0, &vfx_attr, 0, 0, cbEffectSetKeyHandle, "none"));
    }
    eduiMenuSortItemsByTxt(submenu);
    eduiMenuAttach(menu, submenu);
}

/* The VFX item: a popup of the VFX. */
void cbEffectPickVFX(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;
    int i;
    int count;
    char *name;

    submenu = eduiMenuCreate(30, 10, 200, 400, menu->fnt, (eduimcb *)cbEffectKeyMenuCancel, "Pick VFX");
    edui_last_item->text_alignment = 0;
    count = 0;
    for (i = 0; i < VFX_GetCount(); i++) {
        name = VFX_GetName(i);
        if (name != NULL) {
            eduiMenuAddItem(submenu, eduiItemSelCreate(i, &vfx_attr, 0, 0, cbEffectSetKeyHandle, name));
            count++;
        }
    }
    if (count == 0) {
        eduiMenuAddItem(submenu, eduiItemSelCreate(0, &vfx_attr, 0, 0, cbEffectSetKeyHandle, "none"));
    }
    eduiMenuSortItemsByTxt(submenu);
    eduiMenuAttach(menu, submenu);
}

/* A cutscene picked from the list: set the key's cutscene (asking the game to load it). */
void cbEffectPickCutScene(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    NUGCUTSCENE *cut;
    char *name;

    cut = NULL;
    name = NULL;
    if (vfx_data->GetCutSceneInfo != NULL) {
        vfx_data->GetCutSceneInfo(item->uval, &name, &cut);
        editing_vfx->key[editing_key].handle = (int)cut;
        if (cut == NULL && vfx_data->RequestCutscene != NULL) {
            editing_vfx->key[editing_key].CutId = FindCutSceneID(name);
            if (editing_vfx->key[editing_key].CutId == -1) {
                editing_vfx->key[editing_key].CutId = AddCutsceneToList(name);
            }
            vfx_data->RequestCutscene(name);
        }
    }
    editing_vfx->key[editing_key].notfound = editing_vfx->key[editing_key].handle != 0 ? NULL : name;
    cbEffectKeyMenuCancel(menu);
}

/* The Cutscene item: a popup of the cutscenes the game knows. */
void cbEffectChangeCutscene(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;
    char *nm;
    NUGCUTSCENE *cut;
    int i;

    submenu = eduiMenuCreate(30, 10, 200, 400, menu->fnt, (eduimcb *)cbEffectKeyMenuCancel, "Pick Cutscene");
    edui_last_item->text_alignment = 0;
    nm = NULL;
    cut = NULL;
    if (vfx_data != NULL && vfx_data->GetNumCutScenes != NULL && vfx_data->GetCutSceneInfo != NULL) {
        for (i = 0; i < vfx_data->GetNumCutScenes(); i++) {
            nm = NULL;
            vfx_data->GetCutSceneInfo(i, &nm, &cut);
            if (nm != NULL) {
                eduiMenuAddItem(submenu, eduiItemSelCreate(i, &vfx_attr, 0, 0, cbEffectPickCutScene, nm));
            }
        }
        if (vfx_data->GetNumCutScenes() == 0) {
            eduiMenuAddItem(submenu, eduiItemSelCreate(0, &vfx_attr, 0, 0, NULL, "none"));
        }
        eduiMenuSortItemsByTxt(submenu);
        eduiMenuAttach(menu, submenu);
    }
}

/* A special object picked from the list (the item's text is its name). */
void cbEffectPickSpecial(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    NUHSPECIAL *obj;

    if (vfx_data->SpecialCount < 300) {
        obj = &vfx_data->Specials[vfx_data->SpecialCount++];
        NuSpecialFind(vfx_data->VFXSpecialScene, obj, item->txt, 0);
        editing_vfx->key[editing_key].handle = (int)obj;
        editing_vfx->key[editing_key].notfound = NULL;
        VFX_CheckKeyForGlass(&editing_vfx->key[editing_key]);
        cbEffectKeyMenuCancel(menu);
    }
}

/* The Special item: a popup of the objects in the VFX scene. */
void cbEffectChangeSpecial(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;
    char title[64];
    char *nm;
    NUHSPECIAL objs[300];
    int count;
    int i;

    count = NuGScnNumSpecials(vfx_data->VFXSpecialScene);
    if (count > 300) {
        count = 300;
    }
    sprintf(title, "Pick Special Obj (%d)", count);
    submenu = eduiMenuCreate(30, 10, 200, 400, menu->fnt, (eduimcb *)cbEffectKeyMenuCancel, title);
    edui_last_item->text_alignment = 0;
    if (submenu != NULL && vfx_data != NULL) {
        for (i = 0; i < count; i++) {
            NuGScnGetSpecial(&objs[i], vfx_data->VFXSpecialScene, i);
            nm = NuSpecialGetName(&objs[i]);
            if (nm != NULL) {
                eduiMenuAddItem(submenu, eduiItemSelCreate(i, &vfx_attr, 0, 0, cbEffectPickSpecial, nm));
            }
        }
        if (count == 0) {
            eduiMenuAddItem(submenu, eduiItemSelCreate(0, &vfx_attr, 0, 0, NULL, "none"));
        }
        eduiMenuSortItemsByTxt(submenu);
        eduiMenuAttach(menu, submenu);
    }
}

/* Sets the selected key's alpha from the slider (at most 1). */
void cbEffectChangeAlpha(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    editing_vfx->key[editing_key].alpha = ((EDUIITEM_SLIDER *)item)->actval;
    if (editing_vfx->key[editing_key].alpha > 1.0f) {
        editing_vfx->key[editing_key].alpha = 1.0f;
    }
}

void cbEffectChangeFadeIn(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    editing_vfx->key[editing_key].fadein = ((EDUIITEM_SLIDER *)item)->actval;
}

void cbEffectChangeFadeOut(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    editing_vfx->key[editing_key].fadeout = ((EDUIITEM_SLIDER *)item)->actval;
}

/* The sliders of the Animate Special Obj popups: each sets one member of the key's extra data. */
void cbEffectSetScaleStart(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;

    if (extra != NULL) {
        extra->scale_start = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbEffectSetScaleEnd(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;

    if (extra != NULL) {
        extra->scale_end = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbEffectSetRotXStart(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;

    if (extra != NULL) {
        extra->rot_x_start = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbEffectSetRotXEnd(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;

    if (extra != NULL) {
        extra->rot_x_end = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbEffectSetRotYStart(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;

    if (extra != NULL) {
        extra->rot_y_start = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbEffectSetRotYEnd(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;

    if (extra != NULL) {
        extra->rot_y_end = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbEffectSetRotZStart(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;

    if (extra != NULL) {
        extra->rot_z_start = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbEffectSetRotZEnd(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;

    if (extra != NULL) {
        extra->rot_z_end = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbEffectSetMoveXStart(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;

    if (extra != NULL) {
        extra->move_x_start = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbEffectSetMoveXEnd(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;

    if (extra != NULL) {
        extra->move_x_end = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbEffectSetMoveYStart(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;

    if (extra != NULL) {
        extra->move_y_start = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbEffectSetMoveYEnd(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;

    if (extra != NULL) {
        extra->move_y_end = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbEffectSetMoveZStart(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;

    if (extra != NULL) {
        extra->move_z_start = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbEffectSetMoveZEnd(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;

    if (extra != NULL) {
        extra->move_z_end = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbEffectSetScaleXStart(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;

    if (extra != NULL) {
        extra->scale_x_start = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbEffectSetScaleXEnd(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;

    if (extra != NULL) {
        extra->scale_x_end = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbEffectSetScaleYStart(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;

    if (extra != NULL) {
        extra->scale_y_start = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbEffectSetScaleYEnd(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;

    if (extra != NULL) {
        extra->scale_y_end = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbEffectSetScaleZStart(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;

    if (extra != NULL) {
        extra->scale_z_start = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbEffectSetScaleZEnd(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;

    if (extra != NULL) {
        extra->scale_z_end = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

static float clip_fadein;

static float clip_fadeout;

static VFX_KEY_EXTRA_SPECIAL clip_extra;

/* Copies the selected special key's fades and animation to the clipboard. */
void cbEffectCopyAnim(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    clip_fadein = editing_vfx->key[editing_key].fadein;
    clip_fadeout = editing_vfx->key[editing_key].fadeout;
    if (editing_vfx->key[editing_key].extra != NULL) {
        NuMemMove(&clip_extra, editing_vfx->key[editing_key].extra, sizeof(VFX_KEY_EXTRA_SPECIAL));
    }
    cbEffectKeyMenuCancel(menu);
}

/* Pastes the copied fades and animation onto the selected special key. */
void cbEffectPasteAnim(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    editing_vfx->key[editing_key].fadein = clip_fadein;
    editing_vfx->key[editing_key].fadeout = clip_fadeout;
    if (editing_vfx->key[editing_key].extra != NULL) {
        NuMemMove(editing_vfx->key[editing_key].extra, &clip_extra, sizeof(VFX_KEY_EXTRA_SPECIAL));
    }
    cbEffectKeyMenuCancel(menu);
}

/* The Rotate Special Obj popup: the object's rotation about each axis, at the start and end of the key. */
void cbEffectAnimateSpecialRotation(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;
    VFX_KEY_EXTRA_SPECIAL *extra;

    submenu = eduiMenuCreate(40, 20, 200, 400, menu->fnt, (eduimcb *)cbEffectKeyMenuCancel, "Rotate Special Obj");
    edui_last_item->text_alignment = 0;
    extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;
    if (submenu != NULL && extra != NULL) {
        eduiMenuAddItem(submenu,
                        eduiItemSliderCreate(0, &vfx_attr, 0, cbEffectSetRotXStart, -720.0f, 1440.0f, extra->rot_x_start, "Rot X from "));
        eduiItemSliderSetGranularity(edui_last_item, 1.0f);
        eduiMenuAddItem(submenu,
                        eduiItemSliderCreate(1, &vfx_attr, 0, cbEffectSetRotXEnd, -720.0f, 1440.0f, extra->rot_x_end, "Rot X to "));
        eduiItemSliderSetGranularity(edui_last_item, 1.0f);
        eduiMenuAddItem(submenu,
                        eduiItemSliderCreate(2, &vfx_attr, 0, cbEffectSetRotYStart, -720.0f, 1440.0f, extra->rot_y_start, "Rot Y from "));
        eduiItemSliderSetGranularity(edui_last_item, 1.0f);
        eduiMenuAddItem(submenu,
                        eduiItemSliderCreate(3, &vfx_attr, 0, cbEffectSetRotYEnd, -720.0f, 1440.0f, extra->rot_y_end, "Rot Y to "));
        eduiItemSliderSetGranularity(edui_last_item, 1.0f);
        eduiMenuAddItem(submenu,
                        eduiItemSliderCreate(4, &vfx_attr, 0, cbEffectSetRotZStart, -720.0f, 1440.0f, extra->rot_z_start, "Rot Z from "));
        eduiItemSliderSetGranularity(edui_last_item, 1.0f);
        eduiMenuAddItem(submenu,
                        eduiItemSliderCreate(5, &vfx_attr, 0, cbEffectSetRotZEnd, -720.0f, 1440.0f, extra->rot_z_end, "Rot Z to "));
        eduiItemSliderSetGranularity(edui_last_item, 1.0f);
        eduiMenuAttach(menu, submenu);
    }
}

/* The Move Special Obj popup. */
void cbEffectAnimateSpecialMovement(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;
    VFX_KEY_EXTRA_SPECIAL *extra;

    submenu = eduiMenuCreate(40, 20, 200, 400, menu->fnt, (eduimcb *)cbEffectKeyMenuCancel, "Move Special Obj");
    edui_last_item->text_alignment = 0;
    extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;
    if (submenu != NULL && extra != NULL) {
        eduiMenuAddItem(submenu,
                        eduiItemSliderCreate(0, &vfx_attr, 0, cbEffectSetMoveXStart, -10.0f, 20.0f, extra->move_x_start, "Move X from "));
        eduiItemSliderSetGranularity(edui_last_item, 0.01f);
        eduiMenuAddItem(submenu,
                        eduiItemSliderCreate(1, &vfx_attr, 0, cbEffectSetMoveXEnd, -10.0f, 20.0f, extra->move_x_end, "Move X to "));
        eduiItemSliderSetGranularity(edui_last_item, 0.01f);
        eduiMenuAddItem(submenu,
                        eduiItemSliderCreate(2, &vfx_attr, 0, cbEffectSetMoveYStart, -10.0f, 20.0f, extra->move_y_start, "Move Y from "));
        eduiItemSliderSetGranularity(edui_last_item, 0.01f);
        eduiMenuAddItem(submenu,
                        eduiItemSliderCreate(3, &vfx_attr, 0, cbEffectSetMoveYEnd, -10.0f, 20.0f, extra->move_y_end, "Move Y to "));
        eduiItemSliderSetGranularity(edui_last_item, 0.01f);
        eduiMenuAddItem(submenu,
                        eduiItemSliderCreate(4, &vfx_attr, 0, cbEffectSetMoveZStart, -10.0f, 20.0f, extra->move_z_start, "Move Z from "));
        eduiItemSliderSetGranularity(edui_last_item, 0.01f);
        eduiMenuAddItem(submenu,
                        eduiItemSliderCreate(5, &vfx_attr, 0, cbEffectSetMoveZEnd, -10.0f, 20.0f, extra->move_z_end, "Move Z to "));
        eduiItemSliderSetGranularity(edui_last_item, 0.01f);
        eduiMenuAttach(menu, submenu);
    }
}

/* The Scale Special Obj popup (per axis). */
void cbEffectAnimateSpecialScale(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;
    VFX_KEY_EXTRA_SPECIAL *extra;

    submenu = eduiMenuCreate(40, 20, 200, 400, menu->fnt, (eduimcb *)cbEffectKeyMenuCancel, "Scale Special Obj");
    edui_last_item->text_alignment = 0;
    extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;
    if (submenu != NULL && extra != NULL) {
        eduiMenuAddItem(
            submenu, eduiItemSliderCreate(0, &vfx_attr, 0, cbEffectSetScaleXStart, -10.0f, 20.0f, extra->scale_x_start, "Scale X from "));
        eduiItemSliderSetGranularity(edui_last_item, 0.01f);
        eduiMenuAddItem(submenu,
                        eduiItemSliderCreate(1, &vfx_attr, 0, cbEffectSetScaleXEnd, -10.0f, 20.0f, extra->scale_x_end, "Scale X to "));
        eduiItemSliderSetGranularity(edui_last_item, 0.01f);
        eduiMenuAddItem(
            submenu, eduiItemSliderCreate(2, &vfx_attr, 0, cbEffectSetScaleYStart, -10.0f, 20.0f, extra->scale_y_start, "Scale Y from "));
        eduiItemSliderSetGranularity(edui_last_item, 0.01f);
        eduiMenuAddItem(submenu,
                        eduiItemSliderCreate(3, &vfx_attr, 0, cbEffectSetScaleYEnd, -10.0f, 20.0f, extra->scale_y_end, "Scale Y to "));
        eduiItemSliderSetGranularity(edui_last_item, 0.01f);
        eduiMenuAddItem(
            submenu, eduiItemSliderCreate(4, &vfx_attr, 0, cbEffectSetScaleZStart, -10.0f, 20.0f, extra->scale_z_start, "Scale Z from "));
        eduiItemSliderSetGranularity(edui_last_item, 0.01f);
        eduiMenuAddItem(submenu,
                        eduiItemSliderCreate(5, &vfx_attr, 0, cbEffectSetScaleZEnd, -10.0f, 20.0f, extra->scale_z_end, "Scale Z to "));
        eduiItemSliderSetGranularity(edui_last_item, 0.01f);
        eduiMenuAttach(menu, submenu);
    }
}

/* The Animate Special Obj popup: copy and paste, the sub-popups, fades and the overall scale. */
void cbEffectAnimateSpecial(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;
    VFX_KEY_EXTRA_SPECIAL *extra;

    submenu = eduiMenuCreate(30, 10, 200, 400, menu->fnt, (eduimcb *)cbEffectKeyMenuCancel, "Animate Special Obj");
    edui_last_item->text_alignment = 0;
    extra = (VFX_KEY_EXTRA_SPECIAL *)editing_vfx->key[editing_key].extra;
    if (submenu != NULL && extra != NULL) {
        eduiMenuAddItem(submenu, eduiItemSelCreate(0, &vfx_attr, 0, 0, cbEffectCopyAnim, "Copy"));
        eduiMenuAddItem(submenu, eduiItemSelCreate(1, &vfx_attr, 0, 0, cbEffectPasteAnim, "Paste"));
        eduiMenuAddItem(submenu, eduiItemSelCreate(2, &vfx_attr, 0, 0, NULL, "-----"));
        eduiMenuAddItem(submenu, eduiItemSelCreate(3, &vfx_attr, 0, 0, cbEffectAnimateSpecialRotation, "Rotation"));
        eduiMenuAddItem(submenu, eduiItemSelCreate(4, &vfx_attr, 0, 0, cbEffectAnimateSpecialMovement, "Movement"));
        eduiMenuAddItem(submenu, eduiItemSelCreate(5, &vfx_attr, 0, 0, cbEffectAnimateSpecialScale, "Scale"));
        eduiMenuAddItem(submenu, eduiItemSliderCreate(6, &vfx_attr, 0, cbEffectChangeFadeIn, 0.0f, 10.0f,
                                                      editing_vfx->key[editing_key].fadein, "Fade in "));
        eduiItemSliderSetGranularity(edui_last_item, 0.05f);
        eduiMenuAddItem(submenu, eduiItemSliderCreate(7, &vfx_attr, 0, cbEffectChangeFadeOut, 0.0f, 10.0f,
                                                      editing_vfx->key[editing_key].fadeout, "Fade out "));
        eduiItemSliderSetGranularity(edui_last_item, 0.05f);
        eduiMenuAddItem(submenu,
                        eduiItemSliderCreate(8, &vfx_attr, 0, cbEffectSetScaleStart, 0.01f, 20.0f, extra->scale_start, "Scale from "));
        eduiItemSliderSetGranularity(edui_last_item, 0.01f);
        eduiMenuAddItem(submenu, eduiItemSliderCreate(9, &vfx_attr, 0, cbEffectSetScaleEnd, 0.01f, 20.0f, extra->scale_end, "Scale to "));
        eduiItemSliderSetGranularity(edui_last_item, 0.01f);
        eduiMenuAttach(menu, submenu);
    }
}

/* A parameter picked from the list: set the key's parameter pointer. */
void cbEffectPickParameter(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    char *nm;
    float *val;

    val = NULL;
    nm = NULL;
    if (vfx_data != NULL && vfx_data->GetParamInfo != NULL) {
        vfx_data->GetParamInfo(item->uval, &nm, &val);
        editing_vfx->key[editing_key].handle = (int)val;
        editing_vfx->key[editing_key].notfound = NULL;
        cbEffectKeyMenuCancel(menu);
    }
}

/* The Parameter item: a popup of the game's parameters. */
void cbEffectChangeParameter(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;
    char *nm;
    float *val;
    int i;

    submenu = eduiMenuCreate(30, 10, 200, 400, menu->fnt, (eduimcb *)cbEffectKeyMenuCancel, "Pick Parameter");
    edui_last_item->text_alignment = 0;
    nm = NULL;
    val = NULL;
    if (vfx_data != NULL && vfx_data->GetNumParams != NULL && vfx_data->GetParamInfo != NULL) {
        for (i = 0; i < vfx_data->GetNumParams(); i++) {
            nm = NULL;
            vfx_data->GetParamInfo(i, &nm, &val);
            if (nm != NULL) {
                eduiMenuAddItem(submenu, eduiItemSelCreate(i, &vfx_attr, 0, 0, cbEffectPickParameter, nm));
            }
        }
        if (vfx_data->GetNumParams() == 0) {
            eduiMenuAddItem(submenu, eduiItemSelCreate(0, &vfx_attr, 0, 0, NULL, "none"));
        }
        eduiMenuAttach(menu, submenu);
    }
}

/* Sets the selected key's parameter value from the slider. */
void cbEffectChangeParameterValue(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    editing_vfx->key[editing_key].parameter1 = ((EDUIITEM_SLIDER *)item)->actval;
}

/* The Volume slider's own callback in the original, folded by its linker into the one above.
 * Declared only, and aliased to it at link time, so the compiler still sees two functions
 * (it ends the shared tail of the slider calls at the callback) and both have one address. */
void cbEffectChangeVolume(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons);

/* A game function picked from the list. */
void cbEffectPickGameFunc(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    char *nm;
    vfxgamefunc *fn;

    fn = NULL;
    nm = NULL;
    if (vfx_data != NULL && vfx_data->GetGameFuncInfo != NULL) {
        vfx_data->GetGameFuncInfo(item->uval, &nm, &fn);
        editing_vfx->key[editing_key].handle = (int)fn;
        editing_vfx->key[editing_key].notfound = NULL;
        cbEffectKeyMenuCancel(menu);
    }
}

/* The Callback item: a popup of the game's functions. */
void cbEffectChangeGameFunc(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;
    char *nm;
    vfxgamefunc *fn;
    int i;

    submenu = eduiMenuCreate(30, 10, 200, 400, menu->fnt, (eduimcb *)cbEffectKeyMenuCancel, "Pick Game Function");
    edui_last_item->text_alignment = 0;
    nm = NULL;
    fn = NULL;
    if (vfx_data != NULL && vfx_data->GetNumGameFuncs != NULL && vfx_data->GetGameFuncInfo != NULL) {
        for (i = 0; i < vfx_data->GetNumGameFuncs(); i++) {
            nm = NULL;
            vfx_data->GetGameFuncInfo(i, &nm, &fn);
            if (nm != NULL) {
                eduiMenuAddItem(submenu, eduiItemSelCreate(i, &vfx_attr, 0, 0, cbEffectPickGameFunc, nm));
            }
        }
        if (vfx_data->GetNumGameFuncs() == 0) {
            eduiMenuAddItem(submenu, eduiItemSelCreate(0, &vfx_attr, 0, 0, NULL, "none"));
        }
        eduiMenuAttach(menu, submenu);
    }
}

static float particle_scale = 1.0f;

/* The Scale Factor slider of the particle scaling popup. */
void cbEffectChangeParticleScale(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    particle_scale = ((EDUIITEM_SLIDER *)item)->actval;
}

/* Scales the selected particle type by the factor, then closes the popup like a cancel. */
void cbEffectScaleParticle(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *parent;

    parent = NULL;
    if (editing_vfx != NULL && editing_key != -1 && editing_vfx->key[editing_key].type == VFX_PARTICLE) {
        particle_editor_open = 1;
        DebrisReScale(editing_vfx->key[editing_key].handle, particle_scale);
    }
    if (menu->parent != NULL) {
        parent = menu->parent;
        eduiMenuDetach(menu);
    }
    if (menu->OnCancel != NULL) {
        menu->OnCancel(menu, parent);
    }
}

/* The Scale Effect item: a popup with a scale factor for the selected particle. */
void cbEffectScaleParticleMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;

    if (editing_vfx != NULL && editing_key != -1 && editing_vfx->key[editing_key].type == VFX_PARTICLE) {
        submenu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, (eduimcb *)cbEdLevelDestroyOnSelect, "Scale Effect");
        if (submenu != NULL) {
            eduiMenuAddItem(submenu,
                            eduiItemSliderCreate(0, &edblack, 0, cbEffectChangeParticleScale, 0.1f, 9.9f, particle_scale, "Scale Factor"));
            eduiMenuAddItem(submenu, eduiItemSelCreate(1, &edblack, 0, 0, cbEffectScaleParticle, "Scale Effect"));
            eduiMenuAttach(menu, submenu);
            submenu->x = menu->x + 10;
            submenu->y = menu->y + 40;
        }
    }
}

/* Renames the VFX (the text box's entry). */
void cbEffectRename(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    int len;

    if (editing_vfx != NULL) {
        len = strlen(((EDUIITEM_TEXTPICK *)item)->buff);
        if (len != 0) {
            NuStrCpy(editing_vfx->name, ((EDUIITEM_TEXTPICK *)item)->buff);
        }
    }
}

static short tool_mode;

void EffectsEdDrawTimeline(void);

/* Draws the button hints. */
void EffectsEdDrawTooltips(void) {
    NuQFntPushPrintMode(2);
    NuQFntPushCoordinateSystem(1);
    NuQFntSet(vfx_qfont);
    NuQFntSetColour(vfx_qfont, 0x80808080);
    if (key_menu != NULL) {
        NuQFntPrintEx(vfx_qfont, 9920, 240, 1, "TRIANGLE - exit menu");
    } else {
        NuQFntPrintEx(vfx_qfont, 9920, 240, 1, "TRIANGLE - exit");
        NuQFntPrintEx(vfx_qfont, 9920, 440, 1, "SQUARE - edit menu");
        NuQFntPrintEx(vfx_qfont, 9920, 640, 1, "CIRCLE - preview");
        if (disable_level_draw) {
            NuQFntPrintEx(vfx_qfont, 320, 240, 0, "SELECT - show level");
        } else {
            NuQFntPrintEx(vfx_qfont, 320, 240, 0, "SELECT - hide level");
        }
        if (editing_key >= 0) {
            switch (tool_mode) {
                case 0:
                    NuQFntPrintEx(vfx_qfont, 320, 440, 0, "L1 - rotate");
                    NuQFntPrintEx(vfx_qfont, 320, 640, 0, "L2 - move");
                    break;
                case 1:
                    NuQFntPrintEx(vfx_qfont, 320, 440, 0, "D-PAD - scale");
                    NuQFntPrintEx(vfx_qfont, 9920, 840, 1, "R2 - depth");
                    break;
                case 2:
                    NuQFntPrintEx(vfx_qfont, 320, 440, 0, "D-PAD - 90 deg rot");
                    NuQFntPrintEx(vfx_qfont, 9920, 840, 1, "R2 - roll");
                    break;
            }
        }
    }
    NuQFntPopPrintMode();
    NuQFntPopCoordinateSystem();
}

/* A float's absolute value through its bits (an inlined helper in the original; name ours). */
static __inline float AbsF(float f) {
    int i = *(int *)&f & 0x7fffffff;
    float result = *(float *)&i;

    return result;
}

/* The key nearest to a time: its index (or -1), and its time through actualtime. */
int FindClosestKey(float targettime, float *actualtime) {
    int best = -1;
    float besttime = 0.0f;
    float prox = 99999.9f;
    float tdist;
    int k;

    for (k = 0; k < editing_vfx->key_count; k++) {
        tdist = AbsF(targettime - editing_vfx->key[k].time);
        if (tdist < prox) {
            besttime = editing_vfx->key[k].time;
            prox = tdist;
            best = k;
        }
    }
    if (actualtime != NULL) {
        *actualtime = besttime;
    }
    return best;
}

/* The first key after a time: its index (or -1), and its time through actualtime. */
int FindNextKey(float currenttime, float *actualtime) {
    int best = -1;
    float besttime = 0.0f;
    float prox = 99999.9f;
    float tdist;
    int k;

    for (k = 0; k < editing_vfx->key_count; k++) {
        tdist = editing_vfx->key[k].time - currenttime;
        if (tdist > 0.0f && tdist < prox) {
            besttime = editing_vfx->key[k].time;
            prox = tdist;
            best = k;
        }
    }
    if (actualtime != NULL) {
        *actualtime = besttime;
    }
    return best;
}

/* The last key before a time: its index (or -1), and its time through actualtime. */
int FindPreviousKey(float currenttime, float *actualtime) {
    int best = -1;
    float besttime = 0.0f;
    float prox = 99999.9f;
    float tdist;
    int k;

    for (k = 0; k < editing_vfx->key_count; k++) {
        tdist = currenttime - editing_vfx->key[k].time;
        if (tdist > 0.0f && tdist < prox) {
            besttime = editing_vfx->key[k].time;
            prox = tdist;
            best = k;
        }
    }
    if (actualtime != NULL) {
        *actualtime = besttime;
    }
    return best;
}

static short preview_vfx = -1;

static float preview_dist = 6.0f;

static NUANG spin_angle;

static _VUMTX testmtx;

/* A rotation about Y (VuMtx::SetRotateY on PC; name ours). */
static void VuMtxSetRotateY(NUMTX *m, NUANG a) {
    float cosx = NU_COS_LUT(a);
    float sinx = NU_SIN_LUT(a);

    m->_00 = cosx;
    m->_01 = 0.0f;
    m->_02 = -sinx;
    m->_03 = 0.0f;
    m->_10 = numtx_identity._10;
    m->_11 = numtx_identity._11;
    m->_12 = numtx_identity._12;
    m->_13 = numtx_identity._13;
    m->_20 = sinx;
    m->_21 = 0.0f;
    m->_22 = cosx;
    m->_23 = 0.0f;
    m->_30 = numtx_identity._30;
    m->_31 = numtx_identity._31;
    m->_32 = numtx_identity._32;
    m->_33 = numtx_identity._33;
}

static __inline void SetRotRow(float *r, float x, float y, float z, float w) {
    r[0] = x;
    r[1] = y;
    r[2] = z;
    r[3] = w;
}

/* A rotation about X (VuMtx::SetRotateX; the last column of the matrix stays as it was). */
static void VuMtxSetRotateX(NUMTX *m, NUANG a) {
    float cosx = NU_COS_LUT(a);
    float sinx = NU_SIN_LUT(a);

    m->_00 = 1.0f;
    m->_01 = 0.0f;
    m->_02 = 0.0f;
    SetRotRow(&m->_10, 0.0f, cosx, sinx, m->_13);
    SetRotRow(&m->_20, 0.0f, -sinx, cosx, m->_23);
}

/* A rotation about Y that leaves the last column and the translation alone. */
static void VuMtxSetRotateY2(NUMTX *m, NUANG a) {
    float cosx = NU_COS_LUT(a);
    float sinx = NU_SIN_LUT(a);

    m->_02 = -sinx;
    m->_00 = cosx;
    m->_01 = 0.0f;
    SetRotRow(&m->_10, 0.0f, 1.0f, 0.0f, m->_13);
    SetRotRow(&m->_20, sinx, 0.0f, cosx, m->_23);
}

/* out = a * b for the rotation and translation parts (VuMtx::Mult; the result goes through a
 * temporary, then NuMtxCopy). */
static void VuMtxMul(NUMTX *out, NUMTX *a, NUMTX *b) {
    _VUMTX r;

    r.m._00 = (a->_00 * b->_00) + (a->_01 * b->_10) + (a->_02 * b->_20);
    r.m._01 = (a->_00 * b->_01) + (a->_01 * b->_11) + (a->_02 * b->_21);
    r.m._02 = (a->_00 * b->_02) + (a->_01 * b->_12) + (a->_02 * b->_22);
    r.m._03 = 0.0f;
    r.m._10 = (a->_10 * b->_00) + (a->_11 * b->_10) + (a->_12 * b->_20);
    r.m._11 = (a->_10 * b->_01) + (a->_11 * b->_11) + (a->_12 * b->_21);
    r.m._12 = (a->_10 * b->_02) + (a->_11 * b->_12) + (a->_12 * b->_22);
    r.m._13 = 0.0f;
    r.m._20 = (a->_20 * b->_00) + (a->_21 * b->_10) + (a->_22 * b->_20);
    r.m._21 = (a->_20 * b->_01) + (a->_21 * b->_11) + (a->_22 * b->_21);
    r.m._22 = (a->_20 * b->_02) + (a->_21 * b->_12) + (a->_22 * b->_22);
    r.m._23 = 0.0f;
    r.m._30 = (a->_30 * b->_00) + (a->_31 * b->_10) + (a->_32 * b->_20) + b->_30;
    r.m._31 = (a->_30 * b->_01) + (a->_31 * b->_11) + (a->_32 * b->_21) + b->_31;
    r.m._32 = (a->_30 * b->_02) + (a->_31 * b->_12) + (a->_32 * b->_22) + b->_32;
    r.m._33 = 1.0f;
    NuMtxCopy(out, &r.m);
}

/* Draws the timeline panel: the keys as bars (stacked where several share a time), the
 * selected key's description, the time cursor, and the test matrix and selected key's matrix
 * as a cross and a cube. */
void EffectsEdDrawTimeline(void) {
    char *keyname;
    int matching;
    _VUVEC pos;
    char text[128];
    int bgcol;
    int curscol;
    int linecol;
    int edgecol;
    int k;
    int placement;
    int t;
    int col;
    int rand;
    char cut[256];
    _VUMTX mtx;
    VFX_KEY *key; /* unused, but it changes the code: 99.86% with it, 99.72% without */
    int HBX;
    float timeline_pos;

    bgcol = 0x60180000;
    curscol = -1;
    linecol = 0xffff0000;
    edgecol = 0xff800000;
    if (tool_mode != 0) {
        linecol = 0xff400000;
        bgcol = 0x60100000;
        curscol = 0xff404040;
        edgecol = linecol;
    }
    NuRndrRect2di(0xa0, 0x960, 0x26c0, 0x410, bgcol, numtl_vfx_alpha);
    NuRndrLineRect2di(0xa0, 0x960, 0x26c0, 0x410, edgecol, numtl_defaultmtl2d);
    NuQFntPushPrintMode(2);
    NuQFntPushCoordinateSystem(NUQFNT_CSMODE_PS2);
    NuQFntSet(vfx_qfont);
    NuQFntSetColour(vfx_qfont, 0x80808080);
    if (editing_vfx == NULL) {
        NuQFntPrintEx(vfx_qfont, 0xa0, 0xa00, 0, "No VFX Selected");
    } else {
        placement = 0;
        rand = NuRand(&nurand);
        switch (tool_mode) {
            case 2:
                sprintf(text, "Edit key ROTATION (L1+R1 to reset)");
                break;
            case 1:
                sprintf(text, "Edit key POSITION (L1+R1 to reset)");
                break;
            case 0:
                sprintf(text, "Editing \"%s\"", editing_vfx->name);
                break;
        }
        NuQFntPrintEx(vfx_qfont, 0xa0, 0xa00, 0, text);
        NuQFntPrintEx(vfx_qfont, 0x26c0, 0xa00, 1, "Seconds");
        NuRndrLineRect2di(0x140, 0xaa0, 0x2580, 0x10, linecol, numtl_defaultmtl2d);
        NuQFntSet(vfx_qfont);
        if (tool_mode == 0) {
            NuQFntPrintEx(vfx_qfont, 0x140, 0xaa0, 0, "0.0");
            sprintf(text, "%.02f", timeline_zoom);
            NuQFntPrintEx(vfx_qfont, 0x26c0, 0xaa0, 1, text);
        }
        k = 0;
        if (k < editing_vfx->key_count) {
            do {
                if (editing_vfx->key[k].time < timeline_zoom) {
                    matching = 0;
                    for (t = 0; t < editing_vfx->key_count; t++) {
                        if (t == k) {
                            placement = matching;
                        }
                        if (editing_vfx->key[t].time != editing_vfx->key[k].time) {
                            continue;
                        }
                        matching++;
                    }
                    if (k == editing_key) {
                        col = rand;
                    } else if (tool_mode != 0) {
                        col = curscol;
                    } else {
                        col = type_col[editing_vfx->key[k].type];
                    }
                    timeline_pos = editing_vfx->key[k].time / timeline_zoom;
                    if ((editing_vfx->key[k].flags & VFX_KEY_FLAG_HIDE) == 0 && editing_vfx->key[k].notfound == NULL) {
                        HBX = (20 - (int)(timeline_pos * -600.0f)) * 16;
                        NuRndrRect2di(HBX, placement * 0x60 + 0xaf0, 0xa0, 0x50, col, numtl_defaultmtl2d);
                    } else {
                        HBX = (20 - (int)(timeline_pos * -600.0f)) * 16;
                        NuRndrLineRect2di(HBX, placement * 0x60 + 0xaf0, 0xa0, 0x50, col, numtl_defaultmtl2d);
                    }
                    NuRndrLineRect2di(HBX, 0xaa0, 0, 0x50, col, numtl_defaultmtl2d);
                }
                k++;
            } while (k < editing_vfx->key_count);
        }
        NuQFntSet(vfx_qfont);
        if (editing_key >= 0) {
            if (tool_mode != 0) {
                col = curscol;
            } else {
                col = type_col[editing_vfx->key[editing_key].type];
            }
            NuQFntSetColour(vfx_qfont, col);
            switch (editing_vfx->key[editing_key].type) {
                case VFX_PARTICLE:
                    sprintf(text, "Key %d: Particle \"%s\" x%d", editing_key, VFX_GetKeyName(&editing_vfx->key[editing_key]),
                            (int)editing_vfx->key[editing_key].parameter1);
                    break;
                case VFX_PART:
                    sprintf(text, "Key %d: PART \"%s\" x%d", editing_key, VFX_GetKeyName(&editing_vfx->key[editing_key]),
                            (int)editing_vfx->key[editing_key].parameter1);
                    break;
                case VFX_CUTSCENE:
                    if (VFX_GetKeyName(&editing_vfx->key[editing_key]) == NULL) {
                        NuStrCpy(cut, "missing\\");
                        NuStrCat(cut, FindCutSceneNameById(editing_vfx->key[editing_key].CutId));
                        k = editing_key;
                        sprintf(text, "Key %d: Cutscene \"%s\" Rate = %d", k, cut, (int)editing_vfx->key[editing_key].parameter1);
                    } else {
                        sprintf(text, "Key %d: Cutscene \"%s\" Rate = %d", editing_key, VFX_GetKeyName(&editing_vfx->key[editing_key]),
                                (int)editing_vfx->key[editing_key].parameter1);
                    }
                    break;
                case VFX_SPECIAL:
                    sprintf(text, "Key %d: Special \"%s\" Duration = %0.2f", editing_key, VFX_GetKeyName(&editing_vfx->key[editing_key]),
                            editing_vfx->key[editing_key].parameter1);
                    break;
                case VFX_SFX:
                    sprintf(text, "Key %d: SFX \"%s\" Vol = %.02f", editing_key, VFX_GetKeyName(&editing_vfx->key[editing_key]),
                            editing_vfx->key[editing_key].parameter1);
                    break;
                case VFX_VFX:
                    keyname = VFX_GetKeyName(&editing_vfx->key[editing_key]);
                    sprintf(text, "Key %d: VFX \"%s\"", editing_key, keyname);
                    break;
                case VFX_PARAM:
                    sprintf(text, "Key %d: Param \"%s\" = %.02f", editing_key, VFX_GetKeyName(&editing_vfx->key[editing_key]),
                            editing_vfx->key[editing_key].parameter1);
                    break;
                case VFX_CALLBACK:
                    sprintf(text, "Key %d: Callback \"%s\" = %.02f", editing_key, VFX_GetKeyName(&editing_vfx->key[editing_key]),
                            editing_vfx->key[editing_key].parameter1);
                    break;
            }
            if (editing_vfx->key[editing_key].notfound != NULL) {
                NuStrCat(text, " (MISSING!)");
                if (rand % 2 != 0) {
                    NuQFntSetColour(vfx_qfont, 0x80000080);
                }
            }
            NuQFntPrintEx(vfx_qfont, 0x280, 0xd70, 0, text);
        }
        NuQFntSetColour(vfx_qfont, 0x80808080);
        if (tool_mode == 0) {
            sprintf(text, "%.02f", timeline_time);
            NuQFntPrintEx(vfx_qfont, (20 - (int)(timeline_time / timeline_zoom * -600.0f)) * 16, 0xaa0, 0, text);
        }
        NuRndrLineRect2di((20 - (int)(timeline_time / timeline_zoom * -600.0f)) * 16, 0xaa0, 0, 0x230, curscol, numtl_defaultmtl2d);
        pos.x = testmtx.m._30;
        pos.y = testmtx.m._31;
        pos.z = testmtx.m._32;
        pos.w = testmtx.m._33;
        EdDrawCross(&pos, 1.5f, 0x80808080);
        if (editing_key >= 0) {
            int *d = (int *)&mtx.m;
            int *s = (int *)&editing_vfx->key[editing_key].mtx;
            d[0] = s[0];
            d[1] = s[1];
            d[2] = s[2];
            d[3] = s[3];
            d[4] = s[4];
            d[5] = s[5];
            d[6] = s[6];
            d[7] = s[7];
            d[8] = s[8];
            d[9] = s[9];
            d[10] = s[10];
            d[11] = s[11];
            d[12] = s[12];
            d[13] = s[13];
            d[14] = s[14];
            d[15] = s[15];
            VuMtxMul(&mtx.m, &mtx.m, &testmtx.m);
            pos.x = mtx.m._30;
            pos.y = mtx.m._31;
            pos.z = mtx.m._32;
            pos.w = mtx.m._33;
            if (tool_mode == 1) {
                col = rand;
            } else {
                col = type_col[editing_vfx->key[editing_key].type];
            }
            EdDrawCross(&pos, 0.5f, col);
            if (tool_mode == 2) {
                col = rand;
            } else {
                col = type_col[editing_vfx->key[editing_key].type];
            }
            EdDrawCube(&mtx, 0.5f, col);
        } else {
            EdDrawCube(&testmtx, 0.5f, 0x80808080);
        }
    }
    NuQFntPopPrintMode();
    NuQFntPopCoordinateSystem();
}

/* The vector steps of EdEffectsUpdateTestMtx, expanded in place there (names ours). */
static __inline void GetForwardInl(_VUVEC *v, NUMTX *m) {
    v->x = m->_20;
    v->y = m->_21;
    v->z = m->_22;
}

static __inline void ScaleVecInl(_VUVEC *d, _VUVEC *s, float f) {
    d->x = f * s->x;
    d->y = f * s->y;
    d->z = f * s->z;
}

static __inline void GetPositionInl(_VUVEC *v, NUMTX *m) {
    v->x = m->_30;
    v->y = m->_31;
    v->z = m->_32;
}

static __inline void AddVecInl(_VUVEC *d, _VUVEC *a, _VUVEC *b) {
    d->x = a->x + b->x;
    d->y = a->y + b->y;
    d->z = a->z + b->z;
}

/* Puts the preview VFX's matrix in front of the camera (spinning if asked). */
void EdEffectsUpdateTestMtx(void) {
    _VUVEC forward;
    _VUVEC forward_scaled;
    _VUVEC campos;

    NuMtxCopy(&testmtx.m, &numtx_identity);
    if (spin_preview != 0) {
        spin_angle += 364;
        VuMtxSetRotateY(&testmtx.m, spin_angle);
    }
    GetForwardInl(&forward, &global_camera.mtx);
    ScaleVecInl(&forward_scaled, &forward, preview_dist);
    GetPositionInl(&campos, &global_camera.mtx);
    AddVecInl((_VUVEC *)&testmtx.m._30, &campos, &forward_scaled);
    testmtx.m._33 = 1.0f;
    if (preview_vfx >= 0) {
        VFX_UpdateMtx(preview_vfx, &testmtx.m);
    }
}

/* The Preview dist slider. */
void cbEffectChangePreviewDist(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    preview_dist = ((EDUIITEM_SLIDER *)item)->actval;
    EdEffectsUpdateTestMtx();
}

/* Adds a key of the item's type at the timeline's current time and selects it. */
void cbEffectCreateKey(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_KEY_EXTRA_SPECIAL *extra;

    if (editing_vfx != NULL && editing_vfx->key_count < 32) {
        editing_vfx->key[editing_vfx->key_count].type = item->uval;
        editing_vfx->key[editing_vfx->key_count].handle = 0;
        editing_vfx->key[editing_vfx->key_count].time = timeline_time;
        NuMtxCopy(&editing_vfx->key[editing_vfx->key_count].mtx, &numtx_identity);
        switch (item->uval) {
            case VFX_PARTICLE:
                editing_vfx->key[editing_vfx->key_count].priority = 30000;
                editing_vfx->key[editing_vfx->key_count].parameter1 = 1.0f;
            case VFX_SPECIAL:
                editing_vfx->key[editing_vfx->key_count].alpha = 1.0f;
                editing_vfx->key[editing_vfx->key_count].parameter1 = 1.0f;
                extra = &vfx_data->VFXExtraSpecials[vfx_data->VFXExtraSpecialCount++];
                if (vfx_data->VFXExtraSpecialCount > 350) {
                    extra = NULL;
                    vfx_data->VFXExtraSpecialCount--;
                }
                editing_vfx->key[editing_vfx->key_count].extra = extra;
                if (extra != NULL) {
                    extra->scale_end = 1.0f;
                    extra->scale_start = 1.0f;
                    extra->scale_x_end = 1.0f;
                    extra->scale_x_start = 1.0f;
                    extra->scale_y_end = 1.0f;
                    extra->scale_y_start = 1.0f;
                    extra->scale_z_end = 1.0f;
                    extra->scale_z_start = 1.0f;
                }
                break;
            case VFX_CUTSCENE:
                editing_vfx->key[editing_vfx->key_count].alpha = 1.0f;
                editing_vfx->key[editing_vfx->key_count].parameter1 = 30.0f;
                break;
            default:
                editing_vfx->key[editing_vfx->key_count].alpha = 1.0f;
                editing_vfx->key[editing_vfx->key_count].parameter1 = 1.0f;
                break;
        }
        editing_key = editing_vfx->key_count;
        editing_vfx->key_count++;
        key_menu = NULL;
    }
    cbEffectKeyMenuCancel(menu);
}

/* The Add key item: a popup of the key types. */
void cbEffectCreateKeyMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;

    submenu = eduiMenuCreate(30, 130, 200, 400, menu->fnt, (eduimcb *)cbEffectKeyMenuCancel, "Key type");
    edui_last_item->text_alignment = 2;
    if (submenu != NULL) {
        eduiMenuAddItem(submenu, eduiItemSelCreate(0, &vfx_attr, 0, 0, cbEffectCreateKey, "Particle key"));
        eduiMenuAddItem(submenu, eduiItemSelCreate(1, &vfx_attr, 0, 0, cbEffectCreateKey, "PART key"));
        eduiMenuAddItem(submenu, eduiItemSelCreate(2, &vfx_attr, 0, 0, cbEffectCreateKey, "SFX key"));
        eduiMenuAddItem(submenu, eduiItemSelCreate(3, &vfx_attr, 0, 0, cbEffectCreateKey, "VFX key"));
        eduiMenuAddItem(submenu, eduiItemSelCreate(4, &vfx_attr, 0, 0, cbEffectCreateKey, "Cutscene key"));
        eduiMenuAddItem(submenu, eduiItemSelCreate(5, &vfx_attr, 0, 0, cbEffectCreateKey, "Special Obj key"));
        eduiMenuAddItem(submenu, eduiItemSelCreate(6, &vfx_attr, 0, 0, cbEffectCreateKey, "Parameter key"));
        eduiMenuAddItem(submenu, eduiItemSelCreate(7, &vfx_attr, 0, 0, cbEffectCreateKey, "Callback key"));
        eduiMenuAttach(menu, submenu);
    }
}

/* The Adjust preview pos item: a popup with the preview distance and a spin switch. */
void cbEffectAdjustPreviewMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;

    submenu = eduiMenuCreate(40, 130, 250, 200, menu->fnt, (eduimcb *)cbEffectKeyMenuCancel, "Adjust preview pos");
    edui_last_item->text_alignment = 2;
    if (submenu != NULL) {
        eduiMenuAddItem(submenu,
                        eduiItemSliderCreate(0, &vfx_attr, 0, cbEffectChangePreviewDist, 5.0f, 50.0f, preview_dist, "Preview dist "));
        eduiMenuAddItem(submenu, eduiItemToggleCreate(0, &vfx_attr, spin_preview, 1, (eduicb *)cbEffectToggleSpin, "Spin preview"));
        eduiMenuAttach(menu, submenu);
    }
}

/* Draws the editor: the tooltips and timeline, and the key menu (or the main menu while no VFX is open). */
void EdEffectsDraw(void) {
    if (editing_vfx_timeline) {
        EffectsEdDrawTooltips();
        EffectsEdDrawTimeline();
        if (key_menu != NULL) {
            eduiMenuRender(key_menu);
        }
    } else if (vfx_ed_parent != NULL) {
        eduiMenuRender(vfx_ed_parent);
    }
}

/* Leaves the editor: stops the preview VFX. */
void EdEffectsExit(void) {
    if (vfx_data->ExitEd != NULL) {
        vfx_data->ExitEd();
    }
    disable_level_draw = 0;
    if (preview_vfx >= 0) {
        VFX_Release(preview_vfx);
        preview_vfx = -1;
    }
}

/* Builds the key menu for the selected key: rename, preview, create/copy/paste/delete, and
 * the settings of its type. */
void CreateKeyMenu(void) {
    EDUIMENU *submenu;

    submenu = eduiMenuCreate(30, 20, 250, 400, ed_fnt, (eduimcb *)cbEffectKeyMenuCancel, "Edit key");
    edui_last_item->text_alignment = 2;
    if (submenu != NULL) {
        eduiMenuAddItem(submenu, eduiItemTextPickCreate(0, &vfx_attr, cbEffectRename, "Rename "));
        NuStrCpy(((EDUIITEM_TEXTPICK *)edui_last_item)->buff, editing_vfx->name);
        ((EDUIITEM_TEXTPICK *)edui_last_item)->maxlen = 31;
        eduiMenuAddItem(submenu, eduiItemSelCreate(0, &vfx_attr, 0, 0, cbEffectAdjustPreviewMenu, "Adjust preview pos"));
        eduiMenuAddItem(submenu, eduiItemSelCreate(1, &vfx_attr, 0, 0, cbEffectCreateKeyMenu, "Create new key"));
        eduiMenuAddItem(submenu, eduiItemSelCreate(2, &vfx_attr, 0, 0, cbEffectPasteKey, "Paste copied key"));
        if (editing_key >= 0) {
            eduiMenuAddItem(submenu, eduiItemSelCreate(3, &vfx_attr, 0, 0, cbEffectCopyKey, "Copy selected key"));
            eduiMenuAddItem(submenu, eduiItemSelCreate(4, &vfx_attr, 0, 0, cbEffectDeleteMenu, "Delete selected key"));
            eduiMenuAddItem(submenu, eduiItemCheckCreate(5, &vfx_attr, (editing_vfx->key[editing_key].flags & VFX_KEY_FLAG_FACEON) > 0, 1,
                                                         cbEffectToggleFaceOn, "Faceon this key"));
            eduiMenuAddItem(submenu, eduiItemCheckCreate(6, &vfx_attr, (editing_vfx->key[editing_key].flags & VFX_KEY_FLAG_HIDE) > 0, 2,
                                                         cbEffectToggleHide, "Hide this key"));
            switch (editing_vfx->key[editing_key].type) {
                case VFX_PARTICLE:
                    eduiMenuAddItem(submenu, eduiItemSelCreate(7, &vfx_attr, 0, 0, cbEffectPickParticle, "Change particle"));
                    eduiMenuAddItem(submenu, eduiItemSelCreate(8, &vfx_attr, 0, 0, cbEffectScaleParticleMenu, "Scale particle"));
                    eduiMenuAddItem(submenu, eduiItemSliderCreate(9, &vfx_attr, 0, cbEffectChangeParameterValue, 0.0f, 20.0f,
                                                                  editing_vfx->key[editing_key].parameter1, "Shots "));
                    eduiItemSliderSetGranularity(edui_last_item, 1.0f);
                    eduiMenuAddItem(submenu, eduiItemSliderCreate(10, &vfx_attr, 0, cbEffectChangePriority, 0.0f, 60000.0f,
                                                                  (float)editing_vfx->key[editing_key].priority, "Priority "));
                    eduiItemSliderSetGranularity(edui_last_item, 100.0f);
                    break;
                case VFX_PART:
                    eduiMenuAddItem(submenu, eduiItemSelCreate(7, &vfx_attr, 0, 0, cbEffectPickPART, "Change PART"));
                    eduiMenuAddItem(submenu, eduiItemSliderCreate(8, &vfx_attr, 0, cbEffectChangeParameterValue, 0.0f, 20.0f,
                                                                  editing_vfx->key[editing_key].parameter1, "Shots "));
                    eduiItemSliderSetGranularity(edui_last_item, 1.0f);
                    break;
                case VFX_SFX:
                    eduiMenuAddItem(submenu, eduiItemSelCreate(7, &vfx_attr, 0, 0, cbEffectPickSfx, "Change SFX"));
                    eduiMenuAddItem(submenu, eduiItemSliderCreate(8, &vfx_attr, 0, cbEffectChangeVolume, 0.0f, 1.0f,
                                                                  editing_vfx->key[editing_key].parameter1, "Volume "));
                    break;
                case VFX_VFX:
                    eduiMenuAddItem(submenu, eduiItemSelCreate(7, &vfx_attr, 0, 0, cbEffectPickVFX, "Change VFX"));
                    break;
                case VFX_CUTSCENE:
                    eduiMenuAddItem(submenu, eduiItemSelCreate(7, &vfx_attr, 0, 0, cbEffectChangeCutscene, "Change cutscene"));
                    eduiMenuAddItem(submenu, eduiItemSliderCreate(8, &vfx_attr, 0, cbEffectChangeParameterValue, 0.0f, 120.0f,
                                                                  editing_vfx->key[editing_key].parameter1, "Rate "));
                    eduiItemSliderSetGranularity(edui_last_item, 1.0f);
                    eduiMenuAddItem(submenu,
                                    eduiItemCheckCreate(9, &vfx_attr, (editing_vfx->key[editing_key].flags & VFX_KEY_FLAG_BACKWARDS) > 0, 3,
                                                        cbEffectToggleBackwards, "Play backwards"));
                    eduiMenuAddItem(submenu, eduiItemSliderCreate(10, &vfx_attr, 0, cbEffectChangeAlpha, 0.0f, 1.0f,
                                                                  editing_vfx->key[editing_key].alpha, "Alpha "));
                    eduiItemSliderSetGranularity(edui_last_item, 0.01f);
                    eduiMenuAddItem(submenu, eduiItemSliderCreate(11, &vfx_attr, 0, cbEffectChangeFadeIn, 0.0f, 10.0f,
                                                                  editing_vfx->key[editing_key].fadein, "Fade in "));
                    eduiItemSliderSetGranularity(edui_last_item, 0.1f);
                    eduiMenuAddItem(submenu, eduiItemSliderCreate(12, &vfx_attr, 0, cbEffectChangeFadeOut, 0.0f, 10.0f,
                                                                  editing_vfx->key[editing_key].fadeout, "Fade out "));
                    eduiItemSliderSetGranularity(edui_last_item, 0.1f);
                    break;
                case VFX_SPECIAL:
                    eduiMenuAddItem(submenu, eduiItemSelCreate(7, &vfx_attr, 0, 0, cbEffectChangeSpecial, "Change special obj"));
                    eduiMenuAddItem(submenu, eduiItemSelCreate(8, &vfx_attr, 0, 0, cbEffectAnimateSpecial, "Animate special obj"));
                    eduiMenuAddItem(submenu, eduiItemSliderCreate(9, &vfx_attr, 0, cbEffectChangeAlpha, 0.0f, 1.0f,
                                                                  editing_vfx->key[editing_key].alpha, "Alpha "));
                    eduiItemSliderSetGranularity(edui_last_item, 0.01f);
                    eduiMenuAddItem(submenu, eduiItemSliderCreate(10, &vfx_attr, 0, cbEffectChangeParameterValue, 0.0f, 100.0f,
                                                                  editing_vfx->key[editing_key].parameter1, "Duration "));
                    eduiItemSliderSetGranularity(edui_last_item, 0.1f);
                    break;
                case VFX_PARAM:
                    eduiMenuAddItem(submenu, eduiItemSelCreate(7, &vfx_attr, 0, 0, cbEffectChangeParameter, "Change parameter"));
                    eduiMenuAddItem(submenu, eduiItemSliderCreate(8, &vfx_attr, 0, cbEffectChangeParameterValue, 0.0f, 1.0f,
                                                                  editing_vfx->key[editing_key].parameter1, "Value "));
                    break;
                case VFX_CALLBACK:
                    eduiMenuAddItem(submenu, eduiItemSelCreate(7, &vfx_attr, 0, 0, cbEffectChangeGameFunc, "Change callback"));
                    eduiMenuAddItem(submenu, eduiItemSliderCreate(8, &vfx_attr, 0, cbEffectChangeParameterValue, 0.0f, 1.0f,
                                                                  editing_vfx->key[editing_key].parameter1, "Value "));
                    break;
            }
        }
    }
    key_menu = submenu;
}

/* The VuVec and VuMtx methods this uses are C++ (thiscall) and out of line (VuVec.h,
 * creature.cpp, creaturemgr.cpp); a __fastcall declaration with a spare second argument
 * puts `this` in ecx and the rest on the stack, as they take them. */
float __fastcall VuVecMagnitude(_VUVEC *self, int unused);
_VUVEC *__fastcall VuVecScale(_VUVEC *self, int unused, _VUVEC *result, float s);
void __fastcall VuVecAddAssign(_VUVEC *self, int unused, _VUVEC *b);
void __fastcall VuVecSubAssign(_VUVEC *self, int unused, _VUVEC *b);
void __fastcall VuMtxMulAssign(NUMTX *self, int unused, NUMTX *b);

/* (0, 0, 0, 1): the translation a key's matrix is given while it is scaled or rotated. */
_VUVEC vec_origin = {{0.0f, 0.0f, 0.0f, 1.0f}};

/* Which of the keys sharing the selected one's time is selected (the d-pad steps through
 * them). */
static short key_cycle;

/* Reads the pad for the timeline editor. Left stick: moves the time cursor (or, with a key
 * selected and a tool held, moves or turns the key); Square/Circle (1, 4 held) pick the
 * position and rotation tools; the d-pad and shoulder buttons step through keys, zoom and
 * turn the key by 90 degrees. paddata bits: 1 and 4 tool buttons, 2 and 8 modifiers; 0x40
 * grab the key to the cursor. */
void EffectsEdProcessTimeline(NUPAD *pad) {
    int x_move;
    int y_move;
    float current_key_time;
    int matching;
    int testing;
    int best;
    int k;
    int cnt;
    float actualtime;
    VFX_KEY *key;
    float t;
    _VUMTX axes;
    _VUVEC stored;
    float targettime;
    VFX_DESC *vfx;
    short ek;
    int ki;

    x_move = pad->l_alg_x - 0x80;
    if (abs(x_move) < 0x20) {
        x_move = 0;
    }
    y_move = pad->l_alg_y - 0x80;
    if (abs(y_move) < 0x20) {
        y_move = 0;
    }
    vfx = editing_vfx;
    ki = editing_key;
    ek = (short)ki;
    current_key_time = -1.0f;
    tool_mode = 0;
    if (ek >= 0) {
        if ((pad->paddata & 1) != 0 && (pad->paddata_db & 1) == 0) {
            tool_mode = 1;
        } else if ((pad->paddata & 4) != 0 && (pad->paddata_db & 4) == 0) {
            tool_mode = 2;
        }
        current_key_time = editing_vfx->key[ki].time;
    }
    if (tool_mode == 0) {
        timeline_time = (float)x_move * timeline_zoom * 0.0001f + timeline_time;
        if (timeline_time < 0.0f) {
            timeline_time = 0.0f;
        }
        targettime = vfx->duration + 5.0f;
        if (timeline_time > targettime) {
            timeline_time = targettime;
        }
        if (timeline_time > timeline_zoom) {
            timeline_zoom = timeline_time;
        }
        if (!((pad->paddata_db & 0x40) == 0 && (pad->paddata_db & 0x4000) == 0)) {
            actualtime = 0.0f;
            k = FindClosestKey(timeline_time, &actualtime);
            matching = 0;
            for (testing = 0; testing < vfx->key_count; testing++) {
                if (vfx->key[testing].time == actualtime) {
                    matching++;
                }
            }
            if (actualtime == current_key_time) {
                key_cycle++;
            }
            if (!(key_cycle < matching)) {
                key_cycle = 0;
                cnt = 0;
            } else {
                if (key_cycle < 0) {
                    key_cycle = (short)(matching - 1);
                }
                cnt = 0;
            }
            best = k;
            for (testing = 0; testing < vfx->key_count; testing++) {
                if (vfx->key[testing].time == actualtime) {
                    if (cnt == key_cycle) {
                        best = testing;
                        break;
                    }
                    cnt++;
                }
            }
            editing_key = (short)best;
            if (0 <= best) {
                timeline_time = vfx->key[best].time;
            }
        } else {
            if ((pad->paddata_db & 0x1000) != 0) {
                actualtime = 0.0f;
                k = FindClosestKey(timeline_time, &actualtime);
                matching = 0;
                for (testing = 0; testing < vfx->key_count; testing++) {
                    if (vfx->key[testing].time == actualtime) {
                        matching++;
                    }
                }
                if (actualtime == current_key_time) {
                    key_cycle--;
                }
                if (!(key_cycle < matching)) {
                    key_cycle = 0;
                    cnt = 0;
                } else {
                    if (key_cycle < 0) {
                        key_cycle = (short)(matching - 1);
                    }
                    cnt = 0;
                }
                best = k;
                for (testing = 0; testing < vfx->key_count; testing++) {
                    if (vfx->key[testing].time == actualtime) {
                        if (cnt == key_cycle) {
                            best = testing;
                            break;
                        }
                        cnt++;
                    }
                }
                editing_key = (short)best;
                if (best >= 0) {
                    timeline_time = vfx->key[best].time;
                }
            } else if (ek >= 0) {
                if ((pad->paddata_db & 0x8000) != 0) {
                    k = FindPreviousKey(current_key_time, &current_key_time);
                    if (k >= 0) {
                        editing_key = (short)k;
                        key_cycle = 0;
                        timeline_time = vfx->key[k].time;
                    }
                } else if ((pad->paddata_db & 0x2000) != 0) {
                    k = FindNextKey(current_key_time, &current_key_time);
                    if (k >= 0) {
                        editing_key = (short)k;
                        timeline_time = vfx->key[k].time;
                        key_cycle = 0;
                    }
                } else if ((pad->paddata & 0x40) != 0) {
                    editing_vfx->key[ki].time = timeline_time;
                    if (timeline_time > editing_vfx->duration) {
                        editing_vfx->duration = timeline_time;
                    }
                }
            }
        }
        if ((pad->paddata & 2) != 0 && timeline_zoom > 0.1f) {
            timeline_zoom = timeline_zoom - 0.01f * timeline_zoom;
        }
        if ((pad->paddata & 8) != 0 && timeline_zoom < 120.0f) {
            timeline_zoom = timeline_zoom * 1.01f;
        }
    } else {
        key = &editing_vfx->key[ki];
        if (tool_mode == 1) {
            stored = *(_VUVEC *)&key->mtx._30;
            if ((pad->paddata & 4) != 0 && (pad->paddata & 8) != 0) {
                *(_VUVEC *)&key->mtx._30 = vec_origin;
            } else if ((pad->paddata & 0x1000) != 0) {
                *(_VUVEC *)&key->mtx._30 = vec_origin;
                VuMtxMulAssign(&editing_vfx->key[ki].mtx, 0, &Scale_up.m);
                *(_VUVEC *)&editing_vfx->key[ki].mtx._30 = stored;
            } else if ((pad->paddata & 0x4000) != 0) {
                *(_VUVEC *)&key->mtx._30 = vec_origin;
                VuMtxMulAssign(&editing_vfx->key[ki].mtx, 0, &Scale_down.m);
                ((_VUVEC *)&editing_vfx->key[ki].mtx._30)->x = stored.x;
                ((_VUVEC *)&editing_vfx->key[ki].mtx._30)->z = stored.z;
                ((_VUVEC *)&editing_vfx->key[ki].mtx._30)->y = stored.y;
            } else {
                {
                    _VUVEC *sel;
                    _VUVEC *dst;
                    _VUVEC moved;

                    axes.v[0] = local_VFX_axes_x;
                    axes.v[1] = v010;
                    axes.v[2] = local_VFX_axes_z;
                    dst = (_VUVEC *)&editing_vfx->key[ki].mtx._30;
                    sel = &axes.v[1];
                    if ((pad->paddata & 2) != 0) {
                        sel = &axes.v[2];
                    }
                    VuVecSubAssign(dst, 0, VuVecScale(sel, 0, &moved, (float)y_move * 0.0005f));
                    dst = (_VUVEC *)&editing_vfx->key[ki].mtx._30;
                    VuVecAddAssign(dst, 0, VuVecScale(&axes.v[0], 0, &moved, (float)x_move * 0.0005f));
                }
            }
        } else if (tool_mode == 2) {
            stored = *(_VUVEC *)&key->mtx._30;
            *(_VUVEC *)&key->mtx._30 = vec_origin;
            if (((pad->paddata_db & 4) != 0 && (pad->paddata & 8) != 0) || ((pad->paddata & 4) != 0 && (pad->paddata_db & 8) != 0)) {
                _VUVEC row;

                row = *(_VUVEC *)&editing_vfx->key[ki].mtx;
                t = NuFloor(VuVecMagnitude(&row, 0) * 100.0f);
                t = t * 0.01f;
                NuMtxCopy(&editing_vfx->key[ki].mtx, &numtx_identity);
                key = &editing_vfx->key[ki];
                key->mtx._00 = t;
                key->mtx._11 = t;
                key->mtx._22 = t;
                key->mtx._33 = 1.0f;
            }
            if ((pad->paddata & 2) != 0) {
                if ((pad->paddata_db & 0x8000) != 0) {
                    VuMtxMul(&editing_vfx->key[ki].mtx, &Rotate_90_RollLeft.m, &editing_vfx->key[ki].mtx);
                } else if ((pad->paddata_db & 0x2000) != 0) {
                    VuMtxMul(&editing_vfx->key[ki].mtx, &Rotate_90_RollRight.m, &editing_vfx->key[ki].mtx);
                }
            } else if ((pad->paddata_db & 0x8000) != 0) {
                VuMtxMulAssign(&editing_vfx->key[ki].mtx, 0, &Rotate_90_Left.m);
            } else if ((pad->paddata_db & 0x2000) != 0) {
                VuMtxMulAssign(&editing_vfx->key[ki].mtx, 0, &Rotate_90_Right.m);
            }
            if ((pad->paddata_db & 0x1000) != 0) {
                VuMtxMul(&editing_vfx->key[ki].mtx, &Rotate_90_Forward.m, &editing_vfx->key[ki].mtx);
            } else if ((pad->paddata_db & 0x4000) != 0) {
                VuMtxMul(&editing_vfx->key[ki].mtx, &Rotate_90_Back.m, &editing_vfx->key[ki].mtx);
            }
            if ((pad->paddata & 2) != 0) {
                if (x_move < -0x50) {
                    VuMtxMul(&editing_vfx->key[ki].mtx, &Rotate_RollLeft.m, &editing_vfx->key[ki].mtx);
                } else if (x_move > 0x50) {
                    VuMtxMul(&editing_vfx->key[ki].mtx, &Rotate_RollRight.m, &editing_vfx->key[ki].mtx);
                }
            } else if (x_move < -0x50) {
                VuMtxMulAssign(&editing_vfx->key[ki].mtx, 0, &Rotate_Left.m);
            } else if (x_move > 0x50) {
                VuMtxMulAssign(&editing_vfx->key[ki].mtx, 0, &Rotate_Right.m);
            }
            if (y_move < -0x50) {
                VuMtxMul(&editing_vfx->key[ki].mtx, &Rotate_Forward.m, &editing_vfx->key[ki].mtx);
            } else if (y_move > 0x50) {
                VuMtxMul(&editing_vfx->key[ki].mtx, &Rotate_Back.m, &editing_vfx->key[ki].mtx);
            }
            *(_VUVEC *)&editing_vfx->key[ki].mtx._30 = stored;
        }
    }
common:
    if ((pad->paddata_db & 0x80) != 0) {
        CreateKeyMenu();
    }
    if ((pad->paddata_db & 0x100) != 0) {
        disable_level_draw = disable_level_draw == 0;
    }
    if ((pad->paddata_db & 0x20) != 0) {
        if (preview_vfx >= 0) {
            VFX_Release(preview_vfx);
        }
        preview_vfx = (short)VFX_TriggerByName(editing_vfx->name, &testmtx.m);
        VFX_UpdateMtx(preview_vfx, &testmtx.m);
    }
    if ((pad->paddata_db & 0x10) != 0 || (pad->paddata_db & 0x800) != 0) {
        editing_vfx_timeline = 0;
        vfx_ed_parent = vfx_ed_menu;
        timeline_time = 0.0f;
        editing_key = -1;
        editing_vfx = NULL;
    }
}

/* A rotation about Z (inlined in EdEffectsEnter). */
static __inline void VuMtxSetRotateZ(NUMTX *m, NUANG a) {
    float cosx = NU_COS_LUT(a);
    float sinx = NU_SIN_LUT(a);

    m->_00 = cosx;
    m->_01 = sinx;
    m->_02 = 0.0f;
    m->_10 = -sinx;
    m->_11 = cosx;
    m->_12 = 0.0f;
    m->_20 = 0.0f;
    m->_21 = 0.0f;
    m->_22 = 1.0f;
}

/* One frame of the editor: the timeline while a VFX is open, else its menu. Returns 1 to leave the editor (2 after its menu
 * was closed). */
int EdEffectsProc(float frametime, NUPAD *pad) {
    CreateEffectsEdMenu();
    NuCameraSet(&vfx_stored_cam);
    if (vfx_ed_parent == NULL) {
        vfx_ed_parent = vfx_ed_menu;
    }
    if (editing_vfx_timeline != 0) {
        if (spin_preview != 0) {
            EdEffectsUpdateTestMtx();
        }
        if (key_menu != NULL) {
            eduiMenuProcess(key_menu, frametime, pad);
        } else {
            EffectsEdProcessTimeline(pad);
        }
    } else if (vfx_ed_parent != NULL) {
        eduiMenuProcess(vfx_ed_parent, frametime, pad);
    }
    if (vfx_ed_destroy != 0) {
        eduiMenuDestroy(vfx_ed_parent);
        vfx_ed_destroy = 0;
        return 2;
    }
    return vfx_ed_parent == NULL;
}

/* Enters the effects editor: remembers the camera, builds the key-editing matrices and the
 * editing axes from the camera's forward vector. */
void EdEffectsEnter(void) {
    _VUVEC scale_up;
    _VUVEC scale_dn;

    vfx_qfont = system_qfont;
    if (vfx_data->EnterEd != NULL) {
        vfx_data->EnterEd();
    }
    NuCameraGet(&vfx_stored_cam);
    EdEffectsUpdateTestMtx();
    v010.x = 0.0f;
    v010.y = 1.0f;
    v010.z = 0.0f;
    v010.w = 1.0f;
    local_VFX_axes_z.x = global_camera.mtx._20;
    local_VFX_axes_z.y = global_camera.mtx._21;
    local_VFX_axes_z.z = global_camera.mtx._22;
    local_VFX_axes_z.w = 1.0f;
    NuVecNorm((NUVEC *)&local_VFX_axes_z, (NUVEC *)&local_VFX_axes_z);
    local_VFX_axes_z.w = 1.0f;
    NuVecCross((NUVEC *)&local_VFX_axes_x, (NUVEC *)&v010, (NUVEC *)&local_VFX_axes_z);
    NuVecCross((NUVEC *)&local_VFX_axes_z, (NUVEC *)&local_VFX_axes_x, (NUVEC *)&v010);
    VuMtxSetRotateY2(&Rotate_Left.m, -364);
    VuMtxSetRotateY2(&Rotate_Right.m, 364);
    VuMtxSetRotateZ(&Rotate_RollLeft.m, -364);
    VuMtxSetRotateZ(&Rotate_RollRight.m, 364);
    VuMtxSetRotateX(&Rotate_Forward.m, 364);
    VuMtxSetRotateX(&Rotate_Back.m, -364);
    VuMtxSetRotateY2(&Rotate_90_Left.m, -0x4000);
    VuMtxSetRotateY2(&Rotate_90_Right.m, 0x4000);
    VuMtxSetRotateZ(&Rotate_90_RollLeft.m, -0x4000);
    VuMtxSetRotateZ(&Rotate_90_RollRight.m, 0x4000);
    VuMtxSetRotateX(&Rotate_90_Forward.m, 0x4000);
    VuMtxSetRotateX(&Rotate_90_Back.m, -0x4000);
    scale_up.x = 1.05f;
    scale_up.y = 1.05f;
    scale_up.z = 1.05f;
    scale_dn.x = 0.95f;
    scale_dn.y = 0.95f;
    scale_dn.z = 0.95f;
    Scale_up.m._00 = scale_up.x;
    Scale_up.m._11 = scale_up.y;
    Scale_up.m._22 = scale_up.z;
    Scale_up.m._33 = 1.0f;
    Scale_down.m._33 = 1.0f;
    Scale_down.m._00 = scale_dn.x;
    Scale_down.m._11 = scale_dn.y;
    Scale_down.m._22 = scale_dn.z;
}
