// from matohero src/game/lev.cpp
#include "game/effectsmgr.h"
#include "game/lev.h"
#include "game/gamesys.h"
#include "game/frontend.h"
#include "game/soundmgr.h"
#include "game/scenemgr.h"

extern "C" {
#include <string.h>
#include <stdio.h>
}

extern "C" {
#include "nu2api/nucore/nustring.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nucore/nufpar.h"
#include "nu2api/numath/nuvec.h"
}

typedef char SizeCheck_leveldata[sizeof(leveldata_s) == 0xcf0 ? 1 : -1];
typedef char SizeCheck_AmbArea[sizeof(AMB_AREA) == 0x50 ? 1 : -1];
typedef char SizeCheck_pseg[sizeof(PUZZLESEGMENT) == 0x1f0 ? 1 : -1];
typedef char SizeCheck_puzzle[sizeof(PUZZLE) == 0xa0 ? 1 : -1];
typedef char SizeCheck_shoot[sizeof(SHOOTABLEINIT) == 0x190 ? 1 : -1];
typedef char SizeCheck_ff[sizeof(FORCEFIELDINIT) == 0x28 ? 1 : -1];
typedef char SizeCheck_TintSpline[sizeof(TINTSPLINE) == 0x50 ? 1 : -1];

/* Placeholder globals of other game files. */
extern char *DAT_006509e8;
extern NAMEID CDiffCreNameList[4];
extern NAMEID LevTypeConvertList[11];
extern NAMEID LevelStatusList[10];
extern CreatureData CData;
extern NAMEID BossCDataNameList[37];
extern LevelManager *DAT_006517c0;
extern int *DAT_0064dc44;

/* Parser statics (the level or lighting section being read). */
leveldata_s *Lev;

static LEVELCONTROL *Control;

static CONTEXTMOVEINIT *ContextMoveInit;

static CONTEXTCAMERAINIT *ContextCameraInit;

static SHOOTABLEINIT *ShootableInit;

static SHOOTABLEEXTRA *ShootableExtra;

static FORCEFIELDINIT *ForceFieldInit;

static int ShootableVulnInit;

static int ParseGameCriticalProgress;

static PUZZLE *PuzzleInit;

static int CurrentLevelsAvailMatched;

static LIGHTDEF *CurrentLight;

static int LevelSetInsert;

static char xCurColour = -1;

static int LevelSetInsertIndx;

static PUZZLESEGMENT *parSeg;

LevelsAvailData *LevelsAvail;

extern NAMEID ColourList[18];
extern NAMEID VulnerableList[24];
extern NUFPCOMJMP cfgtab_LevelControl[14];
extern NUFPCOMJMP cfgtab_ContextMovement[19];
extern NUFPCOMJMP cfgtab_ContextCamera[8];
extern NUFPCOMJMP cfgtab_ShootableExtra[3];
extern NUFPCOMJMP cfgtab_Shootable[52];
extern NUFPCOMJMP cfgtab_ForceField[7];
extern NUFPCOMJMP cfgtab_PuzzleCutscene[46];
extern NUFPCOMJMP cfgtab_Level[48];
extern NUFPCOMJMP cfgtab_Puzzle[20];
extern NUFPCOMJMP cfgtab_upgradeWeaponLevels[3];
extern NUFPCOMJMP cfgtab_upgradeHealthLevels[3];
extern NUFPCOMJMP cfgtab_upgradeAbilityLevels[3];
extern NUFPCOMJMP cfgtab_upgradeLevels[5];
extern NUFPCOMJMP cfgtab_SceneLight[6];
extern NUFPCOMJMP cfgtab_Global[24];
extern NUFPCOMJMP cfgtab_DifficultyLevel[3];
extern NUFPCOMJMP cfgtab_LevelsAvailIgnore[2];
extern NUFPCOMJMP cfgtab_LevelsAvail[5];
extern NUFPCOMJMP cfgtab_UnlockBonus[5];
char *readcfgStringAlloc(char *String);
char *readcfgStringAllocBuff(char *String, VARIPTR *Buff, VARIPTR End);
CutInfo *CreateCutInfo(MemoryBuffer &Mem);
CutSceneInfo *CreateCutSceneInfo(MemoryBuffer &Mem);
SceneInfo *CreateSceneInfo(MemoryBuffer &Mem);
CharacterInfo *CreateCharacterInfo(MemoryBuffer &Mem);
extern VARIPTR *ParseBufferPtr;
extern VARIPTR ParseBufferEnd;

static LIGHTDEF DefaultLights = {{{1.5f, 1.5f, 1.5f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}},
                                 {-0.2628f, 0.8496f, -0.8052f},
                                 {{-0.219f, 0.708f, -0.671f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}},
                                 {1.0f, 1.0f, 1.0f, 0.0f},
                                 1.2f};

void SetSceneLights() {
    LIGHTDEF *Light;

    Light = (LIGHTDEF *)(DAT_006509e8 + 0x1f8);
    if (DAT_006509e8 == 0) {
        Light = &DefaultLights;
    }
    NuRndrSetDirectionalLights(&Light->Direction[0], &Light->Colour[0], &Light->Direction[1], &Light->Colour[1], &Light->Direction[2],
                               &Light->Colour[2]);
    NuRndrSetAmbientLight((NUVEC *)&Light->Ambient);
    NuRndrSetSpecularLight(&Light->DirectionSpec, 0);
}

int FindLevelSlotByName(char *Name) {
    int i;

    if (LevelsAvail != 0 && Name != 0 && *Name != 0) {
        for (i = 0; i < LevelsAvail->NumLevelsAvail; i++) {
            if (NuStrICmp(Name, LevelsAvail->LevelName[i]) == 0) {
                return i;
            }
        }
    }
    return -1;
}

leveldata_s *AssesAllAvailableLevels(VARIPTR *Ptr, VARIPTR End) {
    int i;
    int j;
    int Last;

    if (LevelsAvail == 0) {
        return (leveldata_s *)LevelsAvail;
    }
    for (i = 0; i < LevelsAvail->NumLevelSets; i++) {
        LevelsAvail->LevelSet[i].NumLevels = 0;
        if (i >= LevelsAvail->NumLevelSets - 1) {
            Last = LevelsAvail->NumLevelsAvail;
        } else {
            Last = LevelsAvail->LevelSet[i + 1].Indx;
        }
        for (j = LevelsAvail->LevelSet[i].Indx; j < Last; j++) {
            if (LevelsAvail->LevelCFGPath[j] != 0) {
                LevelsAvail->LevelType[j] = LevelsAvail->LevelSet[i].LevType;
                LevelsAvail->LevelTypeSlot[j] = LevelsAvail->LevelSet[i].NumLevels;
                LevelsAvail->LevelSet[i].NumLevels++;
                LevelsAvail->LevelSetSlot[j] = i;
            }
        }
    }
    return (leveldata_s *)LevelsAvail;
}

int ChangeLevel(int NextSlot, int FEndStart) {
    Game.FrontEndEnterLocation = FEndStart;
    if (NextSlot != -1 && Game.QuitLevelTimer == 0 && Game.QuitLevelNow == 0 && LevelsAvail->LevelName[NextSlot] != 0) {
        Game.LevelSlotToLoad = NextSlot;
        Game.QuitLevelTimer = 10;
        DAT_006517c0->FadeOutLevelNow = 1;
        if (DAT_0064dc44 != 0) {
            ((FrontEnd *)DAT_0064dc44)->ChangingLevel = 1;
        }
        return 1;
    }
    return 0;
}

int FindLevelByName(char *name) {
    int i;

    if (LevelsAvail != 0 && name != 0) {
        for (i = 0; i < LevelsAvail->NumLevelsAvail; i++) {
            if (NuStrICmp(LevelsAvail->LevelName[i], name) == 0) {
                return i;
            }
        }
    }
    return -1;
}

/* PS2: ChangeLevel(char *Name, int FEndStart). */
void ChangeLevel(char *Name, int FEndStart) {
    ChangeLevel(FindLevelByName(Name), FEndStart);
}

void xGScene(NUFPAR *Fp) {
    MemoryBuffer Mem(ParseBufferPtr, &ParseBufferEnd);
    CutInfo *info;
    SceneInfo *si;

    if (Lev != 0) {
        if (Lev->LevelCutscenes == 0) {
            Lev->LevelCutscenes = CreateCutInfo(Mem);
        }
        info = Lev->LevelCutscenes;
    } else {
        if (CutSceneManager::GlobalCutInfo == 0) {
            CutSceneManager::GlobalCutInfo = CreateCutInfo(Mem);
        }
        info = CutSceneManager::GlobalCutInfo;
    }
    NuFParGetWord(Fp);
    for (si = info->sceneInfo.head; si != 0; si = si->next) {
        if (NuStrICmp(Fp->wbuff, si->file) == 0) {
            return;
        }
    }
    si = CreateSceneInfo(Mem);
    si->next = 0;
    si->prev = info->sceneInfo.tail;
    if (info->sceneInfo.tail != 0) {
        info->sceneInfo.tail->next = si;
    }
    info->sceneInfo.tail = si;
    if (info->sceneInfo.head == 0) {
        info->sceneInfo.head = si;
    }
    info->sceneInfo.m_count++;
    si->file = Mem.MemAllocString(Fp->wbuff);
}

void xCutscene(NUFPAR *Fp) {
    MemoryBuffer Mem(ParseBufferPtr, &ParseBufferEnd);
    char Str[256];
    char *File;
    CutSceneInfo *csi;
    CutInfo *info;
    SceneInfo *si;
    CharacterInfo *ci;
    int scanning;

    if (Lev != 0) {
        if (Lev->LevelCutscenes == 0) {
            Lev->LevelCutscenes = CreateCutInfo(Mem);
        }
        info = Lev->LevelCutscenes;
    } else {
        if (CutSceneManager::GlobalCutInfo == 0) {
            CutSceneManager::GlobalCutInfo = CreateCutInfo(Mem);
        }
        info = CutSceneManager::GlobalCutInfo;
    }
    csi = CreateCutSceneInfo(Mem);
    csi->next = 0;
    csi->prev = info->cutSceneInfo.tail;
    if (info->cutSceneInfo.tail != 0) {
        info->cutSceneInfo.tail->next = csi;
    }
    info->cutSceneInfo.tail = csi;
    if (info->cutSceneInfo.head == 0) {
        info->cutSceneInfo.head = csi;
    }
    info->cutSceneInfo.m_count++;
    NuFParGetWord(Fp);
    csi->name = Mem.MemAllocString(Fp->wbuff);
    scanning = 2;
    do {
        NuFParGetWord(Fp);
        if (NuStrIStr(Fp->wbuff, ".cu2") != 0) {
            if (Lev != 0) {
                NuStrCpy(Str, Lev->Path);
                NuStrCat(Str, "\\");
            } else {
                NuStrCpy(Str, "");
            }
            NuStrCat(Str, Fp->wbuff);
            csi->file = readcfgStringAlloc(Str);
            csi->force_instanced = 0;
            csi->rate = 30.0f;
            csi->gcutscene = 0;
            csi->inst = 0;
        } else {
            if (NuStrICmp(Fp->wbuff, "instanced") == 0) {
                csi->force_instanced = 1;
            } else {
                if (NuStrIStr(Fp->wbuff, "search") != 0) {
                    csi->search[0] = Mem.MemAllocString(Fp->wbuff + NuStrLen("search="));
                } else {
                    if (NuStrIStr(Fp->wbuff, "replace") != 0) {
                        csi->replace[0] = Mem.MemAllocString(Fp->wbuff + NuStrLen("replace="));
                    } else if (NuStrIStr(Fp->wbuff, ".ghg") != 0) {
                        for (ci = info->characterInfo.head; ci != 0; ci = ci->next) {
                            if (NuStrICmp(Fp->wbuff, ci->file) == 0) {
                                break;
                            }
                        }
                        if (ci == 0) {
                            ci = CreateCharacterInfo(Mem);
                            ci->next = 0;
                            ci->prev = info->characterInfo.tail;
                            if (info->characterInfo.tail != 0) {
                                info->characterInfo.tail->next = ci;
                            }
                            info->characterInfo.tail = ci;
                            if (info->characterInfo.head == 0) {
                                info->characterInfo.head = ci;
                            }
                            info->characterInfo.m_count++;
                            ci->name = Mem.MemAllocString(csi->name);
                            ci->file = Mem.MemAllocString(Fp->wbuff);

                            csi->charinfo = ci;
                        } else {
                            csi->charinfo = ci;
                        }
                    } else if (NuStrIStr(Fp->wbuff, ".gsc") != 0) {
                        File = Fp->wbuff;
                        for (si = info->sceneInfo.head; si != 0; si = si->next) {
                            if (NuStrICmp(File, si->file) == 0) {
                                break;
                            }
                        }
                        if (si == 0) {
                            si = CreateSceneInfo(Mem);
                            si->next = 0;
                            si->prev = info->sceneInfo.tail;
                            if (info->sceneInfo.tail != 0) {
                                info->sceneInfo.tail->next = si;
                            }
                            info->sceneInfo.tail = si;
                            if (info->sceneInfo.head == 0) {
                                info->sceneInfo.head = si;
                            }
                            info->sceneInfo.m_count++;
                            si->file = Mem.MemAllocString(File);
                        }
                        csi->sceneinfo = si;
                        NuFParGetWord(Fp);
                        if (NuStrICmp(Fp->wbuff, "NOLOAD") == 0) {
                            csi->sceneinfo->NoLoad = 1;
                        } else {
                            csi->sceneinfo->NoLoad = 0;
                        }
                    } else if (*Fp->wbuff == 0) {
                        scanning--;
                    }
                }
            }
        }
    } while (scanning != 0);
}

void xMusic(NUFPAR *Fp) {
    int track;
    float seek_point;
    int found_zero_once;

    NuFParGetWord(Fp);
    if (Lev != 0 && theSoundManager != 0) {
        track = Lev->LevelMusicCount;
        Lev->LevelMusicCount++;
        Lev->LevelMusic[track].Track = theSoundManager->FindStreamByName(Fp->wbuff);
        found_zero_once = 0;
        while (Lev->LevelMusic[track].NumSeek < 5) {
            seek_point = NuFParGetFloat(Fp);
            Lev->LevelMusic[track].Seek[Lev->LevelMusic[track].NumSeek] = seek_point;
            Lev->LevelMusic[track].NumSeek++;
            if (seek_point == 0.0f) {
                if (found_zero_once != 0) {
                    Lev->LevelMusic[track].NumSeek--;
                    return;
                }
                found_zero_once = 1;
            }
        }
    }
}

