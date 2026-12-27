// from matohero src/game/charattrib.cpp
#include "game/gamesys.h"
#include "game/support.h"
#include "gameapi/charsys/charbase.h"
#include "game/lev.h"
#include <string.h>

extern "C" {
#include "nu2api/nucore/nufpar.h"
#include "nu2api/nucore/nustring.h"
}

extern NUFPCOMJMP cfgtab_CharInclude[10];
extern NUFPCOMJMP cfgtab_CharAttrib[59];
extern NAMEID ToyAnimNames[];
extern NAMEID CharNames[];
extern VARIPTR *ParseBufferPtr;
extern TOYATTRIB DAT_0063a2f8[2];
extern CHARACTERATTRIB DAT_0063a7c0[13];

/* The toy attributes the character definition being read goes to. */
TOYATTRIB *CurrentToyAttrib;

/* The character attributes being filled by the file, and the weapon the cutscenes go to. */
static CHARACTERATTRIB *CurrentChar;
static int CurrentWeaponIndx;
static int CurrentCutsceneIndx;
/* How many CHAR_PIRAKA_EARTH entries were read (volatile: the original counts through load, inc, store). */
volatile int NumPirakaEarth;

/* PS2: the shared ParseCFG, here as the file's own copy. */
static int ParseCharCFG(char *File, NUFPCOMJMP *Table) {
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

void fnCharAttribCharacter(NUFPAR *Fp) {
    VARIPTR NoEnd;
    VARIPTR *Ptr;

    NuFParGetWord(Fp);
    NoEnd.intaddr = 0;
    Ptr = (VARIPTR *)NoEnd.intaddr;
    if (CurrentToyAttrib != NULL) {
        CurrentToyAttrib->CharDef = charbaseDefineCharacterByName(Fp, Fp->wbuff, Ptr, NoEnd);
    }
}

/* An integer word of the current line (0 when there is none). */
int GetAttribInt(NUFPAR *Fp) {
    float v = 0.0f;

    NuFParGetWord(Fp);
    if (*Fp->wbuff != '\0') {
        v = (float)NuAToI(Fp->wbuff);
    }
    return (int)v;
}

void fnCharAttribBegin(NUFPAR *Fp) {
    int Id;
    int i;
    WEAPATTRIB *w;

    NuFParGetWord(Fp);
    Id = ConvertNameToId(CharNames, Fp->wbuff);
    if (Id != -1) {
        CurrentChar = &DAT_0063a7c0[Id];
        CurrentChar->Type = Id;
        CurrentChar->Name = readcfgStringAlloc(Fp->wbuff);
        if (NuStrICmp(CurrentChar->Name, "CHAR_PIRAKA_EARTH") == 0) {
            NumPirakaEarth++;
        }
        CurrentChar->TurnSpeed = 1.0f;
        w = (WEAPATTRIB *)((char *)CurrentChar + 0x2b0);
        for (i = 3; i != 0; i--, w++) {
            w->ShotsPerRound = 1;
            w->Magnify = 1.0f;
            w->Spread = 0.0f;
            w->NewHeat[0] = 0.0f;
            w->NewHeat[1] = 0.0f;
            w->Hot = 1.0f;
            w->Cool = 0.0f;
            w->NewFireDelay[0] = 0.1f;
            w->NewFireDelay[1] = 0.1f;
            w->FireInitialDelay = 0.0f;
            w->MuzzleFadeScale = 10000.0f;
            w->MuzzleAngDelta = 0.0f;
            w->MuzzleAngOffset = 0.5f;
            w->WeaponAimType = -1;
            w->RecoilType = 0;
            w->RecoilValue = 2.0f;
            w->RecoilThresh = 1.0f;
        }
    } else {
        CurrentChar = NULL;
    }
}

void fnCharAttribHudType(NUFPAR *Fp) {
    if (CurrentChar != NULL) {
        CurrentChar->HudType = GetAttribInt(Fp);
    }
}

void fnCharAttribToyBody(NUFPAR *fp) {
    NAMEID *NameId;
    int i;

    CurrentToyAttrib = &DAT_0063a2f8[0];
    NuFParGetWord(fp);
    NuFParSuspend(fp);
    ParseCharCFG(fp->wbuff, cfgtab_CharInclude);
    NuFParResume(fp);
    CurrentToyAttrib = NULL;
    NameId = ToyAnimNames;
    if (DAT_0063a2f8[0].CharDef != NULL) {
        for (i = 0; i < 149; i++) {
            DAT_0063a2f8[0].Anim[i] = -1;
        }
        while (NameId->Name != NULL) {
            if (NameId->Id >= 0) {
                DAT_0063a2f8[0].Anim[NameId->Id] = charbaseFindAnimStateByDef(DAT_0063a2f8[0].CharDef, NameId->Name);
            }
            NameId++;
        }
    }
}

void fnCharAttribPirakaBody(NUFPAR *fp) {
    NAMEID *NameId;
    int i;

    CurrentToyAttrib = &DAT_0063a2f8[1];
    NuFParGetWord(fp);
    NuFParSuspend(fp);
    ParseCharCFG(fp->wbuff, cfgtab_CharInclude);
    NuFParResume(fp);
    CurrentToyAttrib = NULL;
    NameId = ToyAnimNames;
    if (DAT_0063a2f8[1].CharDef != NULL) {
        for (i = 0; i < 149; i++) {
            DAT_0063a2f8[1].Anim[i] = -1;
        }
        while (NameId->Name != NULL) {
            if (NameId->Id >= 0) {
                DAT_0063a2f8[1].Anim[NameId->Id] = charbaseFindAnimStateByDef(DAT_0063a2f8[1].CharDef, NameId->Name);
            }
            NameId++;
        }
    }
}

void fnCharAttribNumCutscenes(NUFPAR *fp) {
    int numCut;

    CurrentWeaponIndx = NuFParGetInt(fp);
    numCut = NuFParGetInt(fp);
    CurrentChar->NewWeaponAttrib[CurrentWeaponIndx].NumCutscenes = numCut;
    if (numCut != 0) {
        CurrentChar->NewWeaponAttrib[CurrentWeaponIndx].CharacterName = (void *)((ParseBufferPtr->intaddr + 0xf) & 0xfffffff0);
        ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 0xf) & 0xfffffff0;
        ParseBufferPtr->intaddr += numCut * 4;
        CurrentChar->NewWeaponAttrib[CurrentWeaponIndx].SceneName = (void *)((ParseBufferPtr->intaddr + 0xf) & 0xfffffff0);
        ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 0xf) & 0xfffffff0;
        ParseBufferPtr->intaddr += numCut * 4;
        CurrentChar->NewWeaponAttrib[CurrentWeaponIndx].CutsceneName = (void *)((ParseBufferPtr->intaddr + 0xf) & 0xfffffff0);
        ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 0xf) & 0xfffffff0;
        ParseBufferPtr->intaddr += numCut * 4;
        CurrentChar->NewWeaponAttrib[CurrentWeaponIndx].CutRefName = (void *)((ParseBufferPtr->intaddr + 0xf) & 0xfffffff0);
        ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 0xf) & 0xfffffff0;
        ParseBufferPtr->intaddr += numCut * 4;
        memset(CurrentChar->NewWeaponAttrib[CurrentWeaponIndx].CharacterName, 0, numCut * 4);
        memset(CurrentChar->NewWeaponAttrib[CurrentWeaponIndx].SceneName, 0, numCut * 4);
        memset(CurrentChar->NewWeaponAttrib[CurrentWeaponIndx].CutsceneName, 0, numCut * 4);
        memset(CurrentChar->NewWeaponAttrib[CurrentWeaponIndx].CutRefName, 0, numCut * 4);
    }
    CurrentCutsceneIndx = 0;
}

