// from matohero src/gameapi/gui/guimaker/GuiMaker.cpp
#include "nu2api/nucore/nutypes.h"
#include "gameapi/gui/guimaker/guimaker.h"

#include <new>

extern "C" {
#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/nulang.h"
#include "nu2api/nucore/folded.h"
#include "nu2api/nucore/nufpar.h"
#include "gameapi/gamelib/audio.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/nufmv/nufmv.h"
#include "nu2api/nucore/nufilepak.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuqfnt.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nu3d/nutex.h"
#include "nu2api/nucore/nustring.h"
#include "gameapi/gui/gamemenu/apitext.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
}

extern "C" float SlowButSafeDiv(float Numerator, float Denominator);

/* An absolute value through a separate result (as the PS2's abs.s has one). */
static __inline float GuiFabs(float f) {
    float result;

    *(int *)&result = *(int *)&f & 0x7fffffff;
    return result;
}

/* Sets the next 2D vertex's colour: the header's inline, which the original's compiler left
 * out of line in most of the drawing code (name ours). */
static __declspec(noinline) void GuiVtxColour2d(NUCOLOUR32 c) {
    NuRndrVtxCol2d(c);
}

void MemoryPoolBase::Initialise() {
    if (MinPoolSize > 0) {
        while (PoolSize < MinPoolSize) {
            void *p = Memory->MemAlloc(BlockSize);

            *(void **)p = Pool;
            Pool = p;
            FreeCount++;
        }
    }
}

void *MemoryPoolBase::Alloc() {
    void *p = NULL;

    if (Pool == NULL) {
        if (MaxPoolSize == 0 || PoolSize < MaxPoolSize) {
            p = Memory->MemAlloc(BlockSize);
            PoolSize++;
            AllocCount++;
        }
    } else {
        p = Pool;
        Pool = *(void **)p;
        memset(p, 0, BlockSize);
        AllocCount++;
        FreeCount--;
    }
    return p;
}

void GUINamed::SetName(char *str) {
    if (str != NULL) {
        name_gui = (char *)BigBuffer.MemAlloc(NuStrLen(str) + 1);
        NuStrCpy(name_gui, str);
    }
}

void GUINamed::Initialise() {
    if (initialised == 0) {
        initialised = 1;
    }
}

int GUINamed::Unload(int set) {
    return 1;
}

int GUINamed::GetName(char *buffer, int size) {
    if (name_gui == NULL) {
        return 0;
    }
    strncpy(buffer, name_gui, size);
    buffer[size - 1] = '\0';
    return strlen(buffer);
}

void GUIMovie::Initialise() {
}

int GUIMovie::Unload(int set) {
    return 0;
}

void GUIIcon::Initialise() {
    if (initialised == 0) {
        if (movie != NULL) {
            if (movie->fmvmtl != NULL) {
                NuFmvMtlRewind((NUFMVMTL *)movie->fmvmtl);
            }
        }
        if (image != NULL) {
            if (image->mtl != NULL && image->loaded) {
                if (du != 0.0f) {
                    ((NUMTL *)image->mtl)->attrib.utc = 0;
                }
                if (dv != 0.0f) {
                    ((NUMTL *)image->mtl)->attrib.vtc = 0;
                }
                NuMtlUpdate((NUMTL *)image->mtl);
            }
            if (!ncoords) {
                if (image->w > 0.0f && image->h > 0.0f) {
                    du /= image->w;
                    dv /= image->h;
                    u /= image->w;
                    v /= image->h;
                    this->w /= image->w;
                    this->h /= image->h;
                    initialised = 1;
                }
            } else {
                initialised = 1;
            }
        }
    }
}

void GUIIcon::Animate(float dt) {
    if (image != NULL && (du != 0.0f || dv != 0.0f)) {
        u = dt * du + u;
        v = dt * dv + v;
        if (u < 0.0f) {
            u += 2.0f;
        }
        if (v < 0.0f) {
            v += 2.0f;
        }
        if (u > 2.0f) {
            u -= 2.0f;
        }
        if (v > 2.0f) {
            v -= 2.0f;
        }
    }
}

int GUIWindow::OnEvent(EVENTTYPE type) {
    int ret = 0;

    if (bolt_on_interaction != NULL) {
        for (int i = 0; i < 3; i++) {
            if (bolt_on_interaction->onEventType[i] == type) {
                bolt_on_interaction->onEvent[i]->fn(this, bolt_on_interaction->onEventParam[i]);
                ret = 1;
            }
        }
    }
    return ret;
}

int GUIWindow::FinishedAnimating() {
    GUIWindow *w = this;

    if (!w->active) {
        return 0;
    }
    do {
        if (w->animdir > 0.0f) {
            if (w->time >= w->alen) {
            } else {
                return 0;
            }
        } else if (w->animdir < 0.0f) {
            return 1;
        }
        w = w->parent;
        if (w == NULL) {
            return 1;
        }
    } while (w->active);
    return 0;
}

void GUIWindow::SetParentAnimated() {
    for (GUIWindow *p = parent; p != NULL; p = p->parent) {
        if (p->animtype == NONE) {
            p->animtype = CHILDREN;
            if (p->alen < alen) {
                p->alen = alen;
            }
        }
    }
}

void GUIWindow::Update(float dt) {
    if (bolt_on_button != NULL) {
        bolt_on_button->Update(dt);
    }
}

float GUIWindow::GetAbsoluteX() {
    float r = 0.0f;

    for (GUIWindow *w = this; w != NULL; w = w->parent) {
        r += w->x;
    }
    return r;
}

float GUIWindow::GetStartX() {
    return ax[1];
}

float GUIWindow::GetTextPixelsWide() {
    return textPixelsWide;
}

GUIQuery *GUIWindow::GetQueryForType(int type, int *p) {
    if (bolt_on_interaction != NULL) {
        for (int i = 0; i < 3; i++) {
            if (bolt_on_interaction->query[i] == NULL) {
                return NULL;
            }
            if (bolt_on_interaction->querytype[i] == type) {
                if (p != NULL) {
                    *p = bolt_on_interaction->queryParam[i];
                }
                return bolt_on_interaction->query[i];
            }
        }
    }
    return NULL;
}

void GUIWindow::SetCurrentPos(float xx, float yy) {
    xx -= pivx;
    yy -= pivy;
    ax[2] = xx;
    ax[1] = xx;
    ax[0] = xx;
    x = xx;
    ay[2] = yy;
    ay[1] = yy;
    ay[0] = yy;
    y = yy;
    if (animdir >= 0.0f) {
        animdir = 0.0f;
    }
}

void GUIWindow::SetTarget(float xx, float yy) {
    xx -= pivx;
    yy -= pivy;
    if (animtype != NONE) {
        if (xx != ax[0] || yy != ay[0]) {
            ax[1] = x;
            ay[1] = y;
            ax[2] = ax[0];
            ay[2] = ay[0];
            ax[0] = xx;
            ay[0] = yy;
            time = 0.0f;
            animdir = 1.0f;
        }
    } else {
        ax[2] = xx;
        ax[1] = xx;
        ax[0] = xx;
        x = xx;
        ay[2] = yy;
        ay[1] = yy;
        ay[0] = yy;
        y = yy;
    }
}

float GUIWindow::GetCurrentY() {
    return y;
}

void GUIList::SetUpArrow(GUIWindow *w) {
    uparrow = w;
}

void GUIList::SetDownArrow(GUIWindow *w) {
    downarrow = w;
}

GUIText::GUIText() {
    type = 8;
}

GUIButton::GUIButton() {
    type = 9;
    tooltip[0] = NULL;
    tooltip[1] = NULL;
    tooltip[2] = NULL;
    tooltip[3] = NULL;
    tooltip[4] = NULL;
    tooltip[5] = NULL;
}

void GUIButton::Process(float dt, int b) {
    if (b == 0) {
        has_focus = 0;
    }
}

GUIList::GUIList() {
    dynamic = NULL;
    wrap = 0;
    current_count = 0;
    type = 10;
    i_selected = -1;
    constrainX = 0;
    constrainY = 0;
    horizontal = 0;
    looping = 0;
    pagescroll = 0;
    skip_dead_buttons = 0;
}

void GUIInput::Set(int type, float v, float dt) {
    if (v != 0.0f) {
        int bit = 1 << type;

        if (press & bit) {
            press_db &= ~bit;
        } else {
            press_db |= bit;
        }
        press |= bit;
        value[type] = v;
        if (repeatRepeat + repeatDelay <= time[type]) {
            time[type] = repeatDelay;
            repeat |= bit;
        } else if (time[type] == 0.0f) {
            repeat |= bit;
        }
        time[type] += dt;
    } else {
        int bit = 1 << type;

        if (press & bit) {
            release |= bit;
        }
        press &= ~bit;
        value[type] = v;
        time[type] = 0.0f;
    }
}

void GuiDataBank::LoadPakFile(int slot) {
    if (slot >= 0 && slot < m_NumPakFiles && m_PakFile[slot].PakHeader == NULL) {
        GuiPackBuffer *pak = &m_PakFile[slot];
        VARIPTR ptr;
        VARIPTR end;

        if (pak->BufferStart.intaddr == 0) {
            pak->BufferStart = *BigBuffer.MemPtr;
        }
        ptr = pak->BufferStart;
        end = pak->BufferEnd;
        if (end.intaddr == 0) {
            end = *BigBuffer.MemEnd;
        }
        pak->PakHeader = NuFilePakLoad(pak->Name, &ptr, end, 0x80);
        if (pak->PakHeader != NULL) {
            if (pak->BufferEnd.intaddr == 0) {
                pak->BufferEnd.intaddr = ptr.intaddr + 0x400;
                BigBuffer.MemPtr->intaddr = ptr.intaddr + 0x400;
            }
            m_PakFile[slot].Loaded = 1;
        }
    }
}

void GuiDataBank::LoadPakFiles() {
    for (int i = 0; i < m_NumPakFiles; i++) {
        if (m_PakFile[i].Permanent != 0 && m_PakFile[i].PakHeader == NULL) {
            LoadPakFile(i);
        }
    }
}

void GuiDataBank::UnloadPakFiles() {
    for (int i = 0; i < m_NumPakFiles; i++) {
        UnloadPakFile(i);
    }
}

int GuiDataBank::LoadImgFromPakFile(char *filename, char *source_pak_file) {
    char name[256];
    char path[256];
    void *addr;
    int size;

    NuStrCpy(name, filename);
    NuStrCat(name, ".pnt");
    NuFileExtConvert(path, name, 0x100);
    for (int i = 0; i < m_NumPakFiles; i++) {
        if (m_PakFile[i].Loaded != 0) {
            int item = NuFilePakGetItem(m_PakFile[i].PakHeader, path);

            if (item != 0 && NuFilePakGetItemInfo(m_PakFile[i].PakHeader, item, &addr, &size) != 0) {
                int tid = NuTexCreateNative((NUTEX *)addr);

                *source_pak_file = (char)i;
                return tid;
            }
        }
    }
    return 0;
}

void GUIMaker::AddDefine(char *name, float value) {
    if (define_count < 100) {
        if (strlen(name) <= 16) {
            strcpy(&define_names[define_count * 16], name);
            define_values[define_count] = value;
            define_count++;
        }
    }
}

float GUIMaker::GetDefine(char *name) {
    for (int i = 0; i < define_count; i++) {
        if (NuStrICmp(name, &define_names[i * 16]) == 0) {
            return define_values[i];
        }
    }
    return 0.0f;
}

char *GUIMaker::AllocString(char *str) {
    char *p = (char *)BigBuffer.MemAlloc(NuStrLen(str) + 1);

    NuStrCpy(p, str);
    return p;
}

void GUIMaker::SetSuppressControls(int val) {
    suppressControls = val;
}

void GUIMaker::RequestBackout(GUINamed *w) {
    m_BackoutRequested = w;
}

void GUIMaker::SetAcceptOverride(int val) {
    m_AcceptOverride = val;
}

void GUIMaker::SetFocus(GUIWindow *w) {
    if (w != NULL) {
        if (w != input_focus[0]) {
            for (int i = 7; i > 0; i--) {
                input_focus[i] = input_focus[i - 1];
            }
            input_focus[0] = w;
        }
    } else {
        for (int i = 0; i < 7; i++) {
            input_focus[i] = input_focus[i + 1];
        }
        input_focus[7] = NULL;
    }
}

GUIWindow *GUIMaker::GetFocus() {
    return input_focus[0];
}

void GUIMaker::PurgeFocus(GUIWindow *w) {
    for (int i = 7; i >= 0; i--) {
        if (input_focus[i] == w) {
            for (int j = i; j < 7; j++) {
                input_focus[j] = input_focus[j + 1];
            }
            input_focus[7] = NULL;
        }
    }
}

static float gui_wide_x_6a7b70;
static float gui_wide_y_6a7b74;
static float gui_phys_w_607bb4 = 1.0f;
static float gui_phys_h_607bb8 = 1.0f;

/* Where the next window goes on a wide screen: 0 stretched, 1 centred, 2 left, 3 right. */
inline void GUIMaker::SetWidescreenMode(int mode) {
    m_CurrentWidescreenMode = mode;
    switch (mode) {
        case 0:
            PhysToVirtualRatioWidth = PhysToVirtualRatioWidth_4_3;
            physicalDisplay.x = gui_wide_x_6a7b70;
            break;
        case 1:
            PhysToVirtualRatioWidth = PhysToVirtualRatioWidth_16_9;
            physicalDisplay.x = gui_wide_x_6a7b70 + PhysToVirtualOffset_16_9;
            break;
        case 2:
            PhysToVirtualRatioWidth = PhysToVirtualRatioWidth_16_9;
            physicalDisplay.x = gui_wide_x_6a7b70;
            break;
        case 3:
            PhysToVirtualRatioWidth = PhysToVirtualRatioWidth_16_9;
            physicalDisplay.x = gui_wide_x_6a7b70 + PhysToVirtualOffset_16_9 * 2.0f;
            break;
    }
}

/* Debug override for the 16:9 offset; never set. */
static float widescreen_offset_override;

void GUIMaker::SetVirtualDisplaySize(float w, float h) {
    virtualDisplay.w = w;
    virtualDisplay.h = h;
    PhysToVirtualRatioWidth_4_3 = (physicalDisplay.w / w);
    PhysToVirtualRatioWidth_16_9 = (physicalDisplay.w / w) * 0.75f;
    PhysToVirtualRatioWidth = PhysToVirtualRatioWidth_4_3;
    PhysToVirtualRatioHeight = physicalDisplay.h / h;
    PhysToVirtualOffset_16_9 = (physicalDisplay.w * 0.25f) * 0.5f;
    if (widescreen_offset_override > 0.0f) {
        PhysToVirtualOffset_16_9 = widescreen_offset_override;
    }
    InverseVirtualWidth = 1.0f / w;
    InverseVirtualHeight = 1.0f / h;
}

void GUIMaker::SetNewPage(GUIWindow *w) {
    for (int i = 0; i < 8; i++) {
        if (newPage[i] == NULL) {
            newPage[i] = w;
            return;
        }
    }
}

void GUIMaker::ActiveWindowAdd(GUIWindow *win) {
    int count = m_ActiveWindowCount;
    int i = 0;
    int pos = -1;

    if (count < 32) {
        if (m_ActiveWindowList[0] == NULL) {
            pos = 0;
        }
        for (; i < m_ActiveWindowCount; i++) {
            GUIWindow *cur = m_ActiveWindowList[i];

            if (cur != NULL) {
                if (cur == win) {
                    return;
                }
                if (pos < 0 && cur->z < win->z) {
                    pos = i;
                }
            }
        }
        if (pos < 0) {
            pos = count;
        }
        for (int j = count - 1; j >= pos; j--) {
            m_ActiveWindowList[j + 1] = m_ActiveWindowList[j];
        }
        m_ActiveWindowList[pos] = win;
        m_ActiveWindowCount++;
    }
}

void GUIMaker::ActiveWindowRemove(GUIWindow *win) {
    int i = 0;

    for (; i < m_ActiveWindowCount; i++) {
        if (m_ActiveWindowList[i] == win) {
            break;
        }
    }
    if (i < m_ActiveWindowCount) {
        for (; i < m_ActiveWindowCount; i++) {
            m_ActiveWindowList[i] = m_ActiveWindowList[i + 1];
        }
        m_ActiveWindowCount--;
    }
}

void GUIMaker::CloseAllWindows(GUIWindow *except) {
    GUIWindow *all[64];
    int n = 0;

    if (m_ActiveWindowCount > 0) {
        for (int i = 0; i < m_ActiveWindowCount; i++) {
            all[i] = m_ActiveWindowList[i];
        }
        n = m_ActiveWindowCount;
    }
    if (m_DeathWindowCount > 0) {
        for (int i = 0; i < m_DeathWindowCount; i++) {
            all[n + i] = m_DeathWindowList[i];
        }
        n += m_DeathWindowCount;
    }
    for (int i = 0; i < n; i++) {
        if (all[i] != except) {
            all[i]->Activate(0);
        }
    }
}

