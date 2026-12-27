// from matohero src/gameapi/edlevel/edpropertytool.cpp
#include "gameapi/edlevel/edclass.h"

#include <stdio.h>

extern "C" {
#include "nu2api/nucore/folded.h"
#include "gameapi/edtools/edui.h"
}

/* The editor's tools (gameapi/edlevel/edpropertytool.cpp on the PS2): the base class and
 * the property tool, which shows the selected object's properties as a menu of controls. */

extern EDUIMENU *edLevelActiveMenu;
extern NUFNT *EdLevelFnt;
extern int EdLevelFntScale;

void EdTool::Initialise(VARIPTR &mem, VARIPTR &end, int editmode) {
}

char *EdTool::GetName() {
    return "";
}

void EdTool::Process(EdInputContext &Input) {
}

void EdTool::Render() {
}

/* EdTool's scalar deleting destructor. */
// EdTool::`scalar deleting destructor'

/* The destructors of the tools derived from it (the cursor and spline tools'
 * destructors are the same code, folded). */
// PropertyTool::`scalar deleting destructor'

void PropertyTool::Initialise(VARIPTR &mem, VARIPTR &end, int editmode) {
}

/* Lets the control of the menu's current item see the input. */
void PropertyTool::ProcessControls(EdInputContext &Input) {
    EdControl *ctl;

    if (PropertyMenu) {
        Input.CursorOverPropertyObject = PropertyObject.Object == theClassEditor.NearestObject.Object;
        if (PropertyMenu->curr) {
            ctl = (EdControl *)PropertyMenu->curr->uval;
            if (ctl) {
                ctl->Process(Input);
            }
        }
    }
}

void PropertyTool::Render() {
    EdControl *ctl;

    if (PropertyMenu) {
        eduiMenuRender(PropertyMenu);
        if (PropertyMenu->curr) {
            ctl = (EdControl *)PropertyMenu->curr->uval;
            if (ctl) {
                ctl->Render();
            }
        }
    }
}

PropertyTool::PropertyTool() {
    PropertyObject.Clear();
    QualifiedNames = 1;
    PropertyAttr[0].acol[0] = 0x80000000;
    PropertyAttr[0].acol[1] = 0x80ff0000;
    PropertyAttr[0].bcol[0] = 0x80804040;
    PropertyAttr[0].bcol[1] = 0x80404040;
    PropertyAttr[1].acol[0] = 0x80000000;
    PropertyAttr[1].acol[1] = 0x80ff0000;
    PropertyAttr[1].bcol[0] = 0x80406080;
    PropertyAttr[1].bcol[1] = 0x80404040;
}

char *PropertyTool::GetName() {
    return "Property Tool";
}

/* Puts every member of Class's object into the menu (the control of each, and a class
 * reference's members in turn). */
void PropertyTool::AddPropertyMenuItems(EDUIMENU *submenu, EdClass *Class, void *Object) {
    EdRef *Ref;
    EdClass *SubClass;

    for (Ref = Class->Types.head; Ref; Ref = Ref->next) {
        if (Ref->Flags & 0x80000000) {
            SubClass = theRegistary.GetClass(Ref->Id);
            AddPropertyMenuItems(submenu, SubClass, Ref->GetMemberObject(Object));
        } else if (Ref->Control) {
            Ref->Control->AddMenuItem(submenu, Ref, Object);
        }
    }
}

/* Makes the menu of an object's properties. */
void PropertyTool::CreatePropertyMenu(ClassObject &ObjectHndl) {
    EDUIMENU *submenu;

    submenu = eduiMenuCreate(20, 5, 100, 400, EdLevelFnt, 0, ObjectHndl.Class->Name);
    if (submenu) {
        AddPropertyMenuItems(submenu, ObjectHndl.Class, ObjectHndl.Object);
        submenu->locked = 1;
        submenu->curr = submenu->items;
        eduiMenuFitWidth(submenu, 5);
    }
    PropertyMenu = submenu;
    PropertyObject.Class = ObjectHndl.Class;
    PropertyObject.Object = ObjectHndl.Object;
}

