// from matohero src/game/help.cpp
extern "C" {
#include "nu2api/numath/nuvec.h"
#include "nu2api/nu3d/nuspline.h"
#include "nu2api/nu3d/nugscn.h"
}
#include "game/help.h"
#include "game/gamesys.h"
#include "game/lev.h"
#include "game/support.h"
#include "game/player.h"
#include "game/target.h"
#include "game/levelmgr.h"
#include "game/cutscn.h"
#include "game/download.h"
#include "game/profile.h"
#include "game/frontend.h"
#include "gameapi/gui/guimaker/guimaker.h"

extern "C" int sprintf(char *buffer, const char *format, ...);
void NuEmptyFolded();

extern char *DAT_006509e8; /* the level's data (leveldata_s) */
#define LEV ((leveldata_s *)DAT_006509e8)
extern GUIMaker *theGuiMaker;
extern NAMEID ColourList[18];
extern FPSPlayer *DAT_00652cbc;
extern TargetManager *TheTargetManager;
extern CutSceneManager *theCutSceneManager;
extern DownloadManager *TheDownloadManager;
extern LevelManager *DAT_006517c0;
extern Profile TheProfile;
extern int *DAT_0064dc44;
extern char *DAT_0064dc80;
#define TheFrontEnd ((FrontEnd *)DAT_0064dc44)
#define AISYS (*(void **)(DAT_0064dc80 + 0x1564))
extern "C" void *CheckAIMessage(void *sys, char *name, void *message);

Help *TheHelp;

static NAMEID HelpTypeList[4] = {{1, "Shoot"}, {2, "Target"}, {3, "Sniper"}, {-1, 0}};

static int CurrentHintTargetId;

static float NullCurTargTimer;

static int switchAbility;

static int DRAWHINTAREAS;

static float DefGuurahkTime = 2.0f;

static float DefGuurahk2Time = 2.0f;

static float ChangeToaTime = 2.0f;

static float ConstractBrownTime1 = 1.0f;

static float ConstractBrownTime2 = 1.0f;

static float AbilityBrownTime1 = 1.0f;

static float AbilityBrownTime2 = 1.0f;

static float ConstractGreenTime1 = 1.0f;

static float ConstractGreenTime2 = 1.0f;

static float ConstractWhiteTime1 = 1.0f;

static float ConstractWhiteTime2 = 1.0f;

static float ConstractRedTime1 = 1.0f;

static float ConstractRedTime2 = 1.0f;

static float ConstractBlueTime1 = 1.0f;

static float ConstractBlueTime2 = 1.0f;

static float AbilityBlueTime1 = 0.3f;

static float AbilityBlueTime2 = 1.0f;

static float ConstractGoldTime = 1.0f;

static float ConstractPirakaTime1 = 1.0f;

static float ConstractPirakaTime2 = 1.0f;

static float ConstractVezonTime1 = 1.0f;

static float ConstractVezonTime2 = 1.0f;

static float AbilityRedTime1 = 1.0f;

static float AbilityRedTime2 = 1.0f;

static float AbilityGreenTime1 = 1.0f;

static float AbilityGreenTime2 = 1.0f;

static float AbilityWhiteTime1 = 1.0f;

static float AbilityWhiteTime2 = 1.0f;

static float ConstractBlackTime1 = 1.0f;

static float ConstractBlackTime2 = 1.0f;

static float AbilityBlackTime1 = 1.0f;

static float AbilityBlackTime2 = 1.0f;

static float ShopTime1 = 1.0f;

static float ShopTime2 = 1.0f;

static float CritterTime1 = 2.0f;

static float HeroRemindTime = 20.0f;

static float ShopRemindTime = 25.0f;

static float NullCurTargTime = 0.7f;
static int TESTH = 12;
static int TESTY = -11;
static int DISPLAYHINT = 1;
static int SNIPERTOASLOT = 3;
static int NUMHELPLEGOFIRE = 50;
static int NUMHELPSHOTSFIRE = 100;

static float AbilityRedTimer1;

static float ConstractGreenTimer2;

static float AbilityBlueTimer1;

static float AbilityGreenTimer1;

static float ConstractWhiteTimer1;

static float AbilityBlueTimer2;

static float ConstractRedTimer1;

static float AbilityBlackTimer2;

static float ConstractPirakaTimer1;

static float ConstractBlackTimer2;

static float ConstractBlackTimer1;

static float AbilityWhiteTimer1;

static float ShopTimer1;

static float ConstractPirakaTimer2;

static float AbilityBrownTimer1;

static float HeroRemindTimer;

static float AbilityBrownTimer2;

static float ConstractVezonTimer2;

static float ConstractWhiteTimer2;

static float ConstractGoldTimer;

static float ConstractBlueTimer1;

static float ShopRemindTimer;

static float ChangeToaTimer;

static float AbilityRedTimer2;

static float AbilityBlackTimer1;

static float CritterTimer1;

static float ConstractRedTimer2;

static float ConstractBrownTimer1;

static float AbilityWhiteTimer2;

static float AbilityGreenTimer2;

static float ConstractBrownTimer2;

static float ConstractVezonTimer1;

static float ConstractGreenTimer1;

static float ConstractBlueTimer2;

