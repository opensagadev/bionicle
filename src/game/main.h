// from matohero src/game/main.h
#ifndef MAIN_H
#define MAIN_H

struct NUPAD_;

#include "nu2api/nucore/nutypes.h"

extern "C" {
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nuvport.h"
}
#include "game/camera.h"

/* A picture-in-picture window (PS2: pipwindow_s; the PC's is the same 0x1c bytes). */
struct pipwindow_s {
    float LastRequestTime;
    int Active;
    int UniqueId;
    int OwnerId;
    BaseCamera *Cam;
    int Flags; /* 1 = the main window, 8 = draws the level */
    void *SpecificThing;
};

/* What a room asks the picture-in-picture manager for (PS2: PIPWINDOWREQ, 0x14). */
struct PIPWINDOWREQ {
    int UniqueId;
    int OwnerId;
    BaseCamera *Cam;
    int Flags;
    void *SpecificThing;
};

struct PicInPic {
    /* 0x000 */ pipwindow_s MainWindow;
    /* 0x01c */ pipwindow_s Windows[8];
    /* 0x0fc */ int CurrentWindow;
    /* 0x100 */ float Timer;

    int RequestPipWindow(PIPWINDOWREQ *Req);
    void ResetForRender();
    pipwindow_s *NextWindow(int Mask, int Compare);
    pipwindow_s *FindPipWindow(int Id);
    __forceinline pipwindow_s *GetFreeWindow();
    void ProcessAllPipWindows();
    void Process();
};

extern PicInPic ThePicInPic;

void DrawObj(pipwindow_s *PipWindow);
void RenderPipWindow(pipwindow_s *PipWindow);
void MainRender3d(int rtarget, int ztarget, int clear, pipwindow_s *PipWindow);
void MainRenderFx(int rtarget, int ztarget, pipwindow_s *PipWindow);
void MainRender2d(int rtarget, int ztarget);
void InitSpecialMaterials(VARIPTR *ptr, VARIPTR end);
void InitDebrisStuff();
struct bgprocinfo_s;
void PlayFMV(char *fname, int skippable, int FinalClear, VARIPTR *BuffStart, VARIPTR *BuffEnd);
void PlayLevelFMV(int type);
void PlayAttract(VARIPTR *BuffStart, VARIPTR *BuffEnd);
void PlayIntro();
void PlayTrailer(VARIPTR *BuffStart, VARIPTR *BuffEnd);
void LoadLevelFn(bgprocinfo_s *info);
void LoadStartFn(bgprocinfo_s *info);

void LoadingScreenLoop_New(void (*dofn)(bgprocinfo_s *info), int total);
void PlayLevel();
int NuMain(int argc, char **argv);
void ProcessScreenDump();
void MainLevelLoop();
void InitLevelObj(VARIPTR *Ptr, VARIPTR End);
void ProcessInputs();
void SummonPauseMenu();

#endif
