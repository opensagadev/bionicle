// from matohero src/game/things.cpp
#include "game/things.h"
#include "game/gamesys.h"
#include "game/gamemgr.h"
#include "game/jiggy.h"
#include "game/soundmgr.h"
#include "game/download.h"
#include "game/cutscn.h"
#include "game/effectsmgr.h"
#include "game/gameai.h"
#include "game/scenemgr.h"
#include "game/frontend.h"
#include "game/creaturemgr.h"
#include "game/target.h"
#include "game/WeaponManager.h"
#include "game/creature.h"
#include "game/pickup.h"
#include "game/help.h"
#include "game/camera.h"
#include "game/debug.h"
#include "game/credits.h"
#include "game/main.h"

extern "C" {
#include "nu2api/nu3d/nutimebar.h"
#include "gameapi/edtools/edui.h"
#include "nu2api/nucore/folded.h"
#include <stdio.h>
}

extern char *thingNames[];
extern NUFNT *DAT_006524ec;
extern EDUIATTR DAT_006052ec;
extern int DAT_006052e8;
extern int TimeBarMode;

/* game/things.cpp (PS2: Bionicle.ps2/things.cpp): the list of things. The first
 * NumOnceOnlyThings are made once at start-up; the rest per level. */

static Thing *Things[75];
static int NumOnceOnlyThings;
static int NumThings;
static int AddThingAfterCount;
int tbThings;
int tbThingIx;

/* The sizes AddOnceOnlyThings, AddLevelExtraThing and AddLevelOnlyThings get memory for. */
typedef char check_size_SoundManager[sizeof(SoundManager) == 0x1d0 ? 1 : -1];
typedef char check_size_DownloadManager[sizeof(DownloadManager) == 0x4100 ? 1 : -1];
typedef char check_size_CutSceneManager[sizeof(CutSceneManager) == 0x10c0 ? 1 : -1];
typedef char check_size_EffectsManager[sizeof(EffectsManager) == 0x1cf0 ? 1 : -1];
typedef char check_size_SceneManager[sizeof(SceneManager) == 0x28 ? 1 : -1];
typedef char check_size_CreatureManager[sizeof(CreatureManager) == 0x23a8 ? 1 : -1];
typedef char check_size_TargetManager[sizeof(TargetManager) == 0x6a0 ? 1 : -1];
typedef char check_size_WeaponManager[sizeof(WeaponManager) == 0x93b0 ? 1 : -1];
typedef char check_size_FPSPlayer[sizeof(FPSPlayer) == 0x1fc0 ? 1 : -1];
typedef char check_size_LevelManager[sizeof(LevelManager) == 0x2200 ? 1 : -1];
typedef char check_size_PickupManager[sizeof(PickupManager) == 0x1e80 ? 1 : -1];
typedef char check_size_Help[sizeof(Help) == 0x220 ? 1 : -1];
typedef char check_size_RadarManager[sizeof(RadarManager) == 0x1c4 ? 1 : -1];
typedef char check_size_Camera[sizeof(Camera) == 0x1f0 ? 1 : -1];
typedef char check_size_FrontEnd[sizeof(FrontEnd) == 0x4060 ? 1 : -1];
typedef char check_size_DbugCamera2[sizeof(DbugCamera2) == 0xa4 ? 1 : -1];

extern char *DAT_006509e8; /* the level's data (leveldata_s) */
int NuStrICmp(char *a, char *b);

/* Inlined where the original calls it (the PS2's AddThing): the thing goes in the list,
 * and the ones it asked to follow it (AddThingAfterThis) are skipped over. */
static __forceinline void AddThing(Thing *Summit) {
    if (Summit != NULL && NumThings < 75) {
        Things[NumThings] = Summit;
        NumThings++;
    }
    NumThings += AddThingAfterCount;
    AddThingAfterCount = 0;
}

