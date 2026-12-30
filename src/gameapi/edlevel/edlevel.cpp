// from matohero src/gameapi/edlevel/edlevel.cpp
#include "gameapi/edlevel/edcontrol.h"
#include "gameapi/edlevel/edspline.h"

#include <stdio.h>
#include <string.h>

extern "C" {
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/nucore/folded.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nu3d/nuqfnt.h"
#include "nu2api/nucore/nustring.h"
#include "gameapi/edtools/edcam.h"
#include "gameapi/edtools/edmain.h"
}

/* The level editor (the one instance, theLevelEditor): it owns the editors (class, spline,
 * ...), the data file they are saved to and read from, the text the controls put in the
 * corners of the screen and the editor list menu. */

NUMTL *edLevel2dMtl;

NUMTL *edLevel3dMtl;

NUMTL *edLevelTexMtl;

EDUIMENU *edLevelActiveMenu;

int edLevelDestroyActiveMenu;

void *g_debugPtr;

MemoryBuffer *g_memPtr;

int g_buffSize;

char *g_filename;

int EdLevelFntScale = 24;

NUFNT *EdLevelFnt;

EDUIATTR EdLevelAttr = {{0x80000000, 0x80ff0000}, {0x80808080, 0x80404040}};

/* The vtables' destructors. */
// EdStream::`scalar deleting destructor'

// EditorSettings::`scalar deleting destructor'

LevelEditor::~LevelEditor() {
}

/* Closes the menu that was opened under the editor list. */
void cbEdLevelDestroy(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
    if (menu == edLevelActiveMenu) {
        edLevelActiveMenu = NULL;
    }
}

void cbEdLevelSetSliderFloat(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    float *f;

    f = (float *)item->uval;
    *f = ((EDUIITEM_SLIDER *)item)->actval;
}

void cbEdLevelSetSliderInt(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    int *i;

    i = (int *)item->uval;
    *i = (int)((EDUIITEM_SLIDER *)item)->actval;
}

void cbEdLevelSetText(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    char *dst;
    char *src;
    char c;

    dst = (char *)item->uval;
    src = ((EDUIITEM_TEXTPICK *)item)->buff;
    do {
        c = *src++;
        *dst++ = c;
    } while (c);
}

void cbEdLevelToggleInt(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    int *ip;

    ip = (int *)item->uval;
    *ip ^= 1;
    item->highlight = *ip & 1;
}

static void cbEdLevelEditorSelect(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    theLevelEditor.CurrentEditor = (BaseEditor *)item->uval;
    edLevelDestroyActiveMenu = 1;
}

void LevelEditor::CloseMenu() {
    eduiMenuDestroy(edLevelActiveMenu);
    edLevelActiveMenu = NULL;
}

/* Puts "Button text" in the button list, once for each bit of bits that has none yet at
 * this priority or above. */
void LevelEditor::AddButtonText(int priority, int bits, char *text) {
    char fulltext[128];
    int i;
    char *ptr;
    int len;

    for (i = 0; i < 32; i++) {
        if (bits & (1 << i)) {
            if (ButtonPriority[i] < priority) {
                sprintf(fulltext, "%s %s", PadText[i], text);
                len = NuStrLen(fulltext) + 1;
                ptr = &TextBuffer[TextBufferPos];
                NuStrCpy(ptr, fulltext);
                TextBufferPos += len;
                ButtonText[i] = ptr;
                ButtonPriority[i] = priority;
            }
        }
    }
}

/* Adds a line to the info text. */
void LevelEditor::AddInfoText(char *text) {
    int i;
    char *ptr;
    int len;

    for (i = 0; i < 32; i++) {
        if (InfoText[i] == NULL) {
            len = NuStrLen(text) + 1;
            ptr = &TextBuffer[TextBufferPos];
            NuStrCpy(ptr, text);
            TextBufferPos += len;
            InfoText[i] = ptr;
            return;
        }
    }
}

