// from matohero src/gameapi/edlevel/edcontrol.cpp
#include "gameapi/edlevel/edcontrol.h"

#include <stdio.h>

extern "C" {
#include "nu2api/nucore/nustring.h"
#include "nu2api/nu3d/nuqfnt.h"
#include "nu2api/numath/nufloat.h"
#include "gameapi/edtools/edcam.h"
}

/* The level editor's controls: the input context the editor hands them, and one control
 * class per kind of member (bit flags, int, float, vector, matrix, string, ...). */

/* Moves the editor's cursor, and the editor camera with it (name ours). */
void LevelEditor::SetCursorPos(VuVec &pos) {
    edCursorPos = pos;
    edcamSetPos((NUVEC *)&edCursorPos);
}

EdInputContext::EdInputContext() {
    repeat = 0;
    released = 0;
    pressed = 0;
    buttons = 0;
}

void EdInputContext::Update(VuVec &CURSORPOS, NUPAD *PAD, float FRAMETIME) {
    float t;

    CursorPos = CURSORPOS;
    t = RepeatTime + 0.2f;
    Pad = PAD;
    Frametime = FRAMETIME;
    pressed = PAD->paddata_db;
    released = PAD->paddata_dbr;
    buttons = PAD->paddata;
    repeat = 0;
    RepeatTime = t;
    if (t > 1.0f || pressed) {
        RepeatTime = 0.0f;
        repeat = PAD->paddata;
    }
}

__inline void EdInputContext::Remove(int bits) {
    int xbits = ~bits;

    pressed &= xbits;
    released &= xbits;
    buttons &= xbits;
    repeat &= xbits;
    Pad->paddata &= xbits;
    Pad->paddata_db &= xbits;
    Pad->paddata_dbr &= xbits;
}

/* Fills the control's item rectangle and prints its text; returns the text height. */
int EdRenderControlText(EDUIMENU *menu, EDUIITEM *item, int x, int y, int w, int sel, char *text) {
    int h;
    int yoff;

    item->xp = x;
    item->yp = y;
    h = (int)(NuQFntHeight(system_qfont) * 0.15625f);
    yoff = (int)(NuQFntHeight(system_qfont) * 0.125f + NuQFntBaseline(system_qfont));
    NuRndrRect2di(x << 4, y << 3, w << 4, h << 3, item->attr.bcol[item->highlight & 1], uimtls[ui_bgmtl]);
    NuQFntSet(system_qfont);
    NuQFntSetColour(system_qfont, item->attr.acol[item->highlight & 1]);
    switch (item->text_alignment) {
        case 0:
            NuQFntPrintEx(system_qfont, x << 4, yoff + (y << 3), 0, text);
            break;
        case 1:
            NuQFntPrintEx(system_qfont, (x + w) << 4, yoff + (y << 3), 1, text);
            break;
        default:
            NuQFntPrintEx(system_qfont, (x * 2 + w) << 3, yoff + (y << 3), item->text_alignment, text);
            break;
    }
    return h;
}

__inline EdControl::EdControl() {
}

void EdControl::AddMenuItem(EDUIMENU *menu, EdRef *Ref, void *Object) {
    eduiMenuAddItem(menu, eduiItemSelCreate(0, &EdLevelAttr, 0, 0, NULL, Ref->Name));
    edui_last_item->text_alignment = 0;
}

void EdControl::Process(EdInputContext &Input) {
}

void EdControl::Render() {
}

EdBitToggleControl::EdBitToggleControl(BITFLAG *bitFlags) {
    BitFlags = bitFlags;
}

static EdBitToggleControl *edBitToggleControl;

/* Toggles one of the flags' bits in the edited member. */
void cbEdLevelSetBit(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    int mask;
    int bits;

    if (edBitToggleControl) {
        mask = 1 << item->uval;
        edBitToggleControl->pRef->GetMemberData(edBitToggleControl->pObject, EdType_Int, &bits, 0);
        if (mask & bits) {
            bits &= ~mask;
            item->highlight = 0;
        } else {
            bits |= mask;
            item->highlight = 1;
        }
        edBitToggleControl->pRef->SetMemberData(edBitToggleControl->pObject, EdType_Int, &bits, 0);
    }
}

