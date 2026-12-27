// from matohero src/gameapi/DynoSDK/Editor/DynoEditor.cpp
#define DYNO_EARLY_NEW
#include "gameapi/DynoSDK/Toolkit/Memory.h"
struct Rigid;

template <> struct DynoEarlyNew<Rigid> {
    enum { value = 1 };
};

#include "gameapi/DynoSDK/Editor/DynoEditor.h"
#include "gameapi/DynoSDK/Engine/DynoScene.h"
#include "gameapi/edlevel/edcontrol.h"
#include "gameapi/edlevel/edclass.h"

extern "C" {
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/numtx.h"
}

struct GUIMaker {
    void DataSetLoaded(int set);
};

/* The base's destructor as the original's header defines it: inline here, so ~Rigid inlines it
 * (game/editor.cpp has the out-of-line copy). */
__inline EditorObject::~EditorObject() {
}

/* The rigid bodies' editor class (PS2: gameapi/DynoSDK/Editor/DynoEditor.cpp). */

/* The editor's description of a Rigid's members: Offset is not an offset but which member
 * (0 Pos, 1 Mass, 2 Object, 3 Hibenate, 4 Radius, 5 Name). PS2 names. */
struct EdRefRigid : EdRef {
    __inline EdRefRigid(char *TYPE, char *NAME, int OFFSET, int SIZE, int FLAGS, EdControl *CONTROL)
        : EdRef(TYPE, NAME, OFFSET, SIZE, FLAGS, CONTROL) {
    }

    virtual void GetMemberData(void *Object, int TypeId, void *Data, int DataSize);
    virtual void SetMemberData(void *Object, int TypeId, void *Data, int DataSize);
};

/* Reads one member of a Rigid. */
void EdRefRigid::GetMemberData(void *Object, int TypeId, void *Data, int DataSize) {
    RigidBody *body;
    char *name;

    ((GUIMaker *)this)->DataSetLoaded(TypeId);
    switch (Offset) {
        case 0:
            *(VuMtx *)Data = ((Rigid *)Object)->Mtx;
            break;
        case 1:
            *(float *)Data = ((Rigid *)Object)->Body->MyRigidMass->GetMass();
            break;
        case 2:
            if (((Rigid *)Object)->Body->MySpecial) {
                *(NUHSPECIAL *)Data = ((Rigid *)Object)->Body->MySpecial->Handle;
            } else {
                NuSpecialClear((NUHSPECIAL *)Data);
            }
            break;
        case 3:
            /* The flag byte's bit 4 (Hibernating), read as a plain char: `!= 0` gives and/shr. */
            *(int *)Data = (*((char *)((Rigid *)Object)->Body + 0x1e) & 0x10) != 0;
            break;
        case 4:
            *(float *)Data = ((Rigid *)Object)->GetRadius();
            break;
        case 5:
            name = ((Rigid *)Object)->GetName();
            if (name) {
                NuStrNCpy((char *)Data, name, DataSize);
            } else {
                NuStrNCpy((char *)Data, "No Name", DataSize);
            }
            break;
    }
}

/* Changes one member of a Rigid. */
void EdRefRigid::SetMemberData(void *Object, int TypeId, void *Data, int DataSize) {
    Geom *G;

    ((GUIMaker *)this)->DataSetLoaded(TypeId);
    switch (Offset) {
        case 0:
            ((Rigid *)Object)->Mtx = *(VuMtx *)Data;
            ((Rigid *)Object)->Body->SetTransform(*(VuMtx *)Data);
            break;
        case 1:
            ((Rigid *)Object)->Body->MyRigidMass->SetMass(*(float *)Data);
            break;
        case 2:
            ((Rigid *)Object)->Body->SetSpecial(*(NUHSPECIAL *)Data, true);
            ((Rigid *)Object)->Body->SetTransform(((Rigid *)Object)->Mtx);
            G = ((Rigid *)Object)->Body->Geometry;
            if (G->Type == BOX) {
                VuVec vMin;
                VuVec vMax;

                NuSpecialGetBounds((NUHSPECIAL *)Data, (NUVEC *)&vMin, (NUVEC *)&vMax);
                vMax.w = 1.0f;
                vMin.w = 1.0f;
                ((BoxGeom *)G)->InitBox(vMax);
            }
            if (G->Type == SPHERE) {
                VuVec Cntr;
                float Radius;

                NuSpecialGetRadius((NUHSPECIAL *)Data, (NUVEC *)&Cntr, &Radius);
                ((SphereGeom *)G)->InitSphere(Radius);
            }
            break;
        case 3:
            if (*(int *)Data) {
                ((Rigid *)Object)->Body->Hibernate();
            } else {
                ((Rigid *)Object)->Body->WakeUp();
            }
            break;
    }
}

/* The Rigid's name: its special's. */
char *Rigid::GetName() {
    char *Name = NULL;
    SpecialObj *special = Body->MySpecial;

    if (special) {
        if (NuSpecialExistsFn(&special->Handle)) {
            Name = NuSpecialGetName(&special->Handle);
        }
    }
    return Name;
}