void Help::Initialise(int SoftReset, VARIPTR *Buffer, VARIPTR *BufferEnd) {
    int i;

    i = 0;
    if (SoftReset == 0) {
        NUGSPLINE *Splines[16];

        ((void (*)(NUGSCN *))NuEmptyFolded)(LEV->Scene);
        NumHintAreas = (i16)NuSplineFindAllSub(LEV->Scene, "hint", Splines, 16);
        BossIntroMsg = NULL;
        PickedMask = -1;
        LostMask = 0;
        for (i = 0; i < NumHintAreas; i++) {
            Hints[i].Bounds = GenerateBioSpline(Splines[i], 0, 0, 0, 0.0f, Buffer, BufferEnd);
            if (Hints[i].Bounds != NULL) {
                Hints[i].Type = ConvertNameToId(HelpTypeList, Hints[i].Bounds->Name + 4);
            } else {
                Hints[i].Type = 0;
            }
        }
    }
    CurrentHelpAreaId = -1;
    NextCheckHelpAreaId = 0;
    CurrentHelpArea = NULL;
    IdealToa = -1;
    ConstractPromptLocationActive = 0;
    for (i = 0; i < 6; i++) {
        GenPromptLocationActive[i] = 0;
    }
    SuggestedToa = -1;
    SuggestedConstractToa = 4;
    Prompt_GenHint1 = theGuiMaker->FindWindow("Tooltip_GenHint1", 1);
    Prompt_SuggestedToa = theGuiMaker->FindWindow("Tooltip_TOA", 1);
    Prompt_Fire = theGuiMaker->FindWindow("Tooltip_FIRE", 1);
    Prompt_AbilityZoom = theGuiMaker->FindWindow("Tooltip_ABILITY_ZOOM", 1);
    Prompt_ConstractToa_Upgrade = theGuiMaker->FindWindow("Tooltip_CONSTRACT_UPGRADE", 1);
    Prompt_ConstractToa = theGuiMaker->FindWindow("Tooltip_ConstractToa", 1);
    Prompt_ConstractAbility = theGuiMaker->FindWindow("Tooltip_const", 1);
    Prompt_ConstractChange = theGuiMaker->FindWindow("Tooltip_changetoa", 1);
    Prompt_ChangeToa = theGuiMaker->FindWindow("Tooltip_changetoa", 1);
    Prompt_Ability = theGuiMaker->FindWindow("Tooltip_const", 1);
    for (i = 0; i < 6; i++) {
        char Name[64];
        char *ColourName;

        ColourName = ConvertIdToName(ColourList, i);
        Prompt_GenAbility[i] = theGuiMaker->FindWindow("Tooltip_const", 1);
        sprintf(Name, "Tooltip_%sToa", ColourName);
        Prompt_GenToa[i] = theGuiMaker->FindWindow(Name, 1);
        Prompt_GenChange[i] = theGuiMaker->FindWindow("Tooltip_changetoa", 1);
    }
    Prompt_GoldAbility = theGuiMaker->FindWindow("Tooltip_Gold", 1);
    Prompt_GoldAbilityChange = NULL;
}

Help::~Help() {
    if (TheHelp == this) {
        TheHelp = NULL;
    }
}

void Help::Reset() {
    Initialise(1, NULL, NULL);
    BossIntroMsg = NULL;
}

void Help::Render(int Flags) {
    int i;

    if (DRAWHINTAREAS) {
        for (i = 0; i < NumHintAreas; i++) {
            if (i == CurrentHelpAreaId) {
                DrawSpline(Hints[i].Bounds, 0.2f, 0xffff00, 0xffff, 1, 2, 2500.0f);
            } else {
                DrawSpline(Hints[i].Bounds, 0.2f, 0xffff00, 0xff00ff, 1, 2, 2500.0f);
            }
        }
    }
}

Help::Help(void *LevData, int Param, VARIPTR *Buffer, VARIPTR *BufferEnd) {
    Type = TT_HELP;
    TheHelp = this;
    Initialise(0, Buffer, BufferEnd);
}