static void cbCreateBitFlagList(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    int mask;
    EDUIMENU *submenu;

    edBitToggleControl = (EdBitToggleControl *)item->uval;
    submenu = eduiMenuCreate(menu->x + 10, menu->y + 10, 180, 250, EdLevelFnt, cbEdLevelDestroy, "Bit Control");
    int i;
    if (submenu) {
        int bits;
        for (i = 0; edBitToggleControl->BitFlags[i].flagId != -1; i++) {
            mask = 1 << edBitToggleControl->BitFlags[i].flagId;
            edBitToggleControl->pRef->GetMemberData(edBitToggleControl->pObject, EdType_Int, &bits, 0);
            eduiMenuAddItem(submenu, eduiItemCheckCreate(edBitToggleControl->BitFlags[i].flagId, &EdLevelAttr, (bits & mask) != 0, 0,
                                                         cbEdLevelSetBit, edBitToggleControl->BitFlags[i].flagDesc));
        }
        submenu->locked = 1;
        eduiMenuAttach(menu, submenu);
        eduiMenuFitWidth(submenu, 5);
    }
}

static int cbRenderBitControl(EDUIMENU *menu, EDUIITEM *item, int x, int y, int w, int sel) {
    char text[128];

    sprintf(text, "%s Bits:", item->txt);
    return EdRenderControlText(menu, item, x, y, w, sel, text);
}

void EdBitToggleControl::AddMenuItem(EDUIMENU *menu, EdRef *Ref, void *Object) {
    pRef = Ref;
    pObject = Object;
    eduiMenuAddItem(menu, eduiItemSelCreate((unsigned int)this, &EdLevelAttr, 0, 0, cbCreateBitFlagList, Ref->Name));
    edui_last_item->text_alignment = 0;
    edui_last_item->Render = cbRenderBitControl;
}

EdIntControl::EdIntControl(int Min, int Max) {
    Start = Min;
    Range = Max - Min;
}

static void cbEdControlSetSliderInt(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EdControl *control;
    int val;

    control = (EdControl *)item->uval;
    val = (int)((EDUIITEM_SLIDER *)item)->actval;
    control->pRef->SetMemberData(control->pObject, EdType_Int, &val, 0);
}

static void cbCreateIntSlider(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EdIntControl *control;
    EDUIMENU *submenu;
    int val;

    control = (EdIntControl *)item->uval;
    submenu = eduiMenuCreate(menu->x + 10, menu->y + 10, 180, 250, EdLevelFnt, cbEdLevelDestroy, "Integer Control");
    if (submenu) {
        control->pRef->GetMemberData(control->pObject, EdType_Int, &val, 0);
        eduiMenuAddItem(submenu, eduiItemSliderCreateInt((unsigned int)control, &EdLevelAttr, 0, cbEdControlSetSliderInt, control->Start,
                                                         control->Range, val, item->txt));
        submenu->locked = 1;
        eduiMenuAttach(menu, submenu);
        eduiMenuFitWidth(submenu, 5);
    }
}

static int cbRenderIntControl(EDUIMENU *menu, EDUIITEM *item, int x, int y, int w, int sel) {
    EdControl *control;
    char text[128];
    int val;

    control = (EdControl *)item->uval;
    control->pRef->GetMemberData(control->pObject, EdType_Int, &val, 0);
    sprintf(text, "%s %d", item->txt, val);
    return EdRenderControlText(menu, item, x, y, w, sel, text);
}

void EdIntControl::AddMenuItem(EDUIMENU *menu, EdRef *Ref, void *Object) {
    pRef = Ref;
    pObject = Object;
    eduiMenuAddItem(menu, eduiItemSelCreate((unsigned int)this, &EdLevelAttr, 0, 0, cbCreateIntSlider, Ref->Name));
    edui_last_item->text_alignment = 0;
    edui_last_item->Render = cbRenderIntControl;
}

EdFloatControl::EdFloatControl(int Min, int Max) {
    Start = (float)Min;
    Range = (float)(Max - Min);
}

static void cbEdControlSetSliderFloat(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EdControl *control;
    float val;

    control = (EdControl *)item->uval;
    val = ((EDUIITEM_SLIDER *)item)->actval;
    control->pRef->SetMemberData(control->pObject, EdType_Float, &val, 0);
}

