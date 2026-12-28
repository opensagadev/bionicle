// from matohero src/gameapi/gui/guimaker/GuiParser.cpp
#include "nu2api/nucore/nutypes.h"
#include "gameapi/gui/guimaker/guimaker.h"

#include <new>

extern "C" {
#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/nulang.h"
#include "nu2api/nucore/folded.h"
#include "nu2api/nucore/nufpar.h"
#include "nu2api/nucore/nustring.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
}

/* The object being parsed, the script's directory, and the maker it's being added to. */
static GUIPTR pGUI;

static char scriptpath[64];

static GUIMaker *pGUIMaker;

static CStack<GUIPTR, 16> pGUIStack;

/* The command tables, after the handlers. */
extern NUFPCOMJMP guiFont_com[];
extern NUFPCOMJMP guiImage_com[];
extern NUFPCOMJMP guiMovie_com[];
extern NUFPCOMJMP guiIcon_com[];
extern NUFPCOMJMP guiStyle_com[];
extern NUFPCOMJMP guiWindow_com[];
extern NUFPCOMJMP guiMaker_com[];

/* The window animation names, in ANIM order. */
static char *anim_text[7] = {
    "none", "children", "linear", "accelerate", "decelerate", "judder",
};

/* The original inlines a plain string copy here (and calls NuStrCpy elsewhere). */
static __inline void StrCpyInl(char *dst, char *src) {
    char c;

    do {
        c = *src++;
        *dst++ = c;
    } while (c != '\0');
}

static __inline void StrCpyInl2(char *dst, char *src) {
    while ((*dst++ = *src++) != '\0') {
    }
}

/* Packs four script numbers, first to last, into a colour. */
#define GUI_COLOUR(a, b, c, d) (((((((d) << 8) | ((c) & 0xff)) << 8) | ((b) & 0xff)) << 8) | ((a) & 0xff))

int GUIGetInt(NUFPAR *fp) {
    float val = 0.0f;

    NuFParGetWord(fp);
    if (*fp->wbuff != '\0') {
        val = pGUIMaker->GetDefine(fp->wbuff);
        if (val == 0.0f) {
            val = (float)NuAToI(fp->wbuff);
        }
    }
    return (int)val;
}

float GUIGetFloat(NUFPAR *fp) {
    float val = 0.0f;

    NuFParGetWord(fp);
    if (*fp->wbuff != '\0') {
        val = pGUIMaker->GetDefine(fp->wbuff);
        if (val == 0.0f) {
            val = NuAToF(fp->wbuff);
        }
    }
    return val;
}

void GUIGetOptionalFloat(NUFPAR *fp, float *val) {
    float f;

    NuFParGetWord(fp);
    if (*fp->wbuff != '\0') {
        f = pGUIMaker->GetDefine(fp->wbuff);
        *val = f;
        if (f == 0.0f) {
            *val = NuAToF(fp->wbuff);
        }
    }
}

static void fnGUIName(NUFPAR *fp) {
    NuFParGetWord(fp);
    NuStrLen(fp->wbuff);
    pGUI.named->SetName(fp->wbuff);
}

static void fnGUIFontFile(NUFPAR *fp) {
    NuFParGetWord(fp);
    strncpy(pGUI.font->filename, fp->wbuff, 36);
    pGUI.font->filename[35] = '\0';
    NuStrLwr(pGUI.font->filename, pGUI.font->filename);
}

static void fnGUIFontScale(NUFPAR *fp) {
    pGUI.font->scale_x = NuFParGetFloat(fp);
    pGUI.font->scale_y = NuFParGetFloat(fp);
}

static void fnGUIImageAlpha(NUFPAR *fp) {
    NuFParGetWord(fp);
    if (NuStrICmp(fp->wbuff, "0") == 0) {
        pGUI.image->alpha = 0;
    } else if (NuStrICmp(fp->wbuff, "OFF") == 0) {
        pGUI.image->alpha = 0;
    } else if (NuStrICmp(fp->wbuff, "ADD") == 0) {
        pGUI.image->alpha = 2;
    } else if (NuStrICmp(fp->wbuff, "SUB") == 0) {
        pGUI.image->alpha = 3;
    } else if (NuStrICmp(fp->wbuff, "SCALE") == 0) {
        pGUI.image->alpha = 6;
    } else if (NuStrICmp(fp->wbuff, "LIGHTEN") == 0) {
        pGUI.image->alpha = 4;
    } else if (NuStrICmp(fp->wbuff, "DARKEN") == 0) {
        pGUI.image->alpha = 5;
    } else {
        pGUI.image->alpha = 1;
    }
}

static void fnGUIImageClamped(NUFPAR *fp) {
    pGUI.image->clamped = 1;
}

static void fnGUIImageUnfiltered(NUFPAR *fp) {
    pGUI.image->unfiltered = 1;
}

static void fnGUIMovieFile(NUFPAR *fp) {
    NuFParGetWord(fp);
    sprintf(pGUI.movie->filename, "%s.m2v", fp->wbuff);
    pGUI.movie->filename[35] = '\0';
    NuStrLwr(pGUI.movie->filename, pGUI.movie->filename);
}

static void fnGUIIconImage(NUFPAR *fp) {
    NuFParGetWord(fp);
    NuStrLwr(fp->wbuff, fp->wbuff);
    pGUI.icon->image = pGUIMaker->FindImage(fp->wbuff);
}

static void fnGUIIconMovie(NUFPAR *fp) {
    NuFParGetWord(fp);
    NuStrLwr(fp->wbuff, fp->wbuff);
    pGUI.icon->movie = pGUIMaker->FindMovie(fp->wbuff);
}

static void fnGUIIconCoords(NUFPAR *fp) {
    pGUI.icon->u = GUIGetFloat(fp);
    pGUI.icon->v = GUIGetFloat(fp);
    pGUI.icon->w = GUIGetFloat(fp);
    pGUI.icon->h = GUIGetFloat(fp);
}

static void fnGUIIconNCoords(NUFPAR *fp) {
    pGUI.icon->u = GUIGetFloat(fp);
    pGUI.icon->v = GUIGetFloat(fp);
    pGUI.icon->w = GUIGetFloat(fp);
    pGUI.icon->h = GUIGetFloat(fp);
    pGUI.icon->ncoords = 1;
}

static void fnGUIIconColour(NUFPAR *fp) {
    int a = GUIGetInt(fp);
    int b = GUIGetInt(fp);
    int c = GUIGetInt(fp);
    int d = GUIGetInt(fp);

    pGUI.icon->col = GUI_COLOUR(a, b, c, d);
}

static void fnGUIIconUVScroll(NUFPAR *fp) {
    pGUI.icon->du = GUIGetFloat(fp);
    pGUI.icon->dv = GUIGetFloat(fp);
}

static void fnGUIIconSolid(NUFPAR *fp) {
    pGUI.icon->solid = 1;
}

static void fnGUIStyleFont(NUFPAR *fp) {
    float val;

    NuFParGetWord(fp);
    NuStrLwr(fp->wbuff, fp->wbuff);
    pGUI.style->font = NULL;
    pGUI.style->font = pGUIMaker->FindFont(fp->wbuff);
    {
        int a = GUIGetInt(fp);
        int b = GUIGetInt(fp);
        int c = GUIGetInt(fp);
        int d = GUIGetInt(fp);

        pGUI.style->fontColour = GUI_COLOUR(a, b, c, d);
    }
    val = (float)GUIGetInt(fp);
    pGUI.style->fontScale[0] = (float)(int)(val * pGUI.style->font->scale_x);
    val = (float)GUIGetInt(fp);
    pGUI.style->fontScale[1] = (float)(int)(val * pGUI.style->font->scale_y);
}