void fnCharAttribEnd(NUFPAR *fp) {
    if (CurrentChar != NULL) {
        CurrentChar = NULL;
    }
}

void fnCharAttribRadiusXZ(NUFPAR *fp) {
    float val;

    if (CurrentChar != NULL) {
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CurrentChar->RadiusXZ = val;
    }
}

void fnCharAttribStandHeight(NUFPAR *fp) {
    float val;

    if (CurrentChar != NULL) {
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CurrentChar->StandHeight = val;
    }
}

void fnCharAttribCrouchHeight(NUFPAR *fp) {
    float val;

    if (CurrentChar != NULL) {
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CurrentChar->CrouchHeight = val;
    }
}

void fnCharAttribWalkSpeed(NUFPAR *fp) {
    float val;

    if (CurrentChar != NULL) {
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CurrentChar->WalkSpeed = val;
    }
}

void fnCharAttribSideStepSpeed(NUFPAR *fp) {
    float val;

    if (CurrentChar != NULL) {
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CurrentChar->SideStepSpeed = val;
    }
}

void fnCharAttribTurnSpeed(NUFPAR *fp) {
    float val;

    if (CurrentChar != NULL) {
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CurrentChar->TurnSpeed = val;
    }
}

void fnCharAttribGlideSpeed(NUFPAR *fp) {
    float val;

    if (CurrentChar != NULL) {
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CurrentChar->GlideSpeed = val;
    }
}