static void cbCreateFloatSlider(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EdFloatControl *control;
    EDUIMENU *submenu;
    float val;

    control = (EdFloatControl *)item->uval;
    submenu = eduiMenuCreate(menu->x + 10, menu->y + 10, 180, 250, EdLevelFnt, cbEdLevelDestroy, "Float Control");
    if (submenu) {
        control->pRef->GetMemberData(control->pObject, EdType_Float, &val, 0);
        eduiMenuAddItem(submenu, eduiItemSliderCreate((unsigned int)control, &EdLevelAttr, 0, cbEdControlSetSliderFloat, control->Start,
                                                      control->Range, val, item->txt));
        submenu->locked = 1;
        eduiMenuAttach(menu, submenu);
        eduiMenuFitWidth(submenu, 5);
    }
}

static int cbRenderFloatControl(EDUIMENU *menu, EDUIITEM *item, int x, int y, int w, int sel) {
    EdControl *control;
    char text[128];
    float val;

    control = (EdControl *)item->uval;
    control->pRef->GetMemberData(control->pObject, EdType_Float, &val, 0);
    sprintf(text, "%s %.2f", item->txt, val);
    return EdRenderControlText(menu, item, x, y, w, sel, text);
}

void EdFloatControl::AddMenuItem(EDUIMENU *menu, EdRef *Ref, void *Object) {
    pRef = Ref;
    pObject = Object;
    eduiMenuAddItem(menu, eduiItemSelCreate((unsigned int)this, &EdLevelAttr, 0, 0, cbCreateFloatSlider, Ref->Name));
    eduiItemSliderSetGranularity(edui_last_item, 1.0f);
    edui_last_item->text_alignment = 0;
    edui_last_item->Render = cbRenderFloatControl;
}

EdVectorControl::EdVectorControl() {
}

static int cbRenderVectorControl(EDUIMENU *menu, EDUIITEM *item, int x, int y, int w, int sel) {
    EdControl *control;
    VuVec v;
    char text[128];

    control = (EdControl *)item->uval;
    control->pRef->GetMemberData(control->pObject, EdType_VuVec, &v, 0);
    sprintf(text, item->txt, v.x, v.y, v.z);
    return EdRenderControlText(menu, item, x, y, w, sel, text);
}

void EdVectorControl::AddMenuItem(EDUIMENU *menu, EdRef *Ref, void *Object) {
    char text[128];

    pRef = Ref;
    pObject = Object;
    NuStrCpy(text, Ref->Name);
    NuStrCat(text, " (%.2f,%.2f,%.2f)");
    eduiMenuAddItem(menu, eduiItemSelCreate((unsigned int)this, &EdLevelAttr, 0, 0, NULL, text));
    edui_last_item->text_alignment = 0;
    edui_last_item->Render = cbRenderVectorControl;
}

void EdVectorControl::Process(EdInputContext &Input) {
    if (Input.CursorOverPropertyObject) {
        theLevelEditor.AddButtonText(2, 0x40, "Move current object");
        if (Input.buttons & 0x40) {
            Input.Remove(0x40);
            pRef->SetMemberData(pObject, EdType_VuVec, &theLevelEditor.edCursorPos, 0);
        }
    }
}

EdMatrixControl::EdMatrixControl() {
}

static int cbRenderMatrixControl(EDUIMENU *menu, EDUIITEM *item, int x, int y, int w, int sel) {
    EdControl *control;
    VuMtx m;
    char text[128];

    control = (EdControl *)item->uval;
    control->pRef->GetMemberData(control->pObject, EdType_VuMtx, &m, 0);
    sprintf(text, item->txt, m.m[3][0], m.m[3][1], m.m[3][2]);
    return EdRenderControlText(menu, item, x, y, w, sel, text);
}

void EdMatrixControl::AddMenuItem(EDUIMENU *menu, EdRef *Ref, void *Object) {
    char text[128];

    pRef = Ref;
    pObject = Object;
    NuStrCpy(text, Ref->Name);
    NuStrCat(text, " (%.2f,%.2f,%.2f)");
    eduiMenuAddItem(menu, eduiItemSelCreate((unsigned int)this, &EdLevelAttr, 0, 0, NULL, text));
    edui_last_item->text_alignment = 0;
    edui_last_item->Render = cbRenderMatrixControl;
}