void AddOnceOnlyThings(VARIPTR *Pntr, VARIPTR *End) {
    NumThings = 0;
    AddThingAfterCount = 0;
    Game.MemWatchStart("TimingBars");
    tbThings = NuTimeBarCreateSet(NULL);
    Game.MemWatchStop();
    Game.MemWatchStart("Game Manager Code");
    AddThing(new (1) GameManager(Pntr, End));
    Game.MemWatchStop();
    if (Game.GenFlags[0x2a] == 0) {
        Game.MemWatchStart("Jiggy Manager Code");
        AddThing(new (1) JiggyManager(Pntr, End));
        Game.MemWatchStop();
    }
    if (Game.AudioOff == 0) {
        Game.MemWatchStart("Sound Manager Code");
        AddThing(new (1) SoundManager());
        Game.MemWatchStop();
    }
    Game.MemWatchStart("Download Manager Code");
    AddThing(new (1) DownloadManager(Pntr, End));
    Game.MemWatchStop();
    Game.MemWatchStart("Cutscene Manager Code");
    AddThing(new (1) CutSceneManager(Pntr, End));
    Game.MemWatchStop();
    Game.MemWatchStart("Effects Manager Code");
    AddThing(new (1) EffectsManager());
    Game.MemWatchStop();
    Game.MemWatchStart("game AI code");
    AddThing(new (1) GameAI());
    Game.MemWatchStop();
    Game.MemWatchStart("Scene Manager");
    AddThing(new (1) SceneManager());
    Game.MemWatchStop();
    NumOnceOnlyThings = NumThings;
}

void AddLevelExtraThing(leveldata_s *LevData, char *Name, int Param, VARIPTR *Pntr, VARIPTR *End) {
    if (NuStrICmp("HubCode", Name) == 0) {
    }
    if (NuStrICmp("FrontEndCode", Name) == 0) {
        Game.MemWatchStart(Name);
        AddThing(new (1) FrontEnd(LevData, Param, Pntr, End));
        Game.MemWatchStop();
    }
    if (NuStrICmp("Standard", Name) == 0) {
        Game.MemWatchStart("Creature Manager Code");
        AddThing(new (1) CreatureManager());
        Game.MemWatchStop();
        Game.MemWatchStart("Target manager");
        AddThing(new (1) TargetManager(Pntr, End));
        Game.MemWatchStop();
        Game.MemWatchStart("Weapon Manager");
        AddThing(new (1) WeaponManager(Pntr, End));
        Game.MemWatchStop();
        Game.MemWatchStart("FPS Player");
        AddThing((Thing *)new (1) FPSPlayer(Pntr, End));
        Game.MemWatchStop();
        Game.MemWatchStart("Level Manager");
        AddThing(new (1) LevelManager(Pntr, End));
        Game.MemWatchStop();
        Game.MemWatchStart("Pickup Manager");
        AddThing(new (1) PickupManager(Pntr, End));
        Game.MemWatchStop();
        Game.MemWatchStart(Name);
        AddThing(new (1) Help(LevData, Param, Pntr, End));
        Game.MemWatchStop();
        if (Game.GenFlags[0xa6] == 0) {
            Game.MemWatchStart("Radar mgr");
            AddThing(new (1) RadarManager(Pntr, End));
            Game.MemWatchStop();
        }
    }
    if (NuStrICmp("Camera", Name) == 0) {
        Game.MemWatchStart("FPS Game cam");
        AddThing(new (1) Camera(NULL, NULL));
        Game.MemWatchStop();
    }
    if (NuStrICmp("Credits", Name) == 0) {
        Game.MemWatchStart("Credits");
        AddThing(new (1) Credits(Pntr, End));
        Game.MemWatchStop();
    }
}

void AddLevelOnlyThings(VARIPTR *Pntr, VARIPTR *End) {
    leveldata_s *Lev = (leveldata_s *)DAT_006509e8;
    int i;

    for (i = 0; i < Lev->NumLevelExtraThings; i++) {
        AddLevelExtraThing(Lev, Lev->LevelExtraThingNames[i], Lev->LevelExtraThingParams[i], Pntr, End);
    }
    if (GameDebug.Enabled != 0) {
        Game.MemWatchStart("Deb cam2");
        AddThing(new (1) DbugCamera2());
        Game.MemWatchStop();
    }
}

