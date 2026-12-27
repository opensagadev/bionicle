// from matohero src/stubs/0x601084.cpp
#include "game/gamesys.h"
#include "gameapi/gui/guimaker/guimaker.h"

struct PARAMENTRY {
    char *name;
    float *ptr;
};

PARAMENTRY GameParamTable[4] = {
    {"BurnoutIntensity", &Game.BurnoutIntensity},
    {"BurnoutThreshold", &Game.BurnoutThreshold},
    {"CameraShake", &Game.CameraShake},
    {0, 0},
};