void EdMatrixControl::Process(EdInputContext &Input) {
    VuMtx m;

    if (Input.CursorOverPropertyObject) {
        theLevelEditor.AddButtonText(2, 0x40, "Move current object");
        if (Input.buttons & 0x40) {
            Input.Remove(0x40);
            pRef->GetMemberData(pObject, EdType_VuMtx, &m, 0);
            m.m[3][0] = theLevelEditor.edCursorPos.x;
            m.m[3][1] = theLevelEditor.edCursorPos.y;
            m.m[3][2] = theLevelEditor.edCursorPos.z;
            m.m[3][3] = 1.0f;
            pRef->SetMemberData(pObject, EdType_VuMtx, &m, 0);
        }
    }
}

__inline EdStringControl::EdStringControl() {
}

__inline void EdStringControl::GetVal(char *buf, int len) {
    if (pRef->Id == EdType_String) {
        pRef->GetMemberData(pObject, EdType_String, buf, 0);
    }
}

__inline void EdStringControl::SetVal(char *buf) {
    if (pRef->Id == EdType_String) {
        pRef->SetMemberData(pObject, EdType_String, buf, 0);
    }
}

static void cbSetTextStringControl(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EdStringControl *control;

    control = (EdStringControl *)item->uval;
    if (control->pRef->Id == EdType_String) {
        control->pRef->SetMemberData(control->pObject, EdType_String, ((EDUIITEM_TEXTPICK *)item)->buff, 0);
    }
}

void EdStringControl::AddMenuItem(EDUIMENU *menu, EdRef *Ref, void *Object) {
    char text[128];

    pRef = Ref;
    pObject = Object;
    if (Ref->Id == EdType_String) {
        Ref->GetMemberData(Object, EdType_String, text, 0);
    }
    eduiMenuAddItem(menu, eduiItemTextPickCreate((unsigned int)this, &EdLevelAttr, cbSetTextStringControl, Ref->Name));
    NuStrCpy(((EDUIITEM_TEXTPICK *)edui_last_item)->buff, text);
    ((EDUIITEM_TEXTPICK *)edui_last_item)->maxlen = (short)Ref->Size;
    edui_last_item->text_alignment = 0;
}

EdSpecialObjectControl::EdSpecialObjectControl() {
    NuSpecialClear(&nearestsph);
}

static EdSpecialObjectControl *edSpecilObjectControl;

/* Sets the member to the special the item stands for. */
static void cbSelectSpecialObject(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    NUHSPECIAL obj;

    if (edSpecilObjectControl) {
        NuGScnGetSpecial(&obj, theLevelEditor.Scene, (int)item->uval);
        edSpecilObjectControl->pRef->SetMemberData(edSpecilObjectControl->pObject, EdType_NuHSpecial, &obj, 0);
    }
}

static void cbCreateSpecialObjectList(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;
    NUHSPECIAL obj;
    NUHSPECIAL current;
    NUGSCN *Scene;
    int i;
    int num;

    edSpecilObjectControl = (EdSpecialObjectControl *)item->uval;
    submenu = eduiMenuCreate(menu->x + 10, menu->y + 10, 180, 250, EdLevelFnt, cbEdLevelDestroy, "Editor List");
    if (submenu) {
        Scene = theLevelEditor.Scene;
        num = NuGScnNumSpecials(Scene);
        edSpecilObjectControl->pRef->GetMemberData(edSpecilObjectControl->pObject, EdType_NuHSpecial, &current, 0);
        for (i = 0; i < num; i++) {
            NuGScnGetSpecial(&obj, Scene, i);
            eduiMenuAddItem(submenu, eduiItemSelCreate(i, &EdLevelAttr, 0, 0, cbSelectSpecialObject, NuSpecialGetName(&obj)));
            if (NuSpecialCompare(&obj, &current)) {
                submenu->curr = edui_last_item;
            }
        }
        submenu->locked = 1;
        eduiMenuAttach(menu, submenu);
        eduiMenuFitWidth(submenu, 5);
    }
}