float Rigid::GetRadius() {
    float Radius = 1.0f;
    NUVEC cntr;
    SpecialObj *special = Body->MySpecial;

    if (special) {
        if (NuSpecialExistsFn(&special->Handle)) {
            NuSpecialGetRadius(&special->Handle, &cntr, &Radius);
        }
    }
    return Radius;
}

NUMTX *Rigid::GetMatrix() {
    return (NUMTX *)&Mtx;
}

void Rigid::SetMatrix(NUMTX *mtx) {
    Mtx = *(VuMtx *)mtx;
}

NUMTX *Rigid::GetDrawMatrix() {
    return (NUMTX *)&Body->GetTransform();
}

void Rigid::SetDrawMatrix(NUMTX *mtx) {
    Body->SetTransform(*(VuMtx *)mtx);
}

NUVEC *Rigid::GetPosition() {
    return (NUVEC *)&Mtx.m[3][0];
}

void Rigid::SetPosition(NUVEC *pos) {
    Mtx[3] = *(VuVec *)pos;
    Mtx.m[3][3] = 1.0f;
}

NUVEC *Rigid::GetDrawPosition() {
    return (NUVEC *)&Body->GetTransform().m[3][0];
}

void Rigid::SetDrawPosition(NUVEC *pos) {
    Body->GetTransform();
}

// Rigid::`scalar deleting destructor'

Rigid::Rigid() {
    VuVec extents;

    Type = 3;
    extents.Set(0.5f, 0.5f, 0.5f);
    Body = DynoScene::CreateBox(10.0f, extents);
    Mtx = *(VuMtx *)&numtx_identity;
}

Rigid::~Rigid() {
    if (Body) {
        delete Body;
    }
}

// DynoMem<Rigid>::operator delete

/* The editor's list of Rigids: the scene manager's pool of rigid bodies. */

int RigidHelper::GetNumObjects() {
    return Count;
}

void *RigidHelper::GetNextObject(void *Object) {
    if (Object == NULL) {
        return Rigids.Head;
    }
    return ((Rigid *)Object)->Next;
}

void RigidHelper::Render(void *Object, int Selected) {
    Rigid *r = (Rigid *)Object;

    r->Body->RenderGeoms();
    r->Body->RenderSpecial();
}

/* Puts the bodies back in the scene, where the editor's matrices say. */
void RigidHelper::AddAll() {
    Rigid *r;

    if (Scene) {
        for (r = Rigids.Head; r; r = r->Next) {
            if (!r->Body->InScene) {
                r->Body->SetTransform(r->Mtx);
                Scene->AddBody(r->Body);
            }
        }
    }
}

__inline void RigidHelper::RemoveAll() {
    Rigid *r;

    if (Scene) {
        for (r = Rigids.Head; r; r = r->Next) {
            if (r->Body->InScene) {
                Scene->RemoveBody(r->Body);
            }
        }
    }
}

__inline void RigidHelper::ResetAll() {
    Rigid *r;

    for (r = Rigids.Head; r; r = r->Next) {
        r->Body->Reset();
        r->Body->SetTransform(r->Mtx);
    }
}

void RigidHelper::Reset() {
    RemoveAll();
    ResetAll();
    AddAll();
}

void RigidHelper::DestroyObject(void *Object) {
    Rigid *r = (Rigid *)Object;

    Rigids.Remove(r); /* the PS2's inline LinkedList<Rigid>::Remove */
    Count--;
}

void RigidHelper::EnterEditor() {
    Reset();
    RemoveAll();
}

void RigidHelper::ExitEditor() {
    AddAll();
}

/* Forgets the list of bodies (the PS2's ClearAll; pc-names.csv has it as SetDynoScene). */
void RigidHelper::ClearAll() {
    Rigids.Head = NULL;
    Count = 0;
}

// RigidHelper::`scalar deleting destructor'

void *RigidHelper::CreateObject() {
    Rigid *r = new Rigid;

    Rigids.AddHead(r); /* the PS2's inline LinkedList<Rigid>::PushFront */
    Count++;
    return r;
}

/* Registers the Rigid class: its members, the class the PS2 editor's files call EdRigidBody,
 * and the helper that walks the Rigids. */
void DynoEditorInitialise(VARIPTR &ptr, VARIPTR &end) {
    EdClass *c;

    c = theRegistary.RegisterClass("Rigid", &theRigidHelper, 0x8000000);
    theRegistary.AddMapping("EdRigidBody", "Rigid");

    c->AddType(new (ptr) EdRefRigid("VuMtx", "Pos", 0, 0, 1, new (ptr) EdMatrixControl));
    c->AddType(new (ptr) EdRefRigid("Float", "Mass", 1, 0, 0, new (ptr) EdFloatControl(0, 100)));
    c->AddType(new (ptr) EdRefRigid("NuHSpecial", "Object", 2, 0, 0, new (ptr) EdSpecialObjectControl));
    c->AddType(new (ptr) EdRefRigid("Int", "Hibenate", 3, 0, 0, new (ptr) EdIntControl(0, 1)));
    c->AddType(new (ptr) EdRefRigid("Float", "Radius", 4, 0, 0x10000002, NULL));
    c->AddType(new (ptr) EdRefRigid("String", "Name", 5, 0x20, 0x10000004, NULL));

    theEditorObjectHelper.AddObjectType("Editor Rigid", &theRigidHelper);
}