static void fnGUIStyleBackgroundIcon(NUFPAR *fp) {
    NuFParGetWord(fp);
    NuStrLwr(fp->wbuff, fp->wbuff);
    pGUI.style->bkgIcon = pGUIMaker->FindIcon(fp->wbuff);
}

static void fnGUIStyleBackgroundColour(NUFPAR *fp) {
    int a = GUIGetInt(fp);
    int b = GUIGetInt(fp);
    int c = GUIGetInt(fp);
    int d = GUIGetInt(fp);

    pGUI.style->bkgColour = GUI_COLOUR(a, b, c, d);
}

static void fnGUIStyleBorderIcon(NUFPAR *fp) {
    int i;

    for (i = 0; i < 8; i++) {
        NuFParGetWord(fp);
        NuStrLwr(fp->wbuff, fp->wbuff);
        pGUI.style->brdrIcon[i] = pGUIMaker->FindIcon(fp->wbuff);
    }
}

static void fnGUIStyleBorderColour(NUFPAR *fp) {
    int a = GUIGetInt(fp);
    int b = GUIGetInt(fp);
    int c = GUIGetInt(fp);
    int d = GUIGetInt(fp);

    pGUI.style->brdrColour = GUI_COLOUR(a, b, c, d);
}

static void fnGUIStyleBorderThickness(NUFPAR *fp) {
    pGUI.style->brdrThickness = GUIGetFloat(fp);
}

static void fnGUIStyleOutline(NUFPAR *fp) {
    pGUI.style->outline = GUIGetFloat(fp);
}

static void fnGUIStyleOutlineColour(NUFPAR *fp) {
    int a = GUIGetInt(fp);
    int b = GUIGetInt(fp);
    int c = GUIGetInt(fp);
    int d = GUIGetInt(fp);

    pGUI.style->outlineColour = GUI_COLOUR(a, b, c, d);
}

static void fnGUIWindowPosition(NUFPAR *fp) {
    pGUI.window->ax[0] = GUIGetFloat(fp);
    if (*fp->wbuff == '?') {
        NuFParGetWord(fp);
        pGUI.window->SetQuery(fp->wbuff, Q_POSX, 0);
    }
    pGUI.window->ay[0] = GUIGetFloat(fp);
    if (*fp->wbuff == '?') {
        NuFParGetWord(fp);
        pGUI.window->SetQuery(fp->wbuff, Q_POSY, 0);
    }
    pGUI.window->ax[1] = pGUI.window->ax[0];
    pGUI.window->ay[1] = pGUI.window->ay[0];
    GUIGetOptionalFloat(fp, &pGUI.window->ax[1]);
    GUIGetOptionalFloat(fp, &pGUI.window->ay[1]);
    pGUI.window->ax[2] = pGUI.window->ax[1];
    pGUI.window->ay[2] = pGUI.window->ay[1];
    GUIGetOptionalFloat(fp, &pGUI.window->ax[2]);
    GUIGetOptionalFloat(fp, &pGUI.window->ay[2]);
    pGUI.window->x = pGUI.window->ax[0];
    pGUI.window->y = pGUI.window->ay[0];
}

static void fnGUIWindowSize(NUFPAR *fp) {
    pGUI.window->aw[0] = GUIGetFloat(fp);
    if (*fp->wbuff == '?') {
        NuFParGetWord(fp);
        pGUI.window->SetQuery(fp->wbuff, Q_WIDTH, 0);
    }
    pGUI.window->ah[0] = GUIGetFloat(fp);
    if (*fp->wbuff == '?') {
        NuFParGetWord(fp);
        pGUI.window->SetQuery(fp->wbuff, Q_HEIGHT, 0);
    }
    pGUI.window->aw[1] = pGUI.window->aw[0];
    pGUI.window->ah[1] = pGUI.window->ah[0];
    GUIGetOptionalFloat(fp, &pGUI.window->aw[1]);
    GUIGetOptionalFloat(fp, &pGUI.window->ah[1]);
    pGUI.window->aw[2] = pGUI.window->aw[1];
    pGUI.window->ah[2] = pGUI.window->ah[1];
    GUIGetOptionalFloat(fp, &pGUI.window->aw[2]);
    GUIGetOptionalFloat(fp, &pGUI.window->ah[2]);
    pGUI.window->w = pGUI.window->aw[0];
    pGUI.window->h = pGUI.window->ah[0];
}

static void fnGUIWindowPivot(NUFPAR *fp) {
    pGUI.window->pivx = GUIGetFloat(fp);
    pGUI.window->pivy = GUIGetFloat(fp);
}

static void fnGUIWindowAnimPivot(NUFPAR *fp) {
    pGUI.window->flags |= FLAG_ANIMPIV;
}

static void fnGUIWindowAngle(NUFPAR *fp) {
    float val = GUIGetFloat(fp);

    pGUI.window->aangle[0] = val;
    if (*fp->wbuff == '?') {
        pGUI.window->aangle[0] = 0.0f;
        pGUI.window->aangle[1] = 0.0f;
        pGUI.window->aangle[2] = 0.0f;
        NuFParGetWord(fp);
        pGUI.window->SetQuery(fp->wbuff, Q_ANGLE, 0);
        return;
    }
    pGUI.window->aangle[1] = val;
    GUIGetOptionalFloat(fp, &pGUI.window->aangle[1]);
    pGUI.window->aangle[2] = pGUI.window->aangle[1];
    GUIGetOptionalFloat(fp, &pGUI.window->aangle[2]);
}

static void fnGUIWindowZOrder(NUFPAR *fp) {
    pGUI.window->z = GUIGetFloat(fp);
}

static void fnGUIWindowAlpha(NUFPAR *fp) {
    float val = GUIGetFloat(fp);

    pGUI.window->aalpha[0] = val;
    if (*fp->wbuff == '?') {
        pGUI.window->aalpha[0] = 0.0f;
        pGUI.window->aalpha[1] = 0.0f;
        pGUI.window->aalpha[2] = 0.0f;
        NuFParGetWord(fp);
        pGUI.window->SetQuery(fp->wbuff, Q_ALPHA, 0);
        return;
    }
    pGUI.window->aalpha[1] = val;
    GUIGetOptionalFloat(fp, &pGUI.window->aalpha[1]);
    pGUI.window->aalpha[2] = pGUI.window->aalpha[1];
    GUIGetOptionalFloat(fp, &pGUI.window->aalpha[2]);
}

static void fnGUIWindowStyle(NUFPAR *fp) {
    int i;

    NuFParGetWord(fp);
    NuStrLwr(fp->wbuff, fp->wbuff);
    if (*fp->wbuff == '?') {
        NuFParGetWord(fp);
        pGUI.window->SetQuery(fp->wbuff, Q_STYLE, 0);
        return;
    }
    for (i = 0; i < 6; i++) {
        if (strlen(fp->wbuff) != 0) {
            pGUI.window->style[i] = pGUIMaker->FindStyle(fp->wbuff);
            if (pGUI.window->style[i] != NULL && i == 1) {
                pGUI.window->style[3] = pGUI.window->style[i];
            }
        } else if (i > 0) {
            pGUI.window->style[i] = pGUI.window->style[i - 1];
        }
        NuFParGetWord(fp);
        NuStrLwr(fp->wbuff, fp->wbuff);
    }
}