static int cbRenderSpecialObjectControl(EDUIMENU *menu, EDUIITEM *item, int x, int y, int w, int sel) {
    EdControl *control;
    NUHSPECIAL sph;
    char text[128];

    control = (EdControl *)item->uval;
    control->pRef->GetMemberData(control->pObject, EdType_NuHSpecial, &sph, 0);
    sprintf(text, item->txt, NuSpecialGetName(&sph));
    return EdRenderControlText(menu, item, x, y, w, sel, text);
}

void EdSpecialObjectControl::AddMenuItem(EDUIMENU *menu, EdRef *Ref, void *Object) {
    char text[128];

    pRef = Ref;
    pObject = Object;
    NuStrCpy(text, Ref->Name);
    NuStrCat(text, " \"%s\"");
    eduiMenuAddItem(menu, eduiItemSelCreate((unsigned int)this, &EdLevelAttr, 0, 0, cbCreateSpecialObjectList, text));
    edui_last_item->text_alignment = 0;
    edui_last_item->Render = cbRenderSpecialObjectControl;
}

/* Picks the special nearest the cursor; a button press selects it (or the one under the
 * cursor). */
void EdSpecialObjectControl::Process(EdInputContext &Input) {
    NUHSPECIAL obj;
    NUHSPECIAL min_obj;
    NUGSCN *Scene;
    NUVEC *p;
    VuVec pos;
    VuVec dv;
    VuVec min_pos;
    float radius;
    float min_dist2;
    int RadiusCheck;
    int i;
    int num;
    float fMagSqr;
    float f;
    char text[128];

    RadiusCheck = ~((unsigned int)Input.pressed >> 8) & 1;
    Scene = theLevelEditor.Scene;
    min_dist2 = 3.4028235e+38f;
    num = NuGScnNumSpecials(Scene);
    NuSpecialClear(&min_obj);
    for (i = 0; i < num; i++) {
        NuGScnGetSpecial(&obj, Scene, i);
        p = NuSpecialGetPos(&obj);
        pos.x = p->x;
        pos.y = p->y;
        pos.z = p->z;
        dv = Input.CursorPos - pos;
        fMagSqr = dv.x * dv.x + dv.y * dv.y + dv.z * dv.z;
        if (fMagSqr < min_dist2) {
            min_dist2 = fMagSqr;
            min_obj = obj;
            min_pos = pos;
        }
    }
    if (NuSpecialExistsFn(&min_obj) && RadiusCheck) {
        NuSpecialGetRadius(&min_obj, (NUVEC *)&pos, &radius);
        f = NuFsqrt(min_dist2);
        if (f > radius) {
            NuSpecialClear(&min_obj);
        }
    }
    if (NuSpecialExistsFn(&min_obj)) {
        nearestsph = min_obj;
        if (Input.pressed & 0x140) {
            Input.Remove(0x40);
            pRef->SetMemberData(pObject, EdType_NuHSpecial, &min_obj, 0);
            theLevelEditor.edCursorPos = min_pos;
            edcamSetPos((NUVEC *)&theLevelEditor.edCursorPos);
        }
        sprintf(text, "special : %s", NuSpecialGetName(&nearestsph));
        theLevelEditor.AddInfoText(text);
        theLevelEditor.AddButtonText(2, 0x40, "Select cursor special");
        Input.Remove(0x100);
    } else {
        NuSpecialClear(&nearestsph);
    }
    theLevelEditor.AddButtonText(2, 0x100, "Select nearest special");
}

/* Marks the special with a sphere. */
void EdSpecialObjectControl::Render() {
    VuVec cntr;
    VuVec pos;
    NUVEC *p;
    float radius;

    if (NuSpecialExistsFn(&nearestsph)) {
        p = NuSpecialGetPos(&nearestsph);
        pos.x = p->x;
        pos.y = p->y;
        pos.z = p->z;
        NuSpecialGetRadius(&nearestsph, (NUVEC *)&cntr, &radius);
        EdDrawSphere(pos, radius, 1.0f, 0x80808080);
    }
}

EdSpecialObjectNameControl::EdSpecialObjectNameControl() {
    NuSpecialClear(&nearestsph);
}