/* Draws the info text in a box at the top right. */
void LevelEditor::DrawInfoText(char **text, int lines, int sx, int sy, int sw, int sh, int fntcol, int bkgcol) {
    int dy;
    int yoff;
    int i;
    int x;
    int w;
    int h;
    int _w;
    int y;

    h = 0;
    w = 0;
    NuQFntPushPrintMode(2);
    NuQFntPushCoordinateSystem(NUQFNT_CSMODE_PS2);
    NuQFntSet(system_qfont);
    dy = (int)EDUI_LINES(NuQFntHeight(system_qfont), 1.25f);
    yoff = (int)(EDUI_LINES(NuQFntHeight(system_qfont), 1.0f) + NuQFntBaseline(system_qfont));
    for (i = 0; i < lines; i++) {
        if (text[i] != NULL) {
            _w = (int)NuQFntPrintLenU(system_qfont, text[i]);
            if (_w >> 4 > w) {
                w = _w >> 4;
            }
            h += dy;
        }
    }
    NuQFntPopCoordinateSystem();
    NuQFntPopPrintMode();
    if (h > 0) {
        y = 5;
        x = (sw - w - 5) << 4;
        NuRndrRect2di(x, y * 8, w << 4, h * 8, bkgcol, edLevel2dMtl);
        NuQFntPushPrintMode(2);
        NuQFntPushCoordinateSystem(NUQFNT_CSMODE_PS2);
        NuQFntSet(system_qfont);
        NuQFntSetColour(system_qfont, fntcol);
        for (i = 0; i < lines; i++) {
            if (text[i] != NULL) {
                NuQFntPrintEx(system_qfont, x, yoff + y * 8, 0, text[i]);
                y += dy;
            }
        }
        NuQFntPopCoordinateSystem();
        NuQFntPopPrintMode();
    }
}

/* Draws the button text in a box at the bottom right. */
void LevelEditor::DrawButtonText(char **text, int lines, int sx, int sy, int sw, int sh, int fntcol, int bkgcol) {
    int dy;
    int yoff;
    int i;
    int x;
    int y;
    int w;
    int h;
    int _w;

    h = 0;
    w = 0;
    NuQFntPushPrintMode(2);
    NuQFntPushCoordinateSystem(NUQFNT_CSMODE_PS2);
    NuQFntSet(system_qfont);
    dy = (int)EDUI_LINES(NuQFntHeight(system_qfont), 1.25f);
    yoff = (int)(EDUI_LINES(NuQFntHeight(system_qfont), 1.0f) + NuQFntBaseline(system_qfont));
    for (i = 0; i < lines; i++) {
        if (text[i] != NULL) {
            _w = (int)NuQFntPrintLenU(system_qfont, text[i]);
            if (_w >> 4 > w) {
                w = _w >> 4;
            }
            h += dy;
        }
    }
    NuQFntPopCoordinateSystem();
    NuQFntPopPrintMode();
    if (h > 0) {
        x = sw - (w + 5);
        y = sh - (h + 5);
        NuRndrRect2di(x << 4, y << 3, w << 4, h << 3, bkgcol, edLevel2dMtl);
        NuQFntPushPrintMode(2);
        NuQFntPushCoordinateSystem(NUQFNT_CSMODE_PS2);
        NuQFntSet(system_qfont);
        NuQFntSetColour(system_qfont, fntcol);
        for (i = 0; i < lines; i++) {
            if (text[i] != NULL) {
                NuQFntPrintEx(system_qfont, x << 4, yoff + (y << 3), 0, text[i]);
                y += dy;
            }
        }
        NuQFntPopCoordinateSystem();
        NuQFntPopPrintMode();
    }
}