static void fnGUIWindowState(NUFPAR *fp) {
    NuFParGetWord(fp);
    NuStrLwr(fp->wbuff, fp->wbuff);
    if (*fp->wbuff == '?') {
        pGUI.window->SetState(ENABLED);
        NuFParGetWord(fp);
        pGUI.window->SetQuery(fp->wbuff, Q_STATE, 0);
    } else if (NuStrICmp(fp->wbuff, "ENABLED") == 0) {
        pGUI.window->SetState(ENABLED);
    } else if (NuStrICmp(fp->wbuff, "DISABLED") == 0) {
        pGUI.window->SetState(DISABLED);
    } else if (NuStrICmp(fp->wbuff, "SELECTED") == 0) {
        pGUI.window->SetState(SELECTED);
    }
}

static void fnGUIWindowHold(NUFPAR *fp) {
    pGUI.window->flags |= FLAG_HOLD;
}

static void fnGUIWindowWidescreen(NUFPAR *fp) {
    pGUI.window->flags &= ~(FLAG_WIDESCREEN_LEFT | FLAG_WIDESCREEN_RIGHT | FLAG_WIDESCREEN_CENTRE);
    while (NuFParGetWord(fp)) {
        if (NuStrICmp(fp->wbuff, "LEFT") == 0) {
            pGUI.window->flags |= FLAG_WIDESCREEN_LEFT;
        } else if (NuStrICmp(fp->wbuff, "RIGHT") == 0) {
            pGUI.window->flags |= FLAG_WIDESCREEN_RIGHT;
        } else if (NuStrICmp(fp->wbuff, "CENTRE") == 0 || NuStrICmp(fp->wbuff, "CENTER") == 0) {
            pGUI.window->flags |= FLAG_WIDESCREEN_CENTRE;
        }
    }
}

static void fnGUIWindowIcon(NUFPAR *fp) {
    NuFParGetWord(fp);
    NuStrLwr(fp->wbuff, fp->wbuff);
    if (*fp->wbuff == '?') {
        pGUI.window->icon = NULL;
        NuFParGetWord(fp);
        pGUI.window->SetQuery(fp->wbuff, Q_ICON, 0);
    } else {
        pGUI.window->icon = pGUIMaker->FindIcon(fp->wbuff);
    }
}

static void fnGUIWindowAlign(NUFPAR *fp) {
    GUIWindow *parent = pGUI.window->parent;

    if (pGUI.window->bolt_on_text != NULL) {
        NuFParGetWord(fp);
        NuStrLwr(fp->wbuff, fp->wbuff);
        if (strcmp(fp->wbuff, "left") == 0) {
            pGUI.window->bolt_on_text->alignment = 3;
        } else if (strcmp(fp->wbuff, "right") == 0) {
            pGUI.window->bolt_on_text->alignment = 4;
        } else if (strcmp(fp->wbuff, "center") == 0) {
            pGUI.window->bolt_on_text->alignment = 1;
        } else if (strcmp(fp->wbuff, "centre") == 0) {
            pGUI.window->bolt_on_text->alignment = 1;
        } else if (strcmp(fp->wbuff, "scroll") == 0) {
            pGUI.window->bolt_on_text->alignment = 5;
            pGUI.window->bolt_on_text->margin_x = NuFParGetFloat(fp);
        }
    } else if (parent != NULL) {
        NuFParGetWord(fp);
        NuStrLwr(fp->wbuff, fp->wbuff);
        if (strcmp(fp->wbuff, "left") == 0) {
            pGUI.window->ax[0] = 0.0f;
        } else if (strcmp(fp->wbuff, "right") == 0) {
            pGUI.window->ax[0] = parent->aw[0] - pGUI.window->aw[0];
        } else if (strcmp(fp->wbuff, "center") == 0) {
            pGUI.window->ax[0] = (parent->aw[0] - pGUI.window->aw[0]) * 0.5f;
        } else if (strcmp(fp->wbuff, "centre") == 0) {
            pGUI.window->ax[0] = (parent->aw[0] - pGUI.window->aw[0]) * 0.5f;
        }
        pGUI.window->ax[1] = pGUI.window->ax[0];
        pGUI.window->ax[2] = pGUI.window->ax[0];
    }
}

static void fnGUIWindowVAlign(NUFPAR *fp) {
    GUIWindow *parent = pGUI.window->parent;

    if (pGUI.window->bolt_on_text != NULL) {
        NuFParGetWord(fp);
        NuStrLwr(fp->wbuff, fp->wbuff);
        if (strcmp(fp->wbuff, "top") == 0) {
            pGUI.window->bolt_on_text->valignment = 0;
        } else if (strcmp(fp->wbuff, "bottom") == 0) {
            pGUI.window->bolt_on_text->valignment = 2;
        } else if (strcmp(fp->wbuff, "center") == 0) {
            pGUI.window->bolt_on_text->valignment = 1;
        } else if (strcmp(fp->wbuff, "centre") == 0) {
            pGUI.window->bolt_on_text->valignment = 1;
        } else if (strcmp(fp->wbuff, "scroll") == 0) {
            pGUI.window->bolt_on_text->valignment = 5;
            pGUI.window->bolt_on_text->margin_y = NuFParGetFloat(fp);
        }
    } else if (parent != NULL) {
        NuFParGetWord(fp);
        NuStrLwr(fp->wbuff, fp->wbuff);
        if (strcmp(fp->wbuff, "top") == 0) {
            pGUI.window->ay[0] = 0.0f;
        } else if (strcmp(fp->wbuff, "bottom") == 0) {
            pGUI.window->ay[0] = parent->ah[1] - pGUI.window->ah[0];
        } else if (strcmp(fp->wbuff, "center") == 0) {
            pGUI.window->ay[0] = (parent->ah[1] - pGUI.window->ah[0]) * 0.5f;
        } else if (strcmp(fp->wbuff, "centre") == 0) {
            pGUI.window->ay[0] = (parent->ah[1] - pGUI.window->ah[0]) * 0.5f;
        }
        pGUI.window->ay[1] = pGUI.window->ay[0];
        pGUI.window->ay[2] = pGUI.window->ay[0];
    }
}

static void fnGUIWindowNoBlockInput(NUFPAR *fp) {
    pGUI.window->flags |= FLAG_NOBLOCKINPUT;
}

static void fnGUIWindowBlockInput(NUFPAR *fp) {
    pGUI.window->flags &= ~FLAG_NOBLOCKINPUT;
}

static void fnGUIWindowAnimation(NUFPAR *fp) {
    int i;
    float len;

    NuFParGetWord(fp);
    NuStrToLower(fp->wbuff);
    for (i = 0; i < 6; i++) {
        if (NuStrICmp(fp->wbuff, anim_text[i]) == 0) {
            break;
        }
    }
    if (i > 0 && i < 6) {
        pGUI.window->animtype = (ANIM)i;
        len = GUIGetFloat(fp);
        pGUI.window->alen = len;
        if (len == 0.0f) {
            pGUI.window->alen = 0.1f;
        }
        pGUI.window->SetParentAnimated();
    }
}

static void fnGUIWindowTimeout(NUFPAR *fp) {
    pGUI.window->timeout = GUIGetFloat(fp);
}

