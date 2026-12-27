// from matohero src/game/picinpic.cpp
#include <string.h>
#include "game/main.h"
#include "game/gamesys.h"
#include "game/cutscn.h"
#include "game/debug.h"
#include "game/camera.h"

extern float FRAMETIME;
extern char *DAT_0063a2cc; /* the PC's game camera (main.cpp) */

void PicInPic::ResetForRender() {
    CurrentWindow = -1;
}

/* The next window to draw whose flags & Mask == Compare: the main window first, then the active ones. */
pipwindow_s *PicInPic::NextWindow(int Mask, int Compare) {
    if (CurrentWindow == -1) {
        CurrentWindow = 0;
        if (GameDebug.CameraEnabled != 0) {
            MainWindow.Cam = DebugCam;
        } else if (theCutSceneManager != NULL && theCutSceneManager->CutCameraInUseCount == 3) {
            MainWindow.Cam = &theCutSceneManager->CutCamera;
        } else {
            MainWindow.Cam = (BaseCamera *)DAT_0063a2cc;
        }
        if ((MainWindow.Flags & Mask) == Compare) {
            return &MainWindow;
        }
    }
    while (CurrentWindow < 8) {
        if (Windows[CurrentWindow].Active != 0 && (Windows[CurrentWindow].Flags & Mask) == Compare) {
            return &Windows[CurrentWindow++];
        }
        CurrentWindow++;
    }
    return NULL;
}

/* A free window, cleared. */
__forceinline pipwindow_s *PicInPic::GetFreeWindow() {
    pipwindow_s *Window;
    int i;

    Window = &Windows[0];
    i = 0;
    do {
        if (Window->Active == 0) {
            memset(Window, 0, sizeof(pipwindow_s));
            return Window;
        }
        i++;
        Window++;
    } while (i < 8);
    return NULL;
}

/* The window with this id; with id 0, a free one, cleared. */
pipwindow_s *PicInPic::FindPipWindow(int Id) {
    pipwindow_s *Window;
    int i;

    Window = &Windows[0];
    if (Id != 0) {
        for (i = 0; i < 8; i++, Window++) {
            if (Window->Active != 0 && Window->UniqueId == Id) {
                return Window;
            }
        }
    } else {
        for (i = 0; i < 8; i++, Window++) {
            if (Window->Active == 0) {
                memset(Window, 0, sizeof(pipwindow_s));
                return Window;
            }
        }
    }
    return NULL;
}

/* Drops the windows nobody has asked for lately. */
void PicInPic::ProcessAllPipWindows() {
    pipwindow_s *Window;
    int i;

    Window = &Windows[0];
    for (i = 0; i < 8; i++) {
        if (Window->Active != 0 && Timer - Window->LastRequestTime > 1.0f) {
            Window->Active = 0;
        }
        Window++;
    }
}

void PicInPic::Process() {
    ProcessAllPipWindows();
    Timer = FRAMETIME + Timer;
}

/* A room asks for (or keeps) a window: a new one gets the next free slot. */
int PicInPic::RequestPipWindow(PIPWINDOWREQ *Req) {
    pipwindow_s *Window;

    Window = FindPipWindow(Req->UniqueId);
    if (Window == NULL) {
        Window = GetFreeWindow();
        if (Window == NULL) {
            return 0;
        }
    }
    Window->LastRequestTime = Timer;
    *(PIPWINDOWREQ *)&Window->UniqueId = *Req;
    Window->Active = 1;
    return 1;
}