void Help::Process(gamepad_s *GamePad, NUPAD **Pad) {
    float TargetX;
    float TargetY;
    int Colour;
    int UpgradeAbility;
    int DoAbilityStuff;
    int GotToa;
    int GotAbilityLevel;
    int CouldChange;
    TargetInfo *Target;

    IdealToa = -1;
    SuggestedToa = -1;
    ProcessHints();
    if (theCutSceneManager != NULL && theCutSceneManager->CutCameraScene != NULL) {
        return;
    }
    IdealToa = -1;
    Target = (TargetInfo *)DAT_00652cbc->AbilityTargetId;
    Colour = 4;
    if (Target != NULL && Target->Constraction != NULL) {
        Colour = Target->Constraction->SegColour;
        SuggestedConstractToa = Target->Constraction->SegColour;
        UpgradeAbility = Target->Constraction->SegColourUpgrade;
        IdealToa = Target->Constraction->SegColour;
    }
    if (Prompt_ConstractAbility != NULL && Prompt_ConstractToa_Upgrade != NULL && Prompt_ConstractToa != NULL &&
        Prompt_ConstractChange != NULL) {
        DoAbilityStuff = 0;
        if (DAT_00652cbc->AbilityTargetInfo != NULL && DAT_00652cbc->AbilityTargetInfo->Constraction != NULL &&
            !DAT_00652cbc->AbilityTargetInfo->Constraction->HoldComplete && DAT_00652cbc->AbilityTargetInfo->Constraction->Parent != NULL &&
            !DAT_00652cbc->AbilityTargetInfo->Constraction->Parent->Complete &&
            DAT_006517c0->PuzzleSegmentNeedsButton(DAT_00652cbc->AbilityTargetInfo->Constraction) != 0) {
            ConstractPromptLocation = *(VuVec *)&DAT_00652cbc->AbilityTargetInfo->Mtx->m[3][0];
            if (ConstractPromptLocation.x == 0.0f && ConstractPromptLocation.y == 0.0f && ConstractPromptLocation.z == 0.0f) {
                ConstractPromptLocationActive = 0;
                DoAbilityStuff = 0;
            } else {
                ConstractPromptLocationActive = 1;
                DoAbilityStuff = 1;
            }
            if (Colour < 7) {
                GotToa = DAT_00652cbc->CurrentCharacterSlot == Colour;
                GotAbilityLevel = (Colour == 4 && UpgradeAbility == 0) || TheProfile.GetToaAbilityLevel(Colour) != 0 ? 1 : 0;
                CouldChange = DAT_00652cbc->CharacterDeathTime[Colour] == 0.0f && GotAbilityLevel != 0 ? 1 : 0;
            } else {
                if (Colour == 7) {
                    CouldChange = DAT_00652cbc->CanGoGold != 0 || DAT_00652cbc->GoldMode != 0;
                    GotToa = DAT_00652cbc->GoldMode;
                    GotAbilityLevel = 1;
                } else {
                    if (Colour == 14) {
                        if (TheDownloadManager->Toy.PirakaCharacterIndx == 12) {
                            CouldChange = DAT_00652cbc->CharacterDeathTime[6] == 0.0f;
                            GotToa = DAT_00652cbc->CurrentCharacterSlot == 6;
                            GotAbilityLevel = 1;
                        } else {
                            CouldChange = 0;
                            GotToa = 0;
                            GotAbilityLevel = 1;
                        }
                    } else {
                        CouldChange = DAT_00652cbc->CharacterDeathTime[6] == 0.0f;
                        GotToa = DAT_00652cbc->CurrentCharacterSlot == 6;
                        GotAbilityLevel = 1;
                    }
                }
            }
            if (GotToa != 0) {
                if (GotAbilityLevel != 0) {
                    if (CouldChange != 0) {
                        IdealToa = Colour;
                    }
                }
            }
            if (GotAbilityLevel == 0 && GamePad->SpecialAbility) {
                ForceConstractionHint[Colour] = 1;
            }
        }
        if (ConstractPromptLocationActive != 0) {
            TheTargetManager->GenerateTargetScreenCoordsFromLoc(&ConstractPromptLocation, &DAT_00652cbc->UseCamMtx, &TargetX, &TargetY);
            Prompt_ConstractToa_Upgrade->SetCurrentPos(TargetX, TargetY);
            Prompt_ConstractAbility->SetCurrentPos(TargetX, TargetY);
            Prompt_ConstractToa->SetCurrentPos(TargetX, TargetY);
            Prompt_ConstractChange->SetCurrentPos(TargetX, TargetY);
            if (!Prompt_ConstractToa_Upgrade->active && !Prompt_ConstractAbility->active && !Prompt_ConstractToa->active &&
                !Prompt_ConstractChange->active) {
                ConstractPromptLocationActive = 0;
            }
        }
        if (DoAbilityStuff != 0) {
            if (CouldChange == 0) {
                AlternateFlashGuiWindows(UpgradeAbility == 0 && (GotAbilityLevel != 0 || switchAbility != 0) ? Prompt_ConstractToa
                                                                                                             : Prompt_ConstractToa_Upgrade,
                                         NULL, ConstractAbilityToggle);
            } else if (GotToa == 0) {
                AlternateFlashGuiWindows(UpgradeAbility == 0 && (GotAbilityLevel != 0 || switchAbility != 0) ? Prompt_ConstractToa
                                                                                                             : Prompt_ConstractToa_Upgrade,
                                         Prompt_ConstractChange, ConstractAbilityToggle);
            } else {
                AlternateFlashGuiWindows(Prompt_ConstractAbility, NULL, ConstractAbilityToggle);
            }
        }
    }
    if (!(DAT_00652cbc->Flags2 & 0x8000000)) {
        GenAbility(DAT_00652cbc->WalkFireMode ? NULL : DAT_00652cbc->AbilityHelpPoints[0], 0, 1, 0);
        GenAbility(DAT_00652cbc->WalkWaterMode ? NULL : DAT_00652cbc->AbilityHelpPoints[1], 1, 1, 0);
        GenAbility(DAT_00652cbc->ClimbWallMode ? NULL : DAT_00652cbc->AbilityHelpPoints[5], 5, 1,
                   DAT_00652cbc->CurrentAbilityTrigger != NULL && ((ABILITYTRIGGER *)DAT_00652cbc->CurrentAbilityTrigger)->Type == 6);
        GenAbility(GetTargetPos(DAT_00652cbc->AbilityTargetId), 2,
                   DAT_00652cbc->AbilityTargetInfo != NULL && DAT_00652cbc->AbilityTargetInfo->AbilityJump, 1);
        if (DAT_00652cbc->ZoomState == 0) {
            GenAbility(GetTargetPos(DAT_00652cbc->SniperTargetId), 3, DAT_00652cbc->SniperTargetId, 1);
        }
    }
    if (IdealToa > 6) {
        IdealToa = 6;
    }
    if (IdealToa != -1 && DAT_00652cbc->CharacterDeathTime[IdealToa] != 0.0f) {
        IdealToa = -1;
    }
}