__inline static int GUIFreeEventSlot(GUIInteraction *inter) {
    int n;

    for (n = 0; n < 3; n++) {
        if (inter->onEvent[n] == NULL) {
            return n;
        }
    }
    return -1;
}

/* Adds an event handler to the window: the action, then its parameter (a number after
 * "int", else a window, icon or string-table entry by name). */
static void GUIWindowOnEvent(NUFPAR *fp, EVENTTYPE type) {
    int i;

    if (pGUI.window->bolt_on_interaction == NULL) {
        pGUI.window->CreateBoltOnInteraction();
    }
    i = GUIFreeEventSlot(pGUI.window->bolt_on_interaction);
    if (i >= 0) {
        NuFParGetWord(fp);
        NuStrLwr(fp->wbuff, fp->wbuff);
        pGUI.window->bolt_on_interaction->onEvent[i] = pGUIMaker->FindAction(fp->wbuff);
        if (pGUI.window->bolt_on_interaction->onEvent[i] != NULL) {
            pGUI.window->bolt_on_interaction->onEventType[i] = type;
            NuFParGetWord(fp);
            NuStrLwr(fp->wbuff, fp->wbuff);
            if (*fp->wbuff != '\0') {
                if (NuStrICmp("int", fp->wbuff) == 0) {
                    NuFParGetInt(fp);
                    pGUI.window->bolt_on_interaction->onEventParam[i] = (GUINamed *)NuAToI(fp->wbuff);
                } else {
                    pGUI.window->bolt_on_interaction->onEventParam[i] = pGUIMaker->FindWindowIncChildren(fp->wbuff);
                    if (pGUI.window->bolt_on_interaction->onEventParam[i] == NULL) {
                        pGUI.window->bolt_on_interaction->onEventParam[i] = pGUIMaker->FindIcon(fp->wbuff);
                    }
                    if (pGUI.window->bolt_on_interaction->onEventParam[i] == NULL) {
                        pGUI.window->bolt_on_interaction->onEventParam[i] = (GUINamed *)NuStringTableGetByName(fp->wbuff);
                    }
                }
            }
        }
    }
}

static void fnGUIWindowOnSelected(NUFPAR *fp) {
    GUIWindowOnEvent(fp, ON_SELECTED);
}

static void fnGUIWindowOnUnselected(NUFPAR *fp) {
    GUIWindowOnEvent(fp, ON_UNSELECTED);
}

static void fnGUIWindowOnInfo(NUFPAR *fp) {
    GUIWindowOnEvent(fp, ON_INFO);
}

static void fnGUIWindowOnCreate(NUFPAR *fp) {
    GUIWindowOnEvent(fp, ON_CREATE);
}

static void fnGUIWindowOnActivate(NUFPAR *fp) {
    GUIWindowOnEvent(fp, ON_ACTIVATE);
}

static void fnGUIWindowOnDeActivate(NUFPAR *fp) {
    GUIWindowOnEvent(fp, ON_DEACTIVATE);
}

static void fnGUIWindowOnOpened(NUFPAR *fp) {
    GUIWindowOnEvent(fp, ON_OPENED);
}

static void fnGUIWindowOnClosing(NUFPAR *fp) {
    GUIWindowOnEvent(fp, ON_CLOSING);
}

static void fnGUIWindowOnDraw(NUFPAR *fp) {
    GUIWindowOnEvent(fp, ON_DRAW);
}

static void fnGUIWindowOnDrawOverride(NUFPAR *fp) {
    GUIWindowOnEvent(fp, ON_DRAW_OVERRIDE);
}

static void fnGUIWindowOnProcess(NUFPAR *fp) {
    GUIWindowOnEvent(fp, ON_PROCESS);
}

static void fnGUIWindowOnBackout(NUFPAR *fp) {
    GUIWindowOnEvent(fp, ON_BACKOUT);
}

/* Which platform's name a script's file name mentions: 1 for this one (WIN_PC), -1 for
 * another, else 0. Called from the other half; the wrapper after it keeps it alive here. */
static int GUIPlatformTag(char *name) {
    int other = 0;
    int mine = 0;

    if (NuStrIStr(name, "WIN_PC") != NULL) {
        mine = 1;
    }
    if (NuStrIStr(name, "NGC") != NULL) {
        other = -1;
    }
    if (NuStrIStr(name, "PSP") != NULL) {
        other = -1;
    }
    if (NuStrIStr(name, "PS2") != NULL) {
        other = -1;
    }
    if (NuStrIStr(name, "PS3") != NULL) {
        other = -1;
    }
    if (NuStrIStr(name, "XBOX") != NULL) {
        other = -1;
    }
    if (NuStrIStr(name, "360") != NULL) {
        other = -1;
    }
    if (mine) {
        return 1;
    }
    return other;
}

/* Not in the original: stands in for the other half's caller. */
int GuiParserKeepPlatformTag(char *name) {
    return GUIPlatformTag(name);
}

static void fnGUIPath(NUFPAR *fp) {
    NuFParGetWord(fp);
    StrCpyInl(scriptpath, fp->wbuff);
}

static void fnGUIDefine(NUFPAR *fp) {
    char name[64];
    float val;

    NuFParGetWord(fp);
    StrCpyInl2(name, fp->wbuff);
    val = GUIGetFloat(fp);
    pGUIMaker->AddDefine(name, val);
}

/* Both take a file name containing a placeholder (`mask`, "#SKU" or "#LAN") and swap it for
 * the platform's or the current language's tag: "file#LAN.txt" becomes "fileENG.txt". */
void GUIMaker::LocaliseFileName(char *input, char *mask) {
    char l_input[256];
    char *lang;
    char firstPart[256];
    char secondPart[256];
    int MaskLen;

    NuStrCpy(l_input, input);
    lang = NuStrIStr(l_input, mask);
    if (lang != NULL) {
        MaskLen = NuStrLen(mask);
        int language = theGuiMaker->current_language;

        *lang = '\0';
        NuStrCpy(firstPart, l_input);
        NuStrCpy(secondPart, lang + MaskLen);
        switch (language) {
            case 0:
                sprintf(l_input, "%sJPN%s", firstPart, secondPart);
                NuStrCpy(input, l_input);
                break;
            case 1:
            case 18:
                sprintf(l_input, "%sENG%s", firstPart, secondPart);
                NuStrCpy(input, l_input);
                break;
            case 2:
                sprintf(l_input, "%sFRE%s", firstPart, secondPart);
                NuStrCpy(input, l_input);
                break;
            case 3:
                sprintf(l_input, "%sSPA%s", firstPart, secondPart);
                NuStrCpy(input, l_input);
                break;
            case 4:
                sprintf(l_input, "%sGER%s", firstPart, secondPart);
                NuStrCpy(input, l_input);
                break;
            case 5:
                sprintf(l_input, "%sITA%s", firstPart, secondPart);
                NuStrCpy(input, l_input);
                break;
            case 6:
                sprintf(l_input, "%sDUT%s", firstPart, secondPart);
                NuStrCpy(input, l_input);
                break;
            case 7:
                sprintf(l_input, "%sPOR%s", firstPart, secondPart);
                NuStrCpy(input, l_input);
                break;
            case 8:
                sprintf(l_input, "%sDAN%s", firstPart, secondPart);
                NuStrCpy(input, l_input);
                break;
            case 9:
                sprintf(l_input, "%sGRE%s", firstPart, secondPart);
                NuStrCpy(input, l_input);
                break;
            case 10:
                sprintf(l_input, "%sCZE%s", firstPart, secondPart);
                NuStrCpy(input, l_input);
                break;
            case 11:
                sprintf(l_input, "%sPOL%s", firstPart, secondPart);
                NuStrCpy(input, l_input);
                break;
            case 12:
                sprintf(l_input, "%sRUS%s", firstPart, secondPart);
                NuStrCpy(input, l_input);
                break;
            case 13:
                sprintf(l_input, "%sKOR%s", firstPart, secondPart);
                NuStrCpy(input, l_input);
                break;
            case 14:
                sprintf(l_input, "%sSWE%s", firstPart, secondPart);
                NuStrCpy(input, l_input);
                break;
            case 15:
                sprintf(l_input, "%sNOR%s", firstPart, secondPart);
                NuStrCpy(input, l_input);
                break;
            case 16:
                sprintf(l_input, "%sBRA%s", firstPart, secondPart);
                NuStrCpy(input, l_input);
                break;
            case 17:
                sprintf(l_input, "%sFIN%s", firstPart, secondPart);
                NuStrCpy(input, l_input);
                break;
        }
    }
}

