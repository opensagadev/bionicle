// from matohero src/gameapi/gui/guimaker/GuiActions.cpp
#include "nu2api/nucore/nutypes.h"
#include "gameapi/gui/guimaker/guimaker.h"

extern "C" {
#include "nu2api/nucore/nulang.h"
#include "nu2api/nucore/folded.h"
#include "nu2api/nucore/nustring.h"
#include <stdio.h>
}

/* gameapi/gui/guimaker/GuiActions.cpp: what the menu scripts' buttons do (actions, which take
 * the window that fired them and a parameter) and what their text and state ask for
 * (queries, which write an answer through a pointer), plus the on-screen keyboard's state.
 * Names are the PS2's (GUI_...); the script names are in the registration functions at the
 * end. Several actions take the object they work on from the window's fields directly
 * (a list's fields through `parent`), so those are cast here. */

/* The keyboard: numbers shown for list entries ("0".."20"), the string being typed, the
 * finished string, the keys (up to three characters each, "OK" for '@') and their count. */
static int GUI_NumKeys;

static NUWCHAR GUI_Keys[64][3];

static NUWCHAR GUI_KeyFinalString[12];

static NUWCHAR GUI_KeyEditString[12];

static NUWCHAR GUI_Numbers[21][4];

void GUI_AddPage(GUIWindow *caller, GUINamed *param) {
    if (param != NULL) {
        theGuiMaker->SetNewPage((GUIWindow *)param);
    }
}

/* GotoPage, ChangePage and ChangePageNoBack are all this one. */
void GUI_ChangePage(GUIWindow *caller, GUINamed *param) {
    GUIWindow *w = (GUIWindow *)param;
    GUIWindow *top;

    if (w != NULL) {
        top = theGuiMaker->GetTopmostParent(caller);
        top->Activate(0);
        w->previous = top;
        theGuiMaker->SetNewPage(w);
    }
}

void GUI_ClosePage(GUIWindow *caller, GUINamed *param) {
    if (param != NULL) {
        ((GUIWindow *)param)->Activate(0);
    } else {
        theGuiMaker->GetTopmostParent(caller)->Activate(0);
    }
}

void GUI_GiveDeathSentence(GUIWindow *caller, GUINamed *param) {
    int i;
    int ins;
    int n;

    i = 0;
    ins = -1;
    if (theGuiMaker->m_DeathWindowList[0] == NULL) {
        ins = 0;
    }
    n = theGuiMaker->m_DeathWindowCount;
    for (; i < n; i++) {
        if (theGuiMaker->m_DeathWindowList[i] == caller) {
            return;
        }
        if (ins < 0 && theGuiMaker->m_DeathWindowList[i]->z < caller->z) {
            ins = i;
        }
    }
    if (ins < 0) {
        ins = n;
    }
    for (i = n - 1; i >= ins; i--) {
        theGuiMaker->m_DeathWindowList[i + 1] = theGuiMaker->m_DeathWindowList[i];
    }
    theGuiMaker->m_DeathWindowList[ins] = caller;
    theGuiMaker->m_DeathWindowCount++;
}

void GUI_ExitGUI(GUIWindow *caller, GUINamed *param) {
    theGuiMaker->exit = 1;
}

void GUI_StartEditor(GUIWindow *caller, GUINamed *param) {
    theGuiMaker->editor_launched = 1;
}

void GUI_Backout(GUIWindow *caller, GUINamed *param) {
    theGuiMaker->Backout(caller, (int)(int)param);
}

void GUI_ScrollToBottom(GUIList *list, GUINamed *param) {
    if (list != NULL) {
        list->current_topmost = list->current_count - list->num_visible_entries;
        if (list->current_topmost < 0) {
            list->current_topmost = 0;
        }
    }
}

void GUI_ScrollToTop(GUIList *list, GUINamed *param) {
    if (list != NULL) {
        list->current_topmost = 0;
    }
}

