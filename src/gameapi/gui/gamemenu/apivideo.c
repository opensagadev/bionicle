// from matohero src/gameapi/gui/gamemenu/apivideo.c
#include "gameapi/gui/gamemenu/apimenu.h"
#include "gameapi/gui/gamemenu/apitext.h"

extern int menu_6c9794;
extern int menu_6c9790;
extern int menu_6c978c;

/* The PC's display options screen (no PS2 counterpart, so names are ours): switching the
 * display to one of the listed resolutions, or back to the one in use. */

extern int nurndr_pixel_width;
extern int nurndr_pixel_height;
extern int nurndr_pixel_refresh;
extern int menu_3546c24;

void PCGetResolutionEx(int i, int *width, int *height, int *mode_format, int *format, int *refresh);
void PCSetVideoMode(int width, int height, int refresh, int windowed);
int *PCGetConfigTable(void);
void NuRndrFlush();
extern int menu_6c9788;

/* The resolution in use when the screen was opened, which a cancelled change returns to. */
int menu_saved_width = 640;

int menu_saved_height = 480;

int menu_saved_refresh = 60;

/* Switches to resolution `index` (or, for -1, back to the saved one), keeps the config
 * table's size in step and redraws; returns `index`. */
int MenuApplyVideoMode(int index) {
    int width;
    int height;
    int mode_format;
    int format;
    int refresh;
    int *table;

    if (index != -1) {
        menu_saved_width = nurndr_pixel_width;
        menu_saved_height = nurndr_pixel_height;
        menu_saved_refresh = nurndr_pixel_refresh;
        if (index < 3) {
            PCGetResolutionEx(index, &width, &height, &mode_format, &format, &refresh);
        } else if (menu_6c9788 == 0) {
            PCGetResolutionEx(index, &width, &height, &mode_format, &format, &refresh);
        } else {
            PCGetResolutionEx(index + 2, &width, &height, &mode_format, &format, &refresh);
        }
    } else {
        width = menu_saved_width;
        height = menu_saved_height;
        refresh = menu_saved_refresh;
    }
    PCSetVideoMode(width, height, refresh, 0);
    menu_3546c24 = 0;
    table = PCGetConfigTable();
    table[0] = width;
    table[1] = height;
    NuRndrFlush();
    SetQFont2D();
    return index;
}

void MenuCallSystemOptions(int a) {
    menu_6c9794 = a;
    menu_3546c24 = 0;
    menu_6c9790 = menu_6c978c;
    NewMenu(0x3ff, 0, -1);
}