void GUIMaker::PlatformCheckFileName(char *input, char *mask) {
    char l_input[256];
    char *tag;
    char firstPart[256];
    char secondPart[256];
    int MaskLen;

    NuStrCpy(l_input, input);
    tag = NuStrIStr(l_input, mask);
    if (tag != NULL) {
        MaskLen = NuStrLen(mask);
        *tag = '\0';
        NuStrCpy(firstPart, l_input);
        NuStrCpy(secondPart, tag + MaskLen);
        sprintf(l_input, "%sPC%s", firstPart, secondPart);
        NuStrCpy(input, l_input);
    }
}

void GUIMaker::ParseFileWithinCommand(char *filename) {
    NUFPAR *fp = NuFParCreate(filename);

    if (fp != NULL) {
        NuFParPushCom(fp, guiWindow_com);
        while (NuFParGetLine(fp)) {
            NuFParGetWord(fp);
            if (*fp->wbuff != '\0') {
                NuFParInterpretWord(fp);
            }
        }
        NuFParDestroy(fp);
    }
}

int GUIMaker::ParseFile(char *filename) {
    NUFPAR *fp = NuFParCreate(filename);

    if (fp != NULL) {
        NuFParPushCom(fp, guiMaker_com);
        while (NuFParGetLine(fp)) {
            NuFParGetWord(fp);
            if (*fp->wbuff != '\0') {
                NuFParInterpretWord(fp);
            }
        }
        NuFParDestroy(fp);
        return 1;
    }
    return 0;
}

/* Records a command in the token buffer when a script is being saved. */
__inline void GUIMaker::Tokenize(TOKEN token, unsigned char datasize, void *data) {
    if (m_Decrypting == 0 && m_TokenData != NULL) {
        if (m_TokenPtr + datasize + 2 <= m_TokenData + 0x19000) {
            *m_TokenPtr = (char)token;
            m_TokenPtr++;
            *m_TokenPtr = datasize;
            m_TokenPtr++;
            if (datasize > 0) {
                NuMemMove(m_TokenPtr, data, datasize);
                m_TokenPtr += datasize;
            }
        }
    }
}

template <class T> T *MemoryPoolAllocator::CreateObject(MemoryPool<T> &Pool) {
    T *obj = NULL;
    void *mem = Pool.Alloc();

    if (mem != NULL) {
        obj = new (mem) T;
        obj->MemPool = &Pool;
    }
    return obj;
}

// MemoryPoolAllocator::CreateObject<GUIText>
template GUIText *MemoryPoolAllocator::CreateObject<GUIText>(MemoryPool<GUIText> &Pool);

// MemoryPoolAllocator::CreateObject<GUIButton>
template GUIButton *MemoryPoolAllocator::CreateObject<GUIButton>(MemoryPool<GUIButton> &Pool);

// MemoryPoolAllocator::CreateObject<GUIList>
template GUIList *MemoryPoolAllocator::CreateObject<GUIList>(MemoryPool<GUIList> &Pool);

// MemoryPoolAllocator::CreateObject<GUIFont>
template GUIFont *MemoryPoolAllocator::CreateObject<GUIFont>(MemoryPool<GUIFont> &Pool);

// MemoryPoolAllocator::CreateObject<GUIImage>
template GUIImage *MemoryPoolAllocator::CreateObject<GUIImage>(MemoryPool<GUIImage> &Pool);

// MemoryPoolAllocator::CreateObject<GUIMovie>
template GUIMovie *MemoryPoolAllocator::CreateObject<GUIMovie>(MemoryPool<GUIMovie> &Pool);

// MemoryPoolAllocator::CreateObject<GUIIcon>
template GUIIcon *MemoryPoolAllocator::CreateObject<GUIIcon>(MemoryPool<GUIIcon> &Pool);

// MemoryPoolAllocator::CreateObject<GUIStyle>
template GUIStyle *MemoryPoolAllocator::CreateObject<GUIStyle>(MemoryPool<GUIStyle> &Pool);

// MemoryPoolAllocator::CreateObject<GUIWindow>
template GUIWindow *MemoryPoolAllocator::CreateObject<GUIWindow>(MemoryPool<GUIWindow> &Pool);

static void fnGUIImageFile(NUFPAR *fp) {
    NuFParGetWord(fp);
    NuStrCpy(pGUI.image->filename, fp->wbuff);
    theGuiMaker->PlatformCheckFileName(pGUI.image->filename, "#SKU");
    theGuiMaker->LocaliseFileName(pGUI.image->filename, "#LAN");
    pGUI.image->filename[35] = '\0';
    NuStrLwr(pGUI.image->filename, pGUI.image->filename);
}

static void fnGUIWindowDependency(NUFPAR *fp) {
    NuFParGetWord(fp);
    NuStrToLower(fp->wbuff);
    if (NuStrICmp(fp->wbuff, "previous") == 0) {
        pGUI.window->dependency = (GUIWindow *)pGUI.window->prev;
    } else {
        pGUI.window->dependency = pGUIMaker->FindWindowIncChildren(fp->wbuff);
    }
}

/* Adds the window's text, button or list bolt-on if it hasn't one. Not in the PS2's debug
 * info (inlined there); 0 when the pool is full. */
static int GUIWindowAddText() {
    int bank;

    if (pGUI.window->bolt_on_text == NULL) {
        bank = theGuiMaker->m_DataBankCurrent;
        pGUI.window->bolt_on_text = MemoryPoolAllocator::CreateObject<GUIText>(theGuiMaker->m_DataBank[bank].TextPool);
        if (pGUI.window->bolt_on_text == NULL) {
            return 0;
        }
        pGUI.window->bolt_on_text->owner = pGUI.window;
    }
    return 1;
}

static void fnGUIWindowText(NUFPAR *fp) {
    char name[256];

    if (GUIWindowAddText()) {
        pGUI.window->bolt_on_text->wtext = NULL;
        NuFParGetWord(fp);
        if (*fp->wbuff == '?') {
            NuFParGetWord(fp);
            NuStrCpy(name, fp->wbuff);
            pGUI.window->SetQuery(name, Q_TEXT, NuFParGetInt(fp));
            return;
        }
        pGUI.window->bolt_on_text->wtext = NuStringTableGetByName(fp->wbuff);
        if (pGUI.window->bolt_on_text->wtext != NULL) {
            if (NuStringTableGetFormat() == 1) {
                if (theGuiMaker->PreScanStringW(pGUI.window->bolt_on_text->wtext, 0, 0) >= 0) {
                    pGUI.window->bolt_on_text->DoPreScanForCode = 1;
                }
            } else {
                if (theGuiMaker->PreScanString((char *)pGUI.window->bolt_on_text->wtext, 0, 0) >= 0) {
                    pGUI.window->bolt_on_text->DoPreScanForCode = 1;
                }
            }
        }
    }
}