void GUIMaker::CloseAllWindowsImmediately(GUIWindow *except) {
    GUIWindow *CloseList[64];
    int i;
    int count;

    count = 0;
    for (i = 0; i < m_ActiveWindowCount; i++) {
        CloseList[count++] = m_ActiveWindowList[i];
    }
    for (i = 0; i < m_DeathWindowCount; i++) {
        CloseList[count++] = m_DeathWindowList[i];
    }
    for (i = 0; i < count; i++) {
        if (CloseList[i] != except) {
            CloseList[i]->ActivateWithoutAnim(0);
        }
    }
    for (i = 0; i < 8; i++) {
        newPage[i] = NULL;
    }
}

/* The GUI element type names (GUIMaker::GetTypeId's table). */
char *GUIMaker::guiTypeName[22] = {"done",      "action", "font",    "image",       "movie",     "icon",  "style",      "window",
                                   "text",      "button", "list",    "query",       "namedlist", "named", "windowlist", "actionlist",
                                   "querylist", "input",  "display", "interaction", "databank",  NULL};
int use_analogue_stick_in_menus = 1;
float PAD_DEAD_ZONE = 120.0f;

int GUIMaker::GetTypeId(char *name) {
    int i = 0;

    if (guiTypeName[0] != NULL) {
        do {
            if (NuStrICmp(name, guiTypeName[i]) == 0) {
                return i;
            }
            i++;
        } while (guiTypeName[i] != NULL);
    }
    return -1;
}

int GUIMaker::AnyWindowsActive() {
    return m_ActiveWindowCount > 0;
}

GUIWindow *GUIMaker::GetTopmostParent(GUIWindow *w) {
    for (; w != NULL; w = w->parent) {
        if (w->parent == NULL) {
            return w;
        }
    }
    return NULL;
}

int GUIMaker::SetLanguage(int language) {
    if (language == current_language) {
        return 1;
    } else if (language > 19) {
        return 0;
    } else {
        char *file;
        int ok;

        current_language = language;
        file = string_table_files[language].filename;
        ok = 0;
        if (file != NULL) {
            ok = *file != '\0';
        }
        return ok;
    }
}

char *GUIMaker::GetCurrentLanguageString() {
    switch (current_language) {
        case 18:
            return "american";
        case 1:
            return "english";
        case 0:
            return "japanese";
        case 2:
            return "french";
        case 3:
            return "spanish";
        case 4:
            return "german";
        case 5:
            return "italian";
        case 6:
            return "dutch";
        case 7:
            return "portuguese";
        case 15:
            return "norwegian";
        case 17:
            return "finnish";
        case 8:
            return "danish";
        case 11:
            return "polish";
        case 12:
            return "russian";
        case 13:
            return "korean";
    }
    return NULL;
}

void GUIMaker::SetStringTable(int lang, char *fname, char *label, char *language) {
    if (lang <= 19) {
        char *p = (char *)BigBuffer.MemAlloc(NuStrLen(fname) + 1, 1);

        string_table_files[lang].filename = p;
        NuStrCpy(p, fname);
        if (label != NULL) {
            int n = NuStrLen(label) + 1;

            if (n > 1) {
                string_table_files[lang].label = (char *)BigBuffer.MemAllocCall(n, 1, 1);
                NuStrCpy(string_table_files[lang].label, label);
            }
        }
        if (language != NULL) {
            int n = NuStrLen(language) + 1;

            if (n > 1) {
                string_table_files[lang].language = (char *)BigBuffer.MemAllocCall(n, 1, 1);
                NuStrCpy(string_table_files[lang].language, language);
            }
        }
    }
}

void GUIMaker::LoadStrings() {
    char *label = string_table_files[current_language].label;
    char *filename = string_table_files[current_language].filename;
    int isCSV = 0;
    char *language = string_table_files[current_language].language;
    char *c = NuStrRChr(filename, '.');

    if (c != NULL) {
        if (NuStrICmp(c, ".csv") == 0) {
            isCSV = 1;
        }
    }
    NuStringTableSetBank(m_DataBankCurrent);
    if (isCSV) {
        NuStringTableLoadCSV(filename, BigBuffer.MemPtr, *BigBuffer.MemEnd, label, language);
    } else {
        NuStringTableLoadTXT(filename, BigBuffer.MemPtr, *BigBuffer.MemEnd);
    }
}

void GUIMaker::RegisterDataBank(char bank, char *name) {
    NuStrCpy(m_DataBank[bank].name, name);
}

void GUIMaker::RegisterPakFile(char bank, char *name, char perm) {
    int n = m_DataBank[bank].m_NumPakFiles;
    char *buf = (char *)BigBuffer.MemAlloc(NuStrLen(name) + 1);

    m_DataBank->m_PakFile[bank * 73 + n].Name = buf;
    NuStrCpy(m_DataBank->m_PakFile[bank * 73 + n].Name, name);
    m_DataBank->m_PakFile[bank * 73 + n].Permanent = perm;
    m_DataBank->m_PakFile[bank * 73 + n].Loaded = 0;
    m_DataBank->m_PakFile[bank * 73 + n].BufferStart.intaddr = 0;
    m_DataBank->m_PakFile[bank * 73 + n].BufferEnd.intaddr = 0;
    m_DataBank[bank].m_NumPakFiles++;
}

int GUIMaker::PreScanStringW(NUWCHAR *txt, char *dest_code, NUWCHAR *dest_string) {
    NUWCHAR code[66];
    NUWCHAR noncode[514];
    NUWCHAR *wch = txt;
    int code_length = 0;
    int noncode_length = 0;
    int status = 0;
    int found_code = -1;

    while (*wch != 0) {
        if (*wch == '[') {
            if (status < 2) {
                status++;
                goto next;
            }
        } else if (*wch == ']' && status > 0) {
            status--;
            goto next;
        }
        if (status == 2) {
            if (code_length <= 0x40) {
                code[code_length] = *wch;
                code_length++;
                found_code = noncode_length;
            }
        } else if (status == 0 && noncode_length <= 0x200) {
            noncode[noncode_length] = *wch;
            noncode_length++;
        }
    next:
        wch++;
    }
    code[code_length] = 0;
    noncode[noncode_length] = 0;
    if (found_code >= 0) {
        if (dest_code != NULL) {
            NuUnicodeToAscii(dest_code, code);
        }
        if (dest_string != NULL) {
            NuStrCpyW(dest_string, noncode);
        }
        return found_code;
    }
    return -1;
}

int GUIMaker::PreScanString(char *txt, char *dest_code, char *dest_string) {
    char code[68];
    char noncode[516];
    char *ch = txt;
    int code_length = 0;
    int noncode_length = 0;
    int status = 0;
    int found_code = -1;

    while (*ch != '\0') {
        if (*ch == '[') {
            if (status < 2) {
                status++;
                goto next;
            }
        } else if (*ch == ']' && status > 0) {
            status--;
            goto next;
        }
        if (status == 2) {
            if (code_length <= 0x40) {
                code[code_length] = *ch;
                code_length++;
                found_code = noncode_length;
            }
        } else if (status == 0 && noncode_length <= 0x200) {
            noncode[noncode_length] = *ch;
            noncode_length++;
        }
    next:
        ch++;
    }
    code[code_length] = '\0';
    noncode[noncode_length] = '\0';
    if (found_code >= 0) {
        if (dest_code != NULL) {
            NuStrCpy(dest_code, code);
        }
        if (dest_string != NULL) {
            NuStrCpy(dest_string, noncode);
        }
        return found_code;
    }
    return -1;
}

void GUIMaker::DrawSolidBG() {
    int pts[8];
    float uvs[8];

    pts[0] = GuiToScreenX(0.0f);
    pts[1] = GuiToScreenY(0.0f);
    pts[2] = GuiToScreenX(640.0f);
    pts[3] = pts[1];
    pts[4] = pts[0];
    pts[5] = GuiToScreenY(480.0f);
    pts[6] = pts[2];
    pts[7] = pts[5];
    uvs[0] = 0.0f;
    uvs[1] = 0.0f;
    uvs[2] = 1.0f;
    uvs[3] = 0.0f;
    uvs[4] = 0.0f;
    uvs[5] = 1.0f;
    uvs[6] = 1.0f;
    uvs[7] = 1.0f;
    NuRndrTriStrip2di(pts, uvs, 8, solidBGColour, (NUMTL *)editMtl);
}

/* The font maker's script state: the font file, its description and the character list
 * (names after the PS2's). */
static char fntdesc[512];

static char fntfile[256];

static char fntname[256];

static int fntheight;

static int fntbase;

static int fnttrans;

static int fntdescsize;

static void fnName(NUFPAR *fp) {
    NuFParGetWord(fp);
    if (fp->unicode) {
        NuUnicodeToAscii(fntname, (NUWCHAR16 *)fp->wbuff);
        return;
    }
    NuStrCpy(fntname, fp->wbuff);
}

static void fnHeight(NUFPAR *fp) {
    fntheight = NuFParGetInt(fp);
}

static void fnBase(NUFPAR *fp) {
    fntbase = NuFParGetInt(fp);
}

static void fnTrans(NUFPAR *fp) {
    fnttrans = NuFParGetInt(fp);
}

static void fnChars(NUFPAR *fp) {
    NuFParGetWord(fp);
    if (fp->unicode) {
        NuUnicodeToAscii(&fntdesc[fntdescsize], (NUWCHAR16 *)fp->wbuff);
        fntdescsize += NuStrLenW((NUWCHAR *)fp->wbuff);
        return;
    }
    NuStrCpy(&fntdesc[fntdescsize], fp->wbuff);
    fntdescsize += NuStrLen(fp->wbuff);
}

/* The font maker's script commands. */
NUFPCOMJMP font_com[6] = {{"name", fnName}, {"height", fnHeight}, {"base", fnBase}, {"trans", fnTrans}, {"chars", fnChars}, {NULL, NULL}};

void GUIMaker::SetFontFile(char *pName) {
    NuStrNCpy(fntfile, pName, 256);
}

void GUIMaker::SetFontScale(GUIStyle *s, float scalex, float scaley) {
    float sx = (scalex * PhysToVirtualRatioWidth) / 16.0f;
    float sy = (scaley * PhysToVirtualRatioHeight) / 8.0f;

    NuQFntSetScale((NUQFNT *)s->font->qfnt, sx, sy);
}

void CSListHeader::Insert(GUINamed *n, GUINamed *before) {
    if (before != NULL) {
        n->next = before;
        n->prev = before->prev;
        if (before->prev != NULL) {
            before->prev->next = n;
        } else {
            head = n;
        }
        before->prev = n;
    } else {
        n->next = head;
        n->prev = NULL;
        if (head != NULL) {
            head->prev = n;
        }
        if (tail == NULL) {
            tail = n;
        }
        head = n;
    }
    m_count++;
}

// CStack<GUIDisplay,16>::Push
template void CStack<GUIDisplay, 16>::Push(GUIDisplay v);

// CStack<GUIDisplay,16>::Pop
template GUIDisplay CStack<GUIDisplay, 16>::Pop();

void GUINamedList::Clear() {
    GUINamed *p = head;

    while (p != NULL) {
        GUINamed *cur = p;

        p = p->next;
        cur->~GUINamed();
        cur->MemPool->Free(cur);
    }
    m_count = 0;
    head = NULL;
    tail = NULL;
}

GUIFont::GUIFont() {
    type = 2;
    fnt = NULL;
    qfnt = NULL;
    loaded = 0;
    dataset = theGuiMaker->m_DataBankCurrent;
    scale_x = 1.0f;
    scale_y = 1.0f;
}

GUIImage::GUIImage() {
    type = 3;
    mtl = NULL;
    tid = 0;
    alpha = 1;
    loaded = 0;
    refreshed = 0;
    refcount = 0;
    dataset = theGuiMaker->m_DataBankCurrent;
    sourcePakFile = -1;
}

GUIMovie::GUIMovie() {
    type = 4;
    dataset = theGuiMaker->m_DataBankCurrent;
    visible = 0;
    loaded = 0;
    pMemfile = NULL;
    refcount = 0;
    sizeMemfile = 0;
}

GUIIcon::GUIIcon() {
    type = 5;
    h = 0.0f;
    w = 0.0f;
    dv = 0.0f;
    du = 0.0f;
    v = 0.0f;
    u = 0.0f;
    col = 0;
    solid = 0;
}

GUIStyle::GUIStyle() {
    type = 6;
    outlineColour = 0;
}

GUIWindow::GUIWindow() {
    dependency = NULL;
    previous = NULL;
    state = ENABLED;
    type = 7;
    animdir = 0.0f;
    aalpha[0] = 1.0f;
    aalpha[1] = 1.0f;
    aalpha[2] = 1.0f;
    age = 0.0f;
    time = 0.0f;
    z = 0.5f;
    icon = NULL;
    icon_prev = NULL;
    depth = -1;
}

