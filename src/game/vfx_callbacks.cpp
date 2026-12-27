// from matohero src/game/vfx_callbacks.cpp
#include "game/scenemgr.h"
#include "gameapi/gui/guimaker/guimaker.h"

extern "C" {
#include "nu2api/numath/nuvec.h"
#include "nu2api/nu3d/nucamera.h"
}

extern NUCAMERA global_camera;

typedef void vfxgamefunc();

struct CALLBACK_MAP {
    char *name;
    vfxgamefunc *fn;
};

void fnShockwave(VuMtx *mtx) {
    SceneMgr->AddShockWave(0, *(VuVec *)&mtx->m[3], NULL, 0);
}

void fnFlashScreen(VuMtx *mtx) {
    VuVec look;
    VuVec campos;

    if (theGuiMaker != NULL && mtx != NULL) {
        look.x = global_camera.mtx._20;
        look.y = global_camera.mtx._21;
        look.z = global_camera.mtx._22;
        campos.x = global_camera.mtx._30;
        campos.y = global_camera.mtx._31;
        campos.z = global_camera.mtx._32;
        campos.w = 1.0f;
        VuVec v = ((VuVec *)&mtx->m[3])->operator-(campos);
        NuVecNorm((NUVEC *)&v, (NUVEC *)&v);
        v.w = 1.0f;
        if (v.z * look.z + v.y * look.y + v.x * look.x > 0.70710677f) {
            theGuiMaker->FlashScreen();
        }
    }
}

void fnTremor(VuMtx *mtx) {
    if (SceneMgr != NULL) {
        SceneMgr->AddTremor(1.0f, 5.0f, 50.0f, *(VuVec *)&mtx->m[3]);
    }
}

CALLBACK_MAP callback_list[4] = {
    {"Shockwave", (vfxgamefunc *)fnShockwave},
    {"FlashScreen", (vfxgamefunc *)fnFlashScreen},
    {"Tremor", (vfxgamefunc *)fnTremor},
    {0, 0},
};

int fnGetNumGameFuncs() {
    int count;

    count = 0;
    while (callback_list[count].name != NULL) {
        count++;
    }
    return count;
}
