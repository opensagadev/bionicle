// from matohero src/game/GameMgr.cpp
#include "game/gamemgr.h"
#include "game/gamesys.h"
#include "game/profile.h"

GameManager *TheGameManager;

GameManager::~GameManager() {
    if (TheGameManager == this) {
        TheGameManager = NULL;
    }
}

/* The level of a set (the PS2's inline): its slot in the available levels, or -1. */
int GameManager::FindLevelSlot(int Set, int TypeSlot) {
    LEVELSAVAIL *la = Game.LevelsAvailable;
    LEVELSET *MySet = &la->LevelSet[Set];
    int End;
    int i;

    if (Set >= la->NumLevelSets - 1) {
        End = la->NumLevelsAvail;
    } else {
        End = la->LevelSet[Set + 1].Indx;
    }
    for (i = MySet->Indx; i < End; i++) {
        if (la->LevelSetSlot[i] == Set && la->LevelTypeSlot[i] == TypeSlot) {
            return i;
        }
    }
    return -1;
}

void GameManager::UnlockLevel(int Set, int TypeSlot) {
    int LevelIdx = FindLevelSlot(Set, TypeSlot);

    if (LevelIdx != -1) {
        Game.LevelsAvailable->Unlocked[LevelIdx] = 1;
    }
}

LEVELSET *GameManager::FindLevelSetByIndex(int LevelIdx) {
    int i;
    LEVELSET *MySet;

    if (LevelIdx < Game.LevelsAvailable->NumLevelsAvail) {
        for (i = 0; i < 30; i++) {
            MySet = &Game.LevelsAvailable->LevelSet[i];
            if (MySet->Indx <= LevelIdx && MySet->Indx + MySet->NumLevels > LevelIdx) {
                return MySet;
            }
        }
    }
    return NULL;
}

void GameManager::ExitLevel(leveldata_s *Lev, int Completed) {
    LEVELSET *MySet;
    int LevelIdx;
    int Done;
    int i;

    if (Completed != 0) {
        MySet = FindLevelSetByIndex(Game.LevelsAvailable->CurrentLevelSlot);
        if (MySet->LevType == 1) {
            LevelIdx = FindLevelSlot(3, 0);
            if (LevelIdx != -1) {
                Game.LevelsAvailable->Unlocked[LevelIdx] = 1;
            }
        }
        if (MySet->LevType == 3 && Game.LevelsAvailable->LevelTypeSlot[Game.LevelsAvailable->CurrentLevelSlot] == 0) {
            LevelIdx = FindLevelSlot(7, 0);
            if (LevelIdx != -1) {
                Game.LevelsAvailable->Unlocked[LevelIdx] = 1;
            }
            LevelIdx = FindLevelSlot(4, 0);
            if (LevelIdx != -1) {
                Game.LevelsAvailable->Unlocked[LevelIdx] = 1;
            }
            LevelIdx = FindLevelSlot(6, 0);
            if (LevelIdx != -1) {
                Game.LevelsAvailable->Unlocked[LevelIdx] = 1;
            }
            LevelIdx = FindLevelSlot(5, 0);
            if (LevelIdx != -1) {
                Game.LevelsAvailable->Unlocked[LevelIdx] = 1;
            }
            LevelIdx = FindLevelSlot(8, 0);
            if (LevelIdx != -1) {
                Game.LevelsAvailable->Unlocked[LevelIdx] = 1;
            }
        }
        if (MySet->LevType >= 3 && MySet->LevType <= 8 &&
            Game.LevelsAvailable->LevelTypeSlot[Game.LevelsAvailable->CurrentLevelSlot] < MySet->NumLevels - 1) {
            UnlockLevel(Game.LevelsAvailable->LevelSetSlot[Game.LevelsAvailable->CurrentLevelSlot],
                        Game.LevelsAvailable->LevelTypeSlot[Game.LevelsAvailable->CurrentLevelSlot] + 1);
        }
        LevelIdx = FindLevelSlot(9, 0);
        if (LevelIdx != -1 && Game.LevelsAvailable->Unlocked[LevelIdx] != 0) {
            Done = 1;
            for (i = 3; i <= 8; i++) {
                LevelIdx = FindLevelSlot(i, Game.LevelsAvailable->LevelSet[i].NumLevels - 1);
                if (LevelIdx == -1 || Game.LevelsAvailable->Unlocked[LevelIdx] == 0) {
                    Done = 0;
                }
            }
            if (Done != 0) {
                LevelIdx = FindLevelSlot(9, 0);
                if (LevelIdx != -1) {
                    Game.LevelsAvailable->Unlocked[LevelIdx] = 1;
                }
            }
        }
    }
    Game.PadIdleTimer = 0.0f;
}

void GameManager::ResetGame() {
    int i;

    for (i = 0; i < Game.LevelsAvailable->NumLevelsAvail; i++) {
        Game.LevelsAvailable->Unlocked[i] = Game.LevelsAvailable->InitUnlocked[i];
    }
}

GameManager::GameManager(VARIPTR *Buffer, VARIPTR *BufferEnd) {
    Type = TT_GAMEMANAGER;
    TheGameManager = this;
    TheProfile.NewGame();
}
