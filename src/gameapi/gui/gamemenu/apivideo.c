// from matohero src/gameapi/gui/gamemenu/apivideo.c
#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "gameapi/gui/gamemenu/apilang.h"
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
extern int pc_mode_count;
extern char *PcCtlAntialiasText;
extern char *PcCtlOnText;
extern char *PcCtlOffText;

int GetSfxId(char *name);
int NuLanguageGet(void);
int PCGetConfigValue(int index);
void PCSetConfigValue(int index, int value);
int PCGetGlobal_618af4(void);
int PCGetHwFeature(int feature);
void PCSetHwFeatureIfValid(int feature, int value);
int PCSetMultisample(int index);
int PCSupportsMultisample(int index);
void MenuEnterControls(void);

/* The names of the switches the screen lists, per language. */
static char *MenuVideoNamesEnglish[5] = {"BUMP MAPPING", "ENHANCED WATER", "LEGO PLASTIC", "HDR", "ANTIALIAS"};

static char *MenuVideoNamesFrench[5] = {"RENDU DES RELIEFS", "ENHANCED WATER", "REFLETS PLASTIQUES", "HDR", "ANTIALIASING"};

static char *MenuVideoNamesGerman[5] = {"BUMP-MAPPING", "ENHANCED WATER", "PLASTIK-REFLEXIONEN", "HDR", "ANTIALIASING"};

static char *MenuVideoNamesItalian[5] = {"BUMP MAPPING", "ENHANCED WATER", "RIFLESSI SUPERFICI PLASTICHE", "HDR", "ANTIALIASING"};

static char *MenuVideoNamesSpanish[5] = {"MAPEADO DE SUPERFICIES", "ENHANCED WATER", "REFLEJOS PL\xc3\x81STICOS", "HDR", "ANTIALIASING"};

static char *MenuVideoNamesDanish[5] = {"BUMP MAPPING", "ENHANCED WATER", "PLASTIKREFLEKTIONER", "HDR", "ANTIALIAS"};

/* The switches: where the config table keeps each, the hardware feature it needs and the one
 * it turns on and off. */
static int MenuVideoConfig[6] = {11, 15, 16};

static int MenuVideoNeeds[6] = {51, 59, 54};

static int MenuVideoFeature[6] = {1, 9, 4};

static char **MenuVideoNames;

/* The switches this machine has, in the order the screen lists them, and how many. */
static int MenuVideoRows[16];

static int MenuVideoRowCount;

/* When the last change of resolution was made, for the countdown that takes it back. */
static DWORD MenuVideoConfirmStart;

/* The display options screen's texts: "Keep this display" and "Restore previous display". */
char *PcKeepDisplayText = "Keep this display";

char *PcRestoreDisplayText = "Restore previous display";

/* The antialiasing choices (the first is the control panel's, set from the language). */
char *PcAntialiasNames[5] = {"             ", "1x", "2x", "4x", "8x"};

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

/* The display options screen: the resolution, the antialiasing, the switches this machine
 * has, the way to the controls screen, and "Back" or "Apply". */
void MenuDrawVideoMode(MENU *menu) {
    char name[256];
    char text[128];
    int width;
    int height;
    int mode_format;
    int format;
    int refresh;
    int i;
    int n;

    switch (NuLanguageGet()) {
        case 2:
            MenuVideoNames = MenuVideoNamesFrench;
            break;
        case 4:
            MenuVideoNames = MenuVideoNamesGerman;
            break;
        case 5:
            MenuVideoNames = MenuVideoNamesItalian;
            break;
        case 3:
            MenuVideoNames = MenuVideoNamesSpanish;
            break;
        case 8:
            MenuVideoNames = MenuVideoNamesDanish;
            break;
        case 1:
        case 18:
            MenuVideoNames = MenuVideoNamesEnglish;
            break;
        default:
            MenuVideoNames = MenuVideoNamesEnglish;
            break;
    }
    PCGetResolutionEx(menu_6c9790, &width, &height, &mode_format, &format, &refresh);
    sprintf(text, "%d x %d", width, height);
    DrawMenuEntry(menu, text);
    menu->draw_y -= 0.025f;
    memset(MenuVideoRows, 0, sizeof(MenuVideoRows));
    if (PCGetGlobal_618af4() != -1) {
        sprintf(text, "%s %s", PcCtlAntialiasText, PcAntialiasNames[0]);
    } else {
        sprintf(text, "%s %s", PcCtlAntialiasText, PcAntialiasNames[PCGetConfigValue(10) + 1]);
    }
    DrawMenuEntry(menu, text);
    n = 0;
    for (i = 0; i < 3; i++) {
        if (PCGetHwFeature(MenuVideoNeeds[i])) {
            MenuVideoRows[n] = i;
            if (MenuVideoNames[i] != NULL) {
                strcpy(name, MenuVideoNames[i]);
            }
            strcat(name, " ");
            if (PCGetHwFeature(MenuVideoFeature[i]) == 0) {
                strcat(name, PcCtlOffText);
            } else {
                strcat(name, PcCtlOnText);
            }
            DrawMenuEntry(menu, name);
            n++;
        }
    }
    MenuVideoRowCount = n;
    if (menu_6c9794 == 1) {
        DrawMenuEntry(menu, "Control Configuration");
    }
    if (menu_6c978c == menu_6c9790 && menu_3546c24 == 0) {
        DrawMenuEntry(menu, PcCtlBackText);
    } else {
        DrawMenuEntry(menu, PcCtlApplyText);
    }
}

