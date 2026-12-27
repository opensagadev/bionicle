// from matohero src/nu2api/gamelib/pc/saveload.c
#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "nu2api/nucore/nufile.h"
#include "nu2api/gamelib/saveload.h"

/* PC save slots: slot n is the folder savegame_n in the save folder, holding the game's
 * data in savegame.bin and its 4-byte code in code.bin. Loads and saves finish at once;
 * the status settles a second later, after the slots are rescanned. The API and globals
 * are the PS2 saveload.c's; the path helpers and statics are named as in saga's PC-derived
 * gameframework/saveload.c. */

void PCGetSaveFolder(char *path);

int saveload_status;

int saveload_autosave = -1;

int saveload_savepresent;

int saveload_slotid;

int saveload_slotused[6];

unsigned int saveload_slotcode[6];

/* Set by a load or save until the status is reset a second later (name as saga's). */
static int statuswait;

/* GetTickCount at the last load or save (name as saga's). */
static int savetimer;

/* The slot's file name: always savegame.bin, in the slot's folder (name as saga's). */
static __inline char *slotname(int index) {
    static char name[256];

    sprintf(name, "savegame.bin", index);
    return name;
}

/* The slot's folder (name as saga's). */
char *slotfolder(int index) {
    static char name[256];
    char folder[256];

    PCGetSaveFolder(name);
    sprintf(folder, "savegame_%d", index);
    strcat(name, "\\");
    strcat(name, folder);
    return name;
}

/* The unused buffers here and below give the functions the original's /GS cookie (any
 * local array over 4 bytes does, and an unused one takes no stack); perhaps they were
 * used by debug-only code. */
void createslotfolder(int slot) {
    static char name[256];
    char unused[256];

    strcpy(name, slotfolder(slot));
    NuFileCreateDir(name);
}

char *fullslotname(int index) {
    static char name[256];

    strcpy(name, slotfolder(index));
    strcat(name, "\\");
    strcat(name, slotname(index));
    return name;
}

char *fullcodename(int index) {
    static char name[256];

    strcpy(name, slotfolder(index));
    strcat(name, "\\");
    strcat(name, "code.bin");
    return name;
}

/* Rescans the slots: which have a code.bin, and their codes. Returns how many do. */
static int saveload_getinfo(void) {
    int i;
    int count;
    char *path;
    FILE *fp;
    unsigned int code;
    char unused[256];

    count = 0;
    saveload_savepresent = 0;
    for (i = 0; i < 6; i++) {
        saveload_slotused[i] = 0;
        saveload_slotcode[i] = 0;
        path = fullcodename(i);
        fp = fopen(path, "rb");
        if (fp != NULL) {
            fread(&code, 4, 1, fp);
            count++;
            saveload_slotused[i] = 1;
            saveload_slotcode[i] = code;
            saveload_savepresent = 1;
            fclose(fp);
        }
    }
    return count;
}

void saveloadASLoad(int slotid, void *data, int size) {
    char *path;
    FILE *fp;
    char unused[256];

    saveload_status = 7;
    path = fullslotname(slotid);
    fp = fopen(path, "rb");
    fread(data, size, 1, fp);
    fclose(fp);
    statuswait = 1;
    savetimer = GetTickCount();
    saveload_slotid = slotid;
    saveload_autosave = slotid;
}

/* Rescans the slots and sets the status back to 1 a second after a load or save. */
void saveloadASCallEachFrame(void) {
    if (statuswait) {
        if ((int)GetTickCount() - savetimer > 1000) {
            statuswait = 0;
            saveload_getinfo();
            saveload_status = 1;
        }
    }
}

void saveloadASSave(int slotid, void *data, int size, unsigned int code) {
    char *path;
    FILE *fp;
    char unused[256];

    if (!saveload_slotused[slotid]) {
        createslotfolder(slotid);
    }
    statuswait = 1;
    savetimer = GetTickCount();
    saveload_status = 11;
    path = fullslotname(slotid);
    fp = fopen(path, "wb");
    fwrite(data, size, 1, fp);
    fclose(fp);
    path = fullcodename(slotid);
    fp = fopen(path, "wb");
    fwrite(&code, 4, 1, fp);
    fclose(fp);
    saveload_autosave = slotid;
    saveload_slotid = slotid;
}

/* Deletes savegame.bin from the current directory, not the slot's folder. */
void saveloadASDelete(int slotid) {
    remove(slotname(slotid));
    saveload_slotid = slotid;
    if (saveload_autosave == slotid) {
        saveload_autosave = -1;
    }
}

/* The PC ignores the PS2's memory card settings. */
void saveloadInit(VARIPTR *buff, VARIPTR buffend, int maxsavegamesize, char *prodcode, char *iconname, char *unicodename,
                  unsigned short namelinefeedpos) {
    saveload_getinfo();
    saveload_status = 1;
    saveload_autosave = -1;
}