static void fnGUIWindowMargin(NUFPAR *fp) {
    if (GUIWindowAddText()) {
        pGUI.window->bolt_on_text->margin_x = GUIGetFloat(fp);
        pGUI.window->bolt_on_text->margin_y = GUIGetFloat(fp);
    }
}

static int GUIWindowAddButton() {
    int bank;

    if (pGUI.window->bolt_on_button == NULL) {
        bank = theGuiMaker->m_DataBankCurrent;
        pGUI.window->bolt_on_button = MemoryPoolAllocator::CreateObject<GUIButton>(theGuiMaker->m_DataBank[bank].ButtonPool);
        if (pGUI.window->bolt_on_button == NULL) {
            return 0;
        }
        pGUI.window->bolt_on_button->owner = pGUI.window;
    }
    return 1;
}

static void fnGUIWindowAction(NUFPAR *fp) {
    int i;
    int val;

    if (GUIWindowAddButton()) {
        for (i = 0; i < 3; i++) {
            if (pGUI.window->bolt_on_button->action[i] != NULL) {
                continue;
            }
            if (i >= 0) {
                NuFParGetWord(fp);
                NuStrLwr(fp->wbuff, fp->wbuff);
                pGUI.window->bolt_on_button->action[i] = pGUIMaker->FindAction(fp->wbuff);
                NuFParGetWord(fp);
                NuStrLwr(fp->wbuff, fp->wbuff);
                if (*fp->wbuff != '\0') {
                    val = NuAToI(fp->wbuff);
                    if (val != 0) {
                        pGUI.window->bolt_on_button->params[i] = (GUINamed *)val;
                    } else {
                        pGUI.window->bolt_on_button->params[i] = pGUIMaker->FindWindowIncChildren(fp->wbuff);
                        if (pGUI.window->bolt_on_button->params[i] == NULL) {
                            pGUI.window->bolt_on_button->params[i] = pGUIMaker->FindIcon(fp->wbuff);
                        }
                        if (pGUI.window->bolt_on_button->params[i] == NULL) {
                            pGUI.window->bolt_on_button->params[i] = (GUINamed *)theGuiMaker->AllocString(fp->wbuff);
                        }
                    }
                }
            }
            break;
        }
    }
}

static void fnGUIWindowTooltip(NUFPAR *fp) {
    if (GUIWindowAddButton()) {
        pGUI.window->bolt_on_button->tooltip[1] = NULL;
        pGUI.window->bolt_on_button->tooltip[3] = NULL;
        NuFParGetWord(fp);
        if (strlen(fp->wbuff) != 0) {
            if (*fp->wbuff == '?') {
                NuFParGetWord(fp);
                pGUI.window->SetQuery(fp->wbuff, Q_TOOLTIP, 0);
            } else {
                pGUI.window->bolt_on_button->tooltip[1] = NuStringTableGetByName(fp->wbuff);
                pGUI.window->bolt_on_button->tooltip[3] = pGUI.window->bolt_on_button->tooltip[1];
            }
        }
        NuFParGetWord(fp);
        if (strlen(fp->wbuff) != 0) {
            if (*fp->wbuff == '?') {
                NuFParGetWord(fp);
                pGUI.window->SetQuery(fp->wbuff, Q_TOOLTIP, 0);
            } else {
                pGUI.window->bolt_on_button->tooltip[3] = NuStringTableGetByName(fp->wbuff);
            }
        }
        pGUI.window->bolt_on_button->tooltip[0] = pGUI.window->bolt_on_button->tooltip[1];
        pGUI.window->bolt_on_button->tooltip[2] = pGUI.window->bolt_on_button->tooltip[3];
    }
}

static void fnGUIWindowSlider(NUFPAR *fp) {
    if (GUIWindowAddButton()) {
        pGUI.window->bolt_on_button->slider_min = GUIGetInt(fp);
        pGUI.window->bolt_on_button->slider_max = GUIGetInt(fp);
        pGUI.window->bolt_on_button->slider_stepsize = GUIGetInt(fp);
        pGUI.window->bolt_on_button->slider_value = pGUI.window->bolt_on_button->slider_min;
        if (pGUI.window->bolt_on_button->slider_max - pGUI.window->bolt_on_button->slider_min > 100) {
            pGUI.window->bolt_on_button->slider_value =
                pGUI.window->bolt_on_button->slider_max / 2 + pGUI.window->bolt_on_button->slider_min;
        }
    }
}

static int GUIWindowAddList() {
    int bank;

    if (pGUI.window->bolt_on_list == NULL) {
        bank = theGuiMaker->m_DataBankCurrent;
        pGUI.window->bolt_on_list = MemoryPoolAllocator::CreateObject<GUIList>(theGuiMaker->m_DataBank[bank].ListPool);
        if (pGUI.window->bolt_on_list == NULL) {
            return 0;
        }
        pGUI.window->bolt_on_list->owner = pGUI.window;
    }
    return 1;
}

static void fnGUIListSpace(NUFPAR *fp) {
    if (GUIWindowAddList()) {
        pGUI.window->bolt_on_list->space = GUIGetFloat(fp);
    }
}

static void fnGUIListHorizontal(NUFPAR *fp) {
    if (GUIWindowAddList()) {
        pGUI.window->bolt_on_list->horizontal = 1;
    }
}

static void fnGUIListPageScroll(NUFPAR *fp) {
    if (GUIWindowAddList()) {
        pGUI.window->bolt_on_list->pagescroll = 1;
    }
}

static void fnGUIListConstrainX(NUFPAR *fp) {
    if (GUIWindowAddList()) {
        pGUI.window->bolt_on_list->constrainX = 1;
    }
}

static void fnGUIListConstrainY(NUFPAR *fp) {
    if (GUIWindowAddList()) {
        pGUI.window->bolt_on_list->constrainY = 1;
    }
}

static void fnGUIListDynamic(NUFPAR *fp) {
    if (GUIWindowAddList()) {
        NuFParGetWord(fp);
        if (*fp->wbuff == '?') {
            NuFParGetWord(fp);
            NuStrLwr(fp->wbuff, fp->wbuff);
            pGUI.window->bolt_on_list->dynamic = theGuiMaker->FindQuery(fp->wbuff);
        }
    }
}

static void fnGUIListWrap(NUFPAR *fp) {
    if (GUIWindowAddList()) {
        pGUI.window->bolt_on_list->wrap = GUIGetInt(fp);
    }
}

static void fnGUIListLoop(NUFPAR *fp) {
    if (GUIWindowAddList()) {
        pGUI.window->bolt_on_list->looping = 1;
    }
}

static void fnGUIListSkipDead(NUFPAR *fp) {
    if (GUIWindowAddList()) {
        pGUI.window->bolt_on_list->skip_dead_buttons = 1;
    }
}

