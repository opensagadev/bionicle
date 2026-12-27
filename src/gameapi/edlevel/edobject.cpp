// from matohero src/gameapi/edlevel/edobject.cpp
#include "gameapi/edlevel/edobject.h"
#include "gameapi/edlevel/edclassiface.h"

extern "C" {
#include "nu2api/nucore/nustring.h"
}

/* The editor's object classes by name (PS2: edlevel/edobject.cpp). */

void EditorObjectHelper::AddObjectType(char *Name, EdClassInterface *Helper) {
    int i;

    i = NumHelpers++;
    Names[i] = Name;
    Helpers[i] = Helper;
}

EditorObject *EditorObjectHelper::FindObject(char *Name) {
    int i;
    EdClassInterface *helper;
    EditorObject *obj;

    for (i = 0; i < NumHelpers; i++) {
        helper = Helpers[i];
        for (obj = (EditorObject *)helper->GetNextObject(NULL); obj != NULL; obj = (EditorObject *)helper->GetNextObject(obj)) {
            if (NuStrICmp(obj->GetName(), Name) == 0) {
                return obj;
            }
        }
    }
    return NULL;
}

EditorObjectHelper theEditorObjectHelper;
