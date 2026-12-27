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

/* VuVec::Magnitude expanded in place (see creaturemgr.cpp). */
#define VU_MAGNITUDE(vec, result)                                                                                                          \
    {                                                                                                                                      \
        VuVec *vp_ = &(vec);                                                                                                               \
        __asm mov eax, vp_ __asm movaps xmm0, [eax] __asm mulps xmm0, xmm0 __asm movaps xmm1, xmm0 __asm shufps xmm1, xmm1,                \
            0x55 __asm addss xmm0, xmm1 __asm movhlps xmm1, xmm0 __asm addss xmm0, xmm1 __asm sqrtss xmm0, xmm0 __asm movss result, xmm0   \
    }

/* VuVec::Magnitude as an inline function holding the asm (as creature.cpp's VuVecLength). */
__inline float BossVecMagnitude(VuVec *v) {
    float result;

    __asm {
        mov eax, v
        movaps xmm0, [eax]
        mulps xmm0, xmm0
        movaps xmm1, xmm0
        shufps xmm1, xmm1, 0x55
        addss xmm0, xmm1
        movhlps xmm1, xmm0
        addss xmm0, xmm1
        sqrtss xmm0, xmm0
        movss result, xmm0
    }
    return result;
}

#define TERRCHAR(c) (*CREATURE_TERRCHAR(c))

#define BOSS_CINEMATIC(m) CinematicInProgress(m)

/* PS2: Brutaka_/Rahkshi_/... IncrementDamageMessage, one per boss file; the PC's linker folded
 * them into this one function (creatureboss.cpp). */
void BossDamageMessage();

#endif
