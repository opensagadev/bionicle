// from matohero src/game/biomain.cpp
#include <stdio.h>
#include "game/main.h"
#include "game/gamesys.h"
#include "game/profile.h"
#include "nu2api/nucore/folded.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/nustring.h"
extern "C" {
#include "nu2api/nucore/numem.h"
}
extern "C" int NOSOUND;
#include "nu2api/nuwin32/pcapi.h"

char *DefaultArgv[17] = {
    "bionicle.exe", "_noconsole", "newstatus",  "path", ".\\",      "Hints",      "DFS",  "bionicle.dat", "mouse",
    "music",        "fmv",        "attractfmv", "cfgc", "noambsfx", "stream_ext", ".wgt", NULL,
};

int main(int argc, char **argv) {
    if (argc <= 1) {
        argv = DefaultArgv;
        argc = 16;
    }
    return NuMain(argc, argv);
}

/* The first values of the screen's size token (PS2: none; the PC's window). */
int InitScreenWidth = 1024;
int InitScreenHeight = 768;

/* Set to 0x10 by InitHardware (the first of the PC's logging words; its readers aren't known). */
int DAT_034bec8c;

/* main.cpp's start-up options and out-parameters of NuInitHardware. */
extern char app_path[64];
extern char dll_path[64];
extern char sys_path[64];
extern char *DefaultServerPath;
extern char *dfs_name;
extern int cur_fs;
extern int DVD;
extern int tbhandle;
extern int DAT_0063a280;
extern "C" int PCGetConfigValue(int index);
extern "C" void PCSetConfigValue(int index, int value);
extern "C" void PCSetGamma(float gamma, float brightness);
extern NuKeyboardOwner nu_keyboard_owner;
extern "C" void PcInput_SetCreateCallback(void (*callback)(PC_INPUT_RUNTIME *));
extern "C" int NuInitHardware(VARIPTR *ptr, VARIPTR *end, int heap_size, ...);
extern "C" PC_INPUT_RUNTIME *PcInput_GetRuntime(void);
void InputCreateCallback(PC_INPUT_RUNTIME *rt);
extern VARIPTR *DAT_0064ecd0;
extern unsigned int DAT_0064eccc;
extern NUPAD *jpad[2];

/* The default bindings of the PC's input runtime, made when it is created: the commands the
 * PS2 pad's axes and buttons stand for, and the two keyboard configurations (the keyboard and
 * mouse together, and the keyboard alone). */