void fnCharAttribGlideYSpeed(NUFPAR *fp) {
    float val;

    if (CurrentChar != NULL) {
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CurrentChar->GlideYSpeed = val;
    }
}

void fnCharAttribJumpYSpeed(NUFPAR *fp) {
    float val;

    if (CurrentChar != NULL) {
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CurrentChar->JumpYSpeed = val;
    }
}

void fnCharAttribSineMoveMagX(NUFPAR *fp) {
    float val;

    if (CurrentChar != NULL) {
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CurrentChar->SineMoveMagX = val;
    }
}

void fnCharAttribSineMoveMagY(NUFPAR *fp) {
    float val;

    if (CurrentChar != NULL) {
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CurrentChar->SineMoveMagY = val;
    }
}

void fnCharAttribSineMovePeriodX(NUFPAR *fp) {
    float val;

    if (CurrentChar != NULL) {
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CurrentChar->SineMovePeriodX = val;
    }
}

void fnCharAttribSineMovePeriodY(NUFPAR *fp) {
    float val;

    if (CurrentChar != NULL) {
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CurrentChar->SineMovePeriodY = val;
    }
}

void fnCharAttribFOV(NUFPAR *fp) {
    float val;

    if (CurrentChar != NULL) {
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CurrentChar->FOV = val * 0.017453292f;
    }
}

/* The line of the file the TOYBODYCHAR/FACECHAR/... block began on. */
static int CurrentBlockLine;

void fnCharAttribToyBodyBegin(NUFPAR *fp) {
    CurrentToyAttrib = &DAT_0063a2f8[0];
    CurrentBlockLine = fp->line_num;
    NuFParPushCom(fp, cfgtab_CharInclude);
}

void fnCharAttribToyBodyEnd(NUFPAR *fp) {
    NAMEID *NameId;
    int i;

    NuFParPopCom(fp);
    CurrentToyAttrib = NULL;
    NameId = ToyAnimNames;
    if (DAT_0063a2f8[0].CharDef != NULL) {
        for (i = 0; i < 149; i++) {
            DAT_0063a2f8[0].Anim[i] = -1;
        }
        while (NameId->Name != NULL) {
            if (NameId->Id >= 0) {
                DAT_0063a2f8[0].Anim[NameId->Id] = charbaseFindAnimStateByDef(DAT_0063a2f8[0].CharDef, NameId->Name);
            }
            NameId++;
        }
    }
}

void fnCharAttribPirakaBodyBegin(NUFPAR *fp) {
    CurrentToyAttrib = &DAT_0063a2f8[1];
    CurrentBlockLine = fp->line_num;
    NuFParPushCom(fp, cfgtab_CharInclude);
}

void fnCharAttribPirakaBodyEnd(NUFPAR *fp) {
    NAMEID *NameId;
    int i;

    NuFParPopCom(fp);
    CurrentToyAttrib = NULL;
    NameId = ToyAnimNames;
    if (DAT_0063a2f8[1].CharDef != NULL) {
        for (i = 0; i < 149; i++) {
            DAT_0063a2f8[1].Anim[i] = -1;
        }
        while (NameId->Name != NULL) {
            if (NameId->Id >= 0) {
                DAT_0063a2f8[1].Anim[NameId->Id] = charbaseFindAnimStateByDef(DAT_0063a2f8[1].CharDef, NameId->Name);
            }
            NameId++;
        }
    }
}

void fnCharAttribHudBorderName(NUFPAR *fp) {
    if (CurrentChar != NULL) {
        NuFParGetWord(fp);
        CurrentChar->HudBorderName = readcfgStringAlloc(fp->wbuff);
    }
}

extern NAMEID FaceAnimNames[];

#define FACEATTRIB_OF(c) ((FACEATTRIB *)((char *)(c) + 0x260))
#define SPINEATTRIB_OF(c) ((SPINEATTRIB *)((char *)(c) + 0x2a0))