void Help::ProcessHints() {
    int HintActive;
    int State;
    int i;

    if (BossIntroMsg == NULL) {
        BossIntroMsg = (AIMESSAGE *)CheckAIMessage(AISYS, "BossIntroPlayed", NULL);
    }
    if (Prompt_GenHint1 == NULL) {
        return;
    }
    if (theCutSceneManager->CutCameraInUseCount != 0) {
        return;
    }
    if (DAT_00652cbc == NULL) {
        return;
    }
    PUZZLESEGMENT *Seg = (PUZZLESEGMENT *)theCutSceneManager->CutCameraScene;
    if (Seg != NULL) {
        return;
    }
    if (Game.GenFlags[0x54] == 0) {
        return;
    }
    HintActive = Prompt_GenHint1->active;
    if (HintActive && CurrentHintTargetId != -1 && CurrentHintTargetId != DAT_00652cbc->AbilityTargetId &&
        ProcessTimer(NullCurTargTimer) != 0) {
        Prompt_GenHint1->Activate(0);
        HintActive = 0;
    }
    if (TheFrontEnd != NULL) {
        if (Prompt_GenHint1->active && (TheFrontEnd->MapRoom.MapRoomInfoOn != 0 || Game.Paused() != 0)) {
            Prompt_GenHint1->Activate(0);
        }
        if (0 == TheProfile.ToolTips[52] && TheProfile.LvlsCompSinceShop > 1 && TheFrontEnd->BossRoom.Active == 0 &&
            !TheFrontEnd->ShopRoom.bActive && TheFrontEnd->UnlockRoom.Active == 0 && TheFrontEnd->MapRoom.MapRoomInfoOn == 0 &&
            ProcessTimer(ShopRemindTimer) != 0) {
            TheProfile.ToolTips[52] = 1000;
        }
        if (HintActive == 0) {
            State = TheProfile.ToolTips[51];
            if (State != 0) {
                if (TheProfile.LvlsCompSinceShop <= 0 || TheFrontEnd == NULL || TheFrontEnd->ShopRoom.IsShopComplete() != 0) {
                    State = 1000;
                } else {
                    if (State == 1000) {
                        ShopTimer1 = ShopTime1;
                    }
                    State = 999;
                    if (ProcessTimer(ShopTimer1) != 0) {
                        CurrentHintText = "HINT_SHOP";
                        CurrentHintTargetId = -1;
                        Prompt_GenHint1->Activate(1);
                        State = 0;
                        HintActive = 1;
                        TheProfile.LvlsCompSinceShop = 2;
                        ShopRemindTimer = ShopRemindTime;
                        TheProfile.ToolTips[52] = 0;
                    }
                }
                TheProfile.ToolTips[51] = State;
                if (HintActive != 0 || State != 0) {
                    goto Level;
                }
            }
            if (TheProfile.ToolTips[52] != 0) {
                if (TheProfile.LvlsCompSinceShop > 1) {
                    if (TheProfile.ToolTips[52] == 1000) {
                        ShopTimer1 = ShopTime1;
                    }
                    State = 999;
                    if (ProcessTimer(ShopTimer1) != 0) {
                        CurrentHintText = "HINT_SHOP_REMIND";
                        CurrentHintTargetId = -1;
                        Prompt_GenHint1->Activate(1);
                        HintActive = 1;
                        State = 0;
                        ShopRemindTimer = ShopRemindTime;
                    }
                } else {
                    State = 1000;
                }
                TheProfile.ToolTips[52] = State;
            }
        }
    }
Level:
    if (Game.LevelsAvailable->CompletionId[Game.LevelsAvailable->CurrentLevelSlot] == 0) {
        return;
    }
    if (theCutSceneManager != NULL && theCutSceneManager->CutCameraScene != NULL) {
        return;
    }
    if (HintActive == 0) {
        if (TheProfile.ToolTips[18] == 0 || !(DAT_00652cbc->PlayerHealth < 51.0f)) {
            if (!(TheProfile.ToolTips[19] == 0 || LostMask == 0)) {
                CurrentHintText = "HINT_LOSTMASK";
                CurrentHintTargetId = -1;
                Prompt_GenHint1->Activate(1);
                TheProfile.ToolTips[19] = 0;
                HintActive = 1;
            } else {
                if (TheProfile.ToolTips[6] != 0 && PickedMask != -1) {
                    if (TheProfile.ToolTips[6] == 1000) {
                        ChangeToaTimer = ChangeToaTime;
                    }
                    State = 999;
                    if (ProcessTimer(ChangeToaTimer) != 0) {
                        CurrentHintText = "HINT_CHANGETOA";
                        CurrentHintTargetId = -1;
                        Prompt_GenHint1->Activate(1);
                        HintActive = 1;
                        State = 0;
                    }
                    TheProfile.ToolTips[6] = State;
                    if (HintActive != 0) {
                        goto Hero;
                    }
                }
                if (TheProfile.ToolTips[4] == 0 || DAT_00652cbc->CurrentCharacterSlot != 3) {
                    goto Hero;
                }
                CurrentHintText = "HINT_WHITEMASK";
                Prompt_GenHint1->Activate(1);
                CurrentHintTargetId = -1;
                TheProfile.ToolTips[4] = 0;
                HintActive = 1;
            }
        } else {
            CurrentHintText = "HINT_LOWHEALTH";
            CurrentHintTargetId = -1;
            Prompt_GenHint1->Activate(1);
            TheProfile.ToolTips[18] = 0;
            HintActive = 1;
        }
    }
Hero:
    if (DAT_00652cbc->CanGoGold != 0) {
        if (HintActive != 0) {
            goto Clear;
        }
        if (TheProfile.ToolTips[7] != 0 && ProcessTimer(HeroRemindTimer) != 0) {
            CurrentHintText = "HINT_CANGOHERO";
            Prompt_GenHint1->Activate(1);
            CurrentHintTargetId = -1;
            HintActive = 1;
            HeroRemindTimer = HeroRemindTime;
            goto Clear;
        }
    } else {
        if (HintActive != 0) {
            goto Clear;
        }
    }
    if (TheProfile.ToolTips[8] != 0 && DAT_00652cbc->GoldMode != 0) {
        CurrentHintText = "HINT_GONEHERO";
        Prompt_GenHint1->Activate(1);
        CurrentHintTargetId = -1;
        TheProfile.ToolTips[8] = 0;
        HintActive = 1;
    } else {
        if (TheProfile.ToolTips[40] != 0 || ForceConstractionHint[2] != 0) {
            if (DAT_00652cbc->AbilityTargetId == 0 || (Seg = ((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Constraction) == NULL ||
                Seg->SegColour != 2) {
                State = 1000;
            } else {
                State = 999;
                if (ProcessTimer(ConstractGreenTimer1) != 0 || ForceConstractionHint[2] != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_GREENCONSTRACTIONA";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                    State = 0;
                }
            }
            TheProfile.ToolTips[40] = State;
            if (HintActive != 0) {
                goto Clear;
            }
        }
        State = TheProfile.ToolTips[13];
        if (State != 0) {
            if (DAT_00652cbc->AbilityTargetId == 0 || (Seg = ((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Constraction) == NULL ||
                Seg->SegColour != 7 || DAT_00652cbc->GoldMode != 0) {
                State = 1000;
            } else {
                if (TheProfile.ToolTips[13] == 1000) {
                    ConstractGoldTimer = ConstractGoldTime;
                }
                State = 999;
                if (ProcessTimer(ConstractGoldTimer) != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_GOLDCONSTRACTION";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                    State = 0;
                }
            }
            TheProfile.ToolTips[13] = State;
        }
    }
Clear:
    for (i = 0; i < 16; i++) {
        ForceConstractionHint[i] = 0;
    }
    if (HintActive == 0) {
        if (TheProfile.ToolTips[26] != 0 || ForceConstractionHint[6] != 0) {
            if (!(DAT_00652cbc->AbilityTargetId == 0 || (Seg = ((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Constraction) == NULL ||
                  Seg->SegColour != 6)) {
                State = 999;
                if (ProcessTimer(ConstractPirakaTimer1) != 0 || ForceConstractionHint[6] != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_PIRAKACONSTRACTIONA";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                    State = 0;
                }
            } else {
                State = 1000;
            }
            TheProfile.ToolTips[26] = State;
            if (HintActive != 0) {
                return;
            }
        }
        State = TheProfile.ToolTips[27];
        if (State != 0) {
            if (DAT_00652cbc->AbilityTargetId == 0 || (Seg = ((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Constraction) == NULL ||
                Seg->SegColour != 6 || TheProfile.GetToaAbilityLevel(6) == 0) {
                State = 1000;
            } else {
                if (State == 1000) {
                    ConstractPirakaTimer2 = ConstractPirakaTime2;
                }
                State = 999;
                if (ProcessTimer(ConstractPirakaTimer2) != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_PIRAKACONSTRACTIONB";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                    State = 0;
                }
            }
            TheProfile.ToolTips[27] = State;
            if (HintActive != 0) {
                return;
            }
        }
        if (TheProfile.ToolTips[28] != 0 || ForceConstractionHint[14] != 0) {
            if (DAT_00652cbc->AbilityTargetId == 0 || (Seg = ((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Constraction) == NULL ||
                Seg->SegColour != 14) {
                State = 1000;
            } else {
                State = 999;
                if (ProcessTimer(ConstractVezonTimer1) != 0 || ForceConstractionHint[14] != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_VEZONCONSTRACTIONA";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                    State = 0;
                }
            }
            TheProfile.ToolTips[28] = State;
            if (HintActive != 0) {
                return;
            }
        }
        State = TheProfile.ToolTips[29];
        if (State != 0) {
            if (DAT_00652cbc->AbilityTargetId == 0 || (Seg = ((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Constraction) == NULL ||
                Seg->SegColour != 14 || TheProfile.GetToaAbilityLevel(14) == 0) {
                State = 1000;
            } else {
                if (State == 1000) {
                    ConstractVezonTimer2 = ConstractVezonTime2;
                }
                State = 999;
                if (ProcessTimer(ConstractVezonTimer2) != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_VEZONCONSTRACTIONB";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                    State = 0;
                }
            }
            TheProfile.ToolTips[29] = State;
            if (HintActive != 0) {
                return;
            }
        }
        if (TheProfile.ToolTips[22] != 0 || ForceConstractionHint[4] != 0) {
            if (DAT_00652cbc->AbilityTargetId == 0 || (Seg = ((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Constraction) == NULL ||
                Seg->SegColour != 4 || DAT_00652cbc->HasCharacter(4) != 0) {
                State = 1000;
            } else {
                State = 999;
                if (ProcessTimer(ConstractBrownTimer1) != 0 || ForceConstractionHint[4] != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_BROWNCONSTRACTIONA";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                }
            }
            TheProfile.ToolTips[22] = State;
            if (HintActive != 0) {
                return;
            }
        }
        if (TheProfile.ToolTips[23] != 0) {
            if (DAT_00652cbc->AbilityTargetId == 0 || (Seg = ((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Constraction) == NULL ||
                Seg->SegColour != 4) {
                State = 1000;
            } else {
                if (TheProfile.ToolTips[23] == 1000) {
                    ConstractBrownTimer2 = ConstractBrownTime2;
                }
                State = 999;
                if (ProcessTimer(ConstractBrownTimer2) != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_BROWNCONSTRACTIONB";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                }
            }
            TheProfile.ToolTips[23] = State;
            if (HintActive != 0) {
                return;
            }
        }
        State = TheProfile.ToolTips[24];
        if (State != 0) {
            if (DAT_00652cbc->HasCharacter(4) == 0 && DAT_00652cbc->AbilityTargetId != 0 &&
                (Seg = ((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Constraction) != NULL && Seg->SegColour == 4 &&
                Seg->SegColourUpgrade) {
                if (State == 1000) {
                    AbilityBrownTimer1 = AbilityBrownTime1;
                }
                State = 999;
                if (ProcessTimer(AbilityBrownTimer1) != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_BROWNABILITYA";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                    State = 0;
                }
            } else {
                State = 1000;
            }
            TheProfile.ToolTips[24] = State;
            if (0 != HintActive) {
                return;
            }
        }
        State = TheProfile.ToolTips[25];
        if (State != 0) {
            if (DAT_00652cbc->HasCharacter(4) == 0 ||
                !(DAT_00652cbc->AbilityTargetId != 0 && (Seg = ((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Constraction) != NULL &&
                  Seg->SegColour == 4 && Seg->SegColourUpgrade) ||
                TheProfile.GetToaAbilityLevel(4) == 0) {
                State = 1000;
            } else {
                if (State == 1000) {
                    AbilityBrownTimer2 = AbilityBrownTime2;
                }
                State = 999;
                if (ProcessTimer(AbilityBrownTimer2) != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_BROWNABILITYB";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                    State = 0;
                }
            }
            TheProfile.ToolTips[25] = State;
            if (HintActive != 0) {
                return;
            }
        }
        if (TheProfile.ToolTips[32] != 0 || ForceConstractionHint[0] != 0) {
            if (!(DAT_00652cbc->AbilityTargetId == 0 || (Seg = ((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Constraction) == NULL ||
                  Seg->SegColour != 0)) {
                State = 999;
                if (ProcessTimer(ConstractRedTimer1) != 0 || ForceConstractionHint[0] != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_REDCONSTRACTIONA";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                    State = 0;
                }
            } else {
                State = 1000;
            }
            TheProfile.ToolTips[32] = State;
            if (0 != HintActive) {
                return;
            }
        }
        State = TheProfile.ToolTips[33];
        if (State != 0) {
            if (DAT_00652cbc->AbilityTargetId == 0 || (Seg = ((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Constraction) == NULL ||
                Seg->SegColour != 0 || TheProfile.GetToaAbilityLevel(0) == 0) {
                State = 1000;
            } else {
                if (State == 1000) {
                    ConstractRedTimer2 = ConstractRedTime2;
                }
                State = 999;
                if (ProcessTimer(ConstractRedTimer2) != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_REDCONSTRACTIONB";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                    State = 0;
                }
            }
            TheProfile.ToolTips[33] = State;
            if (HintActive != 0) {
                return;
            }
        }
        State = TheProfile.ToolTips[30];
        if (State != 0 && DAT_00652cbc->CurrentAbilityTrigger != NULL &&
            ((ABILITYTRIGGER *)DAT_00652cbc->CurrentAbilityTrigger)->Type == 1 && DAT_00652cbc->HasCharacter(0) == 0) {
            if (State == 1000) {
                AbilityRedTimer1 = AbilityRedTime1;
            }
            if (ProcessTimer(AbilityRedTimer1) != 0) {
                CurrentHintText = "HINT_REDABILITYA";
                CurrentHintTargetId = -1;
                Prompt_GenHint1->Activate(1);
                return;
            }
        }
        State = TheProfile.ToolTips[31];
        if (State != 0) {
            if (DAT_00652cbc->CurrentAbilityTrigger == NULL || ((ABILITYTRIGGER *)DAT_00652cbc->CurrentAbilityTrigger)->Type != 1 ||
                DAT_00652cbc->HasCharacter(0) != 0) {
                State = 1000;
            } else {
                if (State == 1000) {
                    AbilityRedTimer2 = AbilityRedTime2;
                }
                State = 999;
                if (ProcessTimer(AbilityRedTimer2) != 0) {
                    CurrentHintText = "HINT_REDABILITYB";
                    CurrentHintTargetId = -1;
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                }
            }
            TheProfile.ToolTips[31] = State;
            if (HintActive != 0) {
                return;
            }
        }
        if (TheProfile.ToolTips[36] != 0 || ForceConstractionHint[1] != 0) {
            if (DAT_00652cbc->AbilityTargetId == 0 || (Seg = ((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Constraction) == NULL ||
                Seg->SegColour != 1) {
                State = 1000;
            } else {
                State = 999;
                if (ProcessTimer(ConstractBlueTimer1) != 0 || ForceConstractionHint[1] != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_BLUECONSTRACTIONA";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                    State = 0;
                }
            }
            TheProfile.ToolTips[36] = State;
            if (HintActive != 0) {
                return;
            }
        }
        State = TheProfile.ToolTips[37];
        if (State != 0) {
            if (!(DAT_00652cbc->AbilityTargetId == 0 || (Seg = ((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Constraction) == NULL ||
                  Seg->SegColour != 1 || TheProfile.GetToaAbilityLevel(1) == 0)) {
                if (State == 1000) {
                    ConstractBlueTimer2 = ConstractBlueTime2;
                }
                State = 999;
                if (ProcessTimer(ConstractBlueTimer2) != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_BLUECONSTRACTIONB";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                    State = 0;
                }
            } else {
                State = 1000;
            }
            TheProfile.ToolTips[37] = State;
            if (HintActive != 0) {
                return;
            }
        }
        State = TheProfile.ToolTips[34];
        if (State != 0) {
            if (DAT_00652cbc->WalkWaterMode != 0 || !(DAT_00652cbc->EdgeHitTimer[2] < 0.5f) || DAT_00652cbc->HasCharacter(1) != 0) {
                State = 1000;
            } else {
                if (State == 1000) {
                    AbilityBlueTimer1 = AbilityBlueTime1;
                }
                State = 999;
                if (ProcessTimer(AbilityBlueTimer1) != 0) {
                    CurrentHintText = "HINT_BLUEABILITYA";
                    CurrentHintTargetId = -1;
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                }
            }
            TheProfile.ToolTips[34] = State;
            if (HintActive != 0) {
                return;
            }
        }
        State = TheProfile.ToolTips[35];
        if (State != 0) {
            if (DAT_00652cbc->WalkWaterMode != 0 || !(DAT_00652cbc->EdgeHitTimer[2] < 0.5f) || DAT_00652cbc->HasCharacter(1) == 0) {
                State = 1000;
            } else {
                if (State == 1000) {
                    AbilityBlueTimer2 = AbilityBlueTime2;
                }
                State = 999;
                if (ProcessTimer(AbilityBlueTimer2) != 0) {
                    CurrentHintText = "HINT_BLUEABILITYB";
                    CurrentHintTargetId = -1;
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                }
            }
            TheProfile.ToolTips[35] = State;
            if (0 != HintActive) {
                return;
            }
        }
        if (TheProfile.ToolTips[40] != 0 || ForceConstractionHint[2] != 0) {
            if (DAT_00652cbc->AbilityTargetId == 0 || (Seg = ((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Constraction) == NULL ||
                Seg->SegColour != 2) {
                State = 1000;
            } else {
                State = 999;
                if (ProcessTimer(ConstractGreenTimer1) != 0 || ForceConstractionHint[2] != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_GREENCONSTRACTIONA";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                    State = 0;
                }
            }
            TheProfile.ToolTips[40] = State;
            if (HintActive != 0) {
                return;
            }
        }
        State = TheProfile.ToolTips[41];
        if (State != 0) {
            if (DAT_00652cbc->AbilityTargetId == 0 || (Seg = ((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Constraction) == NULL ||
                Seg->SegColour != 2 || TheProfile.GetToaAbilityLevel(2) == 0) {
                State = 1000;
            } else {
                if (State == 1000) {
                    ConstractGreenTimer2 = ConstractGreenTime2;
                }
                State = 999;
                if (ProcessTimer(ConstractGreenTimer2) != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_GREENCONSTRACTIONB";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                    State = 0;
                }
            }
            TheProfile.ToolTips[41] = State;
            if (HintActive != 0) {
                return;
            }
        }
        State = TheProfile.ToolTips[38];
        if (State != 0) {
            if (DAT_00652cbc->AbilityTargetId == 0 || (((TargetInfo *)DAT_00652cbc->AbilityTargetId)->AbilityJump == 0) ||
                DAT_00652cbc->HasCharacter(2) != 0) {
                State = 1000;
            } else {
                if (State == 1000) {
                    AbilityGreenTimer1 = AbilityGreenTime1;
                }
                State = 999;
                if (ProcessTimer(AbilityGreenTimer1) != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_GREENABILITYA";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                }
            }
            TheProfile.ToolTips[38] = State;
            if (HintActive != 0) {
                return;
            }
        }
        State = TheProfile.ToolTips[39];
        if (State != 0) {
            if (DAT_00652cbc->AbilityTargetId == 0 || (((TargetInfo *)DAT_00652cbc->AbilityTargetId)->AbilityJump == 0) ||
                DAT_00652cbc->HasCharacter(2) == 0) {
                State = 1000;
            } else {
                if (State == 1000) {
                    AbilityGreenTimer2 = AbilityGreenTime2;
                }
                State = 999;
                if (ProcessTimer(AbilityGreenTimer2) != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_GREENABILITYB";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                }
            }
            TheProfile.ToolTips[39] = State;
            if (HintActive != 0) {
                return;
            }
        }
        if (TheProfile.ToolTips[42] != 0 || ForceConstractionHint[3] != 0) {
            if (DAT_00652cbc->AbilityTargetId == 0 || (Seg = ((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Constraction) == NULL ||
                Seg->SegColour != 3) {
                State = 1000;
            } else {
                State = 999;
                if (ProcessTimer(ConstractWhiteTimer1) != 0 || ForceConstractionHint[3] != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_WHITECONSTRACTIONA";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                    State = 0;
                }
            }
            TheProfile.ToolTips[42] = State;
            if (0 != HintActive) {
                return;
            }
        }
        State = TheProfile.ToolTips[43];
        if (State != 0) {
            if (DAT_00652cbc->AbilityTargetId == 0 || (Seg = ((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Constraction) == NULL ||
                Seg->SegColour != 3 || TheProfile.GetToaAbilityLevel(3) == 0) {
                State = 1000;
            } else {
                if (1000 == State) {
                    ConstractWhiteTimer2 = ConstractWhiteTime2;
                }
                State = 999;
                if (ProcessTimer(ConstractWhiteTimer2) != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_WHITECONSTRACTIONB";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                    State = 0;
                }
            }
            TheProfile.ToolTips[43] = State;
            if (HintActive != 0) {
                return;
            }
        }
        State = TheProfile.ToolTips[44];
        if (State != 0) {
            if (DAT_00652cbc->SniperTargetId == 0 || DAT_00652cbc->HasCharacter(3) != 0) {
                State = 1000;
            } else {
                if (State == 1000) {
                    AbilityWhiteTimer1 = AbilityWhiteTime1;
                }
                State = 999;
                if (ProcessTimer(AbilityWhiteTimer1) != 0) {
                    CurrentHintText = "HINT_WHITEABILITYA";
                    CurrentHintTargetId = -1;
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                }
            }
            TheProfile.ToolTips[44] = State;
            if (HintActive != 0) {
                return;
            }
        }
        State = TheProfile.ToolTips[45];
        if (State != 0) {
            if (DAT_00652cbc->SniperTargetId == 0 || DAT_00652cbc->HasCharacter(3) == 0) {
                State = 1000;
            } else {
                if (State == 1000) {
                    AbilityWhiteTimer2 = AbilityWhiteTime2;
                }
                State = 999;
                if (ProcessTimer(AbilityWhiteTimer2) != 0) {
                    CurrentHintText = "HINT_WHITEABILITYB";
                    CurrentHintTargetId = -1;
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                }
            }
            TheProfile.ToolTips[45] = State;
            if (HintActive != 0) {
                return;
            }
        }
        if (TheProfile.ToolTips[46] != 0 || ForceConstractionHint[5] != 0) {
            if (DAT_00652cbc->AbilityTargetId == 0 || (Seg = ((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Constraction) == NULL ||
                Seg->SegColour != 5) {
                State = 1000;
            } else {
                State = 999;
                if (ProcessTimer(ConstractBlackTimer1) != 0 || ForceConstractionHint[5] != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_BLACKCONSTRACTIONA";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                    State = 0;
                }
            }
            TheProfile.ToolTips[46] = State;
            if (HintActive != 0) {
                return;
            }
        }
        State = TheProfile.ToolTips[47];
        if (State != 0) {
            if (DAT_00652cbc->AbilityTargetId == 0 || (Seg = ((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Constraction) == NULL ||
                Seg->SegColour != 5 || TheProfile.GetToaAbilityLevel(5) == 0) {
                State = 1000;
            } else {
                if (State == 1000) {
                    ConstractBlackTimer2 = ConstractBlackTime2;
                }
                State = 999;
                if (ProcessTimer(ConstractBlackTimer2) != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_BLACKCONSTRACTIONB";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                    State = 0;
                }
            }
            TheProfile.ToolTips[47] = State;
            if (HintActive != 0) {
                return;
            }
        }
        State = TheProfile.ToolTips[48];
        if (State != 0) {
            if (DAT_00652cbc->CurrentAbilityTrigger == NULL || ((ABILITYTRIGGER *)DAT_00652cbc->CurrentAbilityTrigger)->Type != 6 ||
                DAT_00652cbc->HasCharacter(5) != 0) {
                State = 1000;
            } else {
                if (State == 1000) {
                    AbilityBlackTimer1 = AbilityBlackTime1;
                }
                State = 999;
                if (ProcessTimer(AbilityBlackTimer1) != 0) {
                    CurrentHintText = "HINT_BLACKABILITYA";
                    CurrentHintTargetId = -1;
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                }
            }
            TheProfile.ToolTips[48] = State;
            if (HintActive != 0) {
                return;
            }
        }
        State = TheProfile.ToolTips[49];
        if (State != 0) {
            if (DAT_00652cbc->CurrentAbilityTrigger == NULL || ((ABILITYTRIGGER *)DAT_00652cbc->CurrentAbilityTrigger)->Type != 6 ||
                DAT_00652cbc->HasCharacter(5) == 0) {
                State = 1000;
            } else {
                if (State == 1000) {
                    AbilityBlackTimer2 = AbilityBlackTime2;
                }
                State = 999;
                if (ProcessTimer(AbilityBlackTimer2) != 0) {
                    CurrentHintText = "HINT_BLACKABILITYB";
                    CurrentHintTargetId = -1;
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                }
            }
            TheProfile.ToolTips[49] = State;
            if (HintActive != 0) {
                return;
            }
        }
        if (TheProfile.ToolTips[50] != 0) {
            if (DAT_00652cbc->AbilityTargetId == 0 || !((TargetInfo *)DAT_00652cbc->AbilityTargetId)->Critter) {
                State = 1000;
            } else {
                if (TheProfile.ToolTips[50] == 1000) {
                    CritterTimer1 = CritterTime1;
                }
                State = 999;
                if (ProcessTimer(CritterTimer1) != 0) {
                    CurrentHintTargetId = DAT_00652cbc->AbilityTargetId;
                    NullCurTargTimer = NullCurTargTime;
                    CurrentHintText = "HINT_CRITTER";
                    Prompt_GenHint1->Activate(1);
                    HintActive = 1;
                    State = 0;
                }
            }
            TheProfile.ToolTips[50] = State;
        }
    }
}

void Help::GenAbility(VuVec *TargetPos, int Colour, int CorrectType, int InRange) {
    float TargetX;
    float TargetY;
    int DoAbilityStuff;

    DoAbilityStuff = 0;
    if (Prompt_GenAbility[Colour] != NULL && Prompt_GenToa[Colour] != NULL && Prompt_GenChange[Colour] != NULL) {
        if (CorrectType != 0 && TargetPos != NULL) {
            VuVec v;

            v = *TargetPos;
            GenPromptLocation[Colour] = v;
            GenPromptLocationActive[Colour] = 1;
            IdealToa = Colour;
            DoAbilityStuff = 1;
        }
        if (GenPromptLocationActive[Colour] != 0) {
            TheTargetManager->GenerateTargetScreenCoordsFromLoc(&GenPromptLocation[Colour], &DAT_00652cbc->UseCamMtx, &TargetX, &TargetY);
            Prompt_GenAbility[Colour]->SetCurrentPos(TargetX, TargetY);
            Prompt_GenToa[Colour]->SetCurrentPos(TargetX, TargetY);
            Prompt_GenChange[Colour]->SetCurrentPos(TargetX, TargetY);
            if (!Prompt_GenAbility[Colour]->active && !Prompt_GenToa[Colour]->active && !Prompt_GenChange[Colour]->active) {
                GenPromptLocationActive[Colour] = 0;
            }
        }
        if (DoAbilityStuff != 0) {
            if (DAT_00652cbc->CharacterDeathTime[Colour] != 0.0f) {
                AlternateFlashGuiWindows(Prompt_GenToa[Colour], NULL, GenAbilityToggle[Colour]);
            } else if (DAT_00652cbc->CurrentCharacterSlot != Colour) {
                AlternateFlashGuiWindows(Prompt_GenToa[Colour], Prompt_GenChange[Colour], GenAbilityToggle[Colour]);
            } else if (InRange != 0) {
                AlternateFlashGuiWindows(Prompt_GenAbility[Colour], NULL, GenAbilityToggle[Colour]);
            } else {
                AlternateFlashGuiWindows(Prompt_GenToa[Colour], NULL, GenAbilityToggle[Colour]);
            }
        }
    }
}
