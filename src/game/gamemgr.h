// from matohero src/game/gamemgr.h
#ifndef GAMEMGR_H
#define GAMEMGR_H

#include "game/things.h"

/* game/GameMgr.cpp (PS2: Bionicle.ps2/GameMgr.cpp): the game manager (TT_GAMEMANAGER), a
 * Thing with no members of its own. Only the constructor is declared so far. */
struct LEVELSET;

struct GameManager : Thing {
    GameManager(VARIPTR *Buffer, VARIPTR *BufferEnd);
    virtual ~GameManager();
    virtual void ExitLevel(leveldata_s *Lev, int Completed);
    virtual void ResetGame();

    static int FindLevelSlot(int Set, int TypeSlot);
    static void UnlockLevel(int Set, int TypeSlot);
    LEVELSET *FindLevelSetByIndex(int LevelIdx);
};

/* GameMgr.cpp: the manager Thing (PS2: TheGameManager). */
extern GameManager *TheGameManager;

typedef char check_GameManager_size[sizeof(GameManager) == 0x8 ? 1 : -1];

#endif
