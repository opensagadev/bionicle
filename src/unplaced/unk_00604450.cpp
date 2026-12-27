// from matohero src/stubs/0x604450.cpp
#include "game/lev.h"

/* The handlers (game/lev.cpp). */
void xEndShootableExtra(NUFPAR *Fp);
void xShootableExtraRespawnGoldPuzzle(NUFPAR *Fp);

NUFPCOMJMP cfgtab_ShootableExtra[3] = {
    {"END", xEndShootableExtra},
    {"RESPAWNGOLDPUZZLE", xShootableExtraRespawnGoldPuzzle},
    {0, 0},
};