void GUI_ScrollToMe(GUIWindow *caller, GUINamed *param) {
    GUIList *list;
    int n;

    if (caller != NULL) {
        list = (GUIList *)caller->parent;
        if (list != NULL) {
            n = list->num_visible_entries;
            list->current_topmost = caller->GetDepthFromParent() - (n >> 1);
            if (list->current_topmost > list->current_count - n) {
                list->current_topmost = list->current_count - n;
            }
            if (list->current_topmost < 0) {
                list->current_topmost = 0;
            }
        }
    }
}

void GUI_CycleSlider(GUIWindow *caller, GUINamed *param) {
    if (caller != NULL && caller->bolt_on_button != NULL) {
        caller->bolt_on_button->slider_value += caller->bolt_on_button->slider_stepsize;
        if (caller->bolt_on_button->slider_value > caller->bolt_on_button->slider_max) {
            caller->bolt_on_button->slider_value = caller->bolt_on_button->slider_min;
        }
    }
}

void GUI_SetFocus(GUIWindow *caller, GUINamed *param) {
    GUIWindow *w;

    if (param == NULL) {
        for (w = caller; w != NULL; w = w->parent) {
            if (w == theGuiMaker->GetFocus()) {
                theGuiMaker->SetFocus(NULL);
                return;
            }
        }
    } else {
        theGuiMaker->SetFocus((GUIWindow *)param);
    }
}

void GUI_KeyClearString(GUIWindow *caller, GUINamed *param) {
    GUI_KeyEditString[0] = 0;
    GUI_KeyFinalString[0] = 0;
}

void GUI_KeyPressed(GUIWindow *caller, GUINamed *param) {
    int x;
    int len;

    if (caller != NULL) {
        x = caller->GetDepthFromParent();
        len = NuStrLenW(GUI_KeyEditString);
        if (GUI_Keys[x][0] == 'O' && GUI_Keys[x][1] == 'K') {
            NuStrCpyW(GUI_KeyFinalString, GUI_KeyEditString);
            theGuiMaker->Backout(caller, 0);
        } else if (GUI_Keys[x][0] == '<') {
            if (len > 0) {
                GUI_KeyEditString[len - 1] = 0;
            }
        } else if (len < 10) {
            NuStrCatW(GUI_KeyEditString, GUI_Keys[x]);
        }
    }
}

void GUI_SetTarget(GUIWindow *caller, GUINamed *param) {
    GUIWindow *w = (GUIWindow *)param;

    if (w != NULL) {
        if (caller != NULL) {
            caller->SetTarget(w->GetAbsoluteX() + w->pivx, w->GetAbsoluteY() + w->pivy);
        }
    }
}

void GUI_SetLanguage(GUIWindow *caller, GUINamed *param) {
    switch (caller->GetDepthFromParent()) {
        case 1:
            NuLanguageSet(2);
            break;
        case 2:
            NuLanguageSet(5);
            break;
        case 3:
            NuLanguageSet(4);
            break;
        case 4:
            NuLanguageSet(3);
            break;
        case 5:
            NuLanguageSet(8);
            break;
        case 6:
            NuLanguageSet(7);
            break;
        case 7:
            NuLanguageSet(15);
            break;
        case 8:
            NuLanguageSet(17);
            break;
        case 9:
            NuLanguageSet(0);
            break;
        case 10:
            NuLanguageSet(12);
            break;
        default:
            NuLanguageSet(1);
            break;
    }
    theGuiMaker->SetLanguage(NuLanguageGet());
}

void GUI_Attract(GUIWindow *caller, GUINamed *param) {
    GUIWindow *w = (GUIWindow *)param;

    if (w != NULL) {
        if (caller != NULL) {
            w->SetTarget(caller->GetAbsoluteX() + caller->pivx, caller->GetAbsoluteY() + caller->pivy);
        }
    }
}