/* The screen after a change of resolution: the way back with its countdown (which takes the
 * change back itself when it runs out), and the one that keeps the change. */
void MenuDrawVideoConfirm(MENU *menu) {
    char text[128];
    int seconds;

    seconds = 9 - (GetTickCount() - MenuVideoConfirmStart) / 1000;
    if (seconds < 0) {
        menu_3546c24 = 0;
        MenuApplyVideoMode(-1);
        BackupMenu();
        BackupMenu();
    }
    sprintf(text, "%s %d", PcRestoreDisplayText, seconds);
    DrawMenuEntry(menu, text);
    DrawMenuEntry(menu, PcKeepDisplayText);
}

void MenuUpdateVideoConfirm(MENU *menu) {
    if (menu->SELECT != 0) {
        if (menu->y == 0) {
            MenuApplyVideoMode(-1);
        } else {
            menu_6c978c = menu_6c9790;
        }
        BackupMenu();
        BackupMenu();
    }
}

void MenuCallSystemOptions(int a) {
    menu_6c9794 = a;
    menu_3546c24 = 0;
    menu_6c9790 = menu_6c978c;
    NewMenu(0x3ff, 0, -1);
}

void MenuUpdateVideoMode(MENU *menu) {
    int samples;
    int old;

    if (menu->y == 0) {
        if (menu->LEFT != 0 && menu_6c9790 > 0) {
            menu_6c9790--;
        }
        if (menu->RIGHT != 0 && menu_6c9790 < pc_mode_count - 1) {
            menu_6c9790++;
        }
    }
    if (menu->CANCEL != 0) {
        BackupMenu();
        menu->sfx = GetSfxId("MenuBack");
    }
    if (menu->SELECT != 0) {
        if ((menu->y == MenuVideoRowCount + 2 && menu_6c9794 == 0) || menu->y == MenuVideoRowCount + 3) {
            if (menu_6c978c != menu_6c9790) {
                menu_3546c24 = 0;
                MenuApplyVideoMode(menu_6c9790);
                MenuVideoConfirmStart = GetTickCount();
                NewMenu(0x400, 0, -1);
            } else {
                if (menu_3546c24 != 0) {
                    MenuApplyVideoMode(-1);
                    menu_3546c24 = 0;
                }
                BackupMenu();
            }
        } else if (menu->y == MenuVideoRowCount + 2 && menu_6c9794 != 0) {
            MenuEnterControls();
        } else if (menu->y == 1) {
            samples = PCGetConfigValue(10);
            old = samples;
            do {
                samples = (samples + 1) & 3;
            } while (PCSupportsMultisample(samples) != 1);
            if (old != samples) {
                PCSetMultisample(samples);
                PCSetConfigValue(10, samples);
                menu_3546c24 = 1;
            }
        } else if (menu->y != 0) {
            PCSetHwFeatureIfValid(MenuVideoFeature[MenuVideoRows[menu->y - 2]],
                                  (PCGetHwFeature(MenuVideoFeature[MenuVideoRows[menu->y - 2]]) - 1) & 1);
            PCSetConfigValue(MenuVideoConfig[MenuVideoRows[menu->y - 2]], PCGetHwFeature(MenuVideoFeature[MenuVideoRows[menu->y - 2]]));
        }
    }
}