void RemoveTemporaryThings() {
    int i;

    for (i = NumThings - 1; i >= NumOnceOnlyThings; i--) {
        if (Things[i] != NULL) {
            delete Things[i];
        }
        Things[i] = NULL;
    }
    NumThings = NumOnceOnlyThings;
}

void LoadLevelDataThings(leveldata_s *Lev, VARIPTR *Pntr, VARIPTR *End) {
    int i;
    char text[128];

    for (i = 0; i < NumThings; i++) {
        sprintf(text, "LD %s", thingNames[Things[i]->Type]);
        Game.MemWatchStart(text);
        Things[i]->LoadLevelData(Lev, Pntr, End);
        Game.MemWatchStop();
    }
}

void EnterLevelThings(leveldata_s *Lev, VARIPTR *Pntr, VARIPTR *End) {
    int i;

    Game.MemWatchStart("BeginLevel");
    for (i = 0; i < NumThings; i++) {
        Things[i]->BeginLevel(Lev, Pntr, End);
    }
    Game.MemWatchStop();
}

void ExitLevelThings(leveldata_s *Lev, int Completed) {
    int i;

    for (i = 0; i < NumThings; i++) {
        Things[i]->ExitLevel(Lev, Completed);
    }
}

void ResetGameThings() {
    int i;

    for (i = 0; i < NumThings; i++) {
        Things[i]->ResetGame();
    }
}

int RemoveDependanciesThings(int DepType, int Id) {
    int Success;
    int i;

    Success = 1;
    for (i = 0; i < NumThings; i++) {
        if (Things[i] != NULL) {
            Success &= Things[i]->RemoveDependancies(DepType, Id);
        }
    }
    return Success;
}

#define TIMEBAR_BEGIN(slot, name)                                                                                                          \
    if (i == tbThingIx) {                                                                                                                  \
        _NuTimeBarSlotBegin(tbThings, slot, name);                                                                                         \
    }
#define TIMEBAR_END(slot)                                                                                                                  \
    if (i == tbThingIx) {                                                                                                                  \
        _NuTimeBarSlotEnd(tbThings, slot);                                                                                                 \
    }

void ProcessThings(gamepad_s *GamePad, NUPAD **Pad, int Paused) {
    int i;

    for (i = 0; i < NumThings; i++) {
        if (Things[i] != NULL) {
            TIMEBAR_BEGIN(0, "PROC")
            Things[i]->ProcessEvenWhenPaused(GamePad, Pad);
            TIMEBAR_END(0)
        }
    }
    if (Game.Field3c0 != 0) {
        for (i = 0; i < NumThings; i++) {
            if (Things[i] != NULL) {
                TIMEBAR_BEGIN(0, "PROC")
                Things[i]->ProcessOnlyWhenPaused(GamePad, Pad);
                TIMEBAR_END(0)
            }
        }
    } else {
        for (i = 0; i < NumThings; i++) {
            if (Things[i] != NULL) {
                TIMEBAR_BEGIN(0, "PROC")
                Things[i]->Process(GamePad, Pad);
                TIMEBAR_END(0)
            }
        }
    }
    for (i = 0; i < NumThings; i++) {
        if (Things[i] != NULL) {
            TIMEBAR_BEGIN(0, "PROC")
            Things[i]->ProcessLateEvenWhenPaused(GamePad, Pad);
            TIMEBAR_END(0)
        }
    }
}

void RenderThings(pipwindow_s *PipWindow) {
    int i;

    if (PipWindow->SpecificThing != NULL) {
        ((Thing *)PipWindow->SpecificThing)->Render(PipWindow->Flags);
        return;
    }

    for (i = 0; i < NumThings; i++) {
        if (Things[i] != NULL) {
            TIMEBAR_BEGIN(1, "Rnd")
            Things[i]->Render(PipWindow->Flags);
            TIMEBAR_END(1)
        }
    }
}