void GUI_AttachUpArrow(GUIWindow *caller, GUINamed *param) {
    if (param != NULL && caller != NULL && param->type == 10) {
        ((GUIList *)param)->SetUpArrow(caller);
    }
}

void GUI_AttachDownArrow(GUIWindow *caller, GUINamed *param) {
    if (param != NULL && caller != NULL && param->type == 10) {
        ((GUIList *)param)->SetDownArrow(caller);
    }
}

void GUI_GetNumKeyboardChars(GUIWindow *caller, VARIPTR destination, int param) {
    *destination.s32 = GUI_NumKeys;
}

void GUI_GetKey(GUIWindow *caller, VARIPTR destination, int param) {
    *(NUWCHAR **)destination.voidptr = GUI_Keys[param];
}

/* GetKeyEditString and GetKeyFinalString are both this one. */
void GUI_GetKeyEditString(GUIWindow *caller, VARIPTR destination, int param) {
    *(NUWCHAR **)destination.voidptr = GUI_KeyEditString;
}

void GUI_GetTooltipString(GUIWindow *caller, VARIPTR destination, int param) {
    *(u16 **)destination.voidptr = theGuiMaker->m_Tooltip;
}

void GUI_GetParentState(GUIWindow *caller, VARIPTR destination, int param) {
    int *pint = (int *)destination.voidptr;

    if (caller != NULL && caller->parent != NULL) {
        *pint = (caller->parent->state == SELECTED || caller->parent->state == ENABLED);
    } else {
        *pint = 1;
    }
}

void GUI_GetListNum(GUIWindow *caller, VARIPTR destination, int param) {
    *(NUWCHAR **)destination.voidptr = GUI_Numbers[caller->GetDepthFromParent() + 1];
}

void GUI_CanSliderMoveLeft(GUIWindow *caller, VARIPTR destination, int param) {
    int *pint = (int *)destination.voidptr;
    GUIButton *button = (GUIButton *)caller->parent;

    if (button != NULL && button->slider_value > button->slider_min) {
        *pint = 1;
    } else {
        *pint = 0;
    }
}

void GUI_CanSliderMoveRight(GUIWindow *caller, VARIPTR destination, int param) {
    int *pint = (int *)destination.voidptr;
    GUIButton *button = (GUIButton *)caller->parent;

    if (button != NULL && button->slider_value < button->slider_max) {
        *pint = 1;
    } else {
        *pint = 0;
    }
}

void GUI_AddGenericQueries(GUIMaker *pGUIMaker) {
    GUIQueryList *list = &pGUIMaker->queries;
    char number[8];
    int i;

    list->NewQuery("Dummy", (GUIQUERYFN *)NuEmptyFolded);
    list->NewQuery("GetNumKeyboardChars", GUI_GetNumKeyboardChars);
    list->NewQuery("GetKey", GUI_GetKey);
    list->NewQuery("GetKeyEditString", GUI_GetKeyEditString);
    list->NewQuery("GetKeyFinalString", GUI_GetKeyEditString);
    list->NewQuery("GetTooltip", GUI_GetTooltipString);
    list->NewQuery("GetListNum", GUI_GetListNum);
    list->NewQuery("CanSliderMoveLeft", GUI_CanSliderMoveLeft);
    list->NewQuery("CanSliderMoveRight", GUI_CanSliderMoveRight);
    list->NewQuery("GetParentState", GUI_GetParentState);
    for (i = 0; i <= 20; i++) {
        sprintf(number, "%d", i);
        NuAsciiToUnicode(GUI_Numbers[i], number);
    }
}