void xSfxPakFile(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    if (Lev != 0 && theSoundManager != 0) {
        Lev->SfxPakName = readcfgStringAlloc(Fp->wbuff);
    }
}

void xEnvBright(NUFPAR *Fp) {
    Lev->EnvBright = NuFParGetInt(Fp) << 24;
}

void xIntEnvBright(NUFPAR *Fp) {
    Lev->IntEnvBright = NuFParGetInt(Fp) << 24;
}

void xPath(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    Lev->Path = readcfgStringAlloc(Fp->wbuff);
}

void xRadar(NUFPAR *Fp) {
    int more;

    Lev->NumRadarLevels = 1;
    more = NuFParGetWord(Fp);
    while (more != 0 && Lev->NumRadarLevels < 8) {
        Lev->RadarLevelName[Lev->NumRadarLevels] = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
        Lev->NumRadarLevels++;
        more = NuFParGetWord(Fp);
    }
}

void xCanIgnoreRemap(NUFPAR *Fp) {
    Lev->CanIgnoreCreatureRemaps = 1;
}

void xWaitIntroCutscene(NUFPAR *Fp) {
    Lev->WaitIntroCutscene = 1;
}

void xScene(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    Lev->SceneName = readcfgStringAlloc(Fp->wbuff);
}

void xLevelExtraThing(NUFPAR *Fp) {
    if (Lev->NumLevelExtraThings < 4) {
        NuFParGetWord(Fp);
        Lev->LevelExtraThingNames[Lev->NumLevelExtraThings] = readcfgStringAlloc(Fp->wbuff);
        Lev->LevelExtraThingParams[Lev->NumLevelExtraThings] = NuFParGetInt(Fp);
        Lev->NumLevelExtraThings++;
    }
}

void xSkies(NUFPAR *Fp) {
    Lev->SkydomeIndex[0] = NuFParGetInt(Fp);
    Lev->SkydomeIndex[1] = NuFParGetInt(Fp);
}

void xStartPos(NUFPAR *Fp) {
    Lev->StartPos.x = NuFParGetFloat(Fp);
    Lev->StartPos.y = NuFParGetFloat(Fp);
    Lev->StartPos.z = NuFParGetFloat(Fp);
    Lev->StartAng.y = NuFParGetInt(Fp);
}

void xEndLevelControl(NUFPAR *Fp) {
    NuFParPopCom(Fp);
    Control = 0;
}

void xLevelControl(NUFPAR *Fp) {
    NuFParPushCom(Fp, cfgtab_LevelControl);
    NuFParGetWord(Fp);
}

void xNewToa(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    Lev->NewToaId = ConvertNameToId(ColourList, Fp->wbuff);
}

void xEndContextMove(NUFPAR *Fp) {
    NuFParPopCom(Fp);
    ContextMoveInit = 0;
}