/* The editor's materials, and the shared constants of the text it draws. */
void edLevelInit() {
    edLevel2dMtl = NuMtlCreate(1);
    edLevel2dMtl->diffuse.r = 0.5f;
    edLevel2dMtl->diffuse.g = 0.5f;
    edLevel2dMtl->diffuse.b = 0.5f;
    edLevel2dMtl->attrib.cull = 2;
    edLevel2dMtl->attrib.zmode = 3;
    edLevel2dMtl->alpha = 1.0f;
    edLevel2dMtl->attrib.alpha = 1;
    edLevel2dMtl->attrib.colour = 1;
    NuMtlUpdate(edLevel2dMtl);
    edLevel3dMtl = NuMtlCreate(1);
    edLevel3dMtl->diffuse.r = 0.5f;
    edLevel3dMtl->diffuse.g = 0.5f;
    edLevel3dMtl->diffuse.b = 0.5f;
    edLevel3dMtl->alpha = 1.0f;
    edLevel3dMtl->attrib.alpha = 0;
    edLevel3dMtl->attrib.lighting = 2;
    edLevel3dMtl->attrib.colour = 1;
    NuMtlUpdate(edLevel3dMtl);
    edLevelTexMtl = NuMtlCreate(1);
    edLevelTexMtl->diffuse.r = 0.5f;
    edLevelTexMtl->diffuse.g = 0.5f;
    edLevelTexMtl->diffuse.b = 0.5f;
    edLevelTexMtl->attrib.cull = 2;
    edLevelTexMtl->attrib.zmode = 3;
    edLevelTexMtl->alpha = 1.0f;
    edLevelTexMtl->attrib.alpha = 0;
    edLevelTexMtl->attrib.colour = 1;
    NuMtlUpdate(edLevelTexMtl);
    ((void (*)(NUFNT *))NuEmptyFolded)(EdLevelFnt);
    ((void (*)(int, int))NuEmptyFolded)(EdLevelFntScale, EdLevelFntScale);
}

void LevelEditor::Render() {
    NUCAMERA *cam;
    float f;

    cam = edmainGetCamera();
    f = edcamGetDist();
    f += f;
    if (f > global_camera.farclip) {
        cam->farclip = f;
    }
    edcamSet();
    EdDrawCross(edCursorPos, 1.0f, 0xffffff);
    if (CurrentEditor) {
        CurrentEditor->Render();
    }
    NuEmptyFolded();
    DrawInfoText(InfoText, 32, info_x, info_y, info_w, info_h, info_fntcol, info_bkgcol);
    DrawButtonText(ButtonText, 32, button_x, button_y, button_w, button_h, button_fntcol, button_bkgcol);
    if (edLevelActiveMenu) {
        eduiMenuRender(edLevelActiveMenu);
    }
}

// EdFileInputStream::`scalar deleting destructor'

/* Starts the editors and the subsystems, and sets the file buffer aside. */
void LevelEditor::Initalise(VARIPTR &mem, VARIPTR &end, int EDITMODE) {
    BaseEditor *edit;

    EditMode = EDITMODE;
    if (EDITMODE) {
        FileBufferStart.intaddr = (mem.intaddr + 0xf) & ~0xf;
        mem.intaddr = ((mem.intaddr + 0xf) & ~0xf) + 0x10000;
        FileBufferEnd = mem;
    }
    Editors.Append((BaseEditor *)&theClassEditor);
    Editors.Append((BaseEditor *)&theSplineEditor);
    for (edit = Editors.head; edit != NULL; edit = edit->next) {
        edit->Initialise(mem, end, EDITMODE);
    }
    CurrentEditor = (BaseEditor *)&theClassEditor;
    theEdSystem.Initalise(mem, end, EDITMODE);
}

/* Reads one block of editor data from a data file in memory, passing each block to the
 * editor that knows it. */
void LevelEditor::ReadData(DATAPTR *ptr) {
    int read_block;
    DATAPTR start;
    BaseEditor *edit;

    start = *ptr;
    ptr->s8 += 0x10;
    while (ptr->s8 < start.s8 + start.block->size) {
        read_block = 0;
        for (edit = Editors.head; edit != NULL && !read_block; edit = edit->next) {
            read_block = edit->ReadBlock(ptr);
        }
        if (!read_block) {
            ptr->s8 += ptr->block->size;
        }
    }
    ptr->s8 = start.s8 + start.block->size;
}