void fnCharAttribFace(NUFPAR *fp) {
    NAMEID *NameId;
    int i;

    if (CurrentChar != NULL) {
        CurrentToyAttrib = (TOYATTRIB *)FACEATTRIB_OF(CurrentChar);
        NuFParGetWord(fp);
        NuFParSuspend(fp);
        ParseCharCFG(fp->wbuff, cfgtab_CharInclude);
        NuFParResume(fp);
        NameId = FaceAnimNames;
        CurrentToyAttrib = NULL;
        if (FACEATTRIB_OF(CurrentChar)->CharDef != NULL) {
            for (i = 0; i < 15; i++) {
                FACEATTRIB_OF(CurrentChar)->Anim[i] = -1;
            }
            while (NameId->Name != NULL) {
                if (NameId->Id >= 0) {
                    FACEATTRIB_OF(CurrentChar)->Anim[NameId->Id] =
                        charbaseFindAnimStateByDef(FACEATTRIB_OF(CurrentChar)->CharDef, NameId->Name);
                }
                NameId++;
            }
        }
    }
}

void fnCharAttribFaceBegin(NUFPAR *fp) {
    if (CurrentChar != NULL) {
        CurrentToyAttrib = (TOYATTRIB *)FACEATTRIB_OF(CurrentChar);
        CurrentBlockLine = fp->line_num;
        NuFParPushCom(fp, cfgtab_CharInclude);
    }
}

void fnCharAttribFaceEnd(NUFPAR *fp) {
    NAMEID *NameId;
    int i;

    NuFParPopCom(fp);
    CurrentToyAttrib = NULL;
    NameId = FaceAnimNames;
    if (FACEATTRIB_OF(CurrentChar)->CharDef != NULL) {
        for (i = 0; i < 15; i++) {
            FACEATTRIB_OF(CurrentChar)->Anim[i] = -1;
        }
        while (NameId->Name != NULL) {
            if (NameId->Id >= 0) {
                FACEATTRIB_OF(CurrentChar)->Anim[NameId->Id] =
                    charbaseFindAnimStateByDef(FACEATTRIB_OF(CurrentChar)->CharDef, NameId->Name);
            }
            NameId++;
        }
    }
}

void fnCharAttribSpine(NUFPAR *fp) {
    if (CurrentChar != NULL) {
        CurrentToyAttrib = (TOYATTRIB *)SPINEATTRIB_OF(CurrentChar);
        NuFParGetWord(fp);
        NuFParSuspend(fp);
        ParseCharCFG(fp->wbuff, cfgtab_CharInclude);
        NuFParResume(fp);
        CurrentToyAttrib = NULL;
        if (SPINEATTRIB_OF(CurrentChar)->CharDef != NULL) {
            SPINEATTRIB_OF(CurrentChar)->DefaultAnim = charbaseFindAnimStateByDef(SPINEATTRIB_OF(CurrentChar)->CharDef, "Idle");
        }
    }
}

void fnCharAttribSpineBegin(NUFPAR *fp) {
    if (CurrentChar != NULL) {
        CurrentToyAttrib = (TOYATTRIB *)SPINEATTRIB_OF(CurrentChar);
        CurrentBlockLine = fp->line_num;
        NuFParPushCom(fp, cfgtab_CharInclude);
    }
}

void fnCharAttribSpineEnd(NUFPAR *fp) {
    NuFParPopCom(fp);
    CurrentToyAttrib = NULL;
    if (SPINEATTRIB_OF(CurrentChar)->CharDef != NULL) {
        SPINEATTRIB_OF(CurrentChar)->DefaultAnim = charbaseFindAnimStateByDef(SPINEATTRIB_OF(CurrentChar)->CharDef, "Idle");
    }
}

extern NAMEID ToyWeapAnimList[];

/* A float word of the current line (0 when there is none; PS2: fnGetFloat, inlined). */
inline float GetAttribFloat(NUFPAR *fp) {
    float val = 0.0f;

    NuFParGetWord(fp);
    if (*fp->wbuff != '\0') {
        val = NuAToF(fp->wbuff);
    }
    return val;
}

#define CHARWEAP(i) (CurrentChar->NewWeaponAttrib[i])