template <class T> T *MemoryPoolAllocator::CreateObject(MemoryPool<T> &Pool, T &Data) {
    T *obj = NULL;
    void *mem = Pool.Alloc();

    if (mem != NULL) {
        obj = new (mem) T(Data);
        obj->MemPool = &Pool;
    }
    return obj;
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

// MemoryPoolAllocator::CreateObject<GUIInteraction>
template GUIInteraction *MemoryPoolAllocator::CreateObject<GUIInteraction>(MemoryPool<GUIInteraction> &Pool, GUIInteraction &Data);

// MemoryPoolAllocator::CreateObject<GUIInteraction>
template GUIInteraction *MemoryPoolAllocator::CreateObject<GUIInteraction>(MemoryPool<GUIInteraction> &Pool);

void GUIWindow::CreateBoltOnInteraction() {
    GUIInteraction *inter = MemoryPoolAllocator::CreateObject(theGuiMaker->m_DataBank[theGuiMaker->m_DataBankCurrent].InteractionPool);

    bolt_on_interaction = inter;
    inter->onEventType[0] = ON_NONE;
    bolt_on_interaction->onEvent[0] = NULL;
    bolt_on_interaction->onEventParam[0] = NULL;
    bolt_on_interaction->onEventType[1] = ON_NONE;
    bolt_on_interaction->onEvent[1] = NULL;
    bolt_on_interaction->onEventParam[1] = NULL;
    bolt_on_interaction->onEventType[2] = ON_NONE;
    bolt_on_interaction->onEvent[2] = NULL;
    bolt_on_interaction->onEventParam[2] = NULL;
}

void GUIWindow::Initialise() {
    for (GUINamed *w = childList.head; w != NULL; w = w->next) {
        w->Initialise();
    }
    if (bolt_on_list != NULL) {
        bolt_on_list->Initialise();
    }
}

GUINamed *GUINamedList::Find(char *name) {
    for (GUINamed *p = head; p != NULL; p = p->next) {
        if (NuStrICmp(name, p->GetName()) == 0) {
            return p;
        }
    }
    return NULL;
}

GUIWindow *GUIWindow::FindChild(char *tname) {
    if (name_gui != NULL && NuStrICmp(name_gui, tname) == 0) {
        return this;
    }
    for (GUINamed *c = childList.head; c != NULL; c = c->next) {
        GUIWindow *found = ((GUIWindow *)c)->FindChild(tname);

        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

int GUIWindow::GetDepthFromParent() {
    if (parent == NULL) {
        return 0;
    }
    if (depth < 0) {
        GUINamed *p = this;

        depth = 0;
        while ((p = p->prev) != NULL) {
            depth++;
        }
    }
    return depth;
}

void GUIWindowList::InsertWindow(GUIWindow *w) {
    for (GUINamed *cur = head; cur != NULL; cur = cur->next) {
        if (w->z < ((GUIWindow *)cur)->z) {
            Insert(w, cur);
            return;
        }
    }
    Append(w);
}

GUIIcon *GUIMaker::FindIcon(char *name) {
    for (int i = 0; i < m_DataBankCount; i++) {
        GuiDataBank *bank = &m_DataBank[i];

        for (GUINamed *n = bank->icons.head; n != NULL; n = n->next) {
            if (NuStrICmp(name, n->GetName()) == 0) {
                return (GUIIcon *)n;
            }
        }
    }
    return m_EmptyIcon;
}

GUIImage *GUIMaker::FindImage(char *name) {
    for (int i = 0; i < m_DataBankCount; i++) {
        GuiDataBank *bank = &m_DataBank[i];

        for (GUINamed *n = bank->images.head; n != NULL; n = n->next) {
            if (NuStrICmp(name, n->GetName()) == 0) {
                return (GUIImage *)n;
            }
        }
    }
    return NULL;
}

GUIMovie *GUIMaker::FindMovie(char *name) {
    for (int i = 0; i < m_DataBankCount; i++) {
        GuiDataBank *bank = &m_DataBank[i];

        for (GUINamed *n = bank->movies.head; n != NULL; n = n->next) {
            if (NuStrICmp(name, n->GetName()) == 0) {
                return (GUIMovie *)n;
            }
        }
    }
    return NULL;
}

GUIFont *GUIMaker::FindFont(char *name) {
    for (int i = 0; i < m_DataBankCount; i++) {
        GuiDataBank *bank = &m_DataBank[i];

        for (GUINamed *n = bank->fonts.head; n != NULL; n = n->next) {
            if (NuStrICmp(name, n->GetName()) == 0) {
                return (GUIFont *)n;
            }
        }
    }
    return NULL;
}

GUIStyle *GUIMaker::FindStyle(char *name) {
    for (int i = 0; i < m_DataBankCount; i++) {
        GuiDataBank *bank = &m_DataBank[i];

        for (GUINamed *n = bank->styles.head; n != NULL; n = n->next) {
            if (NuStrICmp(name, n->GetName()) == 0) {
                return (GUIStyle *)n;
            }
        }
    }
    return NULL;
}

GUIWindow *GUIMaker::FindWindowIncChildren(char *name) {
    for (int i = 0; i < m_DataBankCount; i++) {
        for (GUINamed *w = m_DataBank[i].windows.head; w != NULL; w = w->next) {
            GUIWindow *found = ((GUIWindow *)w)->FindChild(name);

            if (found != NULL) {
                return found;
            }
        }
    }
    return NULL;
}

GUIAction *GUIMaker::FindAction(char *name) {
    GUINamed *a = actions.Find(name);

    if (a == NULL) {
        a = actions.Find("dummy");
    }
    return (GUIAction *)a;
}

GUIQuery *GUIMaker::FindQuery(char *name) {
    GUINamed *q = queries.Find(name);

    if (q == NULL) {
        q = queries.Find("dummy");
    }
    return (GUIQuery *)q;
}

GUIWindow *GUIMaker::FindWindow(char *name, int bIncludeBusyLoading) {
    GUIWindow *found = NULL;

    for (int i = 0; i < m_DataBankCount; i++) {
        if (bIncludeBusyLoading != 0 || m_DataBank[i].m_BusyLoading == 0) {
            GUINamed *w = m_DataBank[i].windows.head;

            for (; w != NULL; w = w->next) {
                if (NuStrICmp(name, w->GetName()) == 0) {
                    goto hit;
                }
            }
            w = NULL;
        hit:
            found = (GUIWindow *)w;
            if (found != NULL) {
                break;
            }
        }
    }
    return found;
}

void GUIWindow::SetState(STATE newState) {
    if (bolt_on_interaction != NULL) {
        for (int i = 0; i < 3; i++) {
            if (bolt_on_interaction->query[i] == NULL) {
                break;
            }
            if (bolt_on_interaction->querytype[i] == Q_STATE) {
                GUIQuery *q = bolt_on_interaction->query[i];

                if (q != NULL) {
                    int result;

                    VARIPTR dest;
                    dest.s32 = &result;
                    q->fn(this, dest, 0);
                    if (result != 0) {
                        if (newState == SELECTED || newState == DSELECTED) {
                            state = SELECTED;
                        } else {
                            state = ENABLED;
                        }
                    } else {
                        if (newState == SELECTED || newState == DSELECTED) {
                            state = DSELECTED;
                        } else {
                            state = DISABLED;
                        }
                    }
                    return;
                }
                break;
            }
        }
    }
    state = newState;
}

void GUIWindow::OnActivate() {
    if (GetQueryForType(Q_ICON, NULL) != NULL) {
        icon = NULL;
        icon_prev = NULL;
    } else if (icon != NULL) {
        GUIImage *img = icon->image;
        GUIMovie *mov;

        if (img != NULL) {
            img->IncRef();
        }
        mov = icon->movie;
        if (mov != NULL) {
            mov->refcount++;
        }
    }
    for (int i = 0; i < 6; i++) {
        if (style[i] != NULL && style[i]->bkgIcon != NULL && style[i]->bkgIcon->image != NULL) {
            style[i]->bkgIcon->image->IncRef();
        }
    }
    OnEvent(ON_ACTIVATE);
}

void GUIWindow::OnDeactivate() {
    if (GetQueryForType(Q_ICON, NULL) != NULL) {
        icon = NULL;
        icon_prev = NULL;
    }
    if (icon != NULL) {
        GUIImage *img = icon->image;
        GUIMovie *mov;

        if (img != NULL) {
            img->refcount--;
        }
        mov = icon->movie;
        if (mov != NULL) {
            mov->refcount--;
        }
    }
    if (icon_prev != NULL && icon_prev != icon) {
        GUIImage *img = icon_prev->image;
        GUIMovie *mov;

        if (img != NULL) {
            img->refcount--;
        }
        mov = icon_prev->movie;
        if (mov != NULL) {
            mov->refcount--;
        }
    }
    icon_prev = icon;
    icon_blend = 0.0f;
    for (int i = 0; i < 6; i++) {
        if (style[i] != NULL && style[i]->bkgIcon != NULL) {
            GUIImage *img = style[i]->bkgIcon->image;
            GUIMovie *mov;

            if (img != NULL) {
                img->refcount--;
            }
            mov = style[i]->bkgIcon->movie;
            if (mov != NULL) {
                mov->refcount--;
            }
        }
    }
    theGuiMaker->PurgeFocus(this);
    theGuiMaker->ActiveWindowRemove(this);
    OnEvent(ON_DEACTIVATE);
}

void GUIWindow::ActivateWithoutAnim(int b) {
    int on_deactivate;

    SetState((STATE)state);
    on_deactivate = 0;
    if (b != 0) {
        time = alen;
        if (!active) {
            OnActivate();
        }
    } else {
        time = 0.0f;
        if (active) {
            active = 0;
            on_deactivate = 1;
        }
    }
    animdir = 0.0f;
    age = 0.01f;
    active = b;
    for (GUINamed *w = childList.head; w != NULL; w = w->next) {
        ((GUIWindow *)w)->ActivateWithoutAnim(b);
    }
    if (on_deactivate) {
        OnDeactivate();
    }
    if (bolt_on_list != NULL) {
        bolt_on_list->ActivateWithoutAnim(b);
    }
}

void GUIWindow::Process(float dt, int b) {
    SetState(state);
    Animate(dt);
    if (icon != NULL) {
        icon->Animate(dt);
    }
    if (style[state] != NULL && style[state]->bkgIcon != NULL) {
        style[state]->bkgIcon->Animate(dt);
    }
    if (b != 0) {
        Update(dt);
    }
    if (bolt_on_list != NULL) {
        bolt_on_list->Process(dt, b);
    } else {
        for (GUINamed *w = childList.head; w != NULL; w = w->next) {
            if (((GUIWindow *)w)->active) {
                ((GUIWindow *)w)->Process(dt, b);
            }
        }
    }
    OnEvent(ON_PROCESS);
    if (bolt_on_button != NULL) {
        bolt_on_button->Process(dt, b);
    }
}

void GUIWindow::Activate(int b) {
    int on_activate;
    int on_closing;

    SetState((STATE)state);
    on_activate = 0;
    on_closing = 0;
    if (0 != b) {
        if (!active) {
            alpha = aalpha[1];
            angle = aangle[1];
            x = ax[1];
            y = ay[1];
            w = aw[1];
            h = ah[1];
        }
        if (!active || animdir < 0.0f) {
            time = 0.0f;
            on_activate = 1;
            active = b;
            if (parent == NULL) {
                theGuiMaker->ActiveWindowAdd(this);
            }
            if (animtype != NONE) {
                if (!(flags & FLAG_NOBLOCKINPUT)) {
                    theGuiMaker->anyWindowsAnimating = 1;
                }
                animdir = 1.0f;
            }
        }
        age = 0.01f;
    } else if (animdir >= 0.0f) {
        if (animtype != NONE) {
            if (!(flags & FLAG_NOBLOCKINPUT)) {
                theGuiMaker->anyWindowsAnimating = 1;
            }
            if (active) {
                if (animdir != -1.0f) {
                    on_closing = 1;
                }
            }
            animdir = -1.0f;
            time = alen;
        } else if (parent == NULL) {
            on_closing = 1;
            ActivateWithoutAnim(0);
        }
    }
    for (GUINamed *c = childList.head; c != NULL; c = c->next) {
        ((GUIWindow *)c)->Activate(b);
    }
    if (on_closing) {
        OnEvent(ON_CLOSING);
    }
    if (on_activate) {
        OnActivate();
    }
    if (bolt_on_list != NULL) {
        bolt_on_list->Activate(b);
    }
}

void GUIFont::Load(int set, VARIPTR *Pntr, VARIPTR *End) {
    if (loaded == 0 && set == dataset) {
        qfnt = NuQFntLoadPtr(filename, NULL, 4, 0, Pntr, End);
        if (fnt != NULL) {
            ((NUFNT *)fnt)->icgap = 1;
            ((void (*)(void *))NuEmptyFolded)(fnt);
            qfnt = NuQFntCreate((NUFNT *)fnt, 4, 0, Pntr, *End);
        }
        if (qfnt != NULL) {
            NuQFntSet((NUQFNT *)qfnt);
            NuQFntSetICGap((NUQFNT *)qfnt, 2.0f);
            NuQFntSetSpaceWidth((NUQFNT *)qfnt, 10.0f);
            loaded = 1;
        }
    }
}

int GUIFont::Unload(int set) {
    if (set == dataset) {
        if (loaded != 0) {
            fnt = NULL;
            qfnt = NULL;
            loaded = 0;
        }
        return 1;
    }
    return 0;
}

int GUIImage::Unload(int set) {
    if (set == dataset) {
        if (loaded) {
            NuMtlDestroy((NUMTL *)mtl);
            mtl = NULL;
            NuTexDestroy(tid);
            tid = 0;
            loaded = 0;
        }
        return 1;
    }
    return 0;
}

int GUIImage::UnloadImageOnly(int set) {
    if (set == dataset) {
        if (loaded) {
            NuTexDestroy(tid);
            tid = 0;
            loaded = 0;
        }
        return 1;
    }
    return 0;
}

/* GUINamedList::Find and GUIMaker::FindQuery as SetQuery has them: expanded in place. */
static __inline GUINamed *FindInList(GUINamedList *list, char *name) {
    for (GUINamed *p = list->head; p != NULL; p = p->next) {
        if (NuStrICmp(name, p->GetName()) == 0) {
            return p;
        }
    }
    return NULL;
}

static GUIQuery *FindQueryInList(GUINamedList *list, char *name) {
    return (GUIQuery *)FindInList(list, name);
}

static __forceinline GUIQuery *FindQueryByName(GUIMaker *maker, char *name) {
    GUIQuery *q = FindQueryInList(&maker->queries, name);

    if (q == NULL) {
        q = FindQueryInList(&maker->queries, "dummy");
    }
    return q;
}

void GUIWindow::SetQuery(char *qname, QUERYTYPE type, int param) {
    int freeslot;

    if (bolt_on_interaction == NULL) {
        CreateBoltOnInteraction();
    }
    freeslot = -1;
    for (int i = 0; i < 3; i++) {
        if (bolt_on_interaction->query[i] == NULL) {
            freeslot = i;
            break;
        }
    }
    NuStrToLower(qname);
    bolt_on_interaction->query[freeslot] = FindQueryByName(theGuiMaker, qname);
    bolt_on_interaction->querytype[freeslot] = type;
    bolt_on_interaction->queryParam[freeslot] = param;
}

GUIWindow *GUIWindow::ContainsPoint(float px, float py, int *depth) {
    for (GUINamed *c = childList.head; c != NULL; c = c->next) {
        GUIWindow *hit = ((GUIWindow *)c)->ContainsPoint(px - x, py - y, depth);

        if (hit != NULL) {
            if (*depth == 0) {
                return hit;
            }
            (*depth)--;
        }
    }
    if (px > x && py > y && x + w > px && y + h > py) {
        if (*depth == 0) {
            return this;
        }
        (*depth)--;
    }
    return NULL;
}

void GUIButton::Draw() {
    if (owner->bolt_on_interaction != NULL) {
        for (int i = 0; i < 3; i++) {
            if (owner->bolt_on_interaction->query[i] == NULL) {
                return;
            }
            if (owner->bolt_on_interaction->querytype[i] == Q_TOOLTIP) {
                GUIQuery *q = owner->bolt_on_interaction->query[i];

                if (q != NULL) {
                    VARIPTR result;
                    result.voidptr = &tooltip[owner->state];

                    q->fn(owner, result, owner->GetDepthFromParent());
                }
                return;
            }
        }
    }
}

GUIWindow *GUIList::GetSelected() {
    if (i_selected >= 0) {
        GUINamed *w = owner->childList.head;

        if (w != NULL) {
            for (int i = 0; i < i_selected; i++) {
                w = w->next;
                if (w == NULL) {
                    return NULL;
                }
            }
            return (GUIWindow *)w;
        }
    }
    return NULL;
}

void GUIList::Initialise() {
    GUIWindow *templ = (GUIWindow *)template_win;

    num_visible_entries = 0;
    if (templ == NULL) {
        templ = (GUIWindow *)owner->childList.head;
        if (templ == NULL) {
            return;
        }
    }
    num_visible_entries_x = (i16)(owner->w / (templ->w + space) + 0.1f);
    if (num_visible_entries_x < 1) {
        num_visible_entries_x = 1;
    }
    num_visible_entries_y = (i16)(owner->h / (templ->h + space) + 0.1f);
    if (num_visible_entries_y < 1) {
        num_visible_entries_y = 1;
    }
    num_visible_entries = num_visible_entries_x * num_visible_entries_y;
}

GUIWindow *GUIList::ContainsPoint(float px, float py, int *depth) {
    float tx = owner->x;
    float ty = owner->y;

    for (GUIWindow *win = (GUIWindow *)owner->childList.head; win != NULL; win = (GUIWindow *)win->next) {
        if (win->ContainsPoint(px - tx, py - ty, depth) != NULL) {
            if (*depth == 0) {
                return win;
            }
            (*depth)--;
        }
        if (horizontal) {
            tx = win->w + space + tx;
        } else {
            ty = win->h + space + ty;
        }
    }
    if (px > owner->x && py > owner->y && owner->x + owner->w > px && owner->y + owner->h > py) {
        if (*depth == 0) {
            return owner;
        }
        (*depth)--;
    }
    return NULL;
}

void GUIList::ClearDynamicEntries() {
    if (dynamic != NULL) {
        while (owner->childList.m_count > 0) {
            GUIWindow *w = (GUIWindow *)owner->childList.tail;

            w->ActivateWithoutAnim(0);
            owner->childList.Remove(w);
            w->~GUIWindow();
            w->MemPool->Free(w);
        }
    }
}

GUIWindow *GUIList::SelectNextValidEntry(GUIWindow *cur_sel) {
    int found = 0;
    int count;
    int wraps = 0;
    GUIWindow *w = cur_sel;

    count = pagescroll ? num_visible_entries_y : 1;
    if (horizontal) {
        count = pagescroll ? num_visible_entries_x : 1;
    }
    if (cur_sel != NULL) {
        do {
            if (count <= 0 && found) {
                break;
            }
            w = (GUIWindow *)w->next;
            if (w == NULL) {
                if (looping) {
                    w = (GUIWindow *)owner->childList.head;
                } else {
                    found = 1;
                }
                if (wraps > 1) {
                    found = 1;
                }
                wraps++;
                if (w == NULL) {
                    break;
                }
            }
            count--;
            if (!skip_dead_buttons || w->state == 0 || w->state == 1 || (int)w->state == 5 || (int)w->state == 4) {
                found = 1;
            }
        } while (w != NULL);
    }
    return w;
}

GUIWindow *GUIList::SelectPrevValidEntry(GUIWindow *cur_sel) {
    int found = 0;
    int count;
    int wraps = 0;
    GUIWindow *w = cur_sel;

    count = pagescroll ? num_visible_entries_y : 1;
    if (horizontal) {
        count = pagescroll ? num_visible_entries_x : 1;
    }
    if (cur_sel != NULL) {
        do {
            if (count <= 0 && found) {
                break;
            }
            w = (GUIWindow *)w->prev;
            if (w == NULL) {
                if (looping) {
                    w = (GUIWindow *)owner->childList.tail;
                } else {
                    found = 1;
                }
                if (wraps > 1) {
                    found = 1;
                }
                wraps++;
                if (w == NULL) {
                    break;
                }
            }
            count--;
            if (!skip_dead_buttons || w->state == 0 || w->state == 1 || (int)w->state == 5 || (int)w->state == 4) {
                found = 1;
            }
        } while (w != NULL);
    }
    return w;
}

void GUIList::SetSelected(int index) {
    GUINamed *w;

    i_selected = index;
    w = owner->childList.head;
    for (int i = 0; i < index; i++) {
        if (w == NULL) {
            return;
        }
        w = w->next;
    }
    SetSelected((GUIWindow *)w);
}

void GUIList::SetSelectedInline(int index) {
    GUINamed *w;

    i_selected = index;
    w = owner->childList.head;
    for (int i = 0; i < index; i++) {
        if (w == NULL) {
            return;
        }
        w = w->next;
    }
    SetSelected((GUIWindow *)w);
}

// MemoryPoolAllocator::CreateObject<GUIAction>
template GUIAction *MemoryPoolAllocator::CreateObject<GUIAction>(MemoryPool<GUIAction> &Pool);

/* The linker folded this with CreateObject<GUIAction> (same code). */
template GUIQuery *MemoryPoolAllocator::CreateObject<GUIQuery>(MemoryPool<GUIQuery> &Pool);

void GUIActionList::NewAction(char *name, GUIACTIONFN *fn) {
    GUIAction *a = MemoryPoolAllocator::CreateObject(theGuiMaker->m_DataBank->ActionPool);

    a->SetName(name);
    a->fn = fn;
    Append(a);
}

void GUIQueryList::NewQuery(char *name, GUIQUERYFN *fn) {
    GUIQuery *q = MemoryPoolAllocator::CreateObject(theGuiMaker->m_DataBank->QueryPool);

    q->SetName(name);
    q->fn = fn;
    Append(q);
}

GUIWindow::GUIWindow(GUIWindow &src) : GUINamed(src) {
    int i;

    for (i = 0; i < 6; i++) {
        style[i] = src.style[i];
    }
    childList.Clear();
    parent = NULL;
    dependency = src.dependency;
    previous = NULL;
    active = 0;
    flags = src.flags;
    state = src.state;
    x = src.x;
    y = src.y;
    w = src.w;
    h = src.h;
    z = src.z;
    alpha = src.alpha;
    bolt_on_interaction = NULL;
    bolt_on_text = NULL;
    bolt_on_button = NULL;
    bolt_on_list = NULL;
    pivx = src.pivx;
    pivy = src.pivy;
    angle = src.angle;
    animtype = src.animtype;
    animdir = src.animdir;
    for (i = 0; i < 3; i++) {
        aangle[i] = src.aangle[i];
        ax[i] = src.ax[i];
        ay[i] = src.ay[i];
        aw[i] = src.aw[i];
        ah[i] = src.ah[i];
        aalpha[i] = src.aalpha[i];
    }
    alen = src.alen;
    time = src.time;
    age = src.age;
    timeout = src.timeout;
    icon = src.icon;
    icon_prev = src.icon_prev;
    icon_blend = src.icon_blend;
}

/* The copy constructors are the compiler's (member-wise, a bit field at a time). */
// GUIList::GUIList

// GUIText::GUIText

// GUIButton::GUIButton

// ??0GUIInteraction@@QAE@ABV0@@Z

// MemoryPoolAllocator::CreateObject<GUIWindow>
template GUIWindow *MemoryPoolAllocator::CreateObject<GUIWindow>(MemoryPool<GUIWindow> &Pool, GUIWindow &Data);

// MemoryPoolAllocator::CreateObject<GUIList>
template GUIList *MemoryPoolAllocator::CreateObject<GUIList>(MemoryPool<GUIList> &Pool, GUIList &Data);

// MemoryPoolAllocator::CreateObject<GUIText>
template GUIText *MemoryPoolAllocator::CreateObject<GUIText>(MemoryPool<GUIText> &Pool, GUIText &Data);

// MemoryPoolAllocator::CreateObject<GUIButton>
template GUIButton *MemoryPoolAllocator::CreateObject<GUIButton>(MemoryPool<GUIButton> &Pool, GUIButton &Data);

GuiDataBank::GuiDataBank() {
    NamedListPool.Setup(&BigBuffer);
    NamedPool.Setup(&BigBuffer);
    FontPool.Setup(&BigBuffer);
    ImagePool.Setup(&BigBuffer);
    MoviePool.Setup(&BigBuffer);
    IconPool.Setup(&BigBuffer);
    StylePool.Setup(&BigBuffer);
    WindowListPool.Setup(&BigBuffer);
    WindowPool.Setup(&BigBuffer);
    TextPool.Setup(&BigBuffer);
    ButtonPool.Setup(&BigBuffer);
    ListPool.Setup(&BigBuffer);
    ActionListPool.Setup(&BigBuffer);
    ActionPool.Setup(&BigBuffer);
    QueryListPool.Setup(&BigBuffer);
    QueryPool.Setup(&BigBuffer);
    InputPool.Setup(&BigBuffer);
    DisplayPool.Setup(&BigBuffer);
    InteractionPool.Setup(&BigBuffer);
}

GuiDataBank *GUIMaker::InitDataBanks(GuiMemBuf *mem, int NumDataBanks) {
    GuiDataBank *banks = (GuiDataBank *)mem->MemAlloc(NumDataBanks * sizeof(GuiDataBank));

    if (banks != NULL && NumDataBanks > 0) {
        GuiDataBank *p = banks;
        int i = NumDataBanks;

        do {
            new (p) GuiDataBank;
            p++;
        } while (--i != 0);
    }
    return banks;
}

int GUIMaker::ActivateWindow(char *name, int b) {
    GUIWindow *w = FindWindow(name, 0);

    if (w != NULL) {
        w->Activate(b);
        return 1;
    }
    return 0;
}

void GUIMaker::FlashScreen() {
    GUIWindow *w = FindWindow("flash", 0);

    if (w != NULL) {
        w->Activate(1);
    }
    m_FlashTimer = 0.3f;
}

void GUIList::Process(float dt, int b) {
    int i;

    owner->Animate(dt);
    if (i_selected < 0) {
        SetSelected((GUIWindow *)owner->childList.head);
    }
    if (owner->active) {
        CreateDynamicEntries();
    }
    if (b != 0) {
        Update(dt);
    }
    i = 0;
    for (GUIWindow *w = (GUIWindow *)owner->childList.head; w != NULL; w = (GUIWindow *)w->next) {
        if (w->active) {
            if (w->bolt_on_button != NULL) {
                w->Process(dt, i == i_selected);
            } else {
                w->Process(dt, b);
            }
        }
        i++;
    }
}

void GUIList::Activate(int b) {
    if (b != 0) {
        CreateDynamicEntries();

        GUIWindow *w = GetSelectedInline();

        if (w == NULL) {
            w = (GUIWindow *)owner->childList.head;
        }
        if (w != NULL && w->bolt_on_button != NULL) {
            w->bolt_on_button->has_focus = 0;
        }
        SetSelected(w);
    }
}

void GUIList::ActivateWithoutAnim(int b) {
    if (b != 0) {
        CreateDynamicEntries();
    } else {
        ClearDynamicEntries();

        GUIWindow *w = GetSelectedInline();

        if (w != NULL && w->bolt_on_button != NULL) {
            w->bolt_on_button->has_focus = 0;
        }
    }
}

GUIWindow *GUIMaker::CloneWindow(GUIWindow *template_window) {
    GUIWindow *w = NULL;
    GUIWindow *newch;
    int abort = 0;

    if (template_window == NULL) {
        return NULL;
    }
    if (template_window->type == 7) {
        w = MemoryPoolAllocator::CreateObject(theGuiMaker->m_DataBank[theGuiMaker->m_DataBankCurrent].WindowPool, *template_window);
        if (w == NULL) {
            return NULL;
        }
        if (template_window->bolt_on_list != NULL) {
            w->bolt_on_list = MemoryPoolAllocator::CreateObject(theGuiMaker->m_DataBank[theGuiMaker->m_DataBankCurrent].ListPool,
                                                                *template_window->bolt_on_list);
            if (w->bolt_on_list != NULL) {
                w->bolt_on_list->owner = w;
            } else {
                abort = 1;
            }
        }
        if (template_window->bolt_on_text != NULL) {
            w->bolt_on_text = MemoryPoolAllocator::CreateObject(theGuiMaker->m_DataBank[theGuiMaker->m_DataBankCurrent].TextPool,
                                                                *template_window->bolt_on_text);
            if (w->bolt_on_text != NULL) {
                w->bolt_on_text->owner = w;
            } else {
                abort = 1;
            }
        }
        if (template_window->bolt_on_button != NULL) {
            w->bolt_on_button = MemoryPoolAllocator::CreateObject(theGuiMaker->m_DataBank[theGuiMaker->m_DataBankCurrent].ButtonPool,
                                                                  *template_window->bolt_on_button);
            if (w->bolt_on_button != NULL) {
                w->bolt_on_button->owner = w;
            } else {
                abort = 1;
            }
        }
        if (template_window->bolt_on_interaction != NULL) {
            w->bolt_on_interaction = MemoryPoolAllocator::CreateObject(
                theGuiMaker->m_DataBank[theGuiMaker->m_DataBankCurrent].InteractionPool, *template_window->bolt_on_interaction);
            if (w->bolt_on_interaction == NULL) {
                abort = 1;
            }
        }
        GUIWindow *link = (GUIWindow *)template_window->childList.head;

        if (link != NULL) {
            /* The original never advances `link`: it clones the first child until the pools run dry. */
            while (link != NULL) {
                newch = CloneWindow(link);
                if (newch == NULL) {
                    break;
                }
                newch->parent = w;
                w->childList.Append(newch);
            }
            if (link == NULL && !abort) {
                goto done;
            }
        } else if (!abort) {
            goto done;
        }
        DestroyWindow(w);
        w = NULL;
    }
done:
    w->depth = -1;
    return w;
}

void GUIList::CreateDynamicEntries() {
    if (dynamic != NULL) {
        current_count = 0;
        VARIPTR dest;
        dest.s32 = &current_count;
        dynamic->fn(owner, dest, 0);
        if (current_count < owner->childList.m_count) {
            while (current_count < owner->childList.m_count) {
                GUIWindow *w = (GUIWindow *)owner->childList.tail;

                w->ActivateWithoutAnim(0);
                owner->childList.Remove(w);
                w->~GUIWindow();
                w->MemPool->Free(w);
            }
            for (GUIWindow *w = (GUIWindow *)owner->childList.head; w != NULL; w = (GUIWindow *)w->next) {
                w->SetState((STATE)1);
            }
            SetSelectedInline(0);
        }
        int have = owner->childList.m_count;
        GUIWindow *tw = template_win;

        if (current_count - have > 0) {
            if (tw != NULL) {
                int kind;

                switch (tw->type) {
                    case 7:
                        kind = 0;
                        break;
                    case 8:
                        kind = 1;
                        break;
                    case 9:
                        kind = 2;
                        break;
                }
            }
        }
        while (template_win != NULL && current_count > owner->childList.m_count) {
            GUIWindow *c = theGuiMaker->CloneWindow(template_win);

            if (c == NULL) {
                break;
            }
            owner->childList.Append(c);
            c->parent = owner;
            c->Activate(1);
        }
    }
}

void GUIList::SetSelected(GUIWindow *w) {
    int i;

    if (w != NULL) {
        if ((int)w->state != 2) {
            if ((int)w->state == 4 || (int)w->state == 5) {
                w->SetState((STATE)5);
            } else {
                w->SetState((STATE)1);
            }
        }
        if ((int)w->state != 1 && (int)w->state != 5 && skip_dead_buttons) {
            w = SelectNextValidEntry(w);
        }
        if (w != NULL) {
            i_selected = w->GetDepthFromParent();
        } else {
            i_selected = 0;
        }
    }
    for (GUIWindow *c = (GUIWindow *)owner->childList.head; c != NULL; c = (GUIWindow *)c->next) {
        if (c != w) {
            if ((int)c->state != 2) {
                if ((int)c->state == 4 || (int)c->state == 5) {
                    c->SetState((STATE)4);
                } else {
                    c->SetState((STATE)0);
                }
            }
        }
    }
    if (i_selected >= 0) {
        if (pagescroll || i_selected < current_topmost) {
            current_topmost = i_selected;
        } else if (i_selected >= current_topmost + num_visible_entries) {
            current_topmost = i_selected - num_visible_entries + 1;
        }
        if (downarrow != NULL) {
            GUINamed *t = owner->childList.head;

            for (i = 0; i < num_visible_entries + current_topmost - 1; i++) {
                if (t == NULL) {
                    break;
                }
                t = t->next;
            }
            if (t == NULL) {
                t = w;
            }

            GUIWindow *r = SelectNextValidEntry((GUIWindow *)t);

            if (r != w && r != NULL) {
                downarrow->aalpha[0] = 1.0f;
            } else {
                downarrow->aalpha[0] = 0.0f;
            }
        }
        if (uparrow != NULL) {
            GUINamed *t = owner->childList.head;

            for (i = 0; i < current_topmost; i++) {
                if (t == NULL) {
                    break;
                }
                t = t->next;
            }
            if (t == NULL) {
                t = w;
            }

            GUIWindow *r = SelectPrevValidEntry((GUIWindow *)t);

            if (r != w && r != NULL) {
                uparrow->aalpha[0] = 1.0f;
            } else {
                uparrow->aalpha[0] = 0.0f;
            }
        }
    }
}

void GUIMaker::DestroyWindow(GUIWindow *win) {
    ActiveWindowRemove(win);
    for (int i = 0; i < m_DataBankCount; i++) {
        for (GUINamed *link = m_DataBank[i].windows.head; link != NULL; link = link->next) {
            if (link == win) {
                m_DataBank[i].windows.Remove(win);
            }
        }
    }
    win->~GUIWindow();
    win->MemPool->Free(win);
}

void GUIMaker::Backout(GUIWindow *caller, int count) {
    GUIWindow *top = GetTopmostParent(caller);
    GUIWindow *prev = top->previous;
    if (prev != NULL) {
        if (count > 1 && count < 6) {
            do {
                GUIWindow *pp = prev->previous;

                count--;
                if (pp == NULL) {
                    break;
                }
                prev = pp;
            } while (count > 1);
        }
        m_Backing_Out = 1;
        top->Activate(0);
        for (int i = 0; i < 8; i++) {
            if (newPage[i] == NULL) {
                newPage[i] = prev;
                break;
            }
        }
    }
    top->OnEvent(ON_BACKOUT);
}

void GUIMaker::UnloadDataSet(int set) {
    m_DataBank[set].UnloadPakFiles();
    m_DataBank[set].Clear();
    m_DataBank[set].Clear();
    m_DataBank[set].m_NumPakFiles = 0;
    NuStringTableSetBank(set);
    NuStringTableUnload();
}

void GUIWindowList::Initialise() {
    for (GUINamed *n = head; n != NULL; n = n->next) {
        n->Initialise();
    }
    for (int i = 0; i < m_count; i++) {
        GUIWindow *w = (GUIWindow *)head;

        while (w != NULL) {
            GUIWindow *next = (GUIWindow *)w->next;

            if (next == NULL) {
                break;
            }
            if (w->z < next->z) {
                Remove(w);
                w->prev = next;
                w->next = next->next;
                if (next->next != NULL) {
                    next->next->prev = w;
                    next->next = w;
                    m_count++;
                } else {
                    tail = w;
                    next->next = w;
                    m_count++;
                }
            } else {
                w = next;
            }
        }
    }
}

void GuiDataBank::Clear() {
    fonts.Clear();
    images.Clear();
    movies.Clear();
    icons.Clear();
    styles.Clear();
    windows.Clear();
    NamedListPool.Reset();
    NamedPool.Reset();
    WindowListPool.Reset();
    ActionListPool.Reset();
    ActionPool.Reset();
    FontPool.Reset();
    ImagePool.Reset();
    MoviePool.Reset();
    IconPool.Reset();
    StylePool.Reset();
    WindowPool.Reset();
    InteractionPool.Reset();
    TextPool.Reset();
    ButtonPool.Reset();
    ListPool.Reset();
    QueryListPool.Reset();
    QueryPool.Reset();
    InputPool.Reset();
    DisplayPool.Reset();
}

void GuiDataBank::Initialise() {
    for (GUINamed *n = fonts.head; n != NULL; n = n->next) {
        n->Initialise();
    }
    for (GUINamed *n = images.head; n != NULL; n = n->next) {
        n->Initialise();
    }
    for (GUINamed *n = movies.head; n != NULL; n = n->next) {
        n->Initialise();
    }
    for (GUINamed *n = icons.head; n != NULL; n = n->next) {
        n->Initialise();
    }
    for (GUINamed *n = styles.head; n != NULL; n = n->next) {
        n->Initialise();
    }
    windows.Initialise();
    m_BusyLoading = 0;
}

void GUIMaker::Initialise() {
    for (int i = 0; i < m_DataBankCount; i++) {
        m_DataBank[i].Initialise();
    }
    NuQFntSetCoordinateSystem(NUQFNT_CSMODE_NORMALISED);
    initialised = 1;
    stop_sfx = 1;
}

void GUIMaker::LoadDataSet(int set, VARIPTR *Pntr, VARIPTR *End, char *filename) {
    GUINamed *n;

    m_DataBankCurrent = set;
    m_DataBank[set].m_BusyLoading = 1;
    NuMtlSetCurrentRenderPlane(0);
    CurrentBank().Clear();
    if (filename == NULL) {
        filename = CurrentBank().name;
    }
    if (filename != NULL) {
        if (LoadScript(filename)) {
            Initialise();
            DataSetLoaded(m_DataBankCurrent);
        }
    }
    n = CurrentBank().fonts.head;
    while (n != NULL) {
        n->Load(set, Pntr, End);
        n = n->next;
    }
    CurrentBank().LoadPakFiles();
    for (n = CurrentBank().images.head; n != NULL; n = n->next) {
        n->Load(set, Pntr, End);
    }
    for (n = CurrentBank().movies.head; n != NULL; n = n->next) {
        n->Load(set, Pntr, End);
    }
    for (n = CurrentBank().icons.head; n != NULL; n = n->next) {
        n->Initialise();
    }
    m_EmptyIcon = FindIcon("Empty");
    if (m_EmptyIcon != NULL) {
        m_EmptyIcon = FindIcon("Invis");
    }
    CurrentBank().m_BusyLoading = 0;
}

float GUIWindow::GetAbsoluteY() {
    float sy = 0.0f;

    for (GUIWindow *p = this; p != NULL; p = p->parent) {
        GUIWindow *par = p->parent;

        if (par != NULL && par->type == 10) {
            /* Never taken: a window's parent is a type 7 window. The code reads the list's fields. */
            GUIList *list = (GUIList *)par;

            if (p->depth < 0) {
                GUINamed *n = p;

                p->depth = 0;
                while ((n = n->prev) != NULL) {
                    p->depth++;
                }
            }
            sy += (p->h + list->space) * (float)(p->depth - list->current_topmost);
        }
        sy += p->y;
    }
    return sy;
}

void GUIMaker::Clear() {
    for (int i = 0; i < m_DataBankCount; i++) {
        m_DataBank[i].Clear();
        m_DataBank[i].m_NumPakFiles = 0;
        NuStringTableSetBank(i);
        NuStringTableUnload();
    }
    currentDisplay.ix = 0;
    clear_requested = 0;
    initialised = 0;
    for (int i = 0; i < 8; i++) {
        newPage[i] = NULL;
    }
    m_ActiveWindowCount = 0;
    activewindows.Clear();
}

int GUIWindow::IsAnimating() {
    GUIWindow *w = this;

    if (!w->active) {
        return 0;
    }
    for (;;) {
        if (w->animdir > 0.0f) {
            if (w->time < w->alen) {
                w = w->parent;
                if (w == NULL) {
                    return 1;
                }
            } else {
                return 0;
            }
        } else if (w->animdir < 0.0f) {
            if (w->time > 0.0f) {
                w = w->parent;
                if (w == NULL) {
                    return 1;
                }
            } else {
                return 0;
            }
        } else {
            w = w->parent;
            if (w == NULL) {
                return 0;
            }
        }
        if (!w->active) {
            return 0;
        }
    }
}

void GUIButton::Update(float dt) {
    GUIWindow *o;
    int handled;
    int i;

    theGuiMaker->m_Tooltip = (u16 *)tooltip[owner->state];
    if (theGuiMaker->input_focus[0] != NULL) {
        GUIWindow *w;

        /* Walks up from the button itself (the original does, reading past it). */
        w = (GUIWindow *)this;
        while (w != NULL) {
            if (w == theGuiMaker->input_focus[0]) {
                goto focused;
            }
            w = w->parent;
        }
        return;
    }
focused:
    if (has_focus == 0) {
        if ((int)owner->state == 4 || (int)owner->state == 5) {
            owner->SetState((STATE)5);
        } else {
            owner->SetState((STATE)1);
        }
        owner->OnEvent(ON_SELECTED);
        has_focus = 1;
    }
    o = owner;
    if (o->IsAnimating()) {
        return;
    }
    handled = 0;
    if (theGuiMaker->input.Press_DB(ACCEPT) != 0.0f) {
        if ((int)o->state != 1 && (int)o->state != 5) {
            if (theGuiMaker->stop_sfx) {
                PlaySfx("SFX_MENUNOENTRY", NULL);
            }
            owner->OnEvent((EVENTTYPE)11);
        } else {
            for (i = 0; i < 3; i++) {
                if (action[i] != NULL) {
                    action[i]->fn(owner, params[i]);
                    handled = 1;
                }
            }
            if (handled == 0) {
                if (slider_stepsize > 0 && theGuiMaker->stop_sfx) {
                    PlaySfx("SFX_MENUNOENTRY", NULL);
                }
            } else {
                if (theGuiMaker->stop_sfx) {
                    PlaySfx("SFX_MENUSELECT", NULL);
                }
            }
        }
    }
    if (theGuiMaker->input.Press_DB(CANCEL) != 0.0f) {
        theGuiMaker->m_BackoutCaller = owner;

        GUIWindow *top = theGuiMaker->GetTopmostParent(owner);
        if (top->previous != NULL && theGuiMaker->stop_sfx) {
            PlaySfx("SFX_MENUBACK", NULL);
        }
    }
    if (theGuiMaker->input.Press_DB(INFO) != 0.0f) {
        owner->OnEvent(ON_INFO);
    }
    if (slider_stepsize > 0 && owner->state == SELECTED) {
        if (theGuiMaker->input.Repeat(AX) > 0.0f) {
            if (theGuiMaker->input.Press(SHIFT) != 0.0f) {
                slider_value += slider_stepsize * 10;
            } else {
                slider_value += slider_stepsize;
            }
            if (slider_value > slider_max) {
                slider_value = slider_max;
                return;
            }
            if (theGuiMaker->stop_sfx) {
                PlaySfx("SFX_MENUMOVE", NULL);
            }
        } else if (theGuiMaker->input.Repeat(AX) < 0.0f) {
            if (theGuiMaker->input.Press(SHIFT) != 0.0f) {
                slider_value -= slider_stepsize * 10;
            } else {
                slider_value -= slider_stepsize;
            }
            if (slider_value < slider_min) {
                slider_value = slider_min;
                return;
            }
            if (theGuiMaker->stop_sfx) {
                PlaySfx("SFX_MENUMOVE", NULL);
            }
        }
    }
}

void GUIList::Update(float dt) {
    GUINamed *sel;
    int jump;
    GUIWindow *newsel;
    int axisA;
    int axisB;

    if (theGuiMaker->input_focus[0] != NULL) {
        GUIWindow *w;

        /* Walks up from the list itself (the original does, reading past it). */
        w = (GUIWindow *)this;
        if (w == NULL) {
            return;
        }
        do {
            if (w == theGuiMaker->input_focus[0]) {
                goto focused;
            }
            w = w->parent;
        } while (w != NULL);
        return;
    }
focused:
    newsel = NULL;
    if (i_selected < 0) {
        return;
    }
    sel = owner->childList.head;
    if (sel != NULL) {
        int i = 0;
        while (i < i_selected) {
            sel = sel->next;
            if (sel == NULL) {
                return;
            }
            i++;
        }
        theGuiMaker->m_CurSelInList = ((GUIWindow *)sel)->GetDepthFromParent();
        for (GUIWindow *p = ((GUIWindow *)sel)->parent; p != NULL; p = p->parent) {
            theGuiMaker->m_CurSelWindow = ((GUIWindow *)sel)->parent;
        }
        axisA = 1;
        axisB = 0;
        jump = num_visible_entries_x > 1 ? num_visible_entries_y : 1;
        if (horizontal) {
            axisA = 0;
            axisB = 1;
            jump = num_visible_entries_y > 1 ? num_visible_entries_x : 0;
        }
        if (jump == 1) {
            jump = 0;
        }
        if (theGuiMaker->input.Repeat(axisA) > 0.0f) {
            newsel = SelectNextValidEntry((GUIWindow *)sel);
        } else if (theGuiMaker->input.Repeat(axisA) < 0.0f) {
            newsel = SelectPrevValidEntry((GUIWindow *)sel);
        }
        if (theGuiMaker->input.Repeat(axisB) > 0.0f) {
            newsel = (GUIWindow *)sel;
            while (0 < jump) {
                newsel = (GUIWindow *)newsel->next;
                jump--;
                if (newsel != NULL) {
                    continue;
                }
                return;
            }
        } else if (theGuiMaker->input.Repeat(axisB) < 0.0f) {
            newsel = (GUIWindow *)sel;
            while (jump > 0) {
                newsel = (GUIWindow *)newsel->prev;
                jump--;
                if (newsel != NULL) {
                    continue;
                }
                return;
            }
        }
        if (newsel != NULL && newsel != (GUIWindow *)sel) {
            if (newsel->bolt_on_button != NULL && theGuiMaker->stop_sfx) {
                PlaySfx("SFX_MENUMOVE", NULL);
            }
            SetSelected(newsel);
        }
    }
}

void GUIMaker::ProcessInput(float dt) {
    unsigned int cancel;
    unsigned int accept;
    GUIInput *in;
    unsigned int over;

    if (!suppressControls && m_BackoutRequested == NULL) {
        if (gui_input_blocked_65251c != 0 || gui_input_blocked_6a7b78 != 0 || anyWindowsAnimating) {
            input.Clear();
            return;
        }
        in = &input;
        in->release = 0;
        in->repeat = 0;
        accept = 0x40;
        cancel = 0x10;
        if (theGuiMaker->button_config == 1) {
            accept = 0x20;
            cancel = 0x40;
        }
        over = m_AcceptOverride;
        if (over != 0) {
            accept = over;
            m_AcceptOverride = 0;
        }
        if ((jpad[0]->paddata_db & accept) != 0) {
            in->Set(ACCEPT, 1.0f, dt);
        } else {
            in->Set(ACCEPT, 0.0f, dt);
            if ((jpad[0]->paddata & cancel) != 0) {
                in->Set(CANCEL, 1.0f, dt);
            } else {
                in->Set(CANCEL, 0.0f, dt);
                if ((jpad[0]->paddata_db & 0x80) != 0) {
                    in->Set(INFO, 1.0f, dt);
                } else {
                    in->Set(INFO, 0.0f, dt);
                }
            }
        }
        if ((jpad[0]->paddata & 0xf) != 0) {
            in->Set(SHIFT, 1.0f, dt);
        } else {
            in->Set(SHIFT, 0.0f, dt);
        }
        if ((jpad[0]->paddata & 0x8000) != 0) {
            in->Set(AX, -1.0f, dt);
        } else if ((jpad[0]->paddata & 0x2000) != 0) {
            in->Set(AX, 1.0f, dt);
        } else {
            in->Set(AX, 0.0f, dt);
        }
        if ((jpad[0]->paddata & 0x1000) != 0) {
            in->Set(AY, -1.0f, dt);
        } else if ((jpad[0]->paddata & 0x4000) != 0) {
            in->Set(AY, 1.0f, dt);
        } else {
            in->Set(AY, 0.0f, dt);
        }
    } else {
        input.press = 0;
        input.press_db = 0;
        if ((int)m_BackoutRequested > 0) {
            m_BackoutRequested = (GUINamed *)((int)m_BackoutRequested - 1);
        }
    }
}

void GUIMaker::Process(float dt) {
    int i;
    int n;

    if (!exit) {
        if (m_FlashTimer > 0.0f) {
            m_FlashTimer -= dt;
        } else {
            m_FlashTimer = 0.0f;
        }
        if (editor_launched) {
            editor_launched = 0;
            gui_input_blocked_65251c = 1;
            theGuiMaker->render_gui = 0;
        }
        if (!anyWindowsAnimating) {
            m_Backing_Out = 0;
        }
        if (gui_input_blocked_65251c != 0) {
            input.Clear();
        } else {
            ProcessInput(dt);
        }
        anyWindowsAnimatingLastFrame = anyWindowsAnimating;
        anyWindowsAnimating = 0;
        if (m_SpecialEffectWin != NULL) {
            float t = m_SpecialEffectTime - dt;

            m_SpecialEffectTime = t;
            if (t <= 0.0f) {
                m_SpecialEffectWin = NULL;
                m_SpecialEffectTime = 0.0f;
            }
        }
        for (i = 0; i < m_DataBankCount; i++) {
            GuiDataBank *bank = m_DataBank + i;
            for (GUINamed *m = bank->movies.head; m != NULL; m = m->next) {
                m->Process(dt, 1);
            }
        }
        n = m_ActiveWindowCount;
        if (n > 32) {
            n = 32;
        }
        for (i = n - 1; i >= 0; i--) {
            if (m_ActiveWindowList[i] != NULL) {
                m_ActiveWindowList[i]->Process(dt, 1);
            }
        }
        if (m_BackoutCaller != NULL) {
            GUIWindow *top = GetTopmostParent(m_BackoutCaller);
            GUIWindow *prev = top->previous;

            if (prev != NULL) {
                m_Backing_Out = 1;
                top->Activate(0);
                for (i = 0; i < 8; i++) {
                    if (newPage[i] == NULL) {
                        newPage[i] = prev;
                        break;
                    }
                }
            }
            top->OnEvent(ON_BACKOUT);
            m_BackoutCaller = NULL;
        }
        if (clear_requested) {
            Clear();
        }
        for (i = 0; i < 8; i++) {
            if (newPage[i] != NULL) {
                newPage[i]->Activate(1);
                newPage[i] = NULL;
            }
        }
        for (i = m_DeathWindowCount - 1; i >= 0; i--) {
            if (m_DeathWindowList[i] != NULL) {
                DestroyWindow(m_DeathWindowList[i]);
                m_DeathWindowList[i] = NULL;
            }
        }
        m_DeathWindowCount = 0;
    }
}

void GUIWindow::Animate(float dt) {
    float t;
    int start;
    int end;

    age = dt + age;
    if (timeout > 0.0f && age > timeout && animdir >= 0.0f) {
        Activate(0);
    }
    if (animdir > 0.0f && dependency != NULL && !dependency->FinishedAnimating()) {
        dt = 0.0f;
    }
    if (icon != icon_prev && icon != NULL && icon->image != NULL && icon->image->loaded) {
        if (alen <= 0.0f) {
            icon_blend = 1.0f;
        } else {
            icon_blend = (dt / alen) + icon_blend;
        }
    }
    dt = dt * animdir;
    if (animtype == CHILDREN) {
        dt = dt + time;
        time = dt;
        if (time <= 0.0f) {
            time = 0.0f;
            ActivateWithoutAnim(0);
        } else if (time >= alen) {
            time = alen;
        }
        x = ax[0];
        y = ay[0];
        w = aw[0];
        h = ah[0];
        alpha = aalpha[0];
        angle = aangle[0];
        return;
    }
    if (animdir > 0.0f) {
        dt = dt + time;
        time = dt;
        if (time > alen) {
            time = alen;
            animdir = 0.0f;
            OnEvent(ON_OPENED);
        } else if (!(flags & FLAG_NOBLOCKINPUT)) {
            theGuiMaker->anyWindowsAnimating = 1;
        }
        t = time / alen;
        if (animtype == ACCELERATE) {
            t = 1.0f - NuTrigTable[((int)((float)(t * 16384.0f) + 16384.0f) >> 1) & 0x7fff];
        }
        if (animtype == DECELERATE) {
            t = NuTrigTable[((int)(t * 16384.0f) >> 1) & 0x7fff];
        }
        start = 0;
        end = 1;
        if (theGuiMaker->m_Backing_Out) {
            end = 2;
        }
        if (animtype == JUDDER) {
            x = (float)((NuRandFloat() * (1.0f - t) * 40.0f) + (((1.0f - t) * ax[end]) + (t * ax[start])));
            y = (float)((NuRandFloat() * (1.0f - t) * 40.0f) + (((1.0f - t) * ay[end]) + (t * ay[start])));
        } else {
            x = ((1.0f - t) * ax[end]) + (t * ax[start]);
            y = ((1.0f - t) * ay[end]) + (t * ay[start]);
        }
        w = ((1.0f - t) * aw[end]) + (t * aw[start]);
        h = ((1.0f - t) * ah[end]) + (t * ah[start]);
        alpha = ((1.0f - t) * aalpha[end]) + (t * aalpha[start]);
        angle = ((1.0f - t) * aangle[end]) + (t * aangle[start]);
    } else if (animdir < 0.0f) {
        dt = dt + time;
        time = dt;
        if ((flags & FLAG_HOLD) && time < 0.01f) {
            time = 0.01f;
        }
        if (time <= 0.0f) {
            time = 0.0f;
            ActivateWithoutAnim(0);
        } else if (!(flags & FLAG_NOBLOCKINPUT)) {
            theGuiMaker->anyWindowsAnimating = 1;
        }
        t = time / alen;
        if (animtype == ACCELERATE) {
            t = 1.0f - NuTrigTable[((int)((float)(t * 16384.0f) + 16384.0f) >> 1) & 0x7fff];
        }
        if (animtype == DECELERATE) {
            t = NuTrigTable[((int)(t * 16384.0f) >> 1) & 0x7fff];
        }
        end = 2;
        if (theGuiMaker->m_Backing_Out) {
            end = 1;
        }
        x = ((1.0f - t) * ax[end]) + (t * ax[0]);
        y = ((1.0f - t) * ay[end]) + (t * ay[0]);
        w = ((1.0f - t) * aw[end]) + (t * aw[0]);
        h = ((1.0f - t) * ah[end]) + (t * ah[0]);
        alpha = ((1.0f - t) * aalpha[end]) + (t * aalpha[0]);
        angle = ((1.0f - t) * aangle[end]) + (t * aangle[0]);
    } else {
        x = ax[0];
        y = ay[0];
        w = aw[0];
        h = ah[0];
        alpha = aalpha[0];
        angle = aangle[0];
    }
}

void GUIWindow::Render() {
    GUIQuery *q;

    if (parent == NULL && theGuiMaker->m_Widescreen != 0) {
        if (flags & FLAG_WIDESCREEN_LEFT) {
            theGuiMaker->SetWidescreenMode(2);
        } else if (flags & FLAG_WIDESCREEN_RIGHT) {
            theGuiMaker->SetWidescreenMode(3);
        } else if (flags & FLAG_WIDESCREEN_CENTRE) {
            theGuiMaker->SetWidescreenMode(1);
        } else {
            theGuiMaker->SetWidescreenMode(0);
        }
    }
    q = GetQueryForType(Q_POSX, NULL);
    if (q != NULL) {
        VARIPTR dest;
        dest.f32 = &x;
        q->fn(this, dest, -1);
    }
    q = GetQueryForType(Q_POSY, NULL);
    if (q != NULL) {
        VARIPTR dest;
        dest.f32 = &y;
        q->fn(this, dest, -1);
    }
    q = GetQueryForType(Q_WIDTH, NULL);
    if (q != NULL) {
        VARIPTR dest;
        dest.f32 = &w;
        q->fn(this, dest, -1);
    }
    q = GetQueryForType(Q_HEIGHT, NULL);
    if (q != NULL) {
        VARIPTR dest;
        dest.f32 = &h;
        q->fn(this, dest, -1);
    }
    q = GetQueryForType(Q_ANGLE, NULL);
    if (q != NULL) {
        VARIPTR dest;
        dest.f32 = &angle;
        q->fn(this, dest, -1);
    }
    q = GetQueryForType(Q_ALPHA, NULL);
    if (q != NULL) {
        VARIPTR dest;
        dest.f32 = &alpha;
        q->fn(this, dest, -1);
    }
    q = GetQueryForType(Q_STYLE, NULL);
    if (q != NULL) {
        VARIPTR dest;
        dest.voidptr = &style[0];
        q->fn(this, dest, -1);
    }
    if (animdir >= 0.0f) {
        q = GetQueryForType(Q_ICON, NULL);
        if (q != NULL) {
            GUIIcon *old = icon_prev;

            icon_prev = icon;
            VARIPTR dest;
            dest.voidptr = &icon;
            q->fn(this, dest, -1);
            if (icon != icon_prev) {
                if (old != icon) {
                    if (icon != NULL && icon->image != NULL) {
                        icon->image->IncRef();
                    }
                    if (old != icon_prev) {
                        if (old != NULL && old->image != NULL) {
                            GUIImage *pImage = old->image;
                            pImage->refcount--;
                        }
                    }
                }
                icon_blend = 0.0f;
            } else {
                icon_prev = old;
            }
            if (icon_blend > 1.0f) {
                if (icon_prev != NULL && icon_prev->image != NULL) {
                    GUIImage *pImage = icon_prev->image;
                    pImage->refcount--;
                }
                icon_blend = 1.0f;
                icon_prev = icon;
            }
        }
    }
    if (bolt_on_list != NULL) {
        bolt_on_list->Render();
        return;
    }

    GUIDisplay display = *theGuiMaker->currentDisplay.Top();

    display.x = display.x + x;
    display.y = display.y + y;
    display.w = w;
    display.h = h;
    display.a = display.a * alpha;
    display.ang = display.ang + angle;
    theGuiMaker->currentDisplay.Push(display);
    Draw();
    if (this == theGuiMaker->m_SpecialEffectWin) {
        float scale = 1.5f - theGuiMaker->m_SpecialEffectTime;
        GUIDisplay special_display = *theGuiMaker->currentDisplay.Top();

        special_display.w = w;
        special_display.h = h;
        special_display.x = special_display.x + (w - scale * w) * 0.5f + x;
        special_display.y = special_display.y + (h - scale * h) * 0.5f + y;
        special_display.s = special_display.s * scale;
        special_display.a = special_display.a * theGuiMaker->m_SpecialEffectTime;
        theGuiMaker->currentDisplay.Push(special_display);
        Draw();
        theGuiMaker->currentDisplay.Pop();
    }
    for (GUIWindow *c = (GUIWindow *)childList.head; c != NULL; c = (GUIWindow *)c->next) {
        if (c->active) {
            c->Render();
        }
    }
    theGuiMaker->currentDisplay.Pop();
}

void GUIList::Render() {
    float hoffset;
    float voffset;
    int draw;
    GUINamed *cur_sel;

    GUIDisplay display = *theGuiMaker->currentDisplay.Top();

    display.x = display.x + owner->x;
    display.y = display.y + owner->y;
    display.w = owner->w;
    display.h = owner->h;
    display.a = display.a * owner->alpha;
    theGuiMaker->currentDisplay.Push(display);
    owner->Draw();
    voffset = 0.0f;
    hoffset = 0.0f;
    draw = 1;
    if (i_selected >= 0) {
        cur_sel = owner->childList.head;
        if (cur_sel != NULL) {
            for (int i = 0; i < i_selected; i++) {
                cur_sel = cur_sel->next;
                if (cur_sel == NULL) {
                    goto children;
                }
            }
            if (horizontal) {
                float targetFloatOffset = (float)current_topmost * ((GUIWindow *)cur_sel)->w;

                scrollOffset = (targetFloatOffset - scrollOffset) * 0.4f + scrollOffset;
                hoffset = 0.0f - scrollOffset;
                theGuiMaker->currentDisplay.Top()->x -= scrollOffset;
            } else {
                float targetFloatOffset = (float)current_topmost * ((GUIWindow *)cur_sel)->h;

                scrollOffset = (targetFloatOffset - scrollOffset) * 0.4f + scrollOffset;
                voffset = 0.0f - scrollOffset;
                theGuiMaker->currentDisplay.Top()->y -= scrollOffset;
            }
        }
    }
children:
    for (GUIWindow *c = (GUIWindow *)owner->childList.head; c != NULL; c = (GUIWindow *)c->next) {
        if (c->active) {
            if (constrainX) {
                if (hoffset + c->x < 0.0f) {
                    draw = 0;
                }
                if (c->x + (hoffset + c->w) > owner->w) {
                    {
                        float *f = &theGuiMaker->currentDisplay.Top()->x;
                        *f = *f - hoffset;
                    }
                    hoffset = 0.0f;
                    {
                        float *f = &theGuiMaker->currentDisplay.Top()->y;
                        *f = space + c->h + *f;
                    }
                    voffset = space + c->h + voffset;
                }
            }
            if (constrainY) {
                if (voffset + c->y < 0.0f) {
                    draw = 0;
                }
                if (c->y + (voffset + c->h) > owner->h) {
                    goto advance;
                }
            }
            if (draw) {
                c->Render();
                if (horizontal) {
                    {
                        float *f = &theGuiMaker->currentDisplay.Top()->x;
                        *f = space + *f;
                    }
                    hoffset = hoffset + space;
                } else {
                    {
                        float *f = &theGuiMaker->currentDisplay.Top()->y;
                        *f = space + *f;
                    }
                    voffset = voffset + space;
                }
            }
        }
    advance:
        if (horizontal) {
            hoffset = hoffset + c->w;
            {
                float *f = &theGuiMaker->currentDisplay.Top()->x;
                *f = *f + c->w;
            }
        } else {
            voffset = voffset + c->h;
            theGuiMaker->currentDisplay.Top()->y += c->h;
        }
        draw = 1;
    }
    theGuiMaker->currentDisplay.Pop();
}

void GUIIcon::Draw(float sx, float sy, float sw, float sh, float angle, float px, float py, NUCOLOUR32 c) {
    float u0;
    float v0;
    float u1;
    float v1;
    void *mtl = NULL;

    u0 = 0.0f;
    u1 = 0.0f;
    v0 = 0.0f;
    v1 = 0.0f;
    if (image != NULL) {
        if (!image->loaded) {
            return;
        }
        void *m = image->mtl;
        if (m != NULL) {
            mtl = m;
            u0 = u;
            u1 = w + u;
            v0 = v;
            v1 = h + v;
        }
    }
    if (movie != NULL) {
        movie->visible = 1;
        if (movie->fmvmtl != NULL) {
            u0 = ((NUFMVMTL *)movie->fmvmtl)->uv_left;
            u1 = ((NUFMVMTL *)movie->fmvmtl)->uv_right;
            v0 = ((NUFMVMTL *)movie->fmvmtl)->uv_top;
            v1 = ((NUFMVMTL *)movie->fmvmtl)->uv_bottom;
            mtl = ((NUFMVMTL *)movie->fmvmtl)->mtl;
        }
    }
    if (mtl == NULL && !theGuiMaker->editmode) {
        return;
    }
    if (col != 0x7f7f7f7f) {
        c = ((((((((int)col >> 24) & 0xff) * (((int)c >> 24) & 0xff)) / 127) << 8) |
              ((((int)col >> 16) & 0xff) * (((int)c >> 16) & 0xff)) / 127)
                 << 8 |
             ((((int)col >> 8) & 0xff) * (((int)c >> 8) & 0xff)) / 127)
                << 8 |
            ((int)col & 0xff) * ((int)c & 0xff) / 127;
    }
    theGuiMaker->DrawBox(sx, sy, sw, sh, u0, v0, u1, v1, angle, px, py, c, mtl);
}

/* Game code (inline on PS2): a / b, or 0 when either is 0. The gamelib and the AI call it too. */
extern "C" float SlowButSafeDiv(float Numerator, float Denominator) {
    if (Numerator != 0.0f && Denominator != 0.0f) {
        return Numerator / Denominator;
    }
    return 0.0f;
}

void GUIWindow::Draw() {
    GUIStyle *s;
    NUCOLOUR32 col;
    NUCOLOUR32 colprev;
    NUCOLOUR32 stylecol;
    int a1;
    int a2;

    if (OnEvent(ON_DRAW_OVERRIDE)) {
        return;
    }
    s = style[state];
    if (s != NULL && ((unsigned char *)&s->bkgColour)[3] != 0) {
        stylecol = s->bkgColour;
        col = stylecol;
        colprev = stylecol;
        if (theGuiMaker->editmode_flashing) {
            col = NuRand(&gui_nurand_6a7ea8);
        }
        if (icon_prev != NULL && icon_prev != icon) {
            float a = (float)((col >> 24) & 0xff);

            a1 = (int)(a * icon_blend);
            a2 = (int)((1.0f - icon_blend) * a);
            col &= 0xffffff;
            if (icon == NULL || !icon->solid) {
                colprev = (a2 << 24) | col;
            }
            col = col | (a1 << 24);
            icon_prev->Draw(0.0f, 0.0f, w, h, angle, pivx, pivy, colprev);
        }
        if (icon != NULL) {
            if (!(flags & FLAG_ANIMPIV)) {
                icon->Draw(0.0f, 0.0f, w, h, 0.0f, pivx, pivy, col);
            } else {
                float fx = SlowButSafeDiv(w, aw[1]) * pivx;
                float fy = SlowButSafeDiv(h, ah[1]) * pivy;

                icon->Draw(0.0f, 0.0f, w, h, 0.0f, fx, fy, col);
            }
        } else if (s->bkgIcon != NULL) {
            s->bkgIcon->Draw(0.0f, 0.0f, w, h, 0.0f, pivx, pivy, col);
        } else {
            theGuiMaker->DrawBox(0.0f, 0.0f, w, h, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, pivx, pivy, s->bkgColour, theGuiMaker->editMtlAlpha);
        }
    } else if (theGuiMaker->editmode) {
        theGuiMaker->DrawBox(0.0f, 0.0f, w, h, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, pivx, pivy, 0, theGuiMaker->editMtlAlpha);
    }
    if (s != NULL && s->brdrColour != 0 && angle == 0.0f) {
        theGuiMaker->DrawBox(-1.0f, -1.0f, w + 2.0f, h + 1.0f, s->brdrColour, theGuiMaker->editMtlAlpha);
    }
    OnEvent(ON_DRAW);
    if (bolt_on_button != NULL) {
        bolt_on_button->Draw();
    }
    if (bolt_on_text != NULL) {
        bolt_on_text->Draw();
    }
}

void GUIMaker::PreScanCallback(int a, int b, int c, int d) {
    if (m_PreScanCallback != NULL) {
        m_PreScanCallback(a, b, c, d);
    }
}

void GUIText::Draw() {
    GUIStyle *s;
    NUWCHAR *txt;
    NUWCHAR *cur;
    NUWCHAR *end;
    NUWCHAR *p;
    GUIQuery *q;
    GUIWindow *top;
    GUIMaker *gm;
    NUCOLOUR32 colour;
    float mw;
    float mh;
    float x;
    float y = 0.0f;
    float lineH;
    float baseline;
    float lineStep;
    float fh;
    float fb;
    int param;
    int n;
    int origin;
    int r;
    unsigned char alpha;
    char code[64];

    param = 0;
    q = owner->GetQueryForType(Q_TEXT, &param);
    if (q != NULL) {
        VARIPTR dest;
        dest.voidptr = &wtext;
        q->fn(owner, dest, param);
    }
    mw = owner->w;
    txt = wtext;
    mh = owner->h;
    s = owner->style[owner->state];
    if (txt != NULL && s != NULL && s->font != NULL && s->font->qfnt != NULL) {
        if (DoPreScanForCode) {
            r = theGuiMaker->PreScanStringW(txt, code, gui_prescan_buf_6a7eb0);
            if (r >= 0) {
                theGuiMaker->PreScanCallback((int)owner, r, (int)code, (int)gui_prescan_buf_6a7eb0);
                txt = gui_prescan_buf_6a7eb0;
            }
        }
        NuQFntPushPrintMode(3);
        NuQFntSet((NUQFNT *)s->font->qfnt);
        theGuiMaker->SetFontScale(s, s->fontScale[0], s->fontScale[1]);
        fh = NuQFntHeight((NUQFNT *)s->font->qfnt);
        fb = NuQFntBaseline((NUQFNT *)s->font->qfnt);
        colour = s->fontColour;
        gm = theGuiMaker;
        {
            float k = gm->PhysToVirtualRatioHeight * 16.0f;
            lineH = k * fh;
            baseline = fb * k;
        }
        alpha = (unsigned char)((int)colour >> 24);
        n = 0;
        for (p = txt; *p != 0; p++) {
            if (!(p[0] == 0x5c && p[1] == 0x6e)) {
                continue;
            }
            n++;
        }
        lineStep = fh * gm->virtualDisplay.h * 0.5f;
        float total = (float)n * lineStep * 0.5f;
        cur = txt;
        if (n + 1 != 0) {
            do {
                for (end = cur;; end++) {
                    if (*end == 0) {
                        end = NULL;
                        break;
                    }
                    if (end[0] == 0x5c && end[1] == 0x6e) {
                        *end = 0;
                        break;
                    }
                }
                switch (this->alignment) {
                    case 3:
                        origin = 0;
                        x = margin_x;
                        mw = mw - (margin_x + margin_x);
                        break;
                    case 4:
                        origin = 1;
                        x = owner->w - margin_x;
                        mw = mw - (margin_x + margin_x);
                        break;
                    default:
                        origin = 2;
                        x = owner->w * 0.5f;
                        mw = mw - (margin_x + margin_x);
                        break;
                    case 5:
                        origin = 0;
                        x = margin_x;
                        mw = mw + mw;
                        margin_x = margin_x - 1.0f;
                        if (margin_x < -owner->w) {
                            margin_x = owner->w;
                        }
                        break;
                }
                switch (this->valignment) {
                    case 0:
                        y = (lineH - baseline) * 0.5f + margin_y;
                        mh -= margin_y + margin_y;
                        break;
                    case 2:
                        y = ((owner->h - margin_y) - baseline) - (lineH - baseline) * 0.5f;
                        mh -= margin_y + margin_y;
                        break;
                    case 5:
                        y = margin_y;
                        if (margin_y < 0.0f) {
                            alpha = (unsigned char)(int)((lineH + margin_y) * (float)alpha / lineH);
                            colour = (alpha << 24) | (colour & 0xffffff);
                        } else if (owner->h - lineH < margin_y) {
                            alpha = (unsigned char)(int)((owner->h - margin_y) * (float)alpha / lineH);
                            colour = (alpha << 24) | (colour & 0xffffff);
                        }
                        margin_y = margin_y - 0.5f;
                        if (margin_y < -lineH) {
                            margin_y = owner->h;
                        }
                        break;
                    default:
                        y = ((owner->h - baseline) - (lineH - baseline)) * 0.5f;
                        y = total + y;
                        y = y + margin_y;
                        mh -= margin_y + margin_y;
                        break;
                }
                total = total - lineStep;
                top = theGuiMaker->GetTopmostParent(owner);
                if (1 == owner->state) {
                    theGuiMaker->DrawText(x, y, origin, colour, cur, s, mw, mh, &top->textPixelsWide);
                } else {
                    theGuiMaker->DrawText(x, y, origin, colour, cur, s, mw, mh, NULL);
                }
                n--;
                if (end != NULL) {
                    *end = 0x5c;
                    cur = end + 2;
                }
            } while (n + 1 != 0);
        }
        NuQFntPopPrintMode();
    }
}

/* Draws a textured, optionally rotated box (angle about (x + px, y + py), in degrees) in
 * virtual 640x480 coordinates. */
void GUIMaker::DrawBox(float x, float y, float w, float h, float u0, float v0, float u1, float v1, float angle, float px, float py,
                       NUCOLOUR32 c, void *mtl) {
    float fpts[8];
    float pts[8];
    float uvs[8];
    float sin_a;
    float cos_a;
    float tx;
    float ty;
    float ny;
    float nx;
    float nw;
    float nh;
    int i;
    int k;
    unsigned char alpha;

    if (gui_draw_enabled_607c20 == 0) {
        return;
    }
    GUIDisplay display = *currentDisplay.Top();

    x = display.x + x;
    y = display.y + y;
    w = display.s * w;
    h = display.s * h;
    angle = display.ang + angle;
    alpha = (unsigned char)(int)((float)((c >> 24) & 0xff) * display.a);
    nx = x * PhysToVirtualRatioWidth + physicalDisplay.x;
    ny = y * PhysToVirtualRatioHeight + physicalDisplay.y;
    nw = w * PhysToVirtualRatioWidth;
    nh = h * PhysToVirtualRatioHeight;
    if (gui_box_override_6a7b80 != 0) {
        nx = gui_box_override_x_6a7b84;
        ny = gui_box_override_y_6a7b88;
        nw = gui_box_override_w_607c24;
        nh = gui_box_override_h_607c28;
    }
    if (alpha == 0) {
        return;
    }
    c = (alpha << 24) | (c & 0xffffff);
    if (angle == 0.0f) {
        NuRndrBegin2d(4, 7, (NUMTL *)mtl);
        GuiVtxColour2d(c);
        NuRndrVtxUV2d(u0, v0);
        NuRndrAddVtx2d(nx, ny);
        GuiVtxColour2d(c);
        NuRndrVtxUV2d(u1, v1);
        NuRndrAddVtx2d(nw + nx, nh + ny);
        NuRndrEnd2d();
        if (!editmode) {
            return;
        }
        NuRndrBegin2d(3, 5, (NUMTL *)mtl);
        GuiVtxColour2d(c);
        NuRndrAddVtx2d(nx, ny);
        GuiVtxColour2d(c);
        NuRndrAddVtx2d(nw + nx, ny);
        GuiVtxColour2d(c);
        NuRndrAddVtx2d(nw + nx, nh + ny);
        GuiVtxColour2d(c);
        NuRndrAddVtx2d(nx, nh + ny);
        GuiVtxColour2d(c);
        NuRndrAddVtx2d(nx, ny);
        NuRndrEnd2d();
    } else {
        sin_a = NuTrigTable[((int)(angle * 182.04445f) >> 1) & 0x7fff];
        cos_a = NuTrigTable[((0x4000 - (int)(angle * -182.04445f)) >> 1) & 0x7fff];
        fpts[0] = x;
        fpts[1] = y;
        fpts[2] = x;
        fpts[3] = y + h;
        fpts[4] = x + w;
        fpts[5] = y;
        fpts[6] = x + w;
        fpts[7] = y + h;
        i = 0;
        do {
            tx = fpts[i * 2] - x - px;
            ty = fpts[i * 2 + 1] - y - py;
            fpts[i * 2] = tx * cos_a - ty * sin_a + x + px;
            fpts[i * 2 + 1] = tx * sin_a + ty * cos_a + y + py;
            pts[i * 2] = fpts[i * 2] * PhysToVirtualRatioWidth + physicalDisplay.x;
            pts[i * 2 + 1] = fpts[i * 2 + 1] * PhysToVirtualRatioHeight + physicalDisplay.y;
            i++;
        } while (i < 4);
        uvs[0] = u0;
        uvs[1] = v0;
        uvs[2] = u0;
        uvs[3] = v1;
        uvs[4] = u1;
        uvs[5] = v0;
        uvs[6] = u1;
        uvs[7] = v1;
        NuRndrBegin2d(1, 7, (NUMTL *)mtl);
        for (i = 0, k = 4; k != 0; k--, i++) {
            NuRndrVtxCol2d(c);
            NuRndrVtxUV2d(uvs[i * 2], uvs[i * 2 + 1]);
            NuRndrAddVtx2dZ(pts[i * 2], pts[i * 2 + 1], 0.0f);
        }
        NuRndrEnd2d();
        if (!editmode) {
            return;
        }
        NuRndrBegin2d(3, 5, (NUMTL *)editMtl);
        NuRndrVtxCol2d(0x80404040);
        NuRndrAddVtx2d(pts[0], pts[1]);
        NuRndrVtxCol2d(0x80404040);
        NuRndrAddVtx2d(pts[2], pts[3]);
        NuRndrVtxCol2d(0x80404040);
        NuRndrAddVtx2d(pts[6], pts[7]);
        NuRndrVtxCol2d(0x80404040);
        NuRndrAddVtx2d(pts[4], pts[5]);
        NuRndrVtxCol2d(0x80404040);
        NuRndrAddVtx2d(pts[0], pts[1]);
        NuRndrEnd2d();
    }
}

/* Draws a plain coloured box. */
void GUIMaker::DrawBox(float x, float y, float w, float h, NUCOLOUR32 c, void *mtl) {
    unsigned char alpha;
    float nx;
    float ny;
    float nw;
    float nh;

    if (gui_draw_enabled_607c20 == 0) {
        return;
    }
    GUIDisplay display = *currentDisplay.Top();

    x = display.x + x;
    y = display.y + y;
    w = display.s * w;
    h = display.s * h;
    alpha = (unsigned char)(int)((float)((c >> 24) & 0xff) * display.a);
    nx = x * PhysToVirtualRatioWidth + physicalDisplay.x;
    ny = y * PhysToVirtualRatioHeight + physicalDisplay.y;
    nw = w * PhysToVirtualRatioWidth;
    nh = h * PhysToVirtualRatioHeight;
    if (alpha == 0) {
        return;
    }
    NuRndrBegin2d(3, 5, (NUMTL *)mtl);
    c = (alpha << 24) | (c & 0xffffff);
    GuiVtxColour2d(c);
    NuRndrAddVtx2d(nx, ny);
    GuiVtxColour2d(c);
    NuRndrAddVtx2d(nw + nx, ny);
    GuiVtxColour2d(c);
    NuRndrAddVtx2d(nw + nx, nh + ny);
    GuiVtxColour2d(c);
    NuRndrAddVtx2d(nx, nh + ny);
    GuiVtxColour2d(c);
    NuRndrAddVtx2d(nx, ny);
    NuRndrEnd2d();
}

/* Draws one line of text at (x, y) in virtual coordinates through the quick font, squashing
 * it to fit max_width and max_height (0 for no limit). origin: 0 left, 1 right, else
 * centred. *pixels_wide gets the width drawn. */
void GUIMaker::DrawText(float x, float y, int origin, NUCOLOUR32 c, NUWCHAR *fmt, GUIStyle *s, float max_width, float max_height,
                        float *pixels_wide) {
    int squash_it;
    float fontscalex;
    float fontscaley;
    float len;
    float fh;
    unsigned char alpha;
    NUCOLOUR32 alpha24;

    GUIDisplay display = *currentDisplay.Top();

    if (display.s != 1.0f) {
        return;
    }
    x = display.x + x;
    y = display.y + y;
    if (gui_text_raised_65245c != 0) {
        y = gui_text_raise_607c38 + y;
    }
    alpha = (unsigned char)(int)((float)((c >> 24) & 0xff) * display.a);
    if (alpha == 0) {
        return;
    }
    alpha24 = alpha << 24;
    c = (c & 0xffffff) | alpha24;
    if (gui_text_utf8_6a7b8c != 0) {
        NuUnicodeToUTF8((NUWCHAR8 *)gui_text_buf_6a7348, fmt);
    } else {
        NuStrCpyW(gui_text_buf_6a7348, fmt);
        NuQFntEncodeUnicodeString((NUQFNT *)s->font->qfnt, gui_text_buf_6a7348);
    }
    x = (x * PhysToVirtualRatioWidth + physicalDisplay.x) * 2.0f - 1.0f;
    y = 1.0f - (y * PhysToVirtualRatioHeight + physicalDisplay.y) * 2.0f;
    if (GuiFabs(x) > 3.0f) {
        return;
    }
    if (GuiFabs(y) > 3.0f) {
        return;
    }
    fontscalex = s->fontScale[0] / 16.0f * m_WideMultiplier;
    fontscaley = s->fontScale[1] / 16.0f;
    if (gui_text_raised_65245c != 0) {
        fontscaley = gui_text_yscale_607c3c * fontscaley;
    }
    squash_it = 0;
    if (gui_text_draw_607c2c == 0) {
        return;
    }
    if (gui_text_draw2_607c30 == 0) {
        return;
    }
    NuQFntPushPrintMode((NUQFNT_PRINTMODE)3);
    if (gui_text_utf8_6a7b8c != 0) {
        SmartTextSetFont(s->font->qfnt);
    }
    NuQFntSet((NUQFNT *)s->font->qfnt);
    NuQFntSetScale((NUQFNT *)s->font->qfnt, fontscalex, fontscaley);
    y = NuQFntBaseline((NUQFNT *)s->font->qfnt) * 0.5f + y;
    len = NuQFntPrintLenW((NUQFNT *)s->font->qfnt, gui_text_buf_6a7348);
    max_width = (max_width + max_width) / virtualDisplay.w;
    max_height = (max_height + max_height) / virtualDisplay.h;
    if (max_width > 0.0f && len > max_width && len != 0.0f) {
        squash_it = 1;
        fontscalex = gui_text_squash_607c34 * fontscalex * max_width / len;
    }
    fh = GuiFabs(NuQFntHeight((NUQFNT *)s->font->qfnt));
    if (max_height > 0.0f && fh > max_height) {
        squash_it = 1;
        fontscaley = max_height / fh * fontscaley;
    }
    if (squash_it) {
        NuQFntSetScale((NUQFNT *)s->font->qfnt, fontscalex, fontscaley);
        len = NuQFntPrintLenW((NUQFNT *)s->font->qfnt, gui_text_buf_6a7348);
        y = (fh - GuiFabs(NuQFntHeight((NUQFNT *)s->font->qfnt))) * 0.5f + y;
    }
    if (pixels_wide != NULL) {
        *pixels_wide = len * virtualDisplay.w * 0.5f;
    }
    switch (origin) {
        case 0:
            break;
        case 1:
            x = x - len;
            break;
        default:
            x = x - len * 0.5f;
            break;
    }
    if (gui_text_utf8_6a7b8c != 0) {
        SmartTextEx((unsigned char *)gui_text_buf_6a7348, x, y, 0.0f, s->fontScale[0] / 16.0f, s->fontScale[1] / 16.0f, 1.0f, 0, c, c >> 8,
                    c >> 16, max_width * 16.0f, 10, NULL, 0, (c >> 23) & 0x1fe);
        NuQFntPopPrintMode();
        return;
    }
    if (s->outline > 0.0f) {
        float ox;
        float oy;

        max_width = s->outline + s->outline;
        ox = (float)(max_width / virtualDisplay.w);
        oy = (float)(max_width / virtualDisplay.h);
        NuQFntSetColour((NUQFNT *)s->font->qfnt, (s->outlineColour & 0xffffff) | alpha24);
        NuQFntMove((NUQFNT *)s->font->qfnt, ox + x, oy + y, 0.0f);
        NuQFntPrintW((NUQFNT *)s->font->qfnt, gui_text_buf_6a7348);
        NuQFntMove((NUQFNT *)s->font->qfnt, ox + x, y - oy, 0.0f);
        NuQFntPrintW((NUQFNT *)s->font->qfnt, gui_text_buf_6a7348);
        NuQFntMove((NUQFNT *)s->font->qfnt, x - ox, oy + y, 0.0f);
        NuQFntPrintW((NUQFNT *)s->font->qfnt, gui_text_buf_6a7348);
        NuQFntMove((NUQFNT *)s->font->qfnt, x - ox, y - oy, 0.0f);
        NuQFntPrintW((NUQFNT *)s->font->qfnt, gui_text_buf_6a7348);
    }
    NuQFntSetColour((NUQFNT *)s->font->qfnt, c);
    NuQFntMove((NUQFNT *)s->font->qfnt, x, y, 0.0f);
    NuQFntPrintW((NUQFNT *)s->font->qfnt, gui_text_buf_6a7348);
    NuQFntPopPrintMode();
}

/* Draws one character like DrawText's single line, without squashing; returns its width
 * (-1 when the display is scaled or the font is switched off). */
float GUIMaker::DrawChar(float x, float y, int origin, NUCOLOUR32 c, NUWCHAR *fmt, GUIStyle *s) {
    float charWidth;
    float len;
    float fontscaley;
    float fontscalex;
    float tx;
    float ty;
    float oy;
    float ox;
    float by;
    float bx;
    int alpha;

    charWidth = 0.0f;
    GUIDisplay display = *currentDisplay.Top();

    if (display.s != 1.0f) {
        return -1.0f;
    }
    x = display.x + x;
    y = display.y + y;
    alpha = (unsigned char)(int)((float)((c >> 24) & 0xff) * display.a);
    c = (c & 0xffffff) | (alpha << 24);
    if (gui_text_utf8_6a7b8c != 0) {
        NuUnicodeToUTF8((NUWCHAR8 *)gui_char_buf_6a7550, fmt);
    } else {
        NuStrCpyW(gui_char_buf_6a7550, fmt);
        NuQFntEncodeUnicodeString((NUQFNT *)s->font->qfnt, gui_char_buf_6a7550);
    }
    x = (x * PhysToVirtualRatioWidth + physicalDisplay.x) * 2.0f - 1.0f;
    y = 1.0f - (y * PhysToVirtualRatioHeight + physicalDisplay.y) * 2.0f;
    fontscalex = s->fontScale[0] / 16.0f;
    fontscaley = s->fontScale[1] / 16.0f;
    if (gui_text_draw_607c2c == 0) {
        return -1.0f;
    }
    if (gui_text_draw2_607c30 != 0) {
        NuQFntPushPrintMode((NUQFNT_PRINTMODE)3);
        if (gui_text_utf8_6a7b8c != 0) {
            SmartTextSetFont(s->font->qfnt);
        }
        NuQFntSet((NUQFNT *)s->font->qfnt);
        NuQFntSetScale((NUQFNT *)s->font->qfnt, fontscalex, fontscaley);
        y = NuQFntBaseline((NUQFNT *)s->font->qfnt) * 0.5f + y;
        len = NuQFntPrintLenW((NUQFNT *)s->font->qfnt, gui_char_buf_6a7550);
        switch (origin) {
            case 0:
                break;
            case 1:
                x = x - len;
                break;
            default:
                x = x - len * 0.5f;
                break;
        }
        if (s->outline > 0.0f) {
            ox = s->outline + s->outline;
            oy = (float)(ox / virtualDisplay.w);
            ox = (float)(ox / virtualDisplay.h);
            NuQFntSetColour((NUQFNT *)s->font->qfnt, (s->outlineColour & 0xffffff) | (alpha << 24));
            ty = ox + y;
            tx = oy + x;
            NuQFntMove((NUQFNT *)s->font->qfnt, tx, ty, 0.0f);
            NuQFntPrintW((NUQFNT *)s->font->qfnt, gui_char_buf_6a7550);
            by = y - ox;
            NuQFntMove((NUQFNT *)s->font->qfnt, tx, by, 0.0f);
            NuQFntPrintW((NUQFNT *)s->font->qfnt, gui_char_buf_6a7550);
            bx = x - oy;
            NuQFntMove((NUQFNT *)s->font->qfnt, bx, ty, 0.0f);
            NuQFntPrintW((NUQFNT *)s->font->qfnt, gui_char_buf_6a7550);
            NuQFntMove((NUQFNT *)s->font->qfnt, bx, by, 0.0f);
            NuQFntPrintW((NUQFNT *)s->font->qfnt, gui_char_buf_6a7550);
        }
        NuQFntSetColour((NUQFNT *)s->font->qfnt, c);
        NuQFntMove((NUQFNT *)s->font->qfnt, x, y, 0.0f);
        NuQFntPrintW((NUQFNT *)s->font->qfnt, gui_char_buf_6a7550);
        charWidth = NuQFntPrintLenW((NUQFNT *)s->font->qfnt, gui_char_buf_6a7550);
        NuQFntPopPrintMode();
    }
    return charWidth;
}

/* Draws every active window in virtual coordinates; with test_qfnt set it also prints a test
 * string through the first font. */
void GUIMaker::Render() {
    static int test_qfnt;
    static unsigned char alpha = 0x40;
    NUWCHAR wtemp[32];
    int i;
    float wide_x;

    if (render_gui && !exit) {
        if (solidBGOn) {
            DrawSolidBG();
        }
        m_TextBufferFree = 0;
        NuRndrPushCoordMode(gui_coord_mode_607bb0);
        int ws = gui_widescreen_607bbc;
        if (ws >= 0) {
            SetWidescreen(ws);
        }
        wide_x = gui_wide_x_6a7b70;
        physicalDisplay.y = gui_wide_y_6a7b74;
        physicalDisplay.w = gui_phys_w_607bb4;
        physicalDisplay.x = wide_x;
        physicalDisplay.h = gui_phys_h_607bb8;
        SetVirtualDisplaySize(virtualDisplay.w, virtualDisplay.h);
        theGuiMaker->currentDisplay.ix = 0;
        theGuiMaker->currentDisplay.Push(virtualDisplay);
        SetWidescreenMode(0);
        for (i = 0; i < m_ActiveWindowCount; i++) {
            if (m_ActiveWindowList[i] != NULL) {
                m_ActiveWindowList[i]->Render();
            }
        }
        NuRndrPopCoordMode();
        if (test_qfnt != 0) {
            GUIFont *font = (GUIFont *)theGuiMaker->m_DataBank->fonts.head;

            if (font != NULL) {
                NuAsciiToUnicode((NUWCHAR16 *)wtemp, "Testing...");
                NuQFntEncodeUnicodeString((NUQFNT *)font->qfnt, wtemp);
                NuQFntPushPrintMode((NUQFNT_PRINTMODE)2);
                NuQFntSet((NUQFNT *)font->qfnt);
                NuQFntSetScale((NUQFNT *)font->qfnt, 2.0f, 2.0f);
                NuQFntSetColour((NUQFNT *)font->qfnt, (alpha << 24) | 0x808080);
                NuQFntMove((NUQFNT *)font->qfnt, 400.0f, 400.0f, 0.0f);
                NuQFntPrintU((NUQFNT *)font->qfnt, "Testing...");
                NuQFntMove((NUQFNT *)font->qfnt, 800.0f, 800.0f, 0.0f);
                NuQFntPrintU((NUQFNT *)font->qfnt, "Testing...");
                NuQFntMove((NUQFNT *)font->qfnt, 1200.0f, 1200.0f, 0.0f);
                NuQFntPrintU((NUQFNT *)font->qfnt, "Testing...");
                NuQFntMove((NUQFNT *)font->qfnt, 1600.0f, 1600.0f, 0.0f);
                NuQFntPrintU((NUQFNT *)font->qfnt, "Testing...");
                NuQFntPopPrintMode();
            }
        }
    }
}

/* The vtables' destructors (the compiler's). */
// MemoryPoolAllocator::`scalar deleting destructor'

// GUIInput::`scalar deleting destructor'

// GUIDisplay::`scalar deleting destructor'

// GUIMaker::`scalar deleting destructor'

// GUIMaker::~GUIMaker

GUIMaker::GUIMaker() {
    int i;
    int h;
    int lang;
    NUTEX tex;
    GUIDisplay t;

    memset(m_ActiveWindowList, 0, sizeof(m_ActiveWindowList));
    m_DeathWindowCount = 0;
    m_ActiveWindowCount = 0;
    define_count = 0;
    clear_requested = 0;
    initialised = 0;
    exit = 0;
    editmode = 0;
    gridAlpha = 0x40;
    editor_launched = 0;
    anyWindowsAnimating = 1;
    anyWindowsAnimatingLastFrame = 1;
    render_gui = 1;
    show_debug_info = 0;
    for (i = 0; i < 8; i++) {
        input_focus[i] = NULL;
    }
    m_FMVcache = NULL;
    m_FMVcacheInUse = 0;
    m_Decrypting = 0;
    m_SpecialEffectWin = NULL;
    m_SpecialEffectTime = 0.0f;
    m_AcceptOverride = 0;
    m_BackoutCaller = NULL;
    m_DataBankCount = 0;
    m_DataBankCurrent = 0;
    lang = NuLanguageGet();
    if (lang != current_language && lang <= 0x13) {
        current_language = lang;
    }
    for (i = 0; i < 19; i++) {
        string_table_files[i].filename = NULL;
        string_table_files[i].label = NULL;
        string_table_files[i].language = NULL;
    }
    button_config = 0;
    virtualDisplay.x = 0.0f;
    virtualDisplay.y = 0.0f;
    virtualDisplay.w = 640.0f;
    virtualDisplay.h = 480.0f;
    virtualDisplay.a = 1.0f;
    virtualDisplay.s = 1.0f;
    physicalDisplay.x = -1.0f;
    physicalDisplay.y = -1.0f;
    physicalDisplay.w = 2.0f;
    physicalDisplay.h = 2.0f;
    physicalDisplay.a = 1.0f;
    physicalDisplay.s = 1.0f;
    currentDisplay.ix = 0;
    t = virtualDisplay;
    currentDisplay.Push(t);
    SetVirtualDisplaySize(virtualDisplay.w, virtualDisplay.h);

    editMtl = NuMtlCreate(1);
    editMtl->diffuse.r = 0.5f;
    editMtl->diffuse.g = 0.5f;
    editMtl->diffuse.b = 0.5f;
    editMtl->attrib.cull = 2;
    editMtl->attrib.zmode = 3;
    editMtl->alpha = 1.0f;
    editMtl->attrib.alpha = 0;
    editMtl->attrib.filter = 1;
    editMtl->attrib.lighting = 2;
    NuMtlUpdate(editMtl);

    editMtlAlpha = NuMtlCreate(1);
    editMtlAlpha->diffuse.r = 0.5f;
    editMtlAlpha->diffuse.g = 0.5f;
    editMtlAlpha->diffuse.b = 0.5f;
    editMtlAlpha->attrib.cull = 2;
    editMtlAlpha->attrib.zmode = 3;
    editMtlAlpha->alpha = 1.0f;
    editMtlAlpha->attrib.alpha = 1;
    editMtlAlpha->attrib.aref = 0;
    editMtlAlpha->attrib.filter = 1;
    editMtlAlpha->attrib.lighting = 2;
    NuMtlUpdate(editMtlAlpha);

    GUIBackBuff = NuMtlCreateEx(1, 5);
    GUIBackBuff->diffuse.r = 1.0f;
    GUIBackBuff->diffuse.g = 1.0f;
    GUIBackBuff->diffuse.b = 1.0f;
    GUIBackBuff->attrib.cull = 2;
    GUIBackBuff->attrib.zmode = 3;
    GUIBackBuff->attrib.filter = 1;
    GUIBackBuff->attrib.lighting = 2;
    GUIBackBuff->attrib.colour = 1;
    GUIBackBuff->alpha = 0.999f;
    GUIBackBuff->attrib.alpha = 1;
    GUIBackBuff->attrib.afail = 1;
    GUIBackBuff->attrib.aref = 1;
    GUIBackBuff->tid = 1;
    GUIBackBuff->sort_pri = 0x80;
    GUIBackBuff->fb_mask = 0;
    GUIBackBuff->special_id = 10;
    NuMtlUpdate(GUIBackBuff);

    tex.type = NUTEX_RTT32;
    tex.width = (int)(physicalDisplay.w * 0.5f);
    tex.height = (int)(physicalDisplay.h * 0.5f);
    h = NuTexCreate(&tex);
    GUIBackBuffCopy = NuMtlCreateEx(1, 5);
    GUIBackBuffCopy->diffuse.r = 1.0f;
    GUIBackBuffCopy->diffuse.g = 1.0f;
    GUIBackBuffCopy->diffuse.b = 1.0f;
    GUIBackBuffCopy->attrib.utc = 1;
    GUIBackBuffCopy->attrib.vtc = 1;
    GUIBackBuffCopy->attrib.cull = 2;
    GUIBackBuffCopy->attrib.zmode = 3;
    GUIBackBuffCopy->attrib.filter = 1;
    GUIBackBuffCopy->attrib.lighting = 2;
    GUIBackBuffCopy->attrib.colour = 1;
    GUIBackBuffCopy->alpha = 0.999f;
    GUIBackBuffCopy->attrib.alpha = 1;
    GUIBackBuffCopy->attrib.aref = 0x7e;
    GUIBackBuffCopy->tid = h;
    GUIBackBuffCopy->sort_pri = 0x80;
    NuMtlUpdate(GUIBackBuffCopy);

    m_CurSelInList = -1;
    lang = NuLanguageGet();
    if (lang != current_language && lang <= 0x13) {
        current_language = lang;
    }
    m_WideMultiplier = 1.0f;
    m_Widescreen = 0;
}

/* Allocates and constructs an object from the GUI's big buffer (the PS2's
 * CreateObject<T>(MemoryBuffer &)). */
template <class T> T *CreateObject(GuiMemBuf &Mem) {
    T *obj = NULL;
    void *p = Mem.MemAlloc(sizeof(T));

    if (p != NULL) {
        obj = new (p) T;
    }
    return obj;
}

// CreateObject<GUIMaker>
template GUIMaker *CreateObject<GUIMaker>(GuiMemBuf &Mem);

void GUIMaker::Create(int NumDataBanks) {
    if (theGuiMaker == NULL) {
        theGuiMaker = ::CreateObject<GUIMaker>(BigBuffer);
    }
    theGuiMaker->CreateDataBanks(NumDataBanks);
    GUI_AddGenericActions(theGuiMaker);
    GUI_AddGenericQueries(theGuiMaker);
}

/* ContainsPoint for a window rotated about its pivot: tests the point against the rotated
 * rectangle's four edges. The corners are also left in gui_rotrect_corners_6a7b50. */
GUIWindow *GUIWindow::ContainsRotRectPoint(float px, float py, int *depth) {
    GUIWindow *ret;
    float sin_a;
    float cos_a;
    float tx;
    float ty;
    float points[4][2];
    float sides[4][2];
    float normals[4][2];
    float corners[4][2];
    float result[4];
    int i;

    for (GUINamed *c = childList.head; c != NULL; c = c->next) {
        ret = ((GUIWindow *)c)->ContainsRotRectPoint(px - x, py - y, depth);
        if (ret != NULL) {
            if (*depth == 0) {
                return ret;
            }
            (*depth)--;
        }
    }
    sin_a = NuTrigTable[((int)(angle * 182.04445f) >> 1) & 0x7fff];
    cos_a = NuTrigTable[((0x4000 - (int)(angle * -182.04445f)) >> 1) & 0x7fff];
    points[0][0] = 0.0f;
    points[0][1] = 0.0f;
    points[1][0] = 0.0f;
    points[1][1] = 0.0f + h;
    points[2][0] = 0.0f + w;
    points[2][1] = 0.0f + h;
    points[3][0] = 0.0f + w;
    points[3][1] = 0.0f;
    for (i = 0; i < 4; i++) {
        tx = points[i][0] - pivx;
        ty = points[i][1] - pivy;
        points[i][0] = (tx * cos_a) - (ty * sin_a);
        points[i][1] = (ty * cos_a) + (tx * sin_a);
        points[i][0] = points[i][0] + pivx + x;
        points[i][1] = points[i][1] + pivy + y;
        gui_rotrect_corners_6a7b50[i * 2] = points[i][0];
        gui_rotrect_corners_6a7b50[(i * 2) + 1] = points[i][1];
    }
    sides[0][0] = points[1][0] - points[0][0];
    sides[0][1] = points[1][1] - points[0][1];
    sides[1][0] = points[2][0] - points[1][0];
    sides[1][1] = points[2][1] - points[1][1];
    sides[2][0] = points[3][0] - points[2][0];
    sides[2][1] = points[3][1] - points[2][1];
    sides[3][0] = points[0][0] - points[3][0];
    sides[3][1] = points[0][1] - points[3][1];
    for (i = 0; i < 4; i++) {
        normals[i][0] = -sides[i][1];
        normals[i][1] = sides[i][0];
    }
    corners[0][0] = px - points[0][0];
    corners[0][1] = py - points[0][1];
    corners[1][0] = px - points[1][0];
    corners[1][1] = py - points[1][1];
    corners[2][0] = px - points[2][0];
    corners[2][1] = py - points[2][1];
    corners[3][0] = px - points[3][0];
    corners[3][1] = py - points[3][1];
    for (i = 0; i < 4; i++) {
        result[i] = (normals[i][0] * corners[i][0]) + (normals[i][1] * corners[i][1]);
    }
    if (result[0] < 0.0f && result[1] < 0.0f && result[2] < 0.0f && result[3] < 0.0f) {
        if (*depth == 0) {
            return this;
        }
        (*depth)--;
    }
    return NULL;
}

/* The GUI classes' destructors (the deleting ones are the compiler's; GUIMovie's, GUIIcon's and
 * the rest were folded into GUINamed's). */
GUIFont::~GUIFont() {
    if (fnt != NULL) {
        ((void (*)(void *))NuEmptyFolded)(fnt);
    }
    if (qfnt != NULL) {
        NuQFntDestroy((NUQFNT *)qfnt);
    }
}

GUIImage::~GUIImage() {
    if (tid != 0) {
        NuTexDestroy(tid);
    }
    if (mtl != NULL) {
        NuMtlDestroy((NUMTL *)mtl);
    }
}

GUIWindow::~GUIWindow() {
    GUIInteraction *inter = bolt_on_interaction;
    GUIList *list;
    GUIButton *button;
    GUIText *text;

    if (inter != NULL) {
        inter->~GUIInteraction();
        inter->MemPool->Free(inter);
    }
    list = bolt_on_list;
    bolt_on_interaction = NULL;
    if (list != NULL) {
        list->~GUIList();
        list->MemPool->Free(list);
    }
    button = bolt_on_button;
    bolt_on_list = NULL;
    if (button != NULL) {
        button->~GUIButton();
        button->MemPool->Free(button);
    }
    text = bolt_on_text;
    bolt_on_button = NULL;
    if (text != NULL) {
        text->~GUIText();
        text->MemPool->Free(text);
    }
    bolt_on_text = NULL;
}

// GUINamed::~GUINamed

// GUINamed::`scalar deleting destructor'

// GUIFont::`scalar deleting destructor'

// GUIImage::`scalar deleting destructor'

// GUIWindow::`scalar deleting destructor'

/* Loads the image's texture (from an earlier image of the same name, a pak file or the data
 * set's buffer) and builds its material. */
void GUIImage::Load(int set, VARIPTR *Pntr, VARIPTR *End) {
    unsigned int before;
    GUINamed *n;

    if (!loaded) {
        before = Pntr != NULL ? Pntr->intaddr : 0;
        tid = 0;
        for (n = theGuiMaker->m_DataBank[theGuiMaker->m_DataBankCurrent].images.head; n != NULL && n != this; n = n->next) {
            if (NuStrICmp(filename, ((GUIImage *)n)->filename) == 0) {
                tid = ((GUIImage *)n)->tid;
                break;
            }
        }
        if (tid == 0) {
            if (theGuiMaker->m_UseRawScripts == 0) {
                tid = theGuiMaker->m_DataBank[set].LoadImgFromPakFile(filename, &sourcePakFile);
            }
        }
        if (tid == 0) {
            if (End->intaddr - Pntr->intaddr < 0x40000) {
                return;
            }
            tid = NuTexRead(filename, Pntr, *End);
            if (tid == 0) {
                return;
            }
            loaded = 1;
        } else {
            loaded = 1;
            refreshed = 1;
        }
        if (Pntr != NULL && before != 0) {
            size = (int)(Pntr->intaddr - before);
        }
        w = (float)NuTexWidth(tid);
        h = (float)NuTexHeight(tid);
        if (mtl == NULL && Pntr != NULL && End != NULL) {
            mtl = NuMtlCreateBuff(1, Pntr, *End);
            ((NUMTL *)mtl)->attrib.alpha = alpha;
            ((NUMTL *)mtl)->attrib.atst = 1;
            ((NUMTL *)mtl)->attrib.zmode = 3;
            ((NUMTL *)mtl)->attrib.utc = clamped != 0;
            ((NUMTL *)mtl)->attrib.vtc = clamped != 0;
            ((NUMTL *)mtl)->attrib.filter = !unfiltered;
            ((NUMTL *)mtl)->attrib.aref = 0;
            ((NUMTL *)mtl)->attrib.cull = 2;
            ((NUMTL *)mtl)->attrib.lighting = 2;
            ((NUMTL *)mtl)->tid = tid;
            NuMtlUpdate((NUMTL *)mtl);
        } else {
            ((NUMTL *)mtl)->tid = tid;
            NuMtlUpdate((NUMTL *)mtl);
        }
    }
}