int LevelEditor::ReadStream(char *Filename, MemoryBuffer *EdMem, MemoryBuffer *TempMem) {
    EdFileInputStream stream(EdMem, TempMem);
    BaseEditor *editor;
    int bytes;
    int fh;
    int i;
    int count;
    int ok;
    char *name;
    void *buff_ptr;
    int size;

    ok = 0;
    NuStrCpy(Streamname, Filename);
    buff_ptr = TempMem->MemPtr->voidptr;
    size = TempMem->Remaining;
    bytes = NuFileLoadBuffer(Filename, buff_ptr, size);
    g_debugPtr = buff_ptr;
    g_memPtr = TempMem;
    g_buffSize = size;
    g_filename = Filename;
    if (bytes > 0) {
        TempMem->MemAlloc(bytes, 1, 0);
        fh = NuMemFileOpen(buff_ptr, bytes, NUFILE_READ);
        if (fh) {
            stream.Open(fh, 3);
            if (stream.BeginBlock("FileInfo")) {
                stream.Serialise(FileRevision);
                stream.EndBlock();
            }
            if (stream.BeginBlock("Settings")) {
                Settings.Serialise(stream);
                stream.EndBlock();
            }
            if (stream.BeginBlock("Editors")) {
                stream.Serialise(count);
                for (i = 0; i < count; i++) {
                    name = stream.BeginBlock(NULL);
                    for (editor = Editors.head; editor != NULL; editor = editor->next) {
                        if (NuStrICmp(editor->GetName(), name) == 0) {
                            break;
                        }
                    }
                    if (editor != NULL) {
                        editor->Serialise(stream);
                    }
                    stream.EndBlock();
                }
                stream.EndBlock();
            }
            NuFileClose(fh);
            ok = 1;
        }
    }
    return ok;
}

int LevelEditor::WriteStream(char *Filename, MemoryBuffer *TempMem) {
    EdFileOutputStream stream;
    BaseEditor *editor;
    int size;
    int count;
    int fh;
    int ok;
    void *buff_ptr;

    ok = 0;
    fh = NuMemFileOpen(buff_ptr = TempMem->MemPtr->voidptr, TempMem->GetRemaining(), NUFILE_WRITE);
    if (fh) {
        stream.Open(fh, 3);
        FileRevision++;
        stream.BeginBlock("FileInfo");
        stream.Serialise(FileRevision);
        stream.EndBlock();
        stream.BeginBlock("Settings");
        Settings.Serialise(stream);
        stream.EndBlock();
        stream.BeginBlock("Editors");
        count = Editors.m_count;
        stream.Serialise(count);
        for (editor = Editors.head; editor != NULL; editor = editor->next) {
            stream.BeginBlock(editor->GetName());
            editor->Serialise(stream);
            stream.EndBlock();
        }
        stream.EndBlock();
        size = NuFilePos(fh);
        stream.Close();
        NuFileClose(fh);
        fh = NuFileOpen(Filename, NUFILE_WRITE);
        if (fh) {
            NuFileWrite(fh, buff_ptr, size);
            NuFileClose(fh);
            ok = 1;
        }
    }
    return ok;
}

/* The editor list: a menu of the editors, selecting one makes it current. */
void LevelEditor::CreateEditorList(EDUIMENU *menu) {
    EDUIMENU *submenu;
    BaseEditor *edit;

    submenu = eduiMenuCreate(menu->x + 10, menu->y + 10, 180, 250, EdLevelFnt, cbEdLevelDestroy, "Editor List");
    if (submenu) {
        for (edit = Editors.head; edit != NULL; edit = edit->next) {
            eduiMenuAddItem(submenu, eduiItemSelCreate((unsigned int)edit, &EdLevelAttr, 0, 0, cbEdLevelEditorSelect, edit->GetName()));
        }
        eduiMenuAttach(menu, submenu);
    }
}

void edLevelRender() {
    theLevelEditor.Render();
}

/* Names a pad button's bits in the button text. */
__inline void LevelEditor::SetPadText(int bits, char *text) {
    int i;

    for (i = 0; i < 32; i++) {
        if (bits & (1 << i)) {
            PadText[i] = text;
        }
    }
}