void InputCreateCallback(PC_INPUT_RUNTIME *rt) {
    PC_INPUT_CONFIG *Dest;

    rt->ResetInputRecords();
    rt->AddInputRecord(3, -1, 6, 0);
    rt->AddInputRecord(3, -1, 5, 0);
    rt->AddInputRecord(3, -1, 4, 0);
    rt->AddInputRecord(3, 6, 3, 0);
    rt->AddInputRecord(3, 4, 2, 0);
    rt->AddInputRecord(3, -1, 9, 0);
    rt->AddInputRecord(3, -1, 10, 0);
    rt->AddInputRecord(3, 7, 1, 0);
    rt->AddInputRecord(1, 1, -1, 0);
    rt->AddInputRecord(2, 1, -1, 0);
    rt->AddInputRecord(1, 0, -1, 0);
    rt->AddInputRecord(2, 0, -1, 0);
    rt->AddInputRecord(1, 3, -1, 0);
    rt->AddInputRecord(2, 3, -1, 0);
    rt->AddInputRecord(3, -1, 0xb, 0);
    rt->AddInputRecord(3, -1, 8, 0);
    rt->AddInputRecord(3, -1, 0xc, 0);
    rt->AddInputRecord(3, -1, 0xe, 0);
    rt->AddInputRecord(3, -1, 0xf, 0);
    rt->AddInputRecord(3, -1, 0xd, 0);
    rt->AddInputRecord(1, 2, -1, 0);
    rt->AddInputRecord(2, 2, -1, 0);
    rt->AddInputRecord(3, 5, 0, 0);
    rt->AddInputRecord(3, -1, 7, 0);
    PC_INPUT_CONFIG KeyboardMouse = {
        "KeyboardMouse",
        1,
        0,
        0,
        {0, 0, 0x50, 0x49, 0x44, 0x56, 0x49, 0x44},
        0xff,
        0,
        0,
        {0, 0, 0, 0, 0},
        {{0xc, 0x1e, 0x20}, {0xa, 0xc8, 0xd0}, {0xc, 0xcb, 0xcd}, {0xd, 0xc8, 0xd0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
        {{0, 3},
         {0, 10},
         {6, 2},
         {5, 2},
         {7, 0x52},
         {4, 1},
         {4, 0},
         {7, 0x39},
         {7, 0x9d},
         {7, 0xcb},
         {7, 0xcd},
         {7, 1},
         {0, 0x52},
         {0, 0x30},
         {0, 0x2f},
         {0, 0x2e}},
    };
    PC_INPUT_CONFIG Keyboard = {
        "DeadKeyboard",
        0,
        0,
        0,
        {0, 0, 0x50, 0x49, 0x44, 0x56, 0x49, 0x44},
        0,
        0,
        0,
        {0, 0, 0, 0, 0},
        {{0, 0x1e, 0x20}, {0, 0x11, 0x1f}, {0, 0xcb, 0xcd}, {0, 0xd0, 200}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
        {{0, 0x10},
         {0, 0x49},
         {0, 2},
         {0, 0x37},
         {0, 0x48},
         {0, 0x4d},
         {0, 0x50},
         {0, 0x4b},
         {0, 0x3b},
         {0, 0x1d},
         {0, 0x9d},
         {0, 0x3c},
         {0, 200},
         {0, 0xcd},
         {0, 0xd0},
         {0, 0xcb}},
    };

    Dest = rt->FindConfigByName(1, "KeyboardMouse");
    NuMemMove(Dest, &KeyboardMouse, sizeof(PC_INPUT_CONFIG));
    Dest = rt->FindConfigByName(1, "Keyboard");
    NuMemMove(Dest, &Keyboard, sizeof(PC_INPUT_CONFIG));
}

/* Starts the engine with the game's settings, then reads the saved ones (gamma, brightness,
 * volumes, the screen mode) from the PC config. */
void InitHardware(int *tbcols) {
    char title[256];
    int val;

    if (app_path[0] == '\0' && cur_fs == 0) {
        NuStrCpy(app_path, DefaultServerPath);
    }
    NuFileSetCurrentDirectory(app_path);
    NuFileSetCurrentSysDirectory(sys_path);
    NuFileSetCurrentDllDirectory(dll_path);
    sprintf(title, "Bionicle Heroes - %s", app_path);
    if (Game.GenFlags[0x2c] != 0) {
        sprintf(title, "Bionicle Heroes Demo");
    }
    sprintf(title, "BIONICLE Heroes");
    PcInput_SetCreateCallback(InputCreateCallback);
    NuInitHardware(DAT_0064ecd0, (VARIPTR *)&DAT_0064eccc, 0, 4, cur_fs, 0x16, dfs_name, 0x17, dfs_name, 0x18, 0x602, 0x15, 1, 5, &DVD, 9,
                   &tbhandle, &tbcols, (NOSOUND != 0 ? 0x1a : 10), 0, 0x3b8, 0, 0, 0xb, 5, 0x1fff, 0xe, &jpad[0], 0xf, &jpad[1], 0x2a,
                   title, 0x2b, "BIONICLEHeroesPC", 0x2c, "EIDOS", 0x2d, "BIONICLE Heroes", 0x2e, NuEmptyFolded, 0x2f, DAT_0063a280, 0x30,
                   InitScreenWidth, InitScreenHeight, 0x31, 2, 0x31, 3, 0x31, 6, 0x31, 9, 0x31, 4, 0x31, 1, 0x31, 10, 0x32, 1, 0x33, 20000,
                   0x34, 20000, 0x35, 0x20000, 0);
    DAT_034bec8c = 0x10;
    PC_INPUT_RUNTIME *rt = PcInput_GetRuntime();
    rt->AutoConfigurePads(2);
    if (jpad[0] != NULL) {
        jpad[0]->deadzone = 1;
    }
    if (jpad[1] != NULL) {
        jpad[1]->deadzone = 1;
    }
    printf("Hardware Init Complete!\n");
    if (nu_keyboard_owner.device_count == 0) {
        Game.GenFlags[0x7a] = 1;
    }
    nu_keyboard_owner.SetMouseCooperative(1);
    if (PCGetConfigValue(0x17) > -1 && PCGetConfigValue(0x16) > -1) {
        val = PCGetConfigValue(0x16);
        PCSetGamma(2.0f - ((float)PCGetConfigValue(0x17) * 0.1f + 0.5f), (float)val * 0.2f);
    }
    val = PCGetConfigValue(9);
    if (val < 0 || val > 9) {
        val = 4;
    }
    PCSetConfigValue(9, val);
    TheProfile.Preferences.Field20 = ((float)val + 1.0f) * 0.4f;
    if (PCGetConfigValue(0x14) > -1) {
        TheProfile.Preferences.Field18 = (char)PCGetConfigValue(0x14);
    }
    if (PCGetConfigValue(0x15) > -1) {
        TheProfile.SetPrefWideScreen(PCGetConfigValue(0x15));
    }
    if (PCGetConfigValue(6) > -1) {
        val = PCGetConfigValue(6);
        TheProfile.SetPrefSFXVolume((float)val);
    }
    if (PCGetConfigValue(5) > -1) {
        val = PCGetConfigValue(5);
        TheProfile.SetPrefMusicVolume((float)val);
    }
}