void fnCharAttribToyWeapon(NUFPAR *fp) {
    NAMEID *NameId;
    int i;

    if (CurrentChar != NULL) {
        CurrentToyAttrib = (TOYATTRIB *)&CHARWEAP(0);
        NuFParGetWord(fp);
        NuFParSuspend(fp);
        ParseCharCFG(fp->wbuff, cfgtab_CharInclude);
        NuFParResume(fp);
        CurrentToyAttrib = NULL;
        NameId = ToyWeapAnimList;
        if (CHARWEAP(0).CharDef != NULL) {
            for (i = 0; i < 8; i++) {
                CHARWEAP(0).Anim[i] = -1;
            }
            while (NameId->Name != NULL) {
                if (NameId->Id >= 0) {
                    CHARWEAP(0).Anim[NameId->Id] = charbaseFindAnimStateByDef(CHARWEAP(0).CharDef, NameId->Name);
                }
                NameId++;
            }
        }
    }
}

void fnCharAttribToyWeaponNew(NUFPAR *fp) {
    NAMEID *NameId;
    int i;
    int CurrentWeaponIndx;

    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        CurrentToyAttrib = (TOYATTRIB *)&CHARWEAP(CurrentWeaponIndx);
        NuFParGetWord(fp);
        NuFParSuspend(fp);
        ParseCharCFG(fp->wbuff, cfgtab_CharInclude);
        NuFParResume(fp);
        CurrentToyAttrib = NULL;
        NameId = ToyWeapAnimList;
        if (CHARWEAP(CurrentWeaponIndx).CharDef != NULL) {
            for (i = 0; i < 8; i++) {
                CHARWEAP(CurrentWeaponIndx).Anim[i] = -1;
            }
            while (NameId->Name != NULL) {
                if (NameId->Id >= 0) {
                    CHARWEAP(CurrentWeaponIndx).Anim[NameId->Id] =
                        charbaseFindAnimStateByDef(CHARWEAP(CurrentWeaponIndx).CharDef, NameId->Name);
                }
                NameId++;
            }
        }
    }
}

void fnCharAttribToyWeaponNewBegin(NUFPAR *fp) {
    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        CurrentToyAttrib = (TOYATTRIB *)&CHARWEAP(CurrentWeaponIndx);
        CurrentBlockLine = fp->line_num;
        NuFParPushCom(fp, cfgtab_CharInclude);
    }
}

void fnCharAttribToyWeaponNewEnd(NUFPAR *fp) {
    NAMEID *NameId;
    int i;

    NuFParPopCom(fp);
    CurrentToyAttrib = NULL;
    NameId = ToyWeapAnimList;
    if (CHARWEAP(CurrentWeaponIndx).CharDef != NULL) {
        for (i = 0; i < 8; i++) {
            CHARWEAP(CurrentWeaponIndx).Anim[i] = -1;
        }
        while (NameId->Name != NULL) {
            if (NameId->Id >= 0) {
                CHARWEAP(CurrentWeaponIndx).Anim[NameId->Id] =
                    charbaseFindAnimStateByDef(CHARWEAP(CurrentWeaponIndx).CharDef, NameId->Name);
            }
            NameId++;
        }
    }
}

void fnCharAttribWeaponShotsPerRound(NUFPAR *fp) {
    int CurrentWeaponIndx;

    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        CHARWEAP(CurrentWeaponIndx).ShotsPerRound = GetAttribInt(fp);
    }
}

void fnCharAttribWeaponRecoil(NUFPAR *fp) {
    int CurrentWeaponIndx;

    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        CHARWEAP(CurrentWeaponIndx).RecoilType = NuFParGetInt(fp);
        CHARWEAP(CurrentWeaponIndx).RecoilValue = NuFParGetFloat(fp);
        CHARWEAP(CurrentWeaponIndx).RecoilThresh = NuFParGetFloat(fp);
    }
}

void fnCharAttribWeaponAimType(NUFPAR *fp) {
    int CurrentWeaponIndx;

    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        CHARWEAP(CurrentWeaponIndx).WeaponAimType = NuFParGetInt(fp);
    }
}

void fnCharAttribWeaponMagnify(NUFPAR *fp) {
    int CurrentWeaponIndx;
    float val;

    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CHARWEAP(CurrentWeaponIndx).Magnify = val;
    }
}

void fnCharAttribWeaponSpread(NUFPAR *fp) {
    int CurrentWeaponIndx;
    float val;

    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CHARWEAP(CurrentWeaponIndx).Spread = val;
    }
}