static EdSpecialObjectNameControl *edSpecialObjectNameControl;

/* Sets the string member to the name of a scene special (or "" for none). */
static void cbSelectSceneSpecialObjectName(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    NUHSPECIAL sph;

    if (edSpecialObjectNameControl) {
        if (item->uval == -1) {
            edSpecialObjectNameControl->SetVal("");
        } else {
            NuGScnGetSpecial(&sph, theLevelEditor.Scene, (int)item->uval);
            edSpecialObjectNameControl->SetVal(NuSpecialGetName(&sph));
        }
    }
}

/* Sets the string member to the name of an editor-placed special (or "" for none). */
static void cbSelectEditorSpecialObjectName(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    SpecialInstance *obj;
    int i;

    if (edSpecialObjectNameControl) {
        if (item->uval == -1) {
            edSpecialObjectNameControl->SetVal("");
        } else {
            obj = (SpecialInstance *)theSpecialObjectManager.GetNextObject(NULL);
            for (i = 0; i < (int)item->uval; i++) {
                obj = (SpecialInstance *)theSpecialObjectManager.GetNextObject(obj);
            }
            edSpecialObjectNameControl->SetVal(obj->name);
        }
    }
}

static void cbCreateSceneSpecialObjectNameList(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;
    NUHSPECIAL obj;
    NUGSCN *Scene;
    int i;
    int num;

    edSpecialObjectNameControl = (EdSpecialObjectNameControl *)item->uval;
    submenu = eduiMenuCreate(menu->x + 10, menu->y + 10, 180, 250, EdLevelFnt, cbEdLevelDestroy, "Scene Object List");
    if (submenu) {
        Scene = theLevelEditor.Scene;
        eduiMenuAddItem(submenu, eduiItemSelCreate(-1, &EdLevelAttr, 0, 0, cbSelectSceneSpecialObjectName, "None"));
        num = NuGScnNumSpecials(Scene);
        for (i = 0; i < num; i++) {
            NuGScnGetSpecial(&obj, Scene, i);
            eduiMenuAddItem(submenu, eduiItemSelCreate(i, &EdLevelAttr, 0, 0, cbSelectSceneSpecialObjectName, NuSpecialGetName(&obj)));
        }
        submenu->locked = 1;
        eduiMenuAttach(menu, submenu);
        eduiMenuFitWidth(submenu, 5);
    }
}

static void cbCreateEditorSpecialObjectNameList(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;
    int numObjects;
    SpecialInstance *obj;
    int i;

    edSpecialObjectNameControl = (EdSpecialObjectNameControl *)item->uval;
    submenu = eduiMenuCreate(menu->x + 10, menu->y + 10, 180, 250, EdLevelFnt, cbEdLevelDestroy, "Editor Object List");
    if (submenu) {
        eduiMenuAddItem(submenu, eduiItemSelCreate(-1, &EdLevelAttr, 0, 0, cbSelectEditorSpecialObjectName, "None"));
        numObjects = theSpecialObjectManager.GetNumObjects();
        obj = (SpecialInstance *)theSpecialObjectManager.GetNextObject(NULL);
        for (i = 0; i < numObjects; i++) {
            eduiMenuAddItem(submenu, eduiItemSelCreate(i, &EdLevelAttr, 0, 0, cbSelectEditorSpecialObjectName, obj->name));
            obj = (SpecialInstance *)theSpecialObjectManager.GetNextObject(obj);
        }
        submenu->locked = 1;
        eduiMenuAttach(menu, submenu);
        eduiMenuFitWidth(submenu, 5);
    }
}

static void cbCreateSpecialObjectChoiceList(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;

    edSpecialObjectNameControl = (EdSpecialObjectNameControl *)item->uval;
    submenu = eduiMenuCreate(menu->x + 10, menu->y + 10, 180, 250, EdLevelFnt, cbEdLevelDestroy, "Editor List");
    if (submenu) {
        eduiMenuAddItem(submenu, eduiItemSelCreate(item->uval, &EdLevelAttr, 0, 0, cbCreateSceneSpecialObjectNameList, "Scene Objects"));
        eduiMenuAddItem(submenu,
                        eduiItemSelCreate(item->uval, &EdLevelAttr, 0, 0, cbCreateEditorSpecialObjectNameList, "Editor Placed Objects"));
    }
    submenu->locked = 1;
    eduiMenuAttach(menu, submenu);
    eduiMenuFitWidth(submenu, 5);
}

