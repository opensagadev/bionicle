// from matohero src/gameapi/edtools/edmain.c
#include "gameapi/edtools/edmain.h"

#include "gameapi/edtools/edui.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nuqfnt.h"
#include "nu2api/numath/nuvec.h"
#include "gameapi/gamelib/edptl.h"

static int ed_init;

static EDREG *ed_list;

static EDREG *ed_curr;

static int ed_module_active;

static EDUIMENU *ed_main_menu;

static EDUIMENU *ed_cfg_menu;

static NUCAMERA *edinternalcam;

static NUCAMERA *edmaincam;

static NUVEC *ed_loc;

int ed_main_menu_x = 220;
int ed_main_menu_y = 50;
int ed_main_menu_w = 180;
int ed_main_menu_h = 320;
float edmain_default_camera_speed = 1.0f;
int edmain_auto_speed = 1;
static float edmain_menu_scale = 1.0f;

static int editor_return;

void edmainSetCamera(NUMTX *mtx) {
    edmaincam->mtx = *mtx;
    NuCameraSet(edmaincam);
}

NUCAMERA *edmainGetCamera(void) {
    return edmaincam;
}

void edmainExtCamera(NUCAMERA *cam) {
    if (cam == NULL) {
        cam = edinternalcam;
    }
    edmaincam = cam;
}

void edmainClose(void) {
    if (ed_init) {
        NuCameraDestroy(edinternalcam);
        while (ed_list != NULL) {
            if (ed_list->Close != NULL) {
                ed_list->Close();
            }
            ed_list = ed_list->succ;
        }
        if (ed_main_menu != NULL) {
            eduiMenuDestroy(ed_main_menu);
            ed_main_menu = NULL;
        }
        if (ed_cfg_menu != NULL) {
            eduiMenuDestroy(ed_cfg_menu);
            ed_cfg_menu = NULL;
        }
        ed_list = NULL;
        ed_curr = NULL;
        ed_init = 0;
    }
}

static void edmainMainMenuProc(float frametime, NUPAD *ctlpad) {
    EDUIITEM *i;

    if (ed_main_menu != NULL) {
        for (i = ed_main_menu->items; i != NULL; i = i->succ) {
            if (i->uval != 0) {
                i->disabled = ((EDREG *)i->uval)->disabled;
            }
        }
        eduiMenuProcess(ed_main_menu, frametime, ctlpad);
    }
}

static void edmainMainMenuRender(void) {
    if (ed_main_menu != NULL) {
        NuQFntPushPrintMode(2);
        NuQFntPushCoordinateSystem(1);
        NuQFntSet(system_qfont);
        NuQFntSetScale(system_qfont, edmain_menu_scale, edmain_menu_scale);
        eduiMenuRender(ed_main_menu);
        NuQFntPopCoordinateSystem();
        NuQFntPopPrintMode();
    }
}

NUVEC *edmainQueryLocVec(void) {
    return ed_loc;
}

int edmainProcess(float frametime, NUPAD *ctlpad) {
    int rv;

    editor_return = 0;
    if (ed_module_active && ed_curr != NULL) {
        if (ed_curr->Proc != NULL) {
            rv = ed_curr->Proc(frametime, ctlpad);
            if (rv != 0) {
                if (ed_curr->Leave != NULL) {
                    ed_curr->Leave();
                }
                ed_module_active = 0;
                if (rv == 2) {
                    editor_return = 1;
                }
            }
        } else {
            ed_module_active = 0;
        }
    } else {
        if (ed_curr == NULL) {
            ed_curr = ed_list;
        }
        edmainMainMenuProc(frametime, ctlpad);
    }
    return editor_return;
}

void edmainRender(void) {
    if (ed_module_active && ed_curr != NULL) {
        if (ed_curr->Render != NULL) {
            ed_curr->Render();
        }
        return;
    }
    edmainMainMenuRender();
}