LevelEditor::LevelEditor() {
    edCursorPos.x = 0.0f;
    edCursorPos.y = 0.0f;
    edCursorPos.z = 0.0f;
    edCursorPos.w = 1.0f;
    edCursorAx = 0;
    edCursorAy = 0;
    edCursorAyPrev = 0;
    edCursorActive = 1;
    MenuEnabled = 1;
    info_x = 0;
    info_y = 0;
    info_w = 640;
    info_h = 450;
    info_fntcol = 0x80808080;
    info_bkgcol = 0x40000000;
    button_x = 0;
    button_y = 0;
    button_w = 640;
    button_h = 450;
    button_fntcol = 0x80000000;
    button_bkgcol = 0x80808080;
    SetPadText(0x1000, "D-Up");
    SetPadText(0x4000, "D-Down");
    SetPadText(0x8000, "D-Left");
    SetPadText(0x2000, "D-Right");
    SetPadText(0x10, "Triangle");
    SetPadText(0x40, "Cross");
    SetPadText(0x80, "Square");
    SetPadText(0x20, "Circle");
    SetPadText(0x4, "L1");
    SetPadText(0x1, "L2");
    SetPadText(0x8, "R1");
    SetPadText(0x2, "R2");
    SetPadText(0x200, "L3");
    SetPadText(0x400, "R1");
    SetPadText(0x800, "START");
    SetPadText(0x100, "SELECT");
}

int LevelEditor::Load(char *filename, VARIPTR *mem, VARIPTR *end) {
    MemoryBuffer EdMem;
    MemoryBuffer TempMem;
    char *ptr;
    int ok;
    DATAPTR data_ptr;
    int bytes;

    theEdSystem.Reset(*mem, *end);
    EdMem.Initialise(mem, end);
    if (EditMode == 0) {
        FileBufferEnd = *end;
        FileBufferStart.s8 = end->s8 - 0x10000;
    }

    FileBufferPtr = FileBufferStart;
    TempMem.Initialise(&FileBufferPtr, &FileBufferEnd);
    VARIPTR &Mem = FileBufferPtr;
    VARIPTR &End = FileBufferEnd;
    if (filename) {
        NuStrCpy(Filename, filename);
    }
    NuStrCpy(Streamname, Filename);
    ptr = NuStrRChr(Streamname, '.');
    if (ptr) {
        *ptr = '\0';
    }
    NuStrCat(Streamname, ".job");
    ok = ReadStream(Streamname, &EdMem, &TempMem);
    if (!ok) {
        void *buff_ptr = Mem.voidptr;
        int Size = (int)(End.s8 - (char *)buff_ptr);
        bytes = NuFileLoadBuffer(Filename, buff_ptr, Size);
        if (bytes > 0) {
            data_ptr.voidptr = buff_ptr;
            Mem.s8 += bytes;
            ReadData(&data_ptr);
            return 1;
        }
    }
    return ok;
}

/* Saves the editors' data (to the .job file) and puts up a message saying whether it
 * worked. */
void cbEdLevelSave(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    MemoryBuffer TempMem;
    VARIPTR *Mem;
    VARIPTR *End;
    EDUIMENU *submenu;

    Mem = &theLevelEditor.FileBufferPtr;
    End = &theLevelEditor.FileBufferEnd;
    *Mem = theLevelEditor.FileBufferStart;
    TempMem.Initialise(Mem, End);
    if (theLevelEditor.WriteStream(theLevelEditor.Streamname, &TempMem)) {
        submenu = eduiMenuCreate(menu->x + 10, menu->y + 10, 180, 250, EdLevelFnt, cbEdLevelDestroy, "Save File");
        if (submenu) {
            eduiMenuAddItem(submenu, eduiItemSelCreate(1, &EdLevelAttr, 0, 0, cbEdLevelDestroyOnSelect, "Save Ok"));
            eduiMenuFitWidth(submenu, 5);
            eduiMenuAttach(menu, submenu);
        }
    } else {
        submenu = eduiMenuCreate(menu->x + 10, menu->y + 10, 180, 250, EdLevelFnt, cbEdLevelDestroy, "Editor List");
        if (submenu) {
            eduiMenuAddItem(submenu,
                            eduiItemSelCreate(1, &EdLevelAttr, 0, 0, cbEdLevelDestroyOnSelect, "Save Failed! Have you got the LOCK?"));
            eduiMenuFitWidth(submenu, 5);
            eduiMenuAttach(menu, submenu);
        }
    }
}

/* The "Editors..." item: opens the editor list. */
static void cbEdLevelEditorList(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    theLevelEditor.CreateEditorList(menu);
}