void fnCharAttribWeaponHot(NUFPAR *fp) {
    int CurrentWeaponIndx;
    float val;

    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CHARWEAP(CurrentWeaponIndx).Hot = val;
    }
}

void fnCharAttribWeaponFireDelay(NUFPAR *fp) {
    int CurrentWeaponIndx;
    float vals[2];
    float ValB;

    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        vals[1] = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            vals[1] = NuAToF(fp->wbuff);
        }
        vals[0] = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            vals[0] = NuAToF(fp->wbuff);
        }
        ValB = vals[0];
        if (ValB == 0.0f) {
            ValB = vals[1];
        }
        CHARWEAP(CurrentWeaponIndx).NewFireDelay[1] = ValB;
        CHARWEAP(CurrentWeaponIndx).NewFireDelay[0] = vals[1];
    }
}

void fnCharAttribWeaponHeat(NUFPAR *fp) {
    int CurrentWeaponIndx;
    float vals[2];
    float ValB;

    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        vals[1] = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            vals[1] = NuAToF(fp->wbuff);
        }
        vals[0] = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            vals[0] = NuAToF(fp->wbuff);
        }
        ValB = vals[0];
        if (ValB == 0.0f) {
            ValB = vals[1];
        }
        CHARWEAP(CurrentWeaponIndx).NewHeat[1] = ValB;
        CHARWEAP(CurrentWeaponIndx).NewHeat[0] = vals[1];
    }
}

void fnCharAttribWeaponCool(NUFPAR *fp) {
    int CurrentWeaponIndx;
    float val;

    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CHARWEAP(CurrentWeaponIndx).Cool = val;
    }
}

void fnCharAttribWeaponFireInitialDelay(NUFPAR *fp) {
    int CurrentWeaponIndx;
    float val;

    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CHARWEAP(CurrentWeaponIndx).FireInitialDelay = val;
    }
}

void fnCharAttribWeaponMuzzleAngDelta(NUFPAR *fp) {
    int CurrentWeaponIndx;
    float val;

    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CHARWEAP(CurrentWeaponIndx).MuzzleAngDelta = val;
    }
}

void fnCharAttribWeaponMuzzleAngOffset(NUFPAR *fp) {
    int CurrentWeaponIndx;
    float val;

    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        val = 0.0f;
        NuFParGetWord(fp);
        if (*fp->wbuff != '\0') {
            val = NuAToF(fp->wbuff);
        }
        CHARWEAP(CurrentWeaponIndx).MuzzleAngOffset = val;
    }
}

void fnCharAttribWeaponMuzzleFade(NUFPAR *fp) {
    int CurrentWeaponIndx;
    float Val;

    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        Val = GetAttribFloat(fp);
        if (Val <= 0.0f) {
            Val = 0.001f;
        }
        CHARWEAP(CurrentWeaponIndx).MuzzleFadeScale = 1.0f / Val;
    }
}

void fnCharAttribWeaponMuzzleObj(NUFPAR *fp) {
    int CurrentWeaponIndx;
    int Indx;
    float val;

    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        Indx = CHARWEAP(CurrentWeaponIndx).NumMuzzleObj;
        if (Indx < 3) {
            NuFParGetWord(fp);
            CHARWEAP(CurrentWeaponIndx).MuzzleObjName[Indx] = readcfgStringAlloc(fp->wbuff);
            val = 0.0f;
            NuFParGetWord(fp);
            if (*fp->wbuff != '\0') {
                val = NuAToF(fp->wbuff);
            }
            CHARWEAP(CurrentWeaponIndx).MuzzleObjScale[Indx] = val;
            if (val == 0.0f) {
                CHARWEAP(CurrentWeaponIndx).MuzzleObjScale[Indx] = 1.0f;
            }
            CHARWEAP(CurrentWeaponIndx).NumMuzzleObj++;
        }
    }
}

void fnCharAttribWeaponMuzzleVFX(NUFPAR *fp) {
    int CurrentWeaponIndx;
    int Indx;

    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        Indx = CHARWEAP(CurrentWeaponIndx).NumMuzzleVfx;
        if (Indx < 3) {
            NuFParGetWord(fp);
            CHARWEAP(CurrentWeaponIndx).MuzzleVfxName[Indx] = readcfgStringAlloc(fp->wbuff);
            CHARWEAP(CurrentWeaponIndx).NumMuzzleVfx++;
        }
    }
}