void RenderThingsPostFx(pipwindow_s *PipWindow) {
    int i;

    if (PipWindow->SpecificThing != NULL) {
        ((Thing *)PipWindow->SpecificThing)->PostFxRender(PipWindow->Flags);
        return;
    }

    for (i = 0; i < NumThings; i++) {
        if (Things[i] != NULL) {
            Things[i]->PostFxRender(PipWindow->Flags);
        }
    }
}

void PostRenderThings(pipwindow_s *PipWindow) {
    int i;

    if (PipWindow->SpecificThing != NULL) {
        ((Thing *)PipWindow->SpecificThing)->PostRender(PipWindow->Flags);
        return;
    }

    for (i = 0; i < NumThings; i++) {
        if (Things[i] != NULL) {
            TIMEBAR_BEGIN(1, "Rnd")
            Things[i]->PostRender(PipWindow->Flags);
            TIMEBAR_END(1)
        }
    }
}

void DisplayThings() {
    int i;

    for (i = 0; i < NumThings; i++) {
        if (Things[i] != NULL) {
            TIMEBAR_BEGIN(3, "Dis")
            Things[i]->Display();
            TIMEBAR_END(3)
        }
    }
}

void ResetThings() {
    int i;

    for (i = 0; i < NumThings; i++) {
        if (Things[i] != NULL) {
            TIMEBAR_BEGIN(4, "Res")
            Things[i]->Reset();
            TIMEBAR_END(4)
        }
    }
}

void EffectsThings() {
    int i;

    for (i = 0; i < NumThings; i++) {
        if (Things[i] != NULL) {
            TIMEBAR_BEGIN(5, "Fx")
            Things[i]->Effects();
            TIMEBAR_END(5)
        }
    }
}

/* The editor's timings menu: picks the thing the time bar shows (tbThingIx; the first two
 * items turn the bar off, or show the system's). */
static EDUIMENU *edTimingMenu;

static void cbEdTrackCancel(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(menu);
    edTimingMenu = NULL;
}

static void cbEdTimingSelect(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    TimeBarMode = (int)item->uval;
    tbThingIx = (int)(item->uval - 2);
    eduiMenuDestroy(menu);
    edTimingMenu = NULL;
}

static void edTimingInit() {
    TimeBarMode = 0;
}

static void edTimingEnter() {
    int i;

    edTimingMenu = eduiMenuCreate(30, 30, 180, 250, DAT_006524ec, cbEdTrackCancel, "Timings");
    if (edTimingMenu != NULL) {
        eduiMenuAddItem(edTimingMenu, eduiItemSelCreate(0, &DAT_006052ec, 0, 1, cbEdTimingSelect, "Off"));
        eduiMenuAddItem(edTimingMenu, eduiItemSelCreate(1, &DAT_006052ec, 0, 1, cbEdTimingSelect, "System"));
        for (i = 0; i < NumThings; i++) {
            eduiMenuAddItem(edTimingMenu, eduiItemSelCreate(i + 2, &DAT_006052ec, 0, 1, cbEdTimingSelect, thingNames[Things[i]->Type]));
        }
    }
}

static int edTimingProc(float frametime, NUPAD *ctlpad) {
    ((void (*)(NUFNT *))NuEmptyFolded)(DAT_006524ec);
    ((void (*)(int, int))NuEmptyFolded)(DAT_006052e8, DAT_006052e8);
    eduiMenuProcess(edTimingMenu, frametime, ctlpad);
    return edTimingMenu != NULL ? 0 : 2;
}

static void edTimingRender() {
    eduiMenuRender(edTimingMenu);
}

EDREG edTimingDesc = {NULL, NULL, "Timings", edTimingInit, NULL,         edTimingEnter,  NULL,
                      NULL, NULL, NULL,      0x656d6974,   edTimingProc, edTimingRender, 0};
