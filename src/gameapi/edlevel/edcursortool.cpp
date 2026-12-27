// from matohero src/gameapi/edlevel/edpropertytool.cpp
#include "gameapi/edlevel/edclass.h"

#include <stdio.h>

CursorTool theCursorTool;

CursorTool::CursorTool() {
}

char *CursorTool::GetName() {
    return "Cursor Tool";
}

void CursorTool::Initialise(VARIPTR &mem, VARIPTR &end, int editmode) {
    PropertyTool::Initialise(mem, end, editmode);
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

    ObjectHndl.Clear();
    ProcessControls(Input);
    if (theLevelEditor.edCursorActive) {
        RadiusCheck = ~((unsigned int)Input.pressed >> 8) & 1;
        if (theClassEditor.FindNearestObject(Input.CursorPos, ObjectHndl, RadiusCheck)) {
            theClassEditor.NearestObject = ObjectHndl;
            theLevelEditor.AddButtonText(1, 0x40, "Select cursor object");
            if (Input.pressed & 0x140) {
                theClassEditor.FindNearbyObject(Input.CursorPos, ObjectHndl, theClassEditor.SelectedObject, RadiusCheck);
                theClassEditor.SelectedObject = ObjectHndl;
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
            ObjectHndl.Clear();
            theClassEditor.NearestObject = ObjectHndl;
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
                    theClassEditor.SelectedObject = ObjectHndl;
                }
            }
        }
        theLevelEditor.AddButtonText(1, 0x100, "Select nearest object");
    }
    ProcessMenu(Input);
}