/* The "Options..." item: a menu with the data file's save and the editor settings. */
static void cbEdLevelSettingsMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;

    submenu = eduiMenuCreate(menu->x + 10, menu->y + 10, 180, 250, EdLevelFnt, cbEdLevelDestroy, "Options");
    if (submenu) {
        eduiMenuAddItem(submenu, eduiItemSelCreate(1, &EdLevelAttr, 0, 0, cbEdLevelSave, "Save Data"));
        theLevelEditor.Settings.AddMenuItems(submenu);
        eduiMenuAttach(menu, submenu);
    }
}

/* The editor's menu: the editor list, the options and the current editor's items. */
void LevelEditor::CreateMenu() {
    EDUIMENU *menu;

    menu = eduiMenuCreate(160, 50, 300, 250, EdLevelFnt, cbEdLevelDestroy, "Level Editor");
    if (menu) {
        eduiMenuAddItem(menu, eduiItemSelCreate(1, &EdLevelAttr, 0, 0, cbEdLevelEditorList, "Editors..."));
        eduiMenuAddItem(menu, eduiItemSelCreate(0, &EdLevelAttr, 0, 0, cbEdLevelSettingsMenu, "Options..."));
        if (CurrentEditor) {
            CurrentEditor->AddMenuItems(menu);
        }
    }
    edLevelActiveMenu = menu;
}

/* The editor module's enter function: every editor is entered, with no menu open. */
void edLevelEnter() {
    BaseEditor *edit;

    for (edit = theLevelEditor.Editors.head; edit != NULL; edit = edit->next) {
        edit->Enter();
    }
    edLevelActiveMenu = NULL;
}

/* The editor module's leave function. */
void edLevelLeave() {
    BaseEditor *edit;

    for (edit = theLevelEditor.Editors.head; edit != NULL; edit = edit->next) {
        edit->Exit();
    }
}

/* One frame of the editor: opens the menu on request, and otherwise moves the cursor and
 * runs the current editor. Returns 1 to leave the editor. */
int LevelEditor::Process(float frametime, NUPAD *ctlpad) {
    TextBufferPos = 0;
    memset(InfoText, 0, sizeof(InfoText));
    memset(ButtonText, 0, sizeof(ButtonText));
    memset(ButtonPriority, 0, sizeof(ButtonPriority));
    if (edLevelActiveMenu == NULL && MenuEnabled != 0 && (ctlpad->paddata_db & 0x80)) {
        theLevelEditor.CreateMenu();
    }
    if (edLevelDestroyActiveMenu != 0) {
        eduiMenuDestroy(edLevelActiveMenu);
        edLevelActiveMenu = NULL;
        edLevelDestroyActiveMenu = 0;
    }
    if (ctlpad->paddata_db & 0x800) {
        return 1;
    }
    Input.Update(edCursorPos, ctlpad, frametime);
    if (edLevelActiveMenu != NULL) {
        ((void (*)(NUFNT *))NuEmptyFolded)(EdLevelFnt);
        ((void (*)(int, int))NuEmptyFolded)(EdLevelFntScale, EdLevelFntScale);
        eduiMenuProcess(edLevelActiveMenu, frametime, ctlpad);
        Input.Remove(0x5050);
        return 0;
    }
    if (edCursorActive != 0) {
        edCursorAyPrev = edCursorAy;
        edcamMove(ctlpad);
        edcamGetPosAng((NUVEC *)&edCursorPos, &edCursorAx, &edCursorAy);
    }
    if (CurrentEditor != NULL) {
        CurrentEditor->Process(Input);
    }
    return 0;
}

/* The editor module's process function. */
int edLevelProc(float frametime, NUPAD *ctlpad) {
    return theLevelEditor.Process(frametime, ctlpad);
}

/* Closes the menu an item belongs to: a select callback for the editor's message boxes. */
void cbEdLevelDestroyOnSelect(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

/* The editor's registration. */
EDREG EdLevelDesc = {NULL, NULL, "Level Editor", edLevelInit, NuEmptyFolded, edLevelEnter,  edLevelLeave,
                     NULL, NULL, NULL,           0x3156454c,  edLevelProc,   edLevelRender, 0};