static int cbRenderSpecialObjectNameControl(EDUIMENU *menu, EDUIITEM *item, int x, int y, int w, int sel) {
    EdStringControl *control;
    char text[128];
    char name[128];

    control = (EdStringControl *)item->uval;
    control->GetVal(name, 128);
    sprintf(text, item->txt, name);
    return EdRenderControlText(menu, item, x, y, w, sel, text);
}

void EdSpecialObjectNameControl::AddMenuItem(EDUIMENU *menu, EdRef *Ref, void *Object) {
    char text[128];

    pRef = Ref;
    pObject = Object;
    NuStrCpy(text, Ref->Name);
    NuStrCat(text, " \"%s\"");
    eduiMenuAddItem(menu, eduiItemSelCreate((unsigned int)this, &EdLevelAttr, 0, 0, cbCreateSpecialObjectChoiceList, text));
    edui_last_item->text_alignment = 0;
    edui_last_item->Render = cbRenderSpecialObjectNameControl;
}

/* As EdSpecialObjectControl::Process, for a string member holding a special's name. */
void EdSpecialObjectNameControl::Process(EdInputContext &Input) {
    NUHSPECIAL obj;
    NUHSPECIAL min_obj;
    NUGSCN *Scene;
    NUVEC *p;
    VuVec pos;
    VuVec dv;
    VuVec min_pos;
    float radius;
    float min_dist2;
    int RadiusCheck;
    int i;
    int num;
    float fMagSqr;
    float f;
    char text[128];

    RadiusCheck = ~((unsigned int)Input.pressed >> 8) & 1;
    Scene = theLevelEditor.Scene;
    min_dist2 = 3.4028235e+38f;
    num = NuGScnNumSpecials(Scene);
    NuSpecialClear(&min_obj);
    for (i = 0; i < num; i++) {
        NuGScnGetSpecial(&obj, Scene, i);
        p = NuSpecialGetPos(&obj);
        pos.x = p->x;
        pos.y = p->y;
        pos.z = p->z;
        dv = Input.CursorPos - pos;
        fMagSqr = dv.x * dv.x + dv.y * dv.y + dv.z * dv.z;
        if (fMagSqr < min_dist2) {
            min_dist2 = fMagSqr;
            min_obj = obj;
            min_pos = pos;
        }
    }
    if (NuSpecialExistsFn(&min_obj) && RadiusCheck) {
        NuSpecialGetRadius(&min_obj, (NUVEC *)&pos, &radius);
        f = NuFsqrt(min_dist2);
        if (f > radius) {
            NuSpecialClear(&min_obj);
        }
    }
    if (NuSpecialExistsFn(&min_obj)) {
        nearestsph = min_obj;
        if (Input.pressed & 0x140) {
            Input.Remove(0x40);
            SetVal(NuSpecialGetName(&min_obj));
            theLevelEditor.edCursorPos = min_pos;
            edcamSetPos((NUVEC *)&theLevelEditor.edCursorPos);
        }
        sprintf(text, "special : %s", NuSpecialGetName(&nearestsph));
        theLevelEditor.AddInfoText(text);
        theLevelEditor.AddButtonText(2, 0x40, "Select cursor special");
        Input.Remove(0x100);
    } else {
        NuSpecialClear(&nearestsph);
    }
    theLevelEditor.AddButtonText(2, 0x100, "Select nearest special");
}

void EdSpecialObjectNameControl::Render() {
    VuVec cntr;
    VuVec pos;
    NUVEC *p;
    float radius;

    if (NuSpecialExistsFn(&nearestsph)) {
        p = NuSpecialGetPos(&nearestsph);
        pos.x = p->x;
        pos.y = p->y;
        pos.z = p->z;
        NuSpecialGetRadius(&nearestsph, (NUVEC *)&cntr, &radius);
        EdDrawSphere(pos, radius, 1.0f, 0x80808080);
    }
}