static void fnGUIWindowInclude(NUFPAR *fp) {
    char fname[64];

    NuFParGetWord(fp);
    sprintf(fname, "%s\\%s.GUI", scriptpath, fp->wbuff);
    NuFParSuspend(fp);
    pGUIMaker->ParseFileWithinCommand(fname);
    NuFParResume(fp);
}

static void fnGUIDisplay(NUFPAR *fp) {
    float v[2];

    v[0] = GUIGetInt(fp);
    v[1] = GUIGetInt(fp);
    pGUIMaker->SetVirtualDisplaySize(v[0], v[1]);
    pGUIMaker->Tokenize(TOK_DISPLAY, 4, v);
}

/* Creates the object a `Begin` names, adds it to its data bank's list, or for a window to
 * its parent (or, if the parent is a list with a dynamic query, as the list's template). */
static void fnParseBegin(i16 type) {
    GUIPTR parent;
    int bank;

    bank = theGuiMaker->m_DataBankCurrent;
    parent.named = NULL;
    if (pGUIStack.Size() > 0) {
        parent = *pGUIStack.Top();
    }
    switch (type) {
        case 2:
            pGUI.font = MemoryPoolAllocator::CreateObject<GUIFont>(theGuiMaker->m_DataBank[bank].FontPool);
            pGUIMaker->m_DataBank[(char)bank].fonts.Append(pGUI.named);
            break;
        case 3:
            pGUI.image = MemoryPoolAllocator::CreateObject<GUIImage>(theGuiMaker->m_DataBank[bank].ImagePool);
            pGUIMaker->m_DataBank[(char)bank].images.Append(pGUI.named);
            break;
        case 4:
            pGUI.movie = MemoryPoolAllocator::CreateObject<GUIMovie>(theGuiMaker->m_DataBank[bank].MoviePool);
            pGUIMaker->m_DataBank[(char)bank].movies.Append(pGUI.named);
            break;
        case 5:
            pGUI.icon = MemoryPoolAllocator::CreateObject<GUIIcon>(theGuiMaker->m_DataBank[bank].IconPool);
            pGUIMaker->m_DataBank[(char)bank].icons.Append(pGUI.named);
            break;
        case 6:
            pGUI.style = MemoryPoolAllocator::CreateObject<GUIStyle>(theGuiMaker->m_DataBank[bank].StylePool);
            pGUIMaker->m_DataBank[(char)bank].styles.Append(pGUI.named);
            break;
        case 7:
        case 8:
        case 9:
        case 10:
            /* All four window kinds create a window (the original's jump table sends 7-10 to
             * one block); with 8-10 as no-ops the stale pGUI, sometimes the parent itself,
             * was linked into the parent's childList below and FindChild recursed forever. */
            pGUI.window = MemoryPoolAllocator::CreateObject<GUIWindow>(theGuiMaker->m_DataBank[bank].WindowPool);
            if (pGUI.window != NULL) {
                pGUI.window->active = 0;
            }
            if (parent.named == NULL) {
                pGUIMaker->m_DataBank[(char)bank].windows.InsertWindow(pGUI.window);
            }
            pGUI.window->flags |= FLAG_NOBLOCKINPUT;
            break;
        default:
            /* The exe shows that something without effect stood here; what it was is not known. */
            type = 0;
            break;
    }
    if (parent.named != NULL) {
        GUIList *list = parent.window->bolt_on_list;

        if (list == NULL || list->dynamic == NULL) {
            parent.window->childList.InsertWindow(pGUI.window);
            pGUI.window->parent = parent.window;
        } else if (list->template_win == NULL) {
            list->template_win = pGUI.window;
        }
    }
    pGUIStack.Push(pGUI);
}

static void fnGUIBegin(NUFPAR *fp) {
    char platformCheckBuff[256];
    i16 type;

    NuFParGetWord(fp);
    NuStrCpy(platformCheckBuff, fp->lbuff);
    if (GUIPlatformTag(platformCheckBuff) < 0) {
        while (NuStrICmp("End", fp->wbuff) != 0) {
            NuFParGetWord(fp);
            if (NuStrLen(fp->wbuff) == 0) {
                if (!NuFParGetLine(fp)) {
                    break;
                }
            }
        }
        return;
    }
    type = pGUIMaker->GetTypeId(fp->wbuff);
    fnParseBegin(type);
    pGUIMaker->Tokenize(TOK_BEGIN, 2, &type);
    switch (type) {
        case 2:
            NuFParPushCom(fp, guiFont_com);
            break;
        case 3:
            NuFParPushCom(fp, guiImage_com);
            break;
        case 4:
            NuFParPushCom(fp, guiMovie_com);
            break;
        case 5:
            NuFParPushCom(fp, guiIcon_com);
            break;
        case 6:
            NuFParPushCom(fp, guiStyle_com);
            break;
        case 7:
        case 8:
        case 9:
        case 10:
            NuFParPushCom(fp, guiWindow_com);
            break;
    }
}

static void fnGUIEnd(NUFPAR *fp) {
    if (pGUI.named->type == 7) {
        pGUI.window->OnEvent(ON_CREATE);
    }
    pGUIStack.Pop();
    if (pGUIStack.Size() > 0) {
        pGUI = *pGUIStack.Top();
    } else {
        pGUI.named = NULL;
    }
    NuFParPopCom(fp);
    pGUIMaker->Tokenize(TOK_END, 0, NULL);
}

static void fnGUIInclude(NUFPAR *fp) {
    char fname[64];

    NuFParGetWord(fp);
    sprintf(fname, "%s\\%s.GUI", scriptpath, fp->wbuff);
    NuFParSuspend(fp);
    pGUIMaker->ParseFile(fname);
    NuFParResume(fp);
}

static void fnGUILanguage(NUFPAR *fp) {
    char data[256];
    char file[256];
    char label[64];
    char language[64];
    int lang;

    NuFParGetWord(fp);
    if (NuStrICmp(fp->wbuff, "english") == 0) {
        lang = 1;
    } else if (NuStrICmp(fp->wbuff, "japanese") == 0) {
        lang = 0;
    } else if (NuStrICmp(fp->wbuff, "french") == 0) {
        lang = 2;
    } else if (NuStrICmp(fp->wbuff, "spanish") == 0) {
        lang = 3;
    } else if (NuStrICmp(fp->wbuff, "german") == 0) {
        lang = 4;
    } else if (NuStrICmp(fp->wbuff, "italian") == 0) {
        lang = 5;
    } else if (NuStrICmp(fp->wbuff, "dutch") == 0) {
        lang = 6;
    } else if (NuStrICmp(fp->wbuff, "portuguese") == 0) {
        lang = 7;
    } else if (NuStrICmp(fp->wbuff, "norwegian") == 0) {
        lang = 15;
    } else if (NuStrICmp(fp->wbuff, "finnish") == 0) {
        lang = 17;
    } else if (NuStrICmp(fp->wbuff, "danish") == 0) {
        lang = 8;
    } else if (NuStrICmp(fp->wbuff, "polish") == 0) {
        lang = 11;
    } else if (NuStrICmp(fp->wbuff, "russian") == 0) {
        lang = 12;
    } else if (NuStrICmp(fp->wbuff, "american") == 0) {
        lang = 18;
    } else {
        lang = -1;
    }
    NuFParGetWord(fp);
    NuStrCpy(file, fp->wbuff);
    theGuiMaker->PlatformCheckFileName(file, "#SKU");
    if (NuFParGetWord(fp)) {
        NuStrCpy(label, fp->wbuff);
    } else {
        label[0] = '\0';
    }
    if (NuFParGetWord(fp)) {
        NuStrCpy(language, fp->wbuff);
    } else {
        language[0] = '\0';
    }
    NuFParSuspend(fp);
    theGuiMaker->SetLanguage(NuLanguageGet());
    theGuiMaker->SetStringTable((char)lang, file, label, language);
    if ((char)lang == theGuiMaker->current_language) {
        theGuiMaker->LoadStrings();
        GuiSetVirtualKeyboardLetters(NuStringTableGetByName("VK_LETTERS"));
    }
    NuFParResume(fp);
    data[0] = (char)lang;
    data[1] = NuStrLen(fp->wbuff);
    NuStrCpy(&data[2], fp->wbuff);
    pGUIMaker->Tokenize(TOK_LANGUAGE, data[1] + 2, data);
}

