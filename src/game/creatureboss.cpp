// from matohero src/game/creatureboss.cpp

#include "game/creatureboss.h"

void BossDamageMessage() {
    float count;

    count = GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossDamage", NULL);
    count++;
    SetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossDamage", count, NULL);
}