void fnCharAttribWeaponMuzzlePTL(NUFPAR *fp) {
    int CurrentWeaponIndx;
    int Indx;

    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        Indx = CHARWEAP(CurrentWeaponIndx).NumMuzzlePtl;
        if (Indx < 3) {
            NuFParGetWord(fp);
            CHARWEAP(CurrentWeaponIndx).MuzzlePtlName[Indx] = readcfgStringAlloc(fp->wbuff);
            CHARWEAP(CurrentWeaponIndx).NumMuzzlePtl++;
        }
    }
}

void fnCharAttribWeaponMuzzleOffVFX(NUFPAR *fp) {
    int CurrentWeaponIndx;

    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        NuFParGetWord(fp);
        CHARWEAP(CurrentWeaponIndx).MuzzleOffVfxName = readcfgStringAlloc(fp->wbuff);
    }
}

void fnCharAttribBulletType(NUFPAR *fp) {
    int CurrentWeaponIndx;

    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        NuFParGetWord(fp);
        CHARWEAP(CurrentWeaponIndx).BulletTypeName = readcfgStringAlloc(fp->wbuff);
    }
}

void fnCharAttribDebouncedFire(NUFPAR *fp) {
    if (CurrentChar != NULL) {
        CHARWEAP(NuFParGetInt(fp)).DebouncedFire = 1;
    }
}

void fnCharAttribControlledDetonate(NUFPAR *fp) {
    if (CurrentChar != NULL) {
        CHARWEAP(NuFParGetInt(fp)).ControlledDetonate = 1;
    }
}

void fnCharAttribShoulderCamBase(NUFPAR *fp) {
    int CurrentWeaponIndx;

    if (CurrentChar != NULL) {
        CurrentWeaponIndx = NuFParGetInt(fp);
        CHARWEAP(CurrentWeaponIndx).ShoulderCamBase.x = NuFParGetFloat(fp);
        CHARWEAP(CurrentWeaponIndx).ShoulderCamBase.y = NuFParGetFloat(fp);
        CHARWEAP(CurrentWeaponIndx).ShoulderCamBase.z = NuFParGetFloat(fp);
        CHARWEAP(CurrentWeaponIndx).ShoulderCamBase.w = 1.0f;
    }
}

void fnCharAttribHeadExplosionPartName(NUFPAR *fp) {
    if (CurrentChar != NULL) {
        NuFParGetWord(fp);
        CurrentChar->HeadExplosionPartName = readcfgStringAlloc(fp->wbuff);
    }
}

void fnCharAttribHeadExplosionParticleName(NUFPAR *fp) {
    if (CurrentChar != NULL) {
        NuFParGetWord(fp);
        CurrentChar->HeadExplosionParticleName = readcfgStringAlloc(fp->wbuff);
    }
}

/* PS2: DefineCharacterAttribs, the CHARACTERATTRIB keyword of the main CFG table. */
void DefineCharacterAttribs(NUFPAR *Fp) {
    NuFParPushCom(Fp, cfgtab_CharAttrib);
}

void xChAttribEndCharacter(NUFPAR *fp, void *data) {
    NuFParPopCom(fp);
}

void fnCharAttribEndCharacter(NUFPAR *fp) {
    NuFParPopCom(fp);
}

void NuEmptyFolded();

/* The table the character files' include reader uses (INCLUDE, TOYBODYCHAREND, ... END). */
NUFPCOMJMP cfgtab_CharInclude[10] = {
    {"INCLUDE", (nufpcomfn *)readcfgIncludeCtx},
    {"TOYBODYCHAREND", fnCharAttribToyBodyEnd},
    {"PIRAKABODYCHAREND", fnCharAttribPirakaBodyEnd},
    {"FACECHAREND", fnCharAttribFaceEnd},
    {"NEWTOYWEAPONCHAREND", fnCharAttribToyWeaponNewEnd},
    {"SPINECHAREND", fnCharAttribSpineEnd},
    {"CHARACTER", fnCharAttribCharacter},
    {"ENDCHARACTER", (nufpcomfn *)xChAttribEndCharacter},
    {"END", (nufpcomfn *)xChAttribEndCharacter},
    {NULL, NULL},
};