static void fnGUIDatabank(NUFPAR *fp) {
    struct {
        char bank;
        char data[33];
    } l;

    l.bank = NuFParGetInt(fp);
    NuFParGetWord(fp);
    NuStrCpy(l.data, fp->wbuff);
    theGuiMaker->RegisterDataBank(l.bank, l.data);
    pGUIMaker->Tokenize(TOK_DATABANK, 33, &l);
}

static void fnGUIPakFile(NUFPAR *fp) {
    int dataset;
    int perm;
    char filename[256];

    dataset = NuFParGetInt(fp);
    NuFParGetWord(fp);
    NuStrCpy(filename, fp->wbuff);
    perm = NuFParGetInt(fp);
    theGuiMaker->PlatformCheckFileName(filename, "#SKU");
    theGuiMaker->LocaliseFileName(filename, "#LAN");
    theGuiMaker->RegisterPakFile(dataset, filename, perm);
}

int GUIMaker::LoadScript(char *filename) {
    int ret;
    char local_define_names[100][16];
    float local_define_values[100];
    char txt[256];

    ret = 0;
    pGUIStack.ix = 0;
    define_names = (char *)local_define_names;
    pGUIMaker = this;
    pGUI.named = NULL;
    define_values = local_define_values;
    if (m_UseRawScripts == 0) {
        if (NuStrLen(filename) > 0) {
            sprintf(txt, "%sc", filename);
            ret = ParseFile(txt);
            if (ret == 0) {
                ret = ParseFile(filename);
            }
        }
    } else {
        ret = ParseFile(filename);
    }
    define_names = NULL;
    define_values = NULL;
    return ret;
}

NUFPCOMJMP guiFont_com[5] = {
    {"Name", fnGUIName},
    {"End", fnGUIEnd},
    {"File", fnGUIFontFile},
    {"Scale", fnGUIFontScale},
};

NUFPCOMJMP guiImage_com[7] = {
    {"Name", fnGUIName},
    {"End", fnGUIEnd},
    {"File", fnGUIImageFile},
    {"Alpha", fnGUIImageAlpha},
    {"Clamped", fnGUIImageClamped},
    {"Unfiltered", fnGUIImageUnfiltered},
};

NUFPCOMJMP guiMovie_com[4] = {
    {"Name", fnGUIName},
    {"End", fnGUIEnd},
    {"File", fnGUIMovieFile},
};

NUFPCOMJMP guiIcon_com[10] = {
    {"Name", fnGUIName},         {"End", fnGUIEnd},
    {"Image", fnGUIIconImage},   {"Movie", fnGUIIconMovie},
    {"Coords", fnGUIIconCoords}, {"NCoords", fnGUIIconNCoords},
    {"Colour", fnGUIIconColour}, {"UVScroll", fnGUIIconUVScroll},
    {"Solid", fnGUIIconSolid},
};

NUFPCOMJMP guiStyle_com[11] = {
    {"Name", fnGUIName},
    {"End", fnGUIEnd},
    {"Font", fnGUIStyleFont},
    {"BackgroundIcon", fnGUIStyleBackgroundIcon},
    {"BackgroundColour", fnGUIStyleBackgroundColour},
    {"BorderIcon", fnGUIStyleBorderIcon},
    {"BorderColour", fnGUIStyleBorderColour},
    {"BorderThickness", fnGUIStyleBorderThickness},
    {"Outline", fnGUIStyleOutline},
    {"OutlineColour", fnGUIStyleOutlineColour},
};

NUFPCOMJMP guiWindow_com[51] = {
    {"Name", fnGUIName},
    {"End", fnGUIEnd},
    {"Begin", fnGUIBegin},
    {"Position", fnGUIWindowPosition},
    {"Size", fnGUIWindowSize},
    {"Pivot", fnGUIWindowPivot},
    {"AnimPivot", fnGUIWindowAnimPivot},
    {"Angle", fnGUIWindowAngle},
    {"ZOrder", fnGUIWindowZOrder},
    {"Alpha", fnGUIWindowAlpha},
    {"Style", fnGUIWindowStyle},
    {"Icon", fnGUIWindowIcon},
    {"Align", fnGUIWindowAlign},
    {"VAlign", fnGUIWindowVAlign},
    {"State", fnGUIWindowState},
    {"Hold", fnGUIWindowHold},
    {"Widescreen", fnGUIWindowWidescreen},
    {"Animation", fnGUIWindowAnimation},
    {"Depends", fnGUIWindowDependency},
    {"Timeout", fnGUIWindowTimeout},
    {"Looping", (nufpcomfn *)NuEmptyFolded},
    {"BlockInput", fnGUIWindowBlockInput},
    {"NoBlockInput", fnGUIWindowNoBlockInput},
    {"OnActivate", fnGUIWindowOnActivate},
    {"OnDeActivate", fnGUIWindowOnDeActivate},
    {"OnOpened", fnGUIWindowOnOpened},
    {"OnClosing", fnGUIWindowOnClosing},
    {"OnDraw", fnGUIWindowOnDraw},
    {"OnDrawOverride", fnGUIWindowOnDrawOverride},
    {"OnProcess", fnGUIWindowOnProcess},
    {"OnBackout", fnGUIWindowOnBackout},
    {"OnCreate", fnGUIWindowOnCreate},
    {"Include", fnGUIWindowInclude},
    {"Text", fnGUIWindowText},
    {"Margin", fnGUIWindowMargin},
    {"Action", fnGUIWindowAction},
    {"OnSelected", fnGUIWindowOnSelected},
    {"OnInfo", fnGUIWindowOnInfo},
    {"OnUnselected", fnGUIWindowOnUnselected},
    {"Slider", fnGUIWindowSlider},
    {"Tooltip", fnGUIWindowTooltip},
    {"ConstrainX", fnGUIListConstrainX},
    {"ConstrainY", fnGUIListConstrainY},
    {"Wrap", fnGUIListWrap},
    {"Loop", fnGUIListLoop},
    {"Space", fnGUIListSpace},
    {"Dynamic", fnGUIListDynamic},
    {"Horizontal", fnGUIListHorizontal},
    {"PageScroll", fnGUIListPageScroll},
    {"SkipDeadButtons", fnGUIListSkipDead},
};

NUFPCOMJMP guiMaker_com[9] = {
    {"Path", fnGUIPath},     {"Display", fnGUIDisplay},   {"Begin", fnGUIBegin},       {"Include", fnGUIInclude},
    {"Define", fnGUIDefine}, {"Language", fnGUILanguage}, {"Databank", fnGUIDatabank}, {"PakFile", fnGUIPakFile},
};
