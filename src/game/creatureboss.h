// from matohero src/game/creatureboss.h
#ifndef CREATUREBOSS_H
#define CREATUREBOSS_H

/* What the boss files of creature.cpp's tail (creature_brutaka.cpp ...) share: the includes (aisys.h
 * goes first, and the game headers see AIMESSAGE and AIAREA through macros, see gameaiscript.cpp),
 * the AI message system and the helpers. */

extern "C" {
#include "gameapi/ai/aisys/aisys.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/gamelib/debris.h"
}
#include "gameapi/charsys/charbase.h"
#include <stdio.h>
#define AIMESSAGE AIMESSAGE_s
#define AIAREA AIAREA_s
#include "game/creature.h"
#include "game/creaturemgr.h"
#include "game/cutscn.h"
#include "game/lev.h"
#include "game/gamesys.h"
#include "game/player.h"
#include "game/profile.h"
#include "game/terrchar.h"
#include "game/support.h"

#define GAMEAI_MSGSYS(g) (*(AIMESSAGESYS **)((g) + 0x1564))
extern char *DAT_0064dc80;
extern FPSPlayer *DAT_00652cbc;

#define TERRCHAR(c) (*CREATURE_TERRCHAR(c))

#define BOSS_CINEMATIC(m) CinematicInProgress(m)

/* PS2: Brutaka_/Rahkshi_/... IncrementDamageMessage, one per boss file; the PC's linker folded
 * them into this one function (creatureboss.cpp). */
void BossDamageMessage();

/* The health the boss keeps until its next phase; 1 when this was the last hit. */
static __inline int SetBossMinHealth(int health) {
    if (health < 1) {
        CurrentBoss->MinHealth = 1;
        return 1;
    }
    CurrentBoss->MinHealth = health;
    return 0;
}

#endif