void xContextMoveBounds(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ContextMoveInit->BoundsName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xContextMovePoint(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ContextMoveInit->PointName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xContextMoveInterest(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ContextMoveInit->InterestName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xContextMoveFront(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ContextMoveInit->FrontName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xContextMoveBack(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ContextMoveInit->BackName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xContextMoveCentre(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ContextMoveInit->CentreName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xContextMoveTarget(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ContextMoveInit->TargetName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xContextMoveTargetShootable(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ContextMoveInit->TargetShootableName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xContextMoveEdge(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ContextMoveInit->EdgeName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xContextMoveWaitStartMessage(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ContextMoveInit->WaitStartMessageName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    ContextMoveInit->WaitStartMessageVal = NuFParGetInt(Fp);
}

void xContextMoveWaitEndMessage(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ContextMoveInit->WaitEndMessageName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    ContextMoveInit->WaitEndMessageVal = NuFParGetInt(Fp);
}

void xContextMoveSetMessage(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ContextMoveInit->SetMessageName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    ContextMoveInit->SetMessageVal = NuFParGetInt(Fp);
}

void xContextMoveInactive(NUFPAR *Fp) {
    ContextMoveInit->InitActive = 0;
}

void xContextMoveClosed(NUFPAR *Fp) {
    ContextMoveInit->Closed = 1;
}

void xContextMoveAllowCheckpoint(NUFPAR *Fp) {
    ContextMoveInit->AllowCheckpoint = 1;
}

void xContextMoveAllowAbilityTarget(NUFPAR *Fp) {
    ContextMoveInit->AllowAbilityTarget = 1;
}

void xContextMoveTargetWidth(NUFPAR *Fp) {
    ContextMoveInit->TargetWidth = NuFParGetFloat(Fp);
}

void xContextMove(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ContextMoveInit = (CONTEXTMOVEINIT *)((ParseBufferPtr->intaddr + 3) & 0xfffffffc);
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 3) & 0xfffffffc;
    ParseBufferPtr->intaddr += sizeof(CONTEXTMOVEINIT);
    memset(ContextMoveInit, 0, sizeof(CONTEXTMOVEINIT));
    ContextMoveInit->Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    ContextMoveInit->Closed = 0;
    ContextMoveInit->AllowCheckpoint = 0;
    ContextMoveInit->AllowAbilityTarget = 0;
    ContextMoveInit->SetMessageVal = -1;
    ContextMoveInit->WaitStartMessageVal = -1;
    ContextMoveInit->WaitEndMessageVal = -1;
    ContextMoveInit->InitActive = 1;
    ContextMoveInit->Next = Control->ContextMoveInit;
    Control->ContextMoveInit = ContextMoveInit;
    NuFParPushCom(Fp, cfgtab_ContextMovement);
    NuFParGetWord(Fp);
}

void xEndContextCamera(NUFPAR *Fp) {
    NuFParPopCom(Fp);
    ContextCameraInit = 0;
}

void xContextCameraDist(NUFPAR *Fp) {
    ContextCameraInit->CamDist = NuFParGetFloat(Fp);
}

void xContextCameraBounds(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ContextCameraInit->BoundsName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xContextCameraNoAuto(NUFPAR *Fp) {
    ContextCameraInit->NoAuto = 1;
}

void xContextCameraSpline(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ContextCameraInit->SplineName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xContextCameraInactive(NUFPAR *Fp) {
    ContextCameraInit->InitActive = 0;
}

void xContextCameraClosed(NUFPAR *Fp) {
    ContextCameraInit->Closed = 1;
}

void xContextCamera(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ContextCameraInit = (CONTEXTCAMERAINIT *)((ParseBufferPtr->intaddr + 3) & 0xfffffffc);
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 3) & 0xfffffffc;
    ParseBufferPtr->intaddr += sizeof(CONTEXTCAMERAINIT);
    memset(ContextCameraInit, 0, sizeof(CONTEXTCAMERAINIT));
    ContextCameraInit->Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    ContextCameraInit->InitActive = 1;
    ContextCameraInit->Closed = 0;
    ContextCameraInit->CamDist = 1.0f;
    ContextCameraInit->Next = Control->ContextCameraInit;
    Control->ContextCameraInit = ContextCameraInit;
    NuFParPushCom(Fp, cfgtab_ContextCamera);
    NuFParGetWord(Fp);
}

void xEndShootableExtra(NUFPAR *Fp) {
    NuFParPopCom(Fp);
    ShootableExtra = 0;
}

void xShootableExtraRespawnGoldPuzzle(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ShootableExtra->RespawnGoldPuzzleName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xShootableExtra(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ShootableExtra = (SHOOTABLEEXTRA *)((ParseBufferPtr->intaddr + 15) & 0xfffffff0);
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 15) & 0xfffffff0;
    ParseBufferPtr->intaddr += sizeof(SHOOTABLEEXTRA);
    memset(ShootableExtra, 0, sizeof(SHOOTABLEEXTRA));
    ShootableExtra->Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    ShootableExtra->Next = Control->ShootableExtra;
    Control->ShootableExtra = ShootableExtra;
    NuFParPushCom(Fp, cfgtab_ShootableExtra);
    NuFParGetWord(Fp);
}

void xEndShootable(NUFPAR *Fp) {
    SHOOTABLEINIT *init;

    NuFParPopCom(Fp);
    if (ShootableInit != 0) {
        if (ShootableInit->LegoTarget == 100) {
            if (ShootableInit->Vortex) {
                ShootableInit->LegoTarget = 3;
            } else {
                ShootableInit->LegoTarget = ShootableInit->Grow;
            }
        }
        if ((ShootableInit->Vulnerable & 0xe03f7f) == 0) {
            ShootableInit->Vulnerable |= 0xe00000;
        }
        init = ShootableInit;
        ShootableInit = 0;
        if ((init->Vulnerable & 0x3f7f) == 0) {
            init->Vulnerable |= 0x7f;
        }
    } else {
        ShootableInit = 0;
    }
}

void xShootableObj(NUFPAR *Fp) {
    char *name;

    NuFParGetWord(Fp);
    ShootableInit->Objs[ShootableInit->NumCombinedObjs].Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    NuFParGetWord(Fp);
    name = Fp->wbuff;
    if (name != 0) {
        ShootableInit->Objs[ShootableInit->NumCombinedObjs].OtherName = readcfgStringAllocBuff(name, ParseBufferPtr, ParseBufferEnd);
    }
    ShootableInit->NumCombinedObjs++;
}

void xShootableDynoMass(NUFPAR *Fp) {
    ShootableInit->DynoMass = NuFParGetFloat(Fp);
}

void xShootableSetMessage(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ShootableInit->MessageName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    ShootableInit->MessageMode = 1;
    ShootableInit->MessageVal = NuFParGetFloat(Fp);
}

void xShootableAddMessage(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ShootableInit->MessageName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    ShootableInit->MessageMode = 2;
    ShootableInit->MessageVal = NuFParGetFloat(Fp);
}

void xShootableEffect(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ShootableInit->EffectName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xShootableDetonatePart(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ShootableInit->DetonatePartName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xShootableDetonateSFX(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ShootableInit->DetonateSFXName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xShootableForceField(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ShootableInit->ForceFieldName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xShootableLegoTarget(NUFPAR *Fp) {
    ShootableInit->LegoTarget = NuFParGetInt(Fp);
}

void xShootableMaxTargetRange(NUFPAR *Fp) {
    ShootableInit->MaxTargetRange = NuFParGetFloat(Fp);
}

void xShootableStopOnPuzzle(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ShootableInit->StopOnPuzzleName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xShootableInitialHits_(NUFPAR *Fp) {
    ShootableInit->InitialHits = NuFParGetInt(Fp);
}

void xShootableNotLockable(NUFPAR *Fp) {
    ShootableInit->NotLockable = 1;
}

void xShootableRefOnly(NUFPAR *Fp) {
    ShootableInit->RefOnly = 1;
}

void xShootableS2CLoop(NUFPAR *Fp) {
    ShootableInit->S2CLoop = 1;
    ShootableInit->S2CLoopMax = NuFParGetInt(Fp);
}

void xShootableTargetable_(NUFPAR *Fp) {
    ShootableInit->Targetable = 0;
}

void xShootableBlastRadius(NUFPAR *Fp) {
    ShootableInit->BlastRadius = NuFParGetFloat(Fp);
}

void xShootableBlastDamage(NUFPAR *Fp) {
    ShootableInit->BlastDamage = NuFParGetInt(Fp);
}

void xShootableHighPriority(NUFPAR *Fp) {
    ShootableInit->HighPriority = 1;
}

void xShootableInvMessageName_(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ShootableInit->InvMessageName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    ShootableInit->InvMessageVal = NuFParGetFloat(Fp);
}

void xShootableHiddenByShootableName_(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ShootableInit->HiddenByShootableName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xShootableHiddenByPuzzle(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ShootableInit->HiddenByPuzzleName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xShootableTargetHiddenByShootableName_(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ShootableInit->TargetHiddenByShootableName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xShootableWobbleScale(NUFPAR *Fp) {
    ShootableInit->WobbleScale = NuFParGetFloat(Fp);
}

void xShootableHealthPickupChance_(NUFPAR *Fp) {
    ShootableInit->HealthPickupChance = NuFParGetFloat(Fp);
}

void xShootableCamRel(NUFPAR *Fp) {
    ShootableInit->CamRel = NuFParGetFloat(Fp);
}

void xShootableSpline(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ShootableInit->SplineName = readcfgStringAlloc(Fp->wbuff);
}

void xShootableRandomTimeMin_(NUFPAR *Fp) {
    ShootableInit->RandomTimeMin = NuFParGetFloat(Fp);
    ShootableInit->RandomTimeMax = NuFParGetFloat(Fp);
}

void xShootableSpawnDelay(NUFPAR *Fp) {
    ShootableInit->SpawnDelay = NuFParGetFloat(Fp);
}

void xShootableContactDamage(NUFPAR *Fp) {
    ShootableInit->ContactDamage = 1;
    ShootableInit->ContactDamageAmount = NuFParGetInt(Fp);
}

void xShootableRespawnGoldPuzzle(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ShootableInit->RespawnGoldPuzzleName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xForceFieldDrawObjName_(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ForceFieldInit->DrawObjName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xForceFieldDeactivateTriggerName_(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ForceFieldInit->DeactivateTriggerName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xForceFieldDeactiveTime(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ForceFieldInit->DeactiveTime = NuFParGetFloat(Fp);
}

void xForceFieldReactivateReset(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ForceFieldInit->ReactivateResetName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xForceFieldMessageName_(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ForceFieldInit->MessageName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    ForceFieldInit->DeactivateMessageVal = NuFParGetFloat(Fp);
    ForceFieldInit->ActivateMessageVal = NuFParGetFloat(Fp);
}

void xPuzzleCompletedByUnlockY_(NUFPAR *Fp) {
    PuzzleInit->CompletedByUnlockY = NuFParGetInt(Fp);
    PuzzleInit->CompletedByUnlockX = NuFParGetInt(Fp);
}

void xPuzzleSetMessage(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    PuzzleInit->MessageName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    PuzzleInit->MessageMode = 1;
    PuzzleInit->MessageVal = NuFParGetFloat(Fp);
}

void xPuzzleAddMessage(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    PuzzleInit->MessageName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    PuzzleInit->MessageMode = 2;
    PuzzleInit->MessageVal = NuFParGetFloat(Fp);
}

void xPuzzleHiddenByPuzzleName_(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    PuzzleInit->HiddenByPuzzleName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xPuzzleHiddenByShootableName_(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    PuzzleInit->HiddenByShootableName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xPuzzleRepeatTime(NUFPAR *Fp) {
    PuzzleInit->RepeatTime = NuFParGetFloat(Fp);
}

void xPuzzleCutsceneCanisterHiddenId_(NUFPAR *Fp) {
    parSeg->CanisterHiddenId = NuFParGetInt(Fp);
}

void xPuzzleCutsceneTriggerRadius_(NUFPAR *Fp) {
    parSeg->TriggerRadius = NuFParGetFloat(Fp);
}

void xPuzzleCutscenePlayRate_(NUFPAR *Fp) {
    parSeg->PlayRate = NuFParGetFloat(Fp);
}

void xPuzzleCutsceneConstractCollision2D_(NUFPAR *Fp) {
    parSeg->ConstractCollision2D = NuFParGetFloat(Fp);
}

void xPuzzleCutsceneConstractCollisionSpline(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parSeg->ConstractCollisionSplineName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xPuzzleCutsceneBecomeShootableType_(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parSeg->BecomeShootableType = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    NuFParGetWord(Fp);
    parSeg->BecomeShootableName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xPuzzleCutsceneMinLegoPickups_(NUFPAR *Fp) {
    parSeg->MinLegoPickups = NuFParGetInt(Fp);
    parSeg->MaxLegoPickups = NuFParGetInt(Fp);
}

void xPuzzleCutsceneTriggerBoundsName_(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parSeg->TriggerBoundsName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xPuzzleCutsceneAutomatic_(NUFPAR *Fp) {
    parSeg->Automatic = 1;
    parSeg->NoHoldButton = 1;
}

void xPuzzleCutsceneWaitMessage(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parSeg->WaitMessageName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    parSeg->WaitMessageVal = NuFParGetFloat(Fp);
}

void xPuzzleCutsceneShockwave(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parSeg->ShockwaveName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xPuzzleCutsceneShockwaveVFX(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parSeg->ShockwaveVFX = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xPuzzleCutsceneResetfirst(NUFPAR *Fp) {
    parSeg->ResetFirst = 1;
}

void xPuzzleCutsceneExplodePartName_(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parSeg->ExplodePartName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xPuzzleCutsceneFailTime(NUFPAR *Fp) {
    parSeg->FailTime = NuFParGetFloat(Fp);
}

void xPuzzleCutsceneHidehotspot(NUFPAR *Fp) {
    parSeg->HideHotSpot = 1;
}

void xPuzzleCutsceneResetToFrame(NUFPAR *Fp) {
    parSeg->ResetToFrame = NuFParGetInt(Fp);
}

void xPuzzleCutsceneIsMagnet(NUFPAR *Fp) {
    parSeg->IsMagnet = 1;
}

void xPuzzleCutsceneNoHoldButton_(NUFPAR *Fp) {
    parSeg->NoHoldButton = 1;
    parSeg->NoPressButton = 1;
    parSeg->HoldDuration = 0;
}

void xPuzzleCutsceneNomagnet(NUFPAR *Fp) {
    parSeg->NoMagnet = 1;
}

void xPuzzleCutsceneNoLockCamera(NUFPAR *Fp) {
    parSeg->NoLockCamera = 1;
}

void xPuzzleCutsceneLockCamera(NUFPAR *Fp) {
    parSeg->LockCamera = 1;
}

void xPuzzleCutsceneMagnetShake(NUFPAR *Fp) {
    parSeg->MagnetShake = 1;
}

void xPuzzleCutsceneHiddenByShootableName_(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parSeg->HiddenByShootableName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xPuzzleCutsceneHideEntireCutscene_(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parSeg->HideEntireCutscene = 1;
    parSeg->HiddenByShootableName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xPuzzleCutsceneHaloX_(NUFPAR *Fp) {
    parSeg->HaloX = NuFParGetFloat(Fp);
    parSeg->HaloY = NuFParGetFloat(Fp);
}

void xPuzzleCutsceneRepeat(NUFPAR *Fp) {
    parSeg->Repeat = 1;
}

void xPuzzleCutsceneNojiggy(NUFPAR *Fp) {
    parSeg->NoJiggy = 1;
}

void xPuzzleCutsceneYOffset(NUFPAR *Fp) {
    parSeg->YOff = NuFParGetFloat(Fp);
}

void xPuzzleYOffset(NUFPAR *Fp) {
    PuzzleInit->YOff = NuFParGetFloat(Fp);
}

void xPuzzleRadarVisible_(NUFPAR *Fp) {
    PuzzleInit->RadarVisible = 1;
}

void xPuzzleResetToCheckpoint(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    PuzzleInit->ResetToCheckpointName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

void xShootableZamorspheres(NUFPAR *Fp) {
    int i;

    for (i = 0; i < 3; i++) {
        ShootableInit->NumZamorspheres[i] = NuFParGetInt(Fp);
    }
}

void xShootableCanisters(NUFPAR *Fp) {
    int i;

    for (i = 0; i < 2; i++) {
        ShootableInit->NumCanisters[i] = NuFParGetInt(Fp);
    }
}

void xShootableMask(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ShootableInit->LegoMaskPickup = ConvertNameToId(ColourList, Fp->wbuff) + 1;
}

void xShootableReallyNotTargetable(NUFPAR *Fp) {
    ShootableInit->Targetable = 0;
    ShootableInit->ReallyNotTargetable = 1;
}

void xShootableVulnerable(NUFPAR *Fp) {
    int Flags;

    NuFParGetWord(Fp);
    Flags = ConvertNameToId(VulnerableList, Fp->wbuff);
    if (Flags != -1) {
        if (ShootableVulnInit == 0) {
            ShootableInit->Vulnerable = 0;
        }
        Flags |= ShootableInit->Vulnerable;
        ShootableVulnInit = 1;
        ShootableInit->Vulnerable = Flags;
    }
}

void xShootableNotVulnerable(NUFPAR *Fp) {
    int Flags;

    NuFParGetWord(Fp);
    Flags = ConvertNameToId(VulnerableList, Fp->wbuff);
    if (Flags != -1) {
        ShootableInit->NotVulnerable |= Flags;
    }
}

void xShootableCollRadius(NUFPAR *Fp) {
    ShootableInit->CollRadius = NuFParGetFloat(Fp);
    ShootableInit->CollRadiusYScale = NuFParGetFloat(Fp);
    if (ShootableInit->CollRadiusYScale == 0.0f) {
        ShootableInit->CollRadiusYScale = 1.0f;
    }
}

void xShootableVortex(NUFPAR *Fp) {
    ShootableInit->Vortex = 1;
    if (NuStrICmp(Fp->wbuff, "BOSSVORTEX") == 0) {
        ShootableInit->BossVortex = 1;
    }
    NuFParGetWord(Fp);
    if (NuStrICmp(Fp->wbuff, "BOMB") == 0) {
        ShootableInit->SmartBomb = 1;
    }
}

void xShootableNoRayCast(NUFPAR *Fp) {
    ShootableInit->NoRayCast = 1;
}

void xShootableCritProgress(NUFPAR *Fp) {
    ParseGameCriticalProgress++;
    ShootableInit->GameCriticalProgress = ParseGameCriticalProgress;
}

void xShootable(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ShootableInit = (SHOOTABLEINIT *)((ParseBufferPtr->intaddr + 15) & 0xfffffff0);
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 15) & 0xfffffff0;
    ParseBufferPtr->intaddr += sizeof(SHOOTABLEINIT);
    InitShootableInit(ShootableInit, 0, readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd));
    ShootableInit->Next = Control->ShootableInit;
    ShootableVulnInit = 0;
    Control->ShootableInit = ShootableInit;
    NuFParPushCom(Fp, cfgtab_Shootable);
    NuFParGetWord(Fp);
}

void xShootableAmend(NUFPAR *Fp) {
    SHOOTABLEINIT *BaseInit;
    SHOOTABLEINIT *MatchInit;

    NuFParGetWord(Fp);
    ShootableInit = (SHOOTABLEINIT *)((ParseBufferPtr->intaddr + 15) & 0xfffffff0);
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 15) & 0xfffffff0;
    ParseBufferPtr->intaddr += sizeof(SHOOTABLEINIT);
    MatchInit = 0;
    for (BaseInit = Control->ShootableInit; BaseInit != 0 && MatchInit == 0; BaseInit = BaseInit->Next) {
        if (BaseInit->Amend == 0 && NuStrICmpWC(BaseInit->Name, Fp->wbuff, 0) == 0) {
            MatchInit = BaseInit;
        }
    }
    InitShootableInit(ShootableInit, MatchInit, readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd));
    ShootableInit->Amend = MatchInit;
    ShootableInit->Amended = 0;
    MatchInit->Amended = 1;
    ShootableInit->Next = Control->ShootableInit;
    Control->ShootableInit = ShootableInit;
    NuFParPushCom(Fp, cfgtab_Shootable);
    NuFParGetWord(Fp);
}

void xEndForceField(NUFPAR *Fp) {
    NuFParPopCom(Fp);
    ForceFieldInit = 0;
}

void xForceField(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ForceFieldInit = (FORCEFIELDINIT *)((ParseBufferPtr->intaddr + 15) & 0xfffffff0);
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 15) & 0xfffffff0;
    ParseBufferPtr->intaddr += sizeof(FORCEFIELDINIT);
    memset(ForceFieldInit, 0, sizeof(FORCEFIELDINIT));
    ForceFieldInit->Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    ForceFieldInit->Next = Control->ForceFieldInit;
    Control->ForceFieldInit = ForceFieldInit;
    NuFParPushCom(Fp, cfgtab_ForceField);
    NuFParGetWord(Fp);
}

void xEndPuzzle(NUFPAR *Fp) {
    NuFParPopCom(Fp);
    PuzzleInit = 0;
}

void xPuzzleReference(NUFPAR *Fp) {
    PuzzleInit->Ref = 1;
    PuzzleInit->Child = (PUZZLESFROMREF *)((ParseBufferPtr->intaddr + 15) & 0xfffffff0);
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 15) & 0xfffffff0;
    ParseBufferPtr->intaddr += 0xc8;
    memset(PuzzleInit->Child, 0, 0xc8);
}

void xPuzzleUnlockedBy(NUFPAR *Fp) {
    if (Game.GenFlags[0x93] == 0) {
        PuzzleInit->HiddenByUnlockY = NuFParGetInt(Fp);
        PuzzleInit->HiddenByUnlockX = NuFParGetInt(Fp);
    }
}

void xPuzzleUnlockedByCut(NUFPAR *Fp) {
    if (Game.GenFlags[0x93] == 0) {
        PuzzleInit->HiddenByUnlockCutY = NuFParGetInt(Fp);
        PuzzleInit->HiddenByUnlockCutX = NuFParGetInt(Fp);
    }
}

void xPuzzleColour(NUFPAR *Fp) {
    char *txt;

    NuFParGetWord(Fp);
    txt = NuStrIStr(Fp->wbuff, "upgrade");
    if (txt != 0) {
        *txt = 0;
        PuzzleInit->ColourUpgrade = 1;
    }
    PuzzleInit->Colour = ConvertNameToId(ColourList, Fp->wbuff);
    if (PuzzleInit->Colour == 0 || PuzzleInit->Colour == 1 || PuzzleInit->Colour == 2 || PuzzleInit->Colour == 3 ||
        PuzzleInit->Colour == 5) {
        PuzzleInit->ColourUpgrade = 1;
    }
}

void xPuzzleCutsceneStage(NUFPAR *Fp) {
    char *Stage;

    Stage = &parSeg->Stage;
    *Stage = NuFParGetInt(Fp);
    if (*Stage < PuzzleInit->Progress) {
        PuzzleInit->Progress = *Stage;
    }
}

void xPuzzleCutsceneColour(NUFPAR *Fp) {
    char *txt;

    NuFParGetWord(Fp);
    txt = NuStrIStr(Fp->wbuff, "upgrade");
    if (txt != 0) {
        *txt = 0;
        parSeg->SegColourUpgrade = 1;
    }
    parSeg->SegColour = ConvertNameToId(ColourList, Fp->wbuff);
    if (parSeg->SegColour == 0 || parSeg->SegColour == 1 || parSeg->SegColour == 2 || parSeg->SegColour == 3 || parSeg->SegColour == 5) {
        parSeg->SegColourUpgrade = 1;
    }
}

void xPuzzleCutsceneZamorspheres(NUFPAR *Fp) {
    int i;

    for (i = 0; i < 3; i++) {
        parSeg->NumZamorspheres[i] = NuFParGetInt(Fp);
    }
}

void xPuzzleCutsceneHopScale(NUFPAR *Fp) {
    parSeg->HopScale = NuFParGetFloat(Fp) * 8.0f;
    parSeg->HopAngScale = NuFParGetFloat(Fp);
}

void xPuzzleCutsceneResetToStage(NUFPAR *Fp) {
    parSeg->ResetToStage = 1;
    parSeg->ResetToStageNumber = NuFParGetInt(Fp);
}

void xPuzzleCutsceneNohold(NUFPAR *Fp) {
    float duration;

    duration = 0.0f;
    NuFParGetOptionalFloat(Fp, &duration);
    parSeg->NoHoldButton = 1;
    parSeg->HoldDuration = duration;
    parSeg->HoldComplete = 0;
    if (parSeg->PickupDelay == 0.0f) {
        parSeg->PickupDelay = 100.0f;
    }
}

void xPuzzleCutsceneDelayPickups(NUFPAR *Fp) {
    float duration;

    duration = 100.0f;
    NuFParGetOptionalFloat(Fp, &duration);
    parSeg->PickupDelay = duration;
    parSeg->bPickupDelay = 1;
}

void xPuzzleCutsceneEnd(NUFPAR *Fp) {
    parSeg = 0;
    NuFParPopCom(Fp);
}

void xPuzzleCutsceneMask(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parSeg->LegoMaskPickup = ConvertNameToId(ColourList, Fp->wbuff) + 1;
}

void xPuzzleCutsceneCanisters(NUFPAR *Fp) {
    int i;

    for (i = 0; i < 2; i++) {
        parSeg->NumCanisters[i] = NuFParGetInt(Fp);
    }
}

void xPuzzleCutsceneGoldRequired(NUFPAR *Fp) {
    int amount;
    int i;

    for (i = 0; i < 4; i++) {
        amount = NuFParGetInt(Fp);
        if (amount == 0) {
            amount = 650;
        }
        parSeg->GoldAmountRequired[parSeg->GoldAmountsStored] = amount;
        parSeg->GoldAmountsStored++;
    }
}

void xPuzzleRepeat(NUFPAR *Fp) {
    int count;

    count = NuFParGetInt(Fp);
    if (count != 0) {
        PuzzleInit->RepeatCountInit = count;
    } else {
        PuzzleInit->RepeatCountInit = -1;
    }
    PuzzleInit->RepeatCount = PuzzleInit->RepeatCountInit;
}

void xPuzzleCritProgress(NUFPAR *Fp) {
    ParseGameCriticalProgress++;
    PuzzleInit->GameCriticalProgress = ParseGameCriticalProgress;
}

void xPuzzleCutsceneSfx(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parSeg->SfxName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    while (Fp->wbuff[0] != 0) {
        NuFParGetWord(Fp);
        if (NuStrICmp(Fp->wbuff, "noloop") == 0) {
            parSeg->NoLoopSfx = 1;
        }
    }
}

void xPuzzleCutsceneMessage(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    if (NuStrICmp(Fp->wbuff, "StartStopAdd") == 0) {
        parSeg->MessageMode = 6;
    } else if (NuStrICmp(Fp->wbuff, "StartAdd") == 0) {
        parSeg->MessageMode = 4;
    } else if (NuStrICmp(Fp->wbuff, "Add") == 0) {
        parSeg->MessageMode = 2;
    } else if (NuStrICmp(Fp->wbuff, "StartStopSet") == 0) {
        parSeg->MessageMode = 5;
    } else if (NuStrICmp(Fp->wbuff, "StartSet") == 0) {
        parSeg->MessageMode = 3;
    } else if (NuStrICmp(Fp->wbuff, "Set") == 0) {
        parSeg->MessageMode = 1;
    } else if (NuStrICmp(Fp->wbuff, "SetTime") == 0) {
        parSeg->MessageMode = 7;
        parSeg->MessageTime = NuFParGetFloat(Fp);
    }
    NuFParGetWord(Fp);
    parSeg->MessageName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    parSeg->MessageVal = NuFParGetFloat(Fp);
}

void xPuzzleCutsceneSpawn(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parSeg->SpawnMode = 1;
    if (NuStrICmp(Fp->wbuff, "Start") == 0) {
        parSeg->SpawnMode = 0;
    }
    if (NuStrICmp(Fp->wbuff, "Stop") == 0) {
        parSeg->SpawnMode = 1;
    }
    parSeg->SpawnMin = NuFParGetInt(Fp);
    parSeg->SpawnMax = NuFParGetInt(Fp);
    parSeg->SpawnCount = 0;
    NuFParGetWord(Fp);
    while (Fp->wbuff[0] != 0 && Fp->wbuff[0] != ';') {
        parSeg->SpawnCritters[parSeg->SpawnCount] = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
        parSeg->SpawnCount++;
        NuFParGetWord(Fp);
    }
}

void xPuzzleCutsceneBegin(NUFPAR *Fp) {
    PUZZLESEGMENT *oldParSeg;
    PUZZLESEGMENT *seg;

    PUZZLESEGMENT *last;

    oldParSeg = 0;
    if (PuzzleInit->PuzzleSegment == 0) {
        seg = (PUZZLESEGMENT *)((ParseBufferPtr->intaddr + 15) & 0xfffffff0);
        PuzzleInit->PuzzleSegment = seg;
        ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 15) & 0xfffffff0;
        ParseBufferPtr->intaddr += sizeof(PUZZLESEGMENT);
    } else {
        last = PuzzleInit->PuzzleSegment;
        while (last->Next != 0) {
            last = last->Next;
        }
        last->Next = (PUZZLESEGMENT *)((ParseBufferPtr->intaddr + 15) & 0xfffffff0);
        ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 15) & 0xfffffff0;
        ParseBufferPtr->intaddr += sizeof(PUZZLESEGMENT);
        seg = last->Next;
        oldParSeg = last;
    }
    memset(seg, 0, sizeof(PUZZLESEGMENT));
    seg->Prev = oldParSeg;
    PuzzleInit->NumSegments++;
    seg->bPickupDelay = 0;
    seg->HopAngScale = 1.0f;
    seg->HaloX = 1.0f;
    seg->HaloY = 1.0f;
    seg->Stage = 1;
    seg->BecomeShootableType = 0;
    seg->BecomeShootableName = 0;
    seg->BecomeShootable = 0;
    seg->LegoMaskPickup = 0;
    seg->PlayRate = 0.0f;
    seg->Parent = PuzzleInit;
    seg->HopScale = 8.0f;
    seg->TriggerRadius = 10.0f;
    seg->PickupDelay = 100.0f;
    seg->CanisterHiddenId = -1;
    seg->SegColour = -1;
    seg->NoJiggy = PuzzleInit->NumSegments > 1;
    parSeg = seg;
    seg->ResetToFrame = -1;
    NuFParGetWord(Fp);
    parSeg->CutsceneName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    NuFParPushCom(Fp, cfgtab_PuzzleCutscene);
}

static leveldata_s LevelBuf;

/* The level named "Default" (a template the other levels' blocks can start from). */
static leveldata_s *DefaultLev;

void DefineLevel(NUFPAR *Fp) {
    int i;
    int j;

    Lev = &LevelBuf;
    memset(Lev, 0, sizeof(leveldata_s));
    Lev->EnvBright = 0x20000000;
    Lev->IntEnvBright = -1;
    Lev->SkydomeIndex[0] = -1;
    Lev->SkydomeIndex[1] = -1;
    Lev->FarPlane = -1.0f;
    Lev->NearPlane = -1.0f;
    Lev->DesiredZamors = 3000;
    Lev->NumLevelExtraThings = 0;
    Lev->BitDepth = 32;
    Lev->NewToaId = -1;
    Lev->DefaultGoldAmount = 650;
    Lev->NumCharAreas = 0;
    Lev->NumLevelChars = 0;
    Lev->CharAreaName[Lev->NumCharAreas] = "Common";
    Lev->CharAreaStart[Lev->NumCharAreas] = 0;
    Lev->NumCharAreas++;
    Lev->CreatureKillY = -500.0f;
    Lev->MaskCheckpointInitial[0] = 0;
    Lev->NumMaskCheckpoints = 1;
    Lev->LevelMusicCount = 0;
    memset(Lev->LevelMusic, 0, sizeof(Lev->LevelMusic));
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 15) & 0xfffffff0;
    ParseGameCriticalProgress = 0;
    for (i = 0; i < 15; i++) {
        Lev->TintColours[i].Name = NULL;
        Lev->TintColours[i].Col = -1;
        Lev->TintColours[i].Mode = -1;
    }
    for (i = 0; i < 10; i++) {
        Lev->TintSplines[i].Name = NULL;
        Lev->TintSplines[i].InSpline = NULL;
        Lev->TintSplines[i].OutSpline = NULL;
        for (j = 0; j < 8; j++) {
            Lev->TintSplines[i].TintColour[j] = NULL;
            Lev->TintSplines[i].Alphas[j] = -1.0f;
        }
    }
    for (i = 0; i < 8; i++) {
        Lev->DayTransitions[i] = 0.0f;
    }
    for (i = 0; i < 10; i++) {
        Lev->AmbSfx[i].Name = NULL;
        Lev->AmbSfx[i].Vol = 0.0f;
        Lev->AmbSfx[i].MinTime = -1;
        Lev->AmbSfx[i].MaxTime = -1;
        Lev->AmbSfx[i].Timer = 0.0f;
        Lev->AmbSfx[i].Looping = 0;
    }
    for (i = 0; i < 7; i++) {
        Lev->AmbArea[i].Name = NULL;
        Lev->AmbArea[i].Vol = 0.0f;
        for (j = 0; j < 4; j++) {
            Lev->AmbArea[i].Sfx[j] = NULL;
        }
        Lev->AmbArea[i].InSpline = NULL;
        Lev->AmbArea[i].OutSpline = NULL;
        Lev->AmbArea[i].Active = 0;
    }
    Control = &Lev->LevelControl;
    Control->ContextCameraInit = NULL;
    Control->ContextMoveInit = NULL;
    Control->ShootableInit = NULL;
    Control->PuzzleInit = NULL;
    Control->ShootableExtra = NULL;
    NuFParPushCom(Fp, cfgtab_Level);
    NuFParGetWord(Fp);
    Lev->Name = readcfgStringAlloc(Fp->wbuff);
    if (NuStrICmp(Lev->Name, "Default") == 0) {
        DefaultLev = Lev;
    }
    for (i = 0; i < 6; i++) {
        Lev->Lights[i] = DefaultLights;
    }
}

void DefineSceneLights(NUFPAR *Fp) {
    char *Name;

    NuFParPushCom(Fp, cfgtab_SceneLight);
    NuFParGetWord(Fp);
    Name = readcfgStringAlloc(Fp->wbuff);
    if (NuStrICmp(Name, "SCENE") == 0) {
        CurrentLight = &Lev->Lights[0];
    } else {
        CurrentLight = 0;
    }
}

void xSkySortPri(NUFPAR *Fp) {
    Game.SortPrioritySky = NuFParGetInt(Fp);
}

void xHorizonSortPri(NUFPAR *Fp) {
    Game.SortPriorityHorizon = NuFParGetInt(Fp);
}

void xSpecularSortPri(NUFPAR *Fp) {
    Game.SortPrioritySpecular = NuFParGetInt(Fp);
}

void xSetPirakaMem(NUFPAR *Fp) {
    Game.PirakaMemSlotSize = NuFParGetInt(Fp);
}

void xSetIdleAnimMem(NUFPAR *Fp) {
    Game.IdleAnimMemSize = NuFParGetInt(Fp);
}

void xSetReserveMem(NUFPAR *Fp) {
    if (Game.GenFlags[0x85] == 0) {
        Game.ReserveMemSize = NuFParGetInt(Fp);
    }
}

void xSetCharPermMem(NUFPAR *Fp) {
    int i;

    if (Game.NoAiCreatures == 0) {
        for (i = 0; i < 3; i++) {
            Game.CharPermMemSize[i] = NuFParGetInt(Fp);
        }
    }
}

void xSetWeapPermMem(NUFPAR *Fp) {
    int i;

    for (i = 0; i < 7; i++) {
        Game.WeapPermMemSize[i] = NuFParGetInt(Fp) << 1;
    }
}

void DefineGlobal(NUFPAR *Fp) {
    NuFParPushCom(Fp, cfgtab_Global);
}

void xDefineDifficultyLevel(NUFPAR *Fp) {
    NuFParPushCom(Fp, cfgtab_DifficultyLevel);
    memset(Game.CreatureDiffLevels, -1, sizeof(Game.CreatureDiffLevels));
}

void xEndLevelsAvail(NUFPAR *Fp) {
    if (CurrentLevelsAvailMatched != 0 && Game.LevelName == 0 && LevelsAvail->NumLevelsAvail != 0) {
        Game.LevelName = LevelsAvail->LevelName[0];
    }
    NuFParPopCom(Fp);
}

void xDefault(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    if (CurrentLevelsAvailMatched != 0 && Game.LevelName == 0) {
        Game.LevelName = readcfgStringAlloc(Fp->wbuff);
    }
}

/* LEVEL <name> [UNLOCK n] [<status> | Levels <cfg> <status>] ...: adds a level to the available
 * levels, or inserts it into the set being read (LevelSetInsert). */
void xLevel(NUFPAR *Fp) {
    char *Name;
    char *RemapName;
    char *UnlockName;
    char *UnlockChar;
    int Status;
    int AllMem;
    int CompleteId;
    int BossUnlock;
    int UnlockBy;
    int BonusStage;
    int Rules;
    signed char Masks[4];
    int i;
    int Indx;
    int Pos;

    NuFParGetWord(Fp);
    char *CFGPath;
    if (CurrentLevelsAvailMatched != 0) {
        Status = 0;
        UnlockName = 0;
        UnlockChar = 0;
        CompleteId = 0;
        UnlockBy = 0;
        BossUnlock = 0;
        AllMem = 0;
        BonusStage = 0;
        Rules = 0;
        Masks[0] = -1;
        Masks[1] = -1;
        Masks[2] = -1;
        Masks[3] = -1;
        Name = readcfgStringAlloc(Fp->wbuff);
        NuFParGetWord(Fp);
        if (NuStrNICmp("UNLOCK", Fp->wbuff, -1) == 0) {
            NuFParGetWord(Fp);
            UnlockName = readcfgStringAlloc(Fp->wbuff);
            NuFParGetWord(Fp);
        }
        CFGPath = 0;
        if (Fp->wbuff[0] != 0) {
            if (NuStrNICmp("Levels", Fp->wbuff, -1) == 0) {
                CFGPath = readcfgStringAlloc(Fp->wbuff);
                NuFParGetWord(Fp);
                Status = ConvertNameToId(LevelStatusList, Fp->wbuff);
                if (Status == -1) {
                    Status = 0;
                }
            } else {
                Status = ConvertNameToId(LevelStatusList, Fp->wbuff);
                if (Status == -1) {
                    Status = 0;
                }
                NuFParGetWord(Fp);
                if (NuStrNICmp("UNLOCK", Fp->wbuff, -1) == 0) {
                    NuFParGetWord(Fp);
                    UnlockName = readcfgStringAlloc(Fp->wbuff);
                    NuFParGetWord(Fp);
                }
                CFGPath = readcfgStringAlloc(Fp->wbuff);
            }
        }
        NuFParGetWord(Fp);
        if (NuStrNICmp("Allmem", Fp->wbuff, -1) == 0) {
            AllMem = 1;
            NuFParGetWord(Fp);
        }
        if (NuStrNICmp("AllmemNGC", Fp->wbuff, -1) == 0) {
            NuFParGetWord(Fp);
        }
        if (NuStrNICmp("UNLOCK", Fp->wbuff, -1) == 0) {
            NuFParGetWord(Fp);
            UnlockName = readcfgStringAlloc(Fp->wbuff);
            NuFParGetWord(Fp);
        }
        if (NuStrNICmp("COMPLETEID", Fp->wbuff, -1) == 0) {
            CompleteId = NuFParGetInt(Fp);
            NuFParGetWord(Fp);
        }
        if (NuStrNICmp("BOSSUNLOCK", Fp->wbuff, -1) == 0) {
            BossUnlock = 1;
            NuFParGetWord(Fp);
        }
        if (NuStrNICmp("UNLOCKBY", Fp->wbuff, -1) == 0) {
            UnlockBy = NuFParGetInt(Fp);
            NuFParGetWord(Fp);
        }
        if (NuStrNICmp("MASKS", Fp->wbuff, -1) == 0) {
            for (i = 0; i < 4; i++) {
                Masks[i] = NuFParGetInt(Fp);
            }
        }
        if (Fp->wbuff[0] != 0) {
            RemapName = readcfgStringAlloc(Fp->wbuff);
        } else {
            RemapName = Name;
        }
        if (NuStrNICmp("BONUSSTAGE", Fp->wbuff, -1) == 0) {
            BonusStage = NuFParGetInt(Fp);
            Rules = 2;
        }
        NuFParGetWord(Fp);
        if (NuStrNICmp("UNLOCKCHAR", Fp->wbuff, -1) == 0) {
            NuFParGetWord(Fp);
            UnlockChar = readcfgStringAlloc(Fp->wbuff);
            NuFParGetWord(Fp);
        }
        if (NuStrNICmp("STAGERULES", Fp->wbuff, -1) == 0) {
            Rules = NuFParGetInt(Fp);
        }
        Pos = LevelSetInsertIndx;
        Indx = LevelsAvail->NumLevelsAvail;
        if (Indx < 50) {
            if (LevelSetInsert != 0) {
                if (Indx > LevelsAvail->LevelSet[Pos].Indx) {
                    do {
                        LevelsAvail->LevelName[Indx] = LevelsAvail->LevelName[Indx - 1];
                        LevelsAvail->RemapName[Indx] = LevelsAvail->RemapName[Indx - 1];
                        LevelsAvail->LevelCFGPath[Indx] = LevelsAvail->LevelCFGPath[Indx - 1];
                        LevelsAvail->Status[Indx] = LevelsAvail->Status[Indx - 1];
                        LevelsAvail->RulesType[Indx] = Rules;
                        Indx--;
                    } while (Indx > LevelsAvail->LevelSet[Pos].Indx);
                }
                LevelsAvail->RemapName[Indx] = RemapName;
                LevelsAvail->LevelCFGPath[Indx] = CFGPath;
                LevelsAvail->Status[Indx] = Status;
                LevelsAvail->LevelName[Indx] = Name;
                for (Pos++; Pos < LevelsAvail->NumLevelSets; Pos++) {
                    LevelsAvail->LevelSet[Pos].Indx++;
                }
                LevelsAvail->NumLevelsAvail++;
            } else {
                LevelsAvail->RemapName[LevelsAvail->NumLevelsAvail] = RemapName;
                LevelsAvail->LevelName[Indx] = Name;
                if (UnlockName != 0) {
                    LevelsAvail->UnlockBonusId[Indx] = ConvertNameToId(BossCDataNameList, UnlockName);
                } else {
                    LevelsAvail->UnlockBonusId[Indx] = -1;
                }
                if (UnlockChar != 0) {
                    LevelsAvail->UnlockCharId[Indx] = ConvertNameToId(BossCDataNameList, UnlockChar);
                } else {
                    LevelsAvail->UnlockCharId[Indx] = -1;
                }
                if (Game.GenFlags[0x67] != 0) {
                    AllMem = 1;
                }
                LevelsAvail->CompletionId[Indx] = CompleteId;
                LevelsAvail->BossUnlock[Indx] = BossUnlock;
                LevelsAvail->UnlockedById[Indx] = UnlockBy;
                LevelsAvail->AllMem[Indx] = AllMem;
                LevelsAvail->BonusStage[Indx] = BonusStage;
                LevelsAvail->RulesType[Indx] = Rules;
                LevelsAvail->LevelCFGPath[LevelsAvail->NumLevelsAvail] = CFGPath;
                LevelsAvail->Status[LevelsAvail->NumLevelsAvail] = Status;
                LevelsAvail->GoldMasksAvailable[LevelsAvail->NumLevelsAvail][0] = Masks[0];
                LevelsAvail->GoldMasksAvailable[LevelsAvail->NumLevelsAvail][1] = Masks[1];
                LevelsAvail->GoldMasksAvailable[LevelsAvail->NumLevelsAvail][2] = Masks[2];
                LevelsAvail->GoldMasksAvailable[LevelsAvail->NumLevelsAvail][3] = Masks[3];
                LevelsAvail->NumLevelsAvail++;
            }
        }
    } else {
        NuFParGetWord(Fp);
    }
}

void DefineLevelsAvail(NUFPAR *Fp) {
    int i;
    int j;

    NuFParGetWord(Fp);
    CurrentLevelsAvailMatched = NuStrICmp(Game.LevelAvailName, Fp->wbuff) == 0;
    if (CurrentLevelsAvailMatched != 0) {
        if (LevelsAvail == 0) {
            LevelsAvail = (LevelsAvailData *)((ParseBufferPtr->intaddr + 15) & 0xfffffff0);
            ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 15) & 0xfffffff0;
            ParseBufferPtr->intaddr += sizeof(LevelsAvailData);
            memset(LevelsAvail, 0, sizeof(LevelsAvailData));
            LevelsAvail->Name = readcfgStringAlloc(Fp->wbuff);
            LevelsAvail->NumLevelSets = 0;
            for (i = 0; i < 50; i++) {
                for (j = 0; j < 4; j++) {
                    LevelsAvail->GoldMasksAvailable[i][j] = -1;
                    LevelsAvail->OriginalGoldMasksAvailable[i][j] = -1;
                }
            }
        }
        NuFParPushCom(Fp, cfgtab_LevelsAvail);
    } else {
        NuFParPushCom(Fp, cfgtab_LevelsAvailIgnore);
    }
}

void DefineUnlockBonus(NUFPAR *Fp) {
    NuFParPushCom(Fp, cfgtab_UnlockBonus);
}

void xStartMask(NUFPAR *Fp) {
    int Indx;
    int MaskId;

    NuFParGetWord(Fp);
    if (NuStrNICmp("CheckPoint", Fp->wbuff, -1) == 0) {
        Indx = Lev->NumMaskCheckpoints;
        Lev->MaskCheckPointNames[Indx] = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
        NuFParGetWord(Fp);
    } else {
        Indx = 0;
        Lev->MaskCheckPointNames[0] = 0;
    }
    Lev->MaskCheckpointInitial[Indx] = 0;
    Lev->MaskCheckpointDefault[Indx] = -1;
    do {
        MaskId = ConvertNameToId(ColourList, Fp->wbuff);
        if (MaskId != -1) {
            if (Lev->MaskCheckpointDefault[Indx] == -1) {
                Lev->MaskCheckpointDefault[Indx] = MaskId;
            }
            Lev->MaskCheckpointInitial[Indx] |= 1 << MaskId;
        }
    } while (NuFParGetWord(Fp) != 0);
    if (Indx != 0) {
        Lev->NumMaskCheckpoints++;
    }
}

void xAbilityJump(NUFPAR *Fp) {
    ABILITYINIT *AbilityInit;

    AbilityInit = (ABILITYINIT *)((ParseBufferPtr->intaddr + 3) & 0xfffffffc);
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 3) & 0xfffffffc;
    ParseBufferPtr->intaddr += sizeof(ABILITYINIT) + 8;
    memset(AbilityInit, 0, sizeof(ABILITYINIT) + 8);
    AbilityInit->Data = (ABILITYINITDATA *)(AbilityInit + 1);
    NuFParGetWord(Fp);
    AbilityInit->Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    if (NuFParGetWord(Fp) != 0) {
        do {
            if (NuStrICmp(Fp->wbuff, "hidden") == 0) {
                NuFParGetWord(Fp);
                AbilityInit->HiddenByShootableName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
            }
            if (NuStrICmp(Fp->wbuff, "PROGRESS") == 0) {
                ParseGameCriticalProgress++;
                AbilityInit->GameCriticalProgress = ParseGameCriticalProgress;
            }
        } while (NuFParGetWord(Fp) != 0);
    }
    AbilityInit->Next = Control->AbilityInit;
    Control->AbilityInit = AbilityInit;
}

void xAbilityGeneric(NUFPAR *Fp) {
    ABILITYINIT *AbilityInit;

    AbilityInit = (ABILITYINIT *)((ParseBufferPtr->intaddr + 3) & 0xfffffffc);
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 3) & 0xfffffffc;
    ParseBufferPtr->intaddr += sizeof(ABILITYINIT);
    memset(AbilityInit, 0, sizeof(ABILITYINIT));
    AbilityInit->Data = 0;
    NuFParGetWord(Fp);
    AbilityInit->Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    AbilityInit->ClimbStrafeMode = 1;
    AbilityInit->ClimbStrafeSplineLookAhead = 0.0f;
    if (NuFParGetWord(Fp) != 0) {
        do {
            if (NuStrICmp(Fp->wbuff, "hidden") == 0) {
                NuFParGetWord(Fp);
                AbilityInit->HiddenByShootableName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
            }
            if (NuStrICmp(Fp->wbuff, "VerticalStrafe") == 0) {
                AbilityInit->ClimbStrafeMode = 1;
            }
            if (NuStrICmp(Fp->wbuff, "VerticalDownStrafe") == 0) {
                AbilityInit->ClimbStrafeMode = 2;
            }
            if (NuStrICmp(Fp->wbuff, "SplineStrafe") == 0 || NuStrICmp(Fp->wbuff, "SplineStrafe2") == 0) {
                AbilityInit->ClimbStrafeMode = 3;
                if (NuStrICmp(Fp->wbuff, "SplineStrafe2") == 0) {
                    AbilityInit->ClimbStrafeMode = 4;
                }
                NuFParGetWord(Fp);
                AbilityInit->ClimbStrafeSplineName[0] = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
                NuFParGetWord(Fp);
                AbilityInit->ClimbStrafeSplineName[1] = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
                AbilityInit->ClimbStrafeSplineLookAhead = NuFParGetFloat(Fp);
            }
            if (NuStrICmp(Fp->wbuff, "NoStrafe") == 0) {
                AbilityInit->ClimbStrafeMode = 0;
            }
            if (NuStrICmp(Fp->wbuff, "PROGRESS") == 0) {
                ParseGameCriticalProgress++;
                AbilityInit->GameCriticalProgress = ParseGameCriticalProgress;
            }
        } while (NuFParGetWord(Fp) != 0);
    }
    AbilityInit->Next = Control->AbilityInit;
    Control->AbilityInit = AbilityInit;
}

void xCreatureRemap(NUFPAR *Fp) {
    char EasyName[64];
    char HardName[64];
    int CreId;
    int i;
    creaturedata_s *cdata;

    NuFParGetWord(Fp);
    sprintf(EasyName, "%s Easy", Fp->wbuff);
    sprintf(HardName, "%s Hard", Fp->wbuff);
    CreId = ConvertNameToId(CDiffCreNameList, Fp->wbuff);
    if (CreId != -1 && Game.CharPermMemSize[CreId] != 0) {
        for (i = 0; i < 6; i++) {
            NuFParGetWord(Fp);
            cdata = CData.GetCData(Fp->wbuff);
            if (cdata != NULL) {
                Game.CreatureDiffRemaps[CreId * 6 + i] = cdata;
                cdata->DiffRemapIndxA = CreId;
                cdata->DiffRemapIndxB = cdata->name[0] - '1';
                Game.CreatureColourRemaps[CreId * 6 + cdata->DiffRemapIndxB] = cdata;
                if (cdata->DiffRemapIndxB != 0) {
                    cdata->DiffRemapIndxB = 1;
                }
                if (cdata->DiffRemapIndxB != 0) {
                    Game.CreatureDiffSimpleName[CreId][cdata->DiffRemapIndxB] =
                        readcfgStringAllocBuff(HardName, ParseBufferPtr, ParseBufferEnd);
                } else {
                    Game.CreatureDiffSimpleName[CreId][cdata->DiffRemapIndxB] =
                        readcfgStringAllocBuff(EasyName, ParseBufferPtr, ParseBufferEnd);
                }
            }
        }
    }
}

void xSetDifficultyLevel(NUFPAR *Fp) {
    int LevIndx;
    int CreIndx;
    int i;

    LevIndx = NuFParGetInt(Fp);
    NuFParGetWord(Fp);
    if (LevIndx >= 0 && LevIndx < 32 && Fp->wbuff[0] != 0) {
        while (Fp->wbuff[0] != 0 && Fp->wbuff[0] != ';') {
            CreIndx = ConvertNameToId(CDiffCreNameList, Fp->wbuff);
            if (CreIndx != -1) {
                for (i = 0; i < 2; i++) {
                    Game.CreatureDiffLevels[LevIndx][CreIndx][i] = NuFParGetInt(Fp) - 1;
                }
            }
            NuFParGetWord(Fp);
        }
    }
}

void xEndDifficultyLevel(NUFPAR *Fp) {
    int k;
    int j;

    NuFParPopCom(Fp);
    for (k = 0; k < 3; k++) {
        if (Game.CreatureDiffLevels[0][k][0] == -1) {
            Game.CreatureDiffLevels[0][k][0] = 0;
        }
        if (Game.CreatureDiffLevels[0][k][1] == -1) {
            Game.CreatureDiffLevels[0][k][1] = 1;
        }
    }
    for (j = 1; j < 32; j++) {
        for (k = 0; 3 > k; k++) {
            if (Game.CreatureDiffLevels[j][k][0] == -1) {
                Game.CreatureDiffLevels[j][k][0] = Game.CreatureDiffLevels[j - 1][k][0];
            }
            if (Game.CreatureDiffLevels[j][k][1] == -1) {
                Game.CreatureDiffLevels[j][k][1] = Game.CreatureDiffLevels[j - 1][k][1];
            }
        }
    }
}

void xLevelSet(NUFPAR *Fp) {
    int i;

    LevelSetInsert = 0;
    NuFParGetWord(Fp);
    if (CurrentLevelsAvailMatched != 0) {
        for (i = 0; i < LevelsAvail->NumLevelSets; i++) {
            if (NuStrICmp(Fp->wbuff, LevelsAvail->LevelSet[i].Name) == 0) {
                LevelSetInsertIndx = i;
                LevelSetInsert = 1;
                return;
            }
        }
        if (LevelSetInsert == 0) {
            LevelsAvail->LevelSet[LevelsAvail->NumLevelSets].Name = readcfgStringAlloc(Fp->wbuff);
            LevelsAvail->LevelSet[LevelsAvail->NumLevelSets].Indx = LevelsAvail->NumLevelsAvail;
            LevelsAvail->LevelSet[LevelsAvail->NumLevelSets].LevType =
                ConvertNameToId(LevTypeConvertList, LevelsAvail->LevelSet[LevelsAvail->NumLevelSets].Name);
            LevelsAvail->NumLevelSets++;
        }
    }
}

void xUnlockBonus(NUFPAR *Fp) {
    char *UBName;
    char *UBPath;
    char *UBString;
    char *UBString2;
    int index;
    int i;

    NuFParGetWord(Fp);
    UBName = readcfgStringAlloc(Fp->wbuff);
    NuFParGetWord(Fp);
    UBPath = readcfgStringAlloc(Fp->wbuff);
    NuFParGetWord(Fp);
    UBString = readcfgStringAlloc(Fp->wbuff);
    NuFParGetWord(Fp);
    UBString2 = readcfgStringAlloc(Fp->wbuff);
    index = ConvertNameToId(BossCDataNameList, UBName);
    if (index >= 0) {
        for (i = 0; i < 4; i++) {
            *((char *)DAT_0064dc44 + index * 20 + 0x302c + i) = NuFParGetInt(Fp);
        }
        *(char **)((char *)DAT_0064dc44 + index * 20 + 0x301c) = UBName;
        *(char **)((char *)DAT_0064dc44 + index * 20 + 0x3020) = UBString;
        *(char **)((char *)DAT_0064dc44 + index * 20 + 0x3024) = UBString2;
        *(char **)((char *)DAT_0064dc44 + index * 20 + 0x3028) = UBPath;
    }
}

void xUnlockMask(NUFPAR *Fp) {
    char *UBName;
    char *UBPath;
    char *UBString;
    int index;

    index = NuFParGetInt(Fp);
    NuFParGetWord(Fp);
    UBName = readcfgStringAlloc(Fp->wbuff);
    NuFParGetWord(Fp);
    UBPath = readcfgStringAlloc(Fp->wbuff);
    NuFParGetWord(Fp);
    UBString = readcfgStringAlloc(Fp->wbuff);
    if (index >= 0) {
        *(char **)((char *)DAT_0064dc44 + index * 20 + 0x32ec) = UBName;
        *(char **)((char *)DAT_0064dc44 + index * 20 + 0x32f0) = UBString;
        *(char **)((char *)DAT_0064dc44 + index * 20 + 0x32f8) = UBPath;
    }
}

void xUnlockAchieve(NUFPAR *Fp) {
    char *UBName;
    char *UBString;
    int index;

    index = NuFParGetInt(Fp);
    NuFParGetWord(Fp);
    UBName = readcfgStringAlloc(Fp->wbuff);
    NuFParGetWord(Fp);
    UBString = readcfgStringAlloc(Fp->wbuff);
    if (index >= 0) {
        *(char **)((char *)DAT_0064dc44 + index * 20 + 0x3abc) = UBName;
        *(char **)((char *)DAT_0064dc44 + index * 20 + 0x3ac0) = UBString;
    }
}

void xShootableDetonateParticle(NUFPAR *Fp) {
    int i;

    NuFParGetWord(Fp);
    for (i = 0; i < 3; i++) {
        if (ShootableInit->DetonateParticleName[i] == 0) {
            ShootableInit->DetonateParticleName[i] = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
        }
    }
}

void xShootableSpawn(NUFPAR *Fp) {
    ShootableInit->SpawnMin = NuFParGetInt(Fp);
    ShootableInit->SpawnMax = NuFParGetInt(Fp);
    ShootableInit->SpawnCount = 0;
    NuFParGetWord(Fp);
    while (Fp->wbuff[0] != 0 && Fp->wbuff[0] != ';') {
        ShootableInit->SpawnCritters[ShootableInit->SpawnCount] = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
        ShootableInit->SpawnCount++;
        NuFParGetWord(Fp);
    }
}

void xShootableSpawnPuzzle(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    while (Fp->wbuff[0] != 0 && Fp->wbuff[0] != ';') {
        ShootableInit->SpawnPuzzleName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
        ShootableInit->SpawnPuzzleChance = NuFParGetFloatRDP(Fp);
        NuFParGetWord(Fp);
    }
}

void xShootableLegoPickups(NUFPAR *Fp) {
    ShootableInit->MinLegoPickups = NuFParGetInt(Fp);
    ShootableInit->MaxLegoPickups = NuFParGetInt(Fp);
    if (ShootableInit->MaxLegoPickups < ShootableInit->MinLegoPickups) {
        ShootableInit->MaxLegoPickups = ShootableInit->MinLegoPickups;
    }
}

void xShootableCutscene(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ShootableInit->CutsceneName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    ShootableInit->CutTriggerMode = 0;
    while (Fp->wbuff[0] != 0) {
        NuFParGetWord(Fp);
        if (NuStrICmp(Fp->wbuff, "ANY") == 0) {
            ShootableInit->CutTriggerMode++;
        } else if (NuStrICmp(Fp->wbuff, "ALL") == 0) {
            ShootableInit->CutTriggerMode += 2;
        } else if (NuStrICmp(Fp->wbuff, "MESSAGE") == 0) {
            ShootableInit->CutTriggerMode += 4;
        } else if (NuStrICmp(Fp->wbuff, "SFX") == 0) {
            NuFParGetWord(Fp);
            ShootableInit->CutsceneSfxName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
        }
    }
}

void xShootableRebuild(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    ShootableInit->RebuildCutsceneName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    NuFParGetWord(Fp);
    if (NuStrICmp(Fp->wbuff, "BACKWARDS") == 0) {
        ShootableInit->RebuildCutsceneDir = 0;
    } else {
        ShootableInit->RebuildCutsceneDir = 1;
    }
}

void xShootableCollRadiusVec(NUFPAR *Fp) {
    VuVec temp0;
    float x;
    float y;
    float z;

    x = NuFParGetFloat(Fp);
    y = NuFParGetFloat(Fp);
    z = NuFParGetFloat(Fp);
    ShootableInit->UseCollRadiusVec = 1;
    ShootableInit->CollRadiusVec.Set(x, y, z);
}

void xGUIScript(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    Lev->GUIScript = readcfgStringAlloc(Fp->wbuff);
}

void xFMV(NUFPAR *Fp) {
    int i;

    for (i = 0; i < 3; i++) {
        if (Game.CurrentLevelFMV[i].Name[0] == 0) {
            NuFParGetWord(Fp);
            if (NuStrICmp(Fp->wbuff, "INTRO") == 0) {
                Game.CurrentLevelFMV[i].Type = 0;
            } else if (NuStrICmp(Fp->wbuff, "OUTRO") == 0) {
                Game.CurrentLevelFMV[i].Type = 1;
            } else if (NuStrICmp(Fp->wbuff, "OUTRO_WON") == 0) {
                Game.CurrentLevelFMV[i].Type = 2;
            } else if (NuStrICmp(Fp->wbuff, "OUTRO_LOST") == 0) {
                Game.CurrentLevelFMV[i].Type = 3;
            }
            NuFParGetWord(Fp);
            NuStrCpy(Game.CurrentLevelFMV[i].Name, Fp->wbuff);
            Game.CurrentLevelFMV[i].Skippable = 1;
            if (NuStrICmp(Fp->wbuff, "NOSKIP") == 0) {
                Game.CurrentLevelFMV[i].Skippable = 0;
            }
            return;
        }
    }
}

void xEndLevel(NUFPAR *Fp) {
    int i;

    for (i = 0; i < 6; i++) {
        if (Lev->Lights[i].Direction[0].x != 0.0f && Lev->Lights[i].Direction[0].y != 0.0f && Lev->Lights[i].Direction[0].z != 0.0f) {
            NuVecNorm(&Lev->Lights[i].DirectionSpec, &Lev->Lights[i].Direction[0]);
        }
        NuVecScale(&Lev->Lights[i].DirectionSpec, &Lev->Lights[i].DirectionSpec, Lev->Lights[i].Specular);
    }
    if (Lev->IntEnvBright == -1) {
        Lev->IntEnvBright = Lev->EnvBright;
    }
    Lev->CharAreaName[Lev->NumCharAreas] = "End";
    Lev->CharAreaStart[Lev->NumCharAreas] = Lev->NumLevelChars;
    Lev->NumCharAreas++;
    if (Lev->MaskCheckpointInitial[0] == 0) {
        Lev->MaskCheckpointInitial[0] = 0x3f;
    }
    NuFParPopCom(Fp);
}

void xFarPlane(NUFPAR *Fp) {
    if (Lev != 0) {
        Lev->FarPlane = NuFParGetFloat(Fp);
    }
}

void xAmbient(NUFPAR *Fp) {
    if (CurrentLight != 0) {
        CurrentLight->Ambient.x = NuFParGetFloat(Fp) * 0.0078125f;
        CurrentLight->Ambient.y = NuFParGetFloat(Fp) * 0.0078125f;
        CurrentLight->Ambient.z = NuFParGetFloat(Fp) * 0.0078125f;
    }
}

void xColour(NUFPAR *Fp) {
    int Indx;

    Indx = NuFParGetInt(Fp);
    if (CurrentLight != 0) {
        CurrentLight->Colour[Indx].r = NuFParGetFloat(Fp) * 0.0078125f;
        CurrentLight->Colour[Indx].g = NuFParGetFloat(Fp) * 0.0078125f;
        CurrentLight->Colour[Indx].b = NuFParGetFloat(Fp) * 0.0078125f;
    }
}

void xDirection(NUFPAR *Fp) {
    int Indx;

    Indx = NuFParGetInt(Fp);
    if (CurrentLight != 0) {
        CurrentLight->Direction[Indx].x = NuFParGetFloat(Fp);
        CurrentLight->Direction[Indx].y = NuFParGetFloat(Fp);
        CurrentLight->Direction[Indx].z = NuFParGetFloat(Fp);
    }
}

void xSpecular(NUFPAR *Fp) {
    if (CurrentLight != 0) {
        CurrentLight->Specular = NuFParGetFloat(Fp);
    }
}

void xBurnoutIntensity(NUFPAR *Fp) {
    float burnout;

    if (Lev != 0) {
        burnout = NuFParGetFloat(Fp);
        if (Lev->TintColours[0].Name == 0) {
            Lev->TintColours[0].Burn = burnout;
        }
        Lev->BurnoutIntensity = burnout;
    }
}

void xBurnoutThreshold(NUFPAR *Fp) {
    if (Lev != 0) {
        Lev->BurnoutThreshold = NuFParGetFloat(Fp);
    }
}

void xBurnoutFlare(NUFPAR *Fp) {
    if (Lev != 0) {
        Lev->BurnoutFlare = NuFParGetFloat(Fp);
    }
}

AMB_SFX *FindAmbSound(char *name) {
    AMB_SFX *Sfx;
    int i;

    if (Game.GenFlags[0x55] != 0) {
        return 0;
    }
    Sfx = 0;
    for (i = 0; i < 10; i++) {
        if (NuStrICmp(Lev->AmbSfx[i].Name, name) == 0) {
            Sfx = &Lev->AmbSfx[i];
        }
    }
    return Sfx;
}

void xDayNight(NUFPAR *Fp) {
    int i;

    if (Lev != 0) {
        for (i = 0; i < 8; i++) {
            Lev->DayTransitions[i] = NuFParGetFloat(Fp);
        }
    }
}

TINTCOLOUR *FindTintColour(char *name) {
    TINTCOLOUR *Col;
    int i;

    Col = 0;
    for (i = 0; i < 15; i++) {
        if (NuStrICmp(Lev->TintColours[i].Name, name) == 0) {
            Col = &Lev->TintColours[i];
        }
    }
    return Col;
}

void xTintSpline(NUFPAR *Fp) {
    int indx;
    int colIndx;

    if (Lev != 0) {
        indx = NuFParGetInt(Fp);
        if (indx != -1) {
            NuFParGetWord(Fp);
            Lev->TintSplines[indx].Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
            NuFParGetWord(Fp);
            if (NuStrLen(Fp->wbuff) != 0) {
                colIndx = 0;
                do {
                    Lev->TintSplines[indx].TintColour[colIndx] = FindTintColour(Fp->wbuff);
                    colIndx++;
                    NuFParGetWord(Fp);
                } while (NuStrLen(Fp->wbuff) != 0);
            }
        }
    }
}

void xWeatherFog(NUFPAR *Fp) {
    if (Lev != 0) {
        Lev->FogAlpha = NuFParGetFloat(Fp);
    }
}

void xWeatherFogCol(NUFPAR *Fp) {
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;

    r = NuFParGetInt(Fp);
    g = NuFParGetInt(Fp);
    b = NuFParGetInt(Fp);
    a = NuFParGetInt(Fp);
    if (Lev != 0) {
        Lev->FogColour = (a << 24) | (b << 16) | (g << 8) | r;
    }
}

void xWeatherFogNear(NUFPAR *Fp) {
    if (Lev != 0) {
        Lev->FogNear = NuFParGetFloat(Fp);
    }
}

void xWeatherFogFar(NUFPAR *Fp) {
    if (Lev != 0) {
        Lev->FogFar = NuFParGetFloat(Fp);
    }
}

void xEndLights(NUFPAR *Fp) {
    CurrentLight = 0;
    NuFParPopCom(Fp);
}

void xBitDepth(NUFPAR *Fp) {
    if (Lev != 0) {
        Lev->BitDepth = NuFParGetInt(Fp);
    }
    if (Lev->BitDepth != 0x20) {
        Lev->BitDepth = 0x10;
    }
}

void xZamorsAmount(NUFPAR *Fp) {
    if (Lev != 0) {
        Lev->DesiredZamors = NuFParGetInt(Fp);
    }
}

void xDefaultGold(NUFPAR *Fp) {
    if (Lev != 0) {
        Lev->DefaultGoldAmount = NuFParGetInt(Fp);
    }
}

void xSetCharMem(NUFPAR *Fp) {
    float Val;

    if (Lev != 0) {
        Val = NuFParGetFloat(Fp);
        if (Val < 100.0f) {
            Val = Val * 1048576.0f;
        }
        Lev->CharacterMemSize = (int)Val;
    }
}

void xCreature(NUFPAR *Fp) {
    creaturedata_s *cdata;

    if (Game.NoAiCreatures == 0) {
        NuFParGetWord(Fp);
        cdata = CData.GetCData(Fp->wbuff);
        if (cdata != 0) {
            if (cdata->DiffRemapIndxA == -1) {
                Lev->LevelChars[Lev->NumLevelChars] = cdata;
                Lev->NumLevelChars++;
            }
            NuFParGetWord(Fp);
            if (NuStrICmp(Fp->wbuff, "BOSS") == 0) {
                cdata->IsBoss = 1;
            }
        }
    }
}

void xCreatureArea(NUFPAR *Fp) {
    if (Game.NoAiCreatures == 0 && Lev->NumCharAreas < 8) {
        NuFParGetWord(Fp);
        Lev->CharAreaName[Lev->NumCharAreas] = readcfgStringAlloc(Fp->wbuff);
        Lev->CharAreaStart[Lev->NumCharAreas] = Lev->NumLevelChars;
        Lev->NumCharAreas++;
    }
}

void xStatus(NUFPAR *Fp) {
    NuFParGetWord(Fp);
}

void xRigidExplosion(NUFPAR *Fp) {
    RIGIDEXPLOSION *pointer;
    RIGIDEXPLOSION *prev;

    prev = 0;
    pointer = EffectsManager::RigidExplosion;
    if (pointer != 0) {
        while (pointer != 0) {
            prev = pointer;
            pointer = pointer->next;
        }
    }
    pointer = (RIGIDEXPLOSION *)((ParseBufferPtr->intaddr + 15) & 0xfffffff0);
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 15) & 0xfffffff0;
    ParseBufferPtr->intaddr += sizeof(RIGIDEXPLOSION);
    if (prev != 0) {
        prev->next = pointer;
    } else {
        EffectsManager::RigidExplosion = pointer;
    }
    if (pointer != 0) {
        memset(pointer, 0, sizeof(RIGIDEXPLOSION));
        NuFParGetWord(Fp);
        pointer->Id = NuFParGetInt(Fp);
        pointer->Name = readcfgStringAlloc(Fp->wbuff);
        pointer->NumToCreate = NuFParGetInt(Fp);
        pointer->NumToSpawn = NuFParGetInt(Fp);
        pointer->SpinVal = NuFParGetFloat(Fp);
        pointer->MinX = NuFParGetFloat(Fp);
        pointer->MaxX = NuFParGetFloat(Fp);
        pointer->MinY = NuFParGetFloat(Fp);
        pointer->MaxY = NuFParGetFloat(Fp);
    }
}

/* The LIGHTS keyword: a bare jump to DefineSceneLights. */
static void xLights(NUFPAR *Fp) {
    DefineSceneLights(Fp);
}

void xPuzzle(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    PuzzleInit = (PUZZLE *)((ParseBufferPtr->intaddr + 15) & 0xfffffff0);
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 15) & 0xfffffff0;
    ParseBufferPtr->intaddr += sizeof(PUZZLE);
    memset(PuzzleInit, 0, sizeof(PUZZLE));
    PuzzleInit->Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    PuzzleInit->Progress = 0xff;
    PuzzleInit->Colour = -1;
    PuzzleInit->HiddenByUnlockY = -1;
    PuzzleInit->CompletedByUnlockY = -1;
    PuzzleInit->HiddenByUnlockCutY = -1;
    PuzzleInit->Next = Control->PuzzleInit;
    if (Control->PuzzleInit != 0) {
        Control->PuzzleInit->Prev = PuzzleInit;
    }
    Control->PuzzleInit = PuzzleInit;
    if (NuStrNICmp("Boss_Head_", PuzzleInit->Name, -1) == 0) {
        char *BossName = PuzzleInit->Name + 10;
        PuzzleInit->LevelAccessId = FindLevelSlotByName(BossName);
    }
    NuFParPushCom(Fp, cfgtab_Puzzle);
    NuFParGetWord(Fp);
}

void xUpgradeEnd(NUFPAR *Fp) {
    TheProfile.ToaWeaponLevel[xCurColour] = 0;
    NuFParPopCom(Fp);
    xCurColour = -1;
    TheProfile.ToaAbilityLevel[5] = 0;
}

void xUpgradeWeaponLevel(NUFPAR *Fp) {
    int Val = 0;
    int Lev;

    Lev = NuFParGetInt(Fp);
    if (Lev <= 11 && Lev >= 0) {
        NuFParGetWord(Fp);
        NuFParGetInt(Fp);
        if (Lev > 0) {
            Val = TheProfile.GetToaWeaponLevel(xCurColour);
        }
        NuFParGetOptionalInt(Fp, &Val);
        TheProfile.FillUpgradeToaLevel(xCurColour, 0, Lev, (float)Val);
        TheProfile.ToaWeaponLevel[xCurColour] = Lev;
    }
}

void xUpgradeWeapon(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    xCurColour = ConvertNameToId(ColourList, Fp->wbuff);
    if (xCurColour <= 6 && xCurColour >= 0) {
        NuFParPushCom(Fp, cfgtab_upgradeWeaponLevels);
    }
}

void xUpgradeHealthLevel(NUFPAR *Fp) {
    float Val = 0;
    int Lev;

    Lev = NuFParGetInt(Fp);
    if (Lev <= 11 && Lev >= 0) {
        NuFParGetWord(Fp);
        NuFParGetInt(Fp);
        if (Lev > 0) {
            Val = (float)TheProfile.GetToaWeaponLevel(xCurColour);
        }
        NuFParGetOptionalFloat(Fp, &Val);
        TheProfile.FillUpgradeToaLevel(xCurColour, 2, Lev, Val);
        TheProfile.ToaStrengthLevel[xCurColour] = Lev;
    }
}

void xUpgradeHealth(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    xCurColour = ConvertNameToId(ColourList, Fp->wbuff);
    if (xCurColour <= 6 && xCurColour >= 0) {
        NuFParPushCom(Fp, cfgtab_upgradeHealthLevels);
    }
}

void xUpgradeAbilityLevel(NUFPAR *Fp) {
    int Val = 0;
    int Lev;

    Lev = NuFParGetInt(Fp);
    if (Lev <= 11 && Lev >= 0) {
        NuFParGetWord(Fp);
        NuFParGetInt(Fp);
        if (Lev > 0) {
            Val = TheProfile.GetToaWeaponLevel(xCurColour);
        }
        NuFParGetOptionalInt(Fp, &Val);
        TheProfile.FillUpgradeToaLevel(xCurColour, 1, Lev, (float)Val);
        TheProfile.ToaAbilityLevel[xCurColour] = Lev;
    }
}

void xUpgradeAbility(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    xCurColour = ConvertNameToId(ColourList, Fp->wbuff);
    if (xCurColour <= 6 && xCurColour >= 0) {
        NuFParPushCom(Fp, cfgtab_upgradeAbilityLevels);
    }
}

void DefineUpgradeStuff(NUFPAR *Fp) {
    NuFParPushCom(Fp, cfgtab_upgradeLevels);
    if (Profile::ToaUpgrade == NULL) {
        xCreateToaUpgradeList();
    }
}

void xTintColour(NUFPAR *Fp) {
    int indx;
    int i;
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;

    if (Lev != 0) {
        indx = -1;
        for (i = 0; i < 15; i++) {
            if (Lev->TintColours[i].Name == 0) {
                indx = i;
                break;
            }
        }
        if (indx != -1) {
            NuFParGetWord(Fp);
            Lev->TintColours[indx].Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
            NuFParGetInt(Fp);
            r = NuAToI(Fp->wbuff);
            NuFParGetInt(Fp);
            g = NuAToI(Fp->wbuff);
            NuFParGetInt(Fp);
            b = NuAToI(Fp->wbuff);
            NuFParGetInt(Fp);
            a = NuAToI(Fp->wbuff);
            Lev->TintColours[indx].Col = (a << 24) | (b << 16) | (g << 8) | r;
            NuFParGetWord(Fp);
            if (Lev != 0) {
                if (NuStrICmp(Fp->wbuff, "MOD") == 0) {
                    Lev->TintColours[indx].Mode = 1;
                }
                if (NuStrICmp(Fp->wbuff, "ADD") == 0) {
                    Lev->TintColours[indx].Mode = 2;
                }
                if (NuStrICmp(Fp->wbuff, "SUB") == 0) {
                    Lev->TintColours[indx].Mode = 3;
                }
                if (NuStrICmp(Fp->wbuff, "LIGHTEN") == 0) {
                    Lev->TintColours[indx].Mode = 4;
                }
                if (NuStrICmp(Fp->wbuff, "DARKEN") == 0) {
                    Lev->TintColours[indx].Mode = 5;
                }
            }
            if (Lev->TintColours[indx].Burn == 0.0f) {
                Lev->TintColours[indx].Burn = NuFParGetFloat(Fp);
            }
        }
    }
}

void xAmbArea(NUFPAR *Fp) {
    int id;
    int i;

    if (Game.GenFlags[0x55] == 0) {
        id = NuFParGetInt(Fp);
        NuFParGetLine(Fp);
        NuFParGetWord(Fp);
        if (NuStrCmp(Fp->wbuff, "END_AREA") != 0) {
            do {
                if (NuStrCmp(Fp->wbuff, "NAME") == 0) {
                    if (NuFParGetWord(Fp) != 0) {
                        Lev->AmbArea[id].Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
                    }
                } else if (NuStrCmp(Fp->wbuff, "VOLUME") == 0) {
                    Lev->AmbArea[id].Vol = NuFParGetFloat(Fp);
                } else if (NuStrCmp(Fp->wbuff, "SFX") == 0) {
                    i = NuFParGetInt(Fp);
                    NuFParGetWord(Fp);
                    Lev->AmbArea[id].Sfx[i] = FindAmbSound(Fp->wbuff);
                } else if (NuStrCmp(Fp->wbuff, "TYPE") == 0) {
                    NuFParGetWord(Fp);
                    if (NuStrCmp(Fp->wbuff, "EXC") == 0) {
                        Lev->AmbArea[id].Type = 0;
                    } else if (NuStrCmp(Fp->wbuff, "ADD") == 0) {
                        Lev->AmbArea[id].Type = 1;
                    }
                } else {
                    NuFParGetLine(Fp);
                }
                NuFParGetWord(Fp);
            } while (NuStrCmp(Fp->wbuff, "END_AREA") != 0);
        }
    }
}

void xAmbSfx(NUFPAR *Fp) {
    int id;
    int i;

    if (Game.GenFlags[0x55] == 0) {
        id = 0;
        for (i = 0; i < 10; i++) {
            if (Lev->AmbSfx[i].Name == 0) {
                id = i;
                break;
            }
            if (i == 9) {
                return;
            }
        }
        if (NuStrCmp(Fp->wbuff, "END_SFX") != 0) {
            do {
                if (NuStrCmp(Fp->wbuff, "NAME") == 0) {
                    if (NuFParGetWord(Fp) != 0) {
                        Lev->AmbSfx[id].Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
                    }
                } else if (NuStrCmp(Fp->wbuff, "VOLUME") == 0) {
                    Lev->AmbSfx[id].Vol = NuFParGetFloat(Fp);
                } else if (NuStrCmp(Fp->wbuff, "PERIOD") == 0) {
                    Lev->AmbSfx[id].MinTime = (int)NuFParGetFloat(Fp);
                    Lev->AmbSfx[id].MaxTime = (int)NuFParGetFloat(Fp);
                } else if (NuStrCmp(Fp->wbuff, "LOOPING") == 0) {
                    Lev->AmbSfx[id].Looping = NuFParGetInt(Fp);
                } else if (NuStrCmp(Fp->wbuff, "SAMPLE") == 0) {
                    if (NuFParGetWord(Fp) != 0) {
                        Lev->AmbSfx[id].Sample = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
                    }
                }
                NuFParGetLine(Fp);
                NuFParGetWord(Fp);
            } while (NuStrCmp(Fp->wbuff, "END_SFX") != 0);
        }
    }
}

void xTintColourMatch(NUFPAR *Fp) {
    int indx;
    int i;
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;

    if (Lev != 0) {
        NuFParGetWord(Fp);
        indx = -1;
        for (i = 0; i < 15; i++) {
            if (Lev->TintColours[i].Name == 0 || NuStrICmp(Fp->wbuff, Lev->TintColours[i].Name) == 0) {
                indx = i;
                break;
            }
        }
        if (indx != -1) {
            Lev->TintColours[indx].Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
            NuFParGetInt(Fp);
            r = NuAToI(Fp->wbuff);
            NuFParGetInt(Fp);
            g = NuAToI(Fp->wbuff);
            NuFParGetInt(Fp);
            b = NuAToI(Fp->wbuff);
            NuFParGetInt(Fp);
            a = NuAToI(Fp->wbuff);
            Lev->TintColours[indx].Col = (a << 24) | (b << 16) | (g << 8) | r;
            NuFParGetWord(Fp);
            if (Lev != 0) {
                if (NuStrICmp(Fp->wbuff, "MOD") == 0) {
                    Lev->TintColours[indx].Mode = 1;
                }
                if (NuStrICmp(Fp->wbuff, "ADD") == 0) {
                    Lev->TintColours[indx].Mode = 2;
                }
                if (NuStrICmp(Fp->wbuff, "SUB") == 0) {
                    Lev->TintColours[indx].Mode = 3;
                }
                if (NuStrICmp(Fp->wbuff, "LIGHTEN") == 0) {
                    Lev->TintColours[indx].Mode = 4;
                }
                if (NuStrICmp(Fp->wbuff, "DARKEN") == 0) {
                    Lev->TintColours[indx].Mode = 5;
                }
            }
            if (Lev->TintColours[indx].Burn == 0.0f) {
                Lev->TintColours[indx].Burn = NuFParGetFloat(Fp);
            }
        }
    }
}

void xCreaturePerm(NUFPAR *Fp) {
    MemoryBuffer Mem(ParseBufferPtr, &ParseBufferEnd);

    NuFParGetWord(Fp);
    if (Game.NumPermCreatures < 16) {
        Game.PermCreatureName[Game.NumPermCreatures] = Mem.MemAllocString(Fp->wbuff);
        Game.NumPermCreatures++;
    }
}

static void xEndGlobal(NUFPAR *Fp) {
    NuFParPopCom(Fp);
}

/* The keywords of the CFG's GLOBAL block. */
NUFPCOMJMP cfgtab_Global[24] = {
    {"SKYDOME_SORT_PRIORITY", xSkySortPri},
    {"HORIZON_SORT_PRIORITY", xHorizonSortPri},
    {"SPECULAR_SORT_PRIORITY", xSpecularSortPri},
    {"EVRESER_PC", xSetReserveMem},
    {"PERMCHARACTERMEM_PC", xSetCharPermMem},
    {"PERMWEAPONMEM_PC", xSetWeapPermMem},
    {"PIRAKAMEM_PC", xSetPirakaMem},
    {"IDLEBUFFER_PC", xSetIdleAnimMem},
    {"GSCENE", xGScene},
    {"CUTSCENE", xCutscene},
    {"MAXSHOCKWAVES", SceneManager::xMaxShockWaves},
    {"SHOCKWAVE", SceneManager::xShockWave},
    {"RIGIDEXPLOSION", xRigidExplosion},
    {"MAXPAIRS", SceneManager::xMaxPairs},
    {"MAXCONTACTS", SceneManager::xMaxContacts},
    {"MAXCONSTRAINTS", SceneManager::xMaxConstraints},
    {"MAXBODIES", SceneManager::xMaxBodies},
    {"MAXBOXES", SceneManager::xMaxBoxes},
    {"MAXSPHERES", SceneManager::xMaxSpheres},
    {"MAXELLIPSES", SceneManager::xMaxEllipses},
    {"DIFFICULTYREMAP", xDefineDifficultyLevel},
    {"CREATUREPERM", xCreaturePerm},
    {"ENDGLOBAL", xEndGlobal},
    {0, 0},
};

static void xUnlockBonusEnd(NUFPAR *Fp) {
    NuFParPopCom(Fp);
}

/* The light block's keywords (LIGHTS <name> ... ENDLIGHTS). */
NUFPCOMJMP cfgtab_SceneLight[6] = {
    {"AMBIENT", xAmbient}, {"COLOUR", xColour}, {"DIRECTION", xDirection}, {"SPECULAR", xSpecular}, {"ENDLIGHTS", xEndLights}, {NULL, NULL},
};

/* The LEVEL block's keywords (the exe has a terminator before the FMV table; the PS2's table
 * has 46 entries). */
NUFPCOMJMP cfgtab_Level[48] = {
    {"STATUS", xStatus},
    {"PATH", xPath},
    {"SCENE", xScene},
    {"WAITINTROCUTSCENE", xWaitIntroCutscene},
    {"CANIGNOREDIFFREMAP", xCanIgnoreRemap},
    {"INCLUDE", readcfgInclude},
    {"RADAR", xRadar},
    {"CONTROL", xLevelControl},
    {"STARTMASK", xStartMask},
    {"NEWTOA", xNewToa},
    {"STARTPOS", xStartPos},
    {"LIGHTS", xLights},
    {"SKIES", xSkies},
    {"FOG", xWeatherFog},
    {"FOGCOLOUR", xWeatherFogCol},
    {"FOGNEAR", xWeatherFogNear},
    {"FOGFAR", xWeatherFogFar},
    {"TINT", (nufpcomfn *)NuEmptyFolded},
    {"TINTCOLOUR", (nufpcomfn *)NuEmptyFolded},
    {"TINTMODE", (nufpcomfn *)NuEmptyFolded},
    {"TINTSPLINE", xTintSpline},
    {"TINT_COLOUR", xTintColour},
    {"TINT_COLOURPC", xTintColourMatch},
    {"TINT_COLOUR360", (nufpcomfn *)NuEmptyFolded},
    {"DAY_NIGHT", xDayNight},
    {"AMB_AREA", xAmbArea},
    {"AMB_SFX", xAmbSfx},
    {"FARPLANE", xFarPlane},
    {"BURNOUT", xBurnoutIntensity},
    {"BURNOUTINTENSITY", xBurnoutIntensity},
    {"BURNOUTTHRESHOLD", xBurnoutThreshold},
    {"BURNOUTFLARE", xBurnoutFlare},
    {"ENDLEVEL", xEndLevel},
    {"ENVBRIGHT", xEnvBright},
    {"INTENVBRIGHT", xIntEnvBright},
    {"BITDEPTH", xBitDepth},
    {"MUSIC", xMusic}, /* "MUSIC" is pooled: marked in main.cpp */
    {"SFXPAKFILE", xSfxPakFile},
    {"EXTRATHING", xLevelExtraThing},
    {"ZAMORS", xZamorsAmount},
    {"GOLD", xDefaultGold},
    {"CHARMEM_PC", xSetCharMem},
    {"CREATURE", xCreature},
    {"CREATUREAREA", xCreatureArea},
    {"GSCENE", xGScene},
    {"CUTSCENE", xCutscene},
    {"GUISCRIPT", xGUIScript},
    {NULL, NULL},
};

/* The FMV keyword: unreachable from the LEVEL table (it sits after that table's terminator). */
NUFPCOMJMP cfgtab_FMV[2] = {
    {"FMV", xFMV},
    {NULL, NULL},
};

/* The PUZZLE block's keywords. */
NUFPCOMJMP cfgtab_Puzzle[20] = {
    {"END", xEndPuzzle},
    {"REFONLY", xPuzzleReference},
    {"UNLOCKEDBYSHOP", xPuzzleUnlockedBy},
    {"UNLOCKEDBY", xPuzzleUnlockedBy},
    {"UNLOCKEDBYCUT", xPuzzleUnlockedByCut},
    {"COMPLETEDBY", xPuzzleCompletedByUnlockY_},
    {"SETMESSAGE", xPuzzleSetMessage},
    {"ADDMESSAGE", xPuzzleAddMessage},
    {"COLOUR", xPuzzleColour},
    {"HIDDEN", xPuzzleHiddenByPuzzleName_},
    {"HIDDENBYSHOOT", xPuzzleHiddenByShootableName_},
    {"CUTSCENE", (nufpcomfn *)NuEmptyFolded},
    {"CUTSCENEBEGIN", xPuzzleCutsceneBegin},
    {"REPEAT", xPuzzleRepeat},
    {"REPEATTIME", xPuzzleRepeatTime},
    {"SPAWNYOFFSET", xPuzzleYOffset},
    {"RADAR", xPuzzleRadarVisible_},
    {"PROGRESS", xPuzzleCritProgress},
    {"RESETTOCHECKPOINT", xPuzzleResetToCheckpoint},
    {NULL, NULL},
};

/* The difficulty remap block's keywords (no terminator in the exe). */
NUFPCOMJMP cfgtab_DifficultyLevel[3] = {
    {"ENDDIFFICULTYREMAP", xEndDifficultyLevel},
    {"LEVEL", xSetDifficultyLevel}, /* "LEVEL" is pooled: marked in readcfg.cpp */
    {"CREATUREREMAP", xCreatureRemap},
};

/* The levels-available block of another game version: only its end counts. */
NUFPCOMJMP cfgtab_LevelsAvailIgnore[2] = {
    {"ENDLEVELSAVAIL", xEndLevelsAvail},
    {NULL, NULL},
};

NUFPCOMJMP cfgtab_LevelsAvail[5] = {
    {"ENDLEVELSAVAIL", xEndLevelsAvail}, {"DEFAULT", xDefault}, {"LEVEL", xLevel}, {"LEVELSET", xLevelSet}, {NULL, NULL},
};

NUFPCOMJMP cfgtab_UnlockBonus[5] = {
    {"UNLOCKBONUS", xUnlockBonus},
    {"UNLOCKMASK", xUnlockMask},
    {"UNLOCKACHIEVE", xUnlockAchieve},
    {"UNLOCKBONUSEND", xUnlockBonusEnd},
    {NULL, NULL},
};

/* The LVL blocks of the upgrade tables (one per colour: weapon, health, ability). */
NUFPCOMJMP cfgtab_upgradeWeaponLevels[3] = {
    {"LVL", xUpgradeWeaponLevel},
    {"END", xUpgradeEnd},
    {NULL, NULL},
};

NUFPCOMJMP cfgtab_upgradeHealthLevels[3] = {
    {"LVL", xUpgradeHealthLevel},
    {"END", xUpgradeEnd},
    {NULL, NULL},
};

NUFPCOMJMP cfgtab_upgradeAbilityLevels[3] = {
    {"LVL", xUpgradeAbilityLevel},
    {"END", xUpgradeEnd},
    {NULL, NULL},
};

NUFPCOMJMP cfgtab_upgradeLevels[5] = {
    {"WEAPON", xUpgradeWeapon}, {"HEALTH", xUpgradeHealth}, {"ABILITY", xUpgradeAbility}, {"SHOPEND", xUpgradeEnd}, {NULL, NULL},
};

/* LoadLevel's progress through the loading bar (10 to 130). */
volatile float LoadLevelProgress;

void Func_49fa80(VARIPTR *Buffer, VARIPTR End, char *File);
int ZonePiraka(int LevSlot);
extern "C" NUGSCN *NuGScnRead(VARIPTR *buffer, VARIPTR buffend, char *gscfile);
extern "C" void NuEmptyFolded(void);
#include "game/pickup.h"
#include "game/frontend.h"
extern "C" {
#include "nu2api/numath/numtx.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nulang.h"
}
extern GUIMaker *theGuiMaker;
class LevelEditor;
extern LevelEditor theLevelEditor;
/* The editor's scene (gameapi/edlevel/edcontrol.h's LevelEditor::Scene, offset 0x60). */
#define EDITOR_SCENE (*(NUGSCN **)((char *)&theLevelEditor + 0x60))

leveldata_s *LoadLevel(int LevSlot, VARIPTR *Ptr, VARIPTR End) {
    leveldata_s *Level;
    int NextPirakaCharacter;
    int LastPirakaCharacter;
    int Skydome;
    char *Slash;
    NUHSPECIAL Special;
    SPLINEHOLDER Holder;
    char FileName[256];
    char GuiFile[256];
    char Path[256];

    Level = NULL;
    LoadLevelProgress = 10.0f;
    LoadLevelProgress = 20.0f;
    if (LevSlot == -1 || LevSlot >= LevelsAvail->NumLevelsAvail) {
        return NULL;
    }
    Game.MemWatchStart("Level CFG");
    if (((int (*)(VARIPTR *, VARIPTR, char *))Func_49fa80)(Ptr, End, LevelsAvail->LevelCFGPath[LevSlot]) != 0) {
        Level = Lev;
    }
    Game.MemWatchStop();
    LevelsAvail->CurrentLevelSlot = LevSlot;
    LoadLevelProgress = 30.0f;
    NextPirakaCharacter = ZonePiraka(-1);
    if (TheProfile.IsPirakaPending(6) != 0 || TheProfile.GetPirakaUnlocked(6) != 0) {
        NextPirakaCharacter = 12;
    } else {
        LastPirakaCharacter = -1;
        if (NextPirakaCharacter != LastPirakaCharacter) {
            if (TheProfile.GetPirakaUnlocked(NextPirakaCharacter - 6) == 0) {
                NextPirakaCharacter = LastPirakaCharacter;
            }
        } else {
            LastPirakaCharacter = ZonePiraka(Game.LastLevelPlayed);
            if (LastPirakaCharacter != NextPirakaCharacter) {
                if (TheProfile.IsPirakaPending(LastPirakaCharacter - 6) != 0) {
                    NextPirakaCharacter = LastPirakaCharacter;
                }
            }
        }
    }
    if (NextPirakaCharacter != -1 && NextPirakaCharacter != TheDownloadManager->Toy.PirakaCharacterIndx) {
        TheDownloadManager->Toy.DirectLoadPiraka(NextPirakaCharacter);
    }
    LoadLevelProgress = 40.0f;
    if (theSoundManager != NULL) {
        ((PickupManager *)theSoundManager)->PickupManager::LoadLevelData(Level, Ptr, &End);
    }
    LoadLevelProgress = 50.0f;
    if (theGuiMaker != NULL) {
        if (NuLanguageGet() != 12 && NuLanguageGet() != 11) {
            theGuiMaker->LoadDataSet(1, Ptr, &End, Level->GUIScript);
        } else {
            NuStrCpy(GuiFile, Level->GUIScript);
            if (strstr(GuiFile, "frontend") != NULL) {
                NuStrCpy(GuiFile, "GUI\\frontend_ru.gui");
            }
            theGuiMaker->LoadDataSet(1, Ptr, &End, GuiFile);
        }
    }
    LoadLevelProgress = 60.0f;
    strcpy(Path, Level->Path);
    Level->Scene = NULL;
    Level->Skydome = NULL;
    sprintf(FileName, "%s\\%s.gsc", Path, Level->SceneName);
    Game.MemWatchStart("Scene Main");
    Level->Scene = NuGScnRead(Ptr, End, FileName);
    Game.MemWatchStop();
    ((void (*)(NUGSCN *))NuEmptyFolded)(Level->Scene);
    Level->RndrCnt = 0;
    Level->RndrTab = NULL;
    LoadLevelProgress = 70.0f;
    if (Level->Scene != NULL) {
        if (NuSpecialFind(Level->Scene, &Special, Game.DefaultStartPos, 0) != 0) {
            Level->StartMtx = *(VuMtx *)NuSpecialGetMtx(&Special);
        } else if (GenSplineFindAllBeg(Level->Scene, Game.DefaultStartPos, &Holder, 1) != 0) {
            GenSplineGetDirMtx(&Holder, (VuVec *)&v010, &Level->StartMtx);
        } else {
            NuMtxSetTranslation((NUMTX *)&Level->StartMtx, &Level->StartPos);
        }
    }
    LoadLevelProgress = 80.0f;
    Skydome = Level->SkydomeIndex[1];
    if (Skydome >= 0 && ((Slash = strchr(Path, '/')) != NULL || (Slash = strchr(Path, '\\')) != NULL)) {
        *Slash = 0;
        strcat(Path, "\\skydomes");
        sprintf(FileName, "%s\\Sky%d.gsc", Path, Skydome);
        Game.MemWatchStart("Scene Sky Dome");
        Level->Skydome = NuGScnRead(Ptr, End, FileName);
        Game.MemWatchStop();
    }
    LoadLevelProgress = 90.0f;
    Level->CurrentLightType = 6;
    LoadLevelProgress = 100.0f;
    Ptr->intaddr = (Ptr->intaddr + 15) & ~15;
    LoadLevelProgress = 110.0f;
    EDITOR_SCENE = Level->Scene;
    LoadLevelProgress = 120.0f;
    if (LevSlot == 3) {
        CShopRoom::ReadShopCFG();
    }
    LoadLevelProgress = 130.0f;
    return Level;
}