/* Keeps the menu in step with the selection and runs it. */
void PropertyTool::ProcessMenu(EdInputContext &Input) {
    NUPAD MenuPad;
    ClassObject ObjectHndl;

    if (PropertyMenu) {
        if (!theClassEditor.SelectedObject.Object || theClassEditor.SelectedObject.Class != PropertyObject.Class ||
            theClassEditor.SelectedObject.Object != PropertyObject.Object) {
            eduiMenuDestroy(edLevelActiveMenu);
            PropertyMenu = 0;
            PropertyObject.Class = 0;
            PropertyObject.Object = 0;
        }
    }
    if (theClassEditor.SelectedObject.Object && !PropertyMenu) {
        CreatePropertyMenu(theClassEditor.SelectedObject);
    }
    if (PropertyMenu) {
        if (PropertyMenu->child) {
            theLevelEditor.edCursorActive = 0;
            theLevelEditor.MenuEnabled = 0;
            MenuPad = *Input.Pad;
        } else {
            memset(&MenuPad, 0, sizeof(MenuPad));
            theLevelEditor.edCursorActive = 1;
            theLevelEditor.MenuEnabled = 1;
            theLevelEditor.AddButtonText(1, 0x1000, "Prev Property");
            theLevelEditor.AddButtonText(1, 0x4000, "Next Property");
        }
        if (!edLevelActiveMenu) {
            ((void (*)(NUFNT *))NuEmptyFolded)(EdLevelFnt);
            ((void (*)(int, int))NuEmptyFolded)(EdLevelFntScale, EdLevelFntScale);
            eduiMenuProcess(PropertyMenu, Input.Frametime, Input.Pad);
        }
        eduiMenuSetAttr(PropertyMenu, &PropertyAttr[1]);
        ObjectHndl.Clear();
        if (theClassEditor.FindNearestObject(theLevelEditor.edCursorPos, ObjectHndl, 1)) {
            eduiMenuSetDisabled(PropertyMenu, 0);
        } else {
            eduiMenuSetDisabled(PropertyMenu, 1);
        }
    } else {
        theLevelEditor.edCursorActive = 1;
    }
}

void PropertyTool::Process(EdInputContext &Input) {
    ProcessMenu(Input);
    if (PropertyMenu) {
        Input.CursorOverPropertyObject = PropertyObject.Object == theClassEditor.NearestObject.Object;
        if (PropertyMenu->curr) {
            EdControl *ctl = (EdControl *)PropertyMenu->curr->uval;
            if (ctl) {
                ctl->Process(Input);
            }
        }
    }
}

SplineTool theSplineTool;

CursorTool theCursorTool;

PropertyTool thePropertyTool;

SplineTool::SplineTool() {
}

void SplineTool::Initialise(VARIPTR &mem, VARIPTR &end, int editmode) {
}

char *SplineTool::GetName() {
    return "Spline Tool";
}

void SplineTool::Process(EdInputContext &Input) {
}

void SplineTool::Render() {
}

CursorTool::CursorTool() {
}

char *CursorTool::GetName() {
    return "Cursor Tool";
}

void CursorTool::Initialise(VARIPTR &mem, VARIPTR &end, int editmode) {
}

void CursorTool::Render() {
    PropertyTool::Render();
}

/* Picks, selects, places, copies and deletes objects with the cursor, then runs the property
 * menu of the selection. */
void CursorTool::Process(EdInputContext &Input) {
    ClassObject ObjectHndl;
    VuVec Pos;
    char name[128];
    char text[128];
    int RadiusCheck;
    EDUIMENU *menu;

    ObjectHndl.Class = 0;
    ObjectHndl.Object = 0;
    ProcessControls(Input);
    if (theLevelEditor.edCursorActive) {
        RadiusCheck = ~((unsigned int)Input.pressed >> 8) & 1;
        if (theClassEditor.FindNearestObject(Input.CursorPos, ObjectHndl, RadiusCheck)) {
            theClassEditor.NearestObject.Class = ObjectHndl.Class;
            theClassEditor.NearestObject.Object = ObjectHndl.Object;
            theLevelEditor.AddButtonText(1, 0x40, "Select cursor object");
            if (Input.pressed & 0x140) {
                theClassEditor.FindNearbyObject(Input.CursorPos, ObjectHndl, theClassEditor.SelectedObject, RadiusCheck);
                theClassEditor.SelectedObject.Class = ObjectHndl.Class;
                theClassEditor.SelectedObject.Object = ObjectHndl.Object;
                if (ObjectHndl.GetAttributeData(1, EdType_VuVec, &Pos, 0)) {
                    theLevelEditor.SetCursorPos(Pos);
                }
            }
            if (ObjectHndl.GetAttributeData(4, EdType_String, name, 0x80)) {
                sprintf(text, "object : %s", name);
                theLevelEditor.AddInfoText(text);
            } else {
                theLevelEditor.AddInfoText("object : no name");
            }
        } else {
            ObjectHndl.Class = 0;
            theClassEditor.NearestObject.Class = 0;
            theClassEditor.NearestObject.Object = 0;
            ObjectHndl.Object = 0;
            if (Input.pressed & 0x40) {
                if (theClassEditor.SelectedObject.Object) {
                    theClassEditor.CreateObject(theClassEditor.SelectedObject);
                } else {
                    theClassEditor.CreateObject();
                }
            }
            theLevelEditor.AddButtonText(1, 0x40, "New object");
        }
        menu = PropertyMenu;
        if (!menu || !menu->child) {
            if (ObjectHndl.Object && ObjectHndl.Object == theClassEditor.SelectedObject.Object) {
                theLevelEditor.AddButtonText(1, 0x10, "Delete current object");
                if (Input.pressed & 0x10) {
                    theClassEditor.DestroyObject(ObjectHndl);
                }
            } else {
                theLevelEditor.AddButtonText(1, 0x10, "Deselect current object");
                if (Input.pressed & 0x10) {
                    ObjectHndl.Clear();
                    theClassEditor.SelectedObject.Clear();
                }
            }
        }
        theLevelEditor.AddButtonText(1, 0x100, "Select nearest object");
    }
    ProcessMenu(Input);
}