/* The character attribute file's table (the character blocks' keywords). */
NUFPCOMJMP cfgtab_CharAttrib[59] = {
    {"TOYBODYCHAR", fnCharAttribToyBody},
    {"TOYBODYCHARBEGIN", fnCharAttribToyBodyBegin},
    {"PIRAKABODYCHAR", fnCharAttribPirakaBody},
    {"PIRAKABODYCHARBEGIN", fnCharAttribPirakaBodyBegin},
    {"PIRAKASPINECHAR", NULL},
    {"Begin", fnCharAttribBegin},
    {"RadiusXZ", fnCharAttribRadiusXZ},
    {"StandHeight", fnCharAttribStandHeight},
    {"CrouchHeight", fnCharAttribCrouchHeight},
    {"WalkSpeed", fnCharAttribWalkSpeed},
    {"SideStepSpeed", fnCharAttribSideStepSpeed},
    {"TurnSpeed", fnCharAttribTurnSpeed},
    {"GlideSpeed", fnCharAttribGlideSpeed},
    {"GlideYSpeed", fnCharAttribGlideYSpeed},
    {"JumpYSpeed", fnCharAttribJumpYSpeed},
    {"SineMoveMagX", fnCharAttribSineMoveMagX},
    {"SineMoveMagY", fnCharAttribSineMoveMagY},
    {"SineMovePeriodX", fnCharAttribSineMovePeriodX},
    {"SineMovePeriodY", fnCharAttribSineMovePeriodY},
    {"HudType", fnCharAttribHudType},
    {"HudReticleName", (nufpcomfn *)NuEmptyFolded},
    {"HudReticleTargetedName", (nufpcomfn *)NuEmptyFolded},
    {"HudBorderName", fnCharAttribHudBorderName},
    {"FOV", fnCharAttribFOV},
    {"SPINECHAR", fnCharAttribSpine},
    {"SPINECHARBEGIN", fnCharAttribSpineBegin},
    {"FACECHAR", fnCharAttribFace},
    {"FACECHARBEGIN", fnCharAttribFaceBegin},
    {"TOYWEAPONCHAR", fnCharAttribToyWeapon},
    {"NEWTOYWEAPONCHAR", fnCharAttribToyWeaponNew},
    {"NEWTOYWEAPONCHARBEGIN", fnCharAttribToyWeaponNewBegin},
    {"NUMCUTSCENES", fnCharAttribNumCutscenes},
    {"CUTSCENE", (nufpcomfn *)NuEmptyFolded},
    {"WeaponMagnify", fnCharAttribWeaponMagnify},
    {"WeaponSpread", fnCharAttribWeaponSpread},
    {"WeaponHot", fnCharAttribWeaponHot},
    {"WeaponShotsPerRound", fnCharAttribWeaponShotsPerRound},
    {"WeaponAimType", fnCharAttribWeaponAimType},
    {"WeaponAimRecoil", fnCharAttribWeaponRecoil},
    {"WeaponHeat", fnCharAttribWeaponHeat},
    {"WeaponCool", fnCharAttribWeaponCool},
    {"WeaponFireDelay", fnCharAttribWeaponFireDelay},
    {"WeaponFireInitialDelay", fnCharAttribWeaponFireInitialDelay},
    {"WeaponMuzzle", fnCharAttribWeaponMuzzleObj},
    {"WeaponMuzzleFade", fnCharAttribWeaponMuzzleFade},
    {"WeaponMuzzleAngDelta", fnCharAttribWeaponMuzzleAngDelta},
    {"WeaponMuzzleAngOffset", fnCharAttribWeaponMuzzleAngOffset},
    {"WeaponMuzzleVFX", fnCharAttribWeaponMuzzleVFX},
    {"WeaponMuzzlePTL", fnCharAttribWeaponMuzzlePTL},
    {"WeaponMuzzleOffVFX", fnCharAttribWeaponMuzzleOffVFX},
    {"BulletType", fnCharAttribBulletType},
    {"DebouncedFire", fnCharAttribDebouncedFire},
    {"ControlledDetonate", fnCharAttribControlledDetonate},
    {"ShoulderCamBase", fnCharAttribShoulderCamBase},
    {"End", fnCharAttribEnd},
    {"HEADEXPOSIONPART", fnCharAttribHeadExplosionPartName},
    {"HEADEXPOSIONPARTICLE", fnCharAttribHeadExplosionParticleName},
    {"CHARACTERATTRIBEND", fnCharAttribEndCharacter},
    {NULL, NULL},
};
