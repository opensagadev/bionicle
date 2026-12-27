// from matohero src/game/readcfg.cpp
#include "game/lev.h"
#include "game/gamesys.h"
#include "game/cutscn.h"
#include <stdio.h>

extern "C" {
#include "nu2api/nucore/nustring.h"
#include "nu2api/nucore/nufpar.h"
#include "nu2api/nucore/nufile.h"
}

extern VARIPTR *ParseBufferPtr;
extern VARIPTR ParseBufferEnd;

/* The pool the CFG data is built in, and how much of it is used. */
static char DataPool[0x1b800];

static int DataPoolUsed;

/* The pool position a level started at (-1: not marked yet). */
static int DataPoolMark = -1;

int CurrentDataPoolUsed() {
    return DataPoolUsed;
}

void DataPoolNewLevel() {
    if (DataPoolMark == -1) {
        DataPoolMark = DataPoolUsed;
    } else {
        DataPoolUsed = DataPoolMark;
    }
}

/* PS2: readcfgAlloc (the PC inlines it into readcfgStringAlloc). */
static __inline void *readcfgAlloc(int Size, int Align) {
    int align_off;

    align_off = (Align - (DataPoolUsed & (Align - 1))) & (Align - 1);
    if (DataPoolUsed + align_off + Size < 0x1b800) {
        DataPoolUsed += align_off + Size;
        return &DataPool[DataPoolUsed - Size];
    }
    return NULL;
}

void *Func_49f790(int Size, int Align) {
    return readcfgAlloc(Size, Align);
}

char *readcfgStringAllocBuff(char *String, VARIPTR *Buff, VARIPTR End) {
    int Size;
    unsigned int NextIntAddr;
    char *rv;

    Size = NuStrLen(String) + 1;
    rv = Buff->s8;
    NextIntAddr = Buff->intaddr + Size;
    if (NextIntAddr < End.intaddr) {
        Buff->intaddr = NextIntAddr;
        NuStrCpy(rv, String);
        return rv;
    }
    return NULL;
}

char *readcfgStringAlloc(char *String) {
    char *rv;
    int size;

    size = NuStrLen(String) + 1;
    rv = (char *)readcfgAlloc(size, 1);
    if (rv != NULL) {
        NuStrCpy(rv, String);
    }
    return rv;
}

/* PS2: the main CFG table's keyword handlers, each only a call of the other file's function
 * (they compile to a bare jmp). */
static void xLevel(NUFPAR *Fp) {
    DefineLevel(Fp);
}

static void xWeaponStuff(NUFPAR *Fp) {
    DefineWeaponStuff(Fp);
}

static void xReadUpgradeCFG(NUFPAR *Fp) {
    DefineUpgradeStuff(Fp);
}

static void xLevelsAvail(NUFPAR *Fp) {
    DefineLevelsAvail(Fp);
}

static void xGlobal(NUFPAR *Fp) {
    DefineGlobal(Fp);
}

static void xUnlockBonusBegin(NUFPAR *Fp) {
    DefineUnlockBonus(Fp);
}

static void xCharacterAttrib(NUFPAR *Fp) {
    DefineCharacterAttribs(Fp);
}

/* The keywords of the main CFG (PS2 cfgtab_main). */
static NUFPCOMJMP cfgtab_Include[11] = {
    {"INCLUDE", readcfgInclude},
    {"LEVEL", xLevel},
    {"LEVELSAVAIL", xLevelsAvail},
    {"CHARACTERATTRIB", xCharacterAttrib},
    {"CUTSCENELIST", CutSceneManager::xfnCutsceneList},
    {"SHOPCFG", xReadUpgradeCFG},
    {"WEAPONSTUFF", xWeaponStuff},
    {"GLOBAL", xGlobal},
    {"CREATURE", CreatureData::xCreature},
    {"UNLOCKBONUSBEGIN", xUnlockBonusBegin},
    {0, 0},
};

/* PS2: ParseCFG(Name, Table). */
int Func_49f8d0(char *File, NUFPCOMJMP *Table) {
    NUFPAR *Fp;

    Fp = NuFParCreate(File);
    if (Fp != NULL) {
        NuFParPushCom(Fp, Table);
        while (NuFParGetLine(Fp) != 0) {
            NuFParGetWord(Fp);
            NuFParInterpretWord(Fp);
        }
        NuFParDestroy(Fp);
        return 1;
    }
    return 0;
}

/* PS2: ParseCFG(Name, Table, Data), the same with a context pointer for the handlers. */
int ParseCFGCtx(char *File, NUFPCOMJMPCTX *Table, void *Data) {
    NUFPAR *Fp;

    Fp = NuFParCreate(File);
    if (Fp != NULL) {
        NuFParPushCom(Fp, (NUFPCOMJMP *)Table);
        while (NuFParGetLine(Fp) != 0) {
            NuFParGetWord(Fp);
            NuFParInterpretWordCTX(Fp, Data);
        }
        NuFParDestroy(Fp);
        return 1;
    }
    return 0;
}

/* The condensed CFG ("<name>c"): loaded into the top of the buffer and parsed from memory. */
static int condensed;

int Func_49f990(VARIPTR *Buffer, VARIPTR End, char *File) {
    char name[256];
    NUFILE fh;
    NUFPAR *Fp;
    unsigned int mem;
    int size;

    sprintf(name, "%sc", File);
    mem = (End.intaddr - 0xaeff1) & 0xfffffff0;
    size = NuFileLoadBuffer(name, (void *)mem, 0xaf000);
    fh = NuMemFileOpen((void *)mem, size, (NUFILEMODE)0);
    Fp = NuFParOpen(fh);
    ParseBufferPtr = Buffer;
    ParseBufferEnd.intaddr = mem;
    condensed = 1;
    NuFParPushCom(Fp, cfgtab_Include);
    while (NuFParGetLine(Fp) != 0) {
        NuFParGetWord(Fp);
        NuFParInterpretWord(Fp);
    }
    condensed = 0;
    NuFParDestroy(Fp);
    NuFileClose(fh);
    return 1;
}

/* PS2: ReadCFG(Ptr, End, Name), reading a file that INCLUDEs the others. */
void Func_49fa80(VARIPTR *Buffer, VARIPTR End, char *File) {
    ParseBufferPtr = Buffer;
    ParseBufferEnd = End;
    Func_49f8d0(File, cfgtab_Include);
}

/* PS2: xInclude. */
void readcfgInclude(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    NuFParSuspend(Fp);
    Func_49f8d0(Fp->wbuff, Fp->comstack.jmp[Fp->compos]);
    NuFParResume(Fp);
}

/* PS2: xInclude(Fp, Data), the INCLUDE of the character files' table. */
void readcfgIncludeCtx(NUFPAR *Fp, void *Data) {
    NuFParGetWord(Fp);
    NuFParSuspend(Fp);
    ParseCFGCtx(Fp->wbuff, Fp->comstack.jmp_ctx[Fp->compos], Data);
    NuFParResume(Fp);
}