void GuiSetVirtualKeyboardLetters(void *letters) {
    NUWCHAR *keys = (NUWCHAR *)letters;
    int n;
    int i;

    GUI_NumKeys = 0;
    GUI_KeyEditString[0] = 0;
    GUI_KeyFinalString[0] = 0;
    if (keys != NULL) {
        n = NuStrLenW(keys);
        GUI_NumKeys = n;
        if (n > 64) {
            n = 64;
            GUI_NumKeys = n;
        }
        for (i = 0; i < n; i++) {
            if (keys[i] == '@') {
                GUI_Keys[i][0] = 'O';
                GUI_Keys[i][1] = 'K';
            } else {
                GUI_Keys[i][0] = keys[i];
                GUI_Keys[i][1] = 0;
            }
            GUI_Keys[i][2] = 0;
        }
    }
}

/* The highlight actions take the list's window as `caller`. */
void GUI_Cycle(GUIWindow *caller, GUINamed *param) {
    GUIWindow *w = (GUIWindow *)param;
    GUIWindow *sel;
    GUIWindow *next;

    if (w != NULL) {
        sel = ((GUIList *)w)->GetSelected();
        if (sel != NULL) {
            next = (GUIWindow *)sel->next;
            if (next == NULL) {
                next = (GUIWindow *)w->childList.head;
            }
            if (w->bolt_on_list != NULL) {
                w->bolt_on_list->SetSelected(next);
            }
        }
    }
}

void GUI_HighlightTop(GUIWindow *caller, GUINamed *param) {
    if (caller->bolt_on_list != NULL) {
        caller->bolt_on_list->SetSelected((GUIWindow *)caller->childList.head);
    }
}

void GUI_HighlightTopButOne(GUIWindow *caller, GUINamed *param) {
    GUIWindow *w;

    if (caller->bolt_on_list != NULL) {
        w = (GUIWindow *)caller->childList.head->next;
        if (w != NULL) {
            caller->bolt_on_list->SetSelected(w);
        }
    }
}

void GUI_HighlightBottom(GUIWindow *caller, GUINamed *param) {
    if (caller->bolt_on_list != NULL) {
        caller->bolt_on_list->SetSelected((GUIWindow *)caller->childList.tail);
    }
}

void GUI_AddGenericActions(GUIMaker *pGUIMaker) {
    GUIActionList *list = &pGUIMaker->actions;

    list->NewAction("Dummy", (GUIACTIONFN *)NuEmptyFolded);
    list->NewAction("GotoPage", GUI_ChangePage);
    list->NewAction("ChangePage", GUI_ChangePage);
    list->NewAction("ChangePageNoBack", GUI_ChangePage);
    list->NewAction("AddPage", GUI_AddPage);
    list->NewAction("ClosePage", GUI_ClosePage);
    list->NewAction("GiveDeathSentence", GUI_GiveDeathSentence);
    list->NewAction("ExitGUI", GUI_ExitGUI);
    list->NewAction("StartEditor", GUI_StartEditor);
    list->NewAction("Backout", GUI_Backout);
    list->NewAction("ScrollToBottom", (GUIACTIONFN *)GUI_ScrollToBottom);
    list->NewAction("ScrollToTop", (GUIACTIONFN *)GUI_ScrollToTop);
    list->NewAction("ScrollToMe", GUI_ScrollToMe);
    list->NewAction("Cycle", GUI_Cycle);
    list->NewAction("CycleSlider", GUI_CycleSlider);
    list->NewAction("SetFocus", GUI_SetFocus);
    list->NewAction("HighlightTop", GUI_HighlightTop);
    list->NewAction("HighlightTopButOne", GUI_HighlightTopButOne);
    list->NewAction("HighlightBottom", GUI_HighlightBottom);
    list->NewAction("KeyPressed", GUI_KeyPressed);
    list->NewAction("KeyClearString", GUI_KeyClearString);
    list->NewAction("SetTarget", GUI_SetTarget);
    list->NewAction("SelectLanguage", GUI_SetLanguage);
    list->NewAction("Attract", GUI_Attract);
    list->NewAction("AttachUpArrow", GUI_AttachUpArrow);
    list->NewAction("AttachDownArrow", GUI_AttachDownArrow);
}
