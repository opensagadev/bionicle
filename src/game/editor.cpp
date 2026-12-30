// from matohero src/game/editor.cpp
#include <stddef.h>
/* aisys.h typedefs AIMESSAGE from AIMESSAGE_s: it goes before the game headers (see
 * gameaiscript.cpp). */
extern "C" {
#include "gameapi/ai/aisys/aisys.h"
#include <stdio.h>
#include <string.h>
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nuvec.h"
#include "gameapi/vfx/vfx_sys.h"
#include "gameapi/effects/objects/part.h"
}
#define AIMESSAGE AIMESSAGE_s
#define AIAREA AIAREA_s
#include <new>
#include "game/editor.h"
#include "game/gamesys.h"

/* Placeholder global of another game file. */
extern char *DAT_0064dc80;
extern VARIPTR *DAT_0064ecd0;
extern unsigned int DAT_0064eccc;
void DynoEditorInitialise(VARIPTR &ptr, VARIPTR &end);
#define AIMESSAGES (*(AIMESSAGESYS **)(DAT_0064dc80 + 0x1564))

/* The editor's controls (PS2: static EdXControl *edXControl). */
static EdMessageControl *edMessageControl;
static EdPartControl *edPartControl;
static EdEffectControl *edEffectControl;
static EdCutSceneControl *edCutSceneControl;

EdShootableHelper edShootableHelper;

/* The big buffer (the GUI's placeholder, typed there). */
struct GuiMemBuf;
extern GuiMemBuf BigBuffer;

/* The level's pool, over the same buffer (PS2: LevelMemory). */
MemoryManager LevelMemory = {(MemoryBuffer *)&BigBuffer};

/* The global pool of the editor's allocations (PS2: GlobalMemory, MemoryManager.cpp), over
 * the big buffer. */
MemoryManager GlobalMemory = {(MemoryBuffer *)&BigBuffer};
#define EdMem (GlobalMemory.Memory)

/* The pool allocator used by the editor's objects. */
void *MemoryManager::PoolAlloc(unsigned int Size, int Flag) {
    int idx = ((int)Size - 1) / 32;
    void *p = Pools[idx];

    if (p == 0) {
        return Memory->MemAlloc((idx + 1) * 32, 16);
    }
    Pools[idx] = *(void **)p;
    return p;
}

// EdClassInterface::`scalar deleting destructor'

void EdClassInterface::CopyConstruct(void *To, void *From) {
}

void EdClassInterface::Process(void *Object) {
}

void EdClassInterface::Render(void *Object, int Selected) {
}

void EdClassInterface::EnterEditor() {
}

void EdClassInterface::ExitEditor() {
}

/* StaticPoolAllocator's scalar deleting destructor. */
// StaticPoolAllocator::`scalar deleting destructor'

// EditorObject::`scalar deleting destructor'

__inline EditorObject::~EditorObject() {
}

NUHSPECIAL *EditorObject::GetNuHSpecial() {
    return 0;
}

int EditorObject::Exists() {
    return 1;
}

char *EditorObject::GetName() {
    return "No Name";
}

int EditorObject::GetNumMtls() {
    return 0;
}

NUMTL *EditorObject::GetMtl(int i) {
    return 0;
}

int EditorObject::GetVisibility() {
    return 1;
}

void EditorObject::SetVisibility(int Visible) {
}

int EditorObject::GetCollision() {
    return 1;
}

void EditorObject::SetCollision(int Collision) {
}

float EditorObject::GetRadius() {
    return 1.0f;
}

NUMTX *EditorObject::GetMatrix() {
    return 0;
}

void EditorObject::SetMatrix(NUMTX *Mtx) {
}

NUMTX *EditorObject::GetDrawMatrix() {
    return 0;
}

void EditorObject::SetDrawMatrix(NUMTX *Mtx) {
}

NUVEC *EditorObject::GetPosition() {
    return 0;
}

void EditorObject::SetPosition(NUVEC *Pos) {
}

NUVEC *EditorObject::GetDrawPosition() {
    return 0;
}

void EditorObject::SetDrawPosition(NUVEC *Pos) {
}

void EditorObject::Render() {
}

void EditorObject::RenderAt(NUMTX *Mtx) {
}

// SpecialInstance::`scalar deleting destructor'

// SpecialInstance::~SpecialInstance

/* The message control: picks an AI message's name. */
static void cbSelectMessageItem(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    AIMESSAGE *message;

    if (edMessageControl) {
        message = (AIMESSAGE *)item->uval;
        edMessageControl->SetVal(message->name);
        cbEdLevelDestroyOnSelect(menu, item, buttons);
    }
}

static void cbCreateMessageList(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;
    AIMESSAGE *message;

    edMessageControl = (EdMessageControl *)item->uval;
    submenu = eduiMenuCreate(menu->x + 10, menu->y + 10, 180, 250, EdLevelFnt, cbEdLevelDestroy, "Message Control");
    if (submenu) {
        for (message = (AIMESSAGE *)NuListGetHead(&AIMESSAGES->used_messages); message != NULL;
             message = (AIMESSAGE *)NuListGetNext(&AIMESSAGES->used_messages, &message->lnk)) {
            eduiMenuAddItem(submenu, eduiItemSelCreate((unsigned int)message, &EdLevelAttr, 0, 0, cbSelectMessageItem, message->name));
        }
        submenu->locked = 1;
        eduiMenuAttach(menu, submenu);
        eduiMenuFitWidth(submenu, 5);
    }
}

static int cbRenderMessageControl(EDUIMENU *menu, EDUIITEM *item, int x, int y, int w, int sel) {
    EdMessageControl *control;
    char text[128];
    char name[128];

    control = (EdMessageControl *)item->uval;
    control->GetVal(name, 0);
    sprintf(text, "%s %s", item->txt, name);
    return EdRenderControlText(menu, item, x, y, w, sel, text);
}

void EdMessageControl::AddMenuItem(EDUIMENU *menu, EdRef *Ref, void *Object) {
    pRef = Ref;
    pObject = Object;
    eduiMenuAddItem(menu, eduiItemSelCreate((unsigned int)this, &EdLevelAttr, 0, 0, cbCreateMessageList, Ref->Name));
    edui_last_item->text_alignment = 0;
    edui_last_item->Render = cbRenderMessageControl;
}

static int cbRenderPartControl(EDUIMENU *menu, EDUIITEM *item, int x, int y, int w, int sel);

/* The part control: picks a debris part. */
static void cbSelectPartItem(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edPartControl) {
        edPartControl->SetVal(GetPartName((int)item->uval));
        cbEdLevelDestroyOnSelect(menu, item, buttons);
    }
}

static void cbCreatePartList(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;
    int NumParts;
    char *name;
    int i;

    edPartControl = (EdPartControl *)item->uval;
    submenu = eduiMenuCreate(menu->x + 10, menu->y + 10, 180, 250, EdLevelFnt, cbEdLevelDestroy, "Part Control");
    if (submenu) {
        NumParts = GetMaxPartTypes();
        for (i = 0; i < NumParts; i++) {
            name = GetPartName(i);
            if (name == NULL) {
                break;
            }
            eduiMenuAddItem(submenu, eduiItemSelCreate(i, &EdLevelAttr, 0, 0, cbSelectPartItem, name));
        }
        submenu->locked = 1;
        eduiMenuAttach(menu, submenu);
        eduiMenuFitWidth(submenu, 5);
    }
}

void EdPartControl::AddMenuItem(EDUIMENU *menu, EdRef *Ref, void *Object) {
    pRef = Ref;
    pObject = Object;
    eduiMenuAddItem(menu, eduiItemSelCreate((unsigned int)this, &EdLevelAttr, 0, 0, cbCreatePartList, Ref->Name));
    edui_last_item->text_alignment = 0;
    edui_last_item->Render = cbRenderPartControl;
}

/* The effect control: picks a VFX effect. */
static void cbSelectEffectItem(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    VFX_DESC *effect;

    if (edEffectControl) {
        effect = (VFX_DESC *)item->uval;
        edEffectControl->SetVal(effect->name);
        cbEdLevelDestroyOnSelect(menu, item, buttons);
    }
}

static void cbCreateEffectList(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;
    VFX_DESC *effect;
    int i;

    edEffectControl = (EdEffectControl *)item->uval;
    submenu = eduiMenuCreate(menu->x + 10, menu->y + 10, 180, 250, EdLevelFnt, cbEdLevelDestroy, "VFX Effect Control");
    if (submenu) {
        effect = vfx_data->VFXList;
        for (i = 0; i < 150; i++) {
            if (strlen(effect->name) == 0) {
                break;
            }
            eduiMenuAddItem(submenu, eduiItemSelCreate((unsigned int)effect, &EdLevelAttr, 0, 0, cbSelectEffectItem, effect->name));
            effect++;
        }
        submenu->locked = 1;
        eduiMenuAttach(menu, submenu);
        eduiMenuFitWidth(submenu, 5);
    }
}

/* The part, effect and cut-scene controls draw alike (PS2: cbRenderPartControl,
 * cbRenderEffectControl and cbRenderCutSceneControl): the linker folded the three renderers
 * into this one, and the three controls use it. */
static int cbRenderPartControl(EDUIMENU *menu, EDUIITEM *item, int x, int y, int w, int sel) {
    EdPartControl *control;
    char text[128];
    char name[128];

    control = (EdPartControl *)item->uval;
    control->GetVal(name, 128);
    sprintf(text, "%s %s", item->txt, name);
    return EdRenderControlText(menu, item, x, y, w, sel, text);
}

void EdEffectControl::AddMenuItem(EDUIMENU *menu, EdRef *Ref, void *Object) {
    pRef = Ref;
    pObject = Object;
    eduiMenuAddItem(menu, eduiItemSelCreate((unsigned int)this, &EdLevelAttr, 0, 0, cbCreateEffectList, Ref->Name));
    edui_last_item->text_alignment = 0;
    edui_last_item->Render = cbRenderPartControl;
}

/* The cut-scene control: an empty list on PC. */
static void cbCreateCutSceneList(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *submenu;

    edCutSceneControl = (EdCutSceneControl *)item->uval;
    submenu = eduiMenuCreate(menu->x + 10, menu->y + 10, 180, 250, EdLevelFnt, cbEdLevelDestroy, "Cut-Scene Control");
    if (submenu) {
        submenu->locked = 1;
        eduiMenuAttach(menu, submenu);
        eduiMenuFitWidth(submenu, 5);
    }
}

void EdCutSceneControl::AddMenuItem(EDUIMENU *menu, EdRef *Ref, void *Object) {
    pRef = Ref;
    pObject = Object;
    eduiMenuAddItem(menu, eduiItemSelCreate((unsigned int)this, &EdLevelAttr, 0, 0, cbCreateCutSceneList, Ref->Name));
    edui_last_item->text_alignment = 0;
    edui_last_item->Render = cbRenderPartControl;
}

/* Places a copy of a shootable the editor has: the copy's objects are the editor's special
 * objects, copied from the originals and moved by the offset of the copy. */
void EdShootableHelper::CopyConstruct(void *Object, void *origObject) {
    EdShootable *shootable = (EdShootable *)Object;
    EdShootable *orig = (EdShootable *)origObject;
    char *specialName;
    SpecialInstance *newSpecial;
    SpecialInstance *specialTemplate;
    VuVec offset;
    VuVec newPos;
    int number;
    int i;

    newPos.x = theLevelEditor.edCursorPos.x;
    newPos.y = theLevelEditor.edCursorPos.y;
    newPos.z = theLevelEditor.edCursorPos.z;
    newPos.w = 1.0f;
    shootable->EditorPos = newPos;
    NuVecSub((NUVEC *)&offset, (NUVEC *)&shootable->EditorPos, (NUVEC *)&orig->EditorPos);
    for (i = 0; i < 8; i++) {
        specialName = shootable->Objs[i].Name;
        specialTemplate = (SpecialInstance *)theSpecialObjectManager.GetNextObject(NULL);
        while (specialTemplate != NULL) {
            if (NuStrICmp(specialName, specialTemplate->name) == 0) {
                newSpecial = (SpecialInstance *)theSpecialObjectManager.CreateObject();
                if (newSpecial == NULL) {
                    return;
                }
                newSpecial->obj = specialTemplate->obj;
                number = theSpecialObjectManager.GetNumObjects();
                NuStrCpy(newSpecial->name, specialTemplate->name);
                sprintf(newSpecial->name, "SpecialObject%d", number);
                NuStrCpy(shootable->Objs[i].Name, newSpecial->name);
                NuMtxCopy((NUMTX *)&newSpecial->mtx, (NUMTX *)&specialTemplate->mtx);
                NuMtxTranslate((NUMTX *)&newSpecial->mtx, (NUVEC *)&offset);
                newSpecial->visible = specialTemplate->visible;
                break;
            }
            specialTemplate = (SpecialInstance *)theSpecialObjectManager.GetNextObject(specialTemplate);
        }
    }
}

/* Finds the scene's special objects for the shootable's object names. */
void EdShootableHelper::Process(void *Object) {
    EdShootable *shootable = (EdShootable *)Object;
    NUGSCN *Scene;
    NUMTX m;
    int j;

    Scene = theLevelEditor.Scene;
    NuMtxSetIdentity(&m);
    for (j = 0; j < 8; j++) {
        if (shootable->Objs[j].Name) {
            NuSpecialFind(Scene, &shootable->EdSpecInst[j].obj, shootable->Objs[j].Name, 0);
        }
    }
}

/* Draws the shootable's objects and a cross at its position. */
void EdShootableHelper::Render(void *Object, int Selected) {
    EdShootable *shootable = (EdShootable *)Object;
    NUMTX m;
    VuVec v;
    int j;

    NuMtxSetIdentity(&m);
    for (j = 0; j < 8; j++) {
        m._30 = shootable->EditorPos.x;
        m._31 = shootable->EditorPos.y;
        m._32 = shootable->EditorPos.z;
        NuSpecialDrawAt(&shootable->EdSpecInst[j].obj, &m);
        v.x = m._30;
        v.y = m._31;
        v.z = m._32;
        v.w = 1.0f;
        EdDrawCross(v, 2.0f, 0xff0000ff);
    }
}

void EdShootableList::Remove(EdShootable *link) {
    if (link->next) {
        link->next->prev = link->prev;
    } else {
        tail = link->prev;
    }
    if (link->prev) {
        link->prev->next = link->next;
    } else {
        head = link->next;
    }
    link->next = 0;
    link->prev = 0;
    m_count--;
}

__inline EdShootable::~EdShootable() {
}

EdShootable::EdShootable() {
    if (Game.GenFlags[0x2e] || Game.GenFlags[0x30]) {
        int i;

        Name = (char *)EdMem->MemAlloc(32, 16);
        for (i = 0; i < 8; i++) {
            Objs[i].Name = (char *)EdMem->MemAlloc(32, 16);
            Objs[i].OtherName = (char *)EdMem->MemAlloc(32, 16);
        }
        ActionName = (char *)EdMem->MemAlloc(32, 16);
        DetonatePartName = (char *)EdMem->MemAlloc(32, 16);
        EffectName = (char *)EdMem->MemAlloc(32, 16);
        CutsceneName = (char *)EdMem->MemAlloc(32, 16);
        MessageName = (char *)EdMem->MemAlloc(32, 16);
        InvMessageName = (char *)EdMem->MemAlloc(32, 16);
        ForceFieldName = (char *)EdMem->MemAlloc(32, 16);
        CollRadiusYScale = 1.0f;
        CollRadius = 1.0f;
    }
}

void *EdShootableHelper::GetNextObject(void *ptr) {
    if (ptr == NULL) {
        return Shootables.head;
    }
    return ((EdShootable *)ptr)->next;
}

/* Makes an EdShootable in the pool (PS2: CreateObject<EdShootable>(MemoryManager *)). */
template <class T> T *CreateObject(MemoryManager *Memory) {
    T *ptr = NULL;
    void *mem = T::operator new(sizeof(T), Memory);

    if (mem != NULL) {
        ptr = ::new (mem) T;
    }
    return ptr;
}

void *EdShootableHelper::CreateObject() {
    EdShootable *obj = ::CreateObject<EdShootable>(&GlobalMemory);

    if (obj) {
        Shootables.Append(obj);
    }
    return obj;
}

void EdShootableHelper::DestroyObject(void *ptr) {
    EdShootable *obj = (EdShootable *)ptr;

    Shootables.Remove(obj);
    delete obj;
}

int EdShootableHelper::GetNumObjects() {
    return Shootables.m_count;
}

EdShootableHelper::EdShootableHelper() {
}

/* The members' bits, for EdBitToggleControl. */
static BITFLAG VulnerabilityBits[] = {{0, "Red Vulnerable"},
                                      {1, "Blue Vulnerable"},
                                      {2, "green Vulnerable"},
                                      {3, "White Vulnerable"},
                                      {4, "Brown Vulnerable"},
                                      {5, "Black Vulnerable"},
                                      {6, "Generic"},
                                      {7, "Splash"},
                                      {8, "NotAi"},
                                      {9, "NotPlayer"},
                                      {10, "NotShootable"},
                                      {11, "Lego"},
                                      {-1, 0}};

/* The members' bits, for EdBitToggleControl. */
static BITFLAG ShootAttribBits[] = {{8, "InitialActive"}, {9, "Targetable"},        {10, "NotLockable"}, {11, "Vortex"},
                                    {12, "SmartBomb"},    {13, "UseCollRadiusVec"}, {14, "Grow"},        {-1, 0}};

/* Registers the shootable with the editor and describes its members: each member is an EdRef
 * with the control that edits it, allocated from the editor's memory. */
void InitEditorClasses() {
    VARIPTR &ptr = *((MemoryBuffer *)&BigBuffer)->MemPtr;
    EdClass *c;

    DynoEditorInitialise(*DAT_0064ecd0, *(VARIPTR *)&DAT_0064eccc);
    EdShootable dummy;

    c = theRegistary.RegisterClass("Shootable", &edShootableHelper, 8);

    c->AddType(new (ptr) EdRef("VuVec", "Pos", (int)offsetof(EdShootable, EditorPos), 0, 1, new (ptr) EdVectorControl));

    c->AddType(new (ptr) EdRef("String*", "Name", (int)offsetof(EdShootable, Name), 0x20, 4, new (ptr) EdStringControl));

    c->AddType(new (ptr) EdRef("String*", "Detonate", (int)offsetof(EdShootable, DetonatePartName), 0x20, 0, new (ptr) EdPartControl));

    c->AddType(new (ptr) EdRef("String*", "Action", (int)offsetof(EdShootable, ActionName), 0x20, 0, new (ptr) EdControl));

    c->AddType(new (ptr) EdRef("String*", "Effect", (int)offsetof(EdShootable, EffectName), 0x20, 0, new (ptr) EdEffectControl));

    c->AddType(new (ptr) EdRef("String*", "Cutscene", (int)offsetof(EdShootable, CutsceneName), 0x20, 0, new (ptr) EdCutSceneControl));

    c->AddType(new (ptr) EdRef("String*", "Message", (int)offsetof(EdShootable, MessageName), 0x20, 0, new (ptr) EdMessageControl));

    c->AddType(new (ptr) EdRef("Float", "Message Val", (int)offsetof(EdShootable, MessageVal), 0, 0, new (ptr) EdFloatControl(0, 100)));

    c->AddType(new (ptr) EdRef("String*", "InvMessage", (int)offsetof(EdShootable, InvMessageName), 0x20, 0, new (ptr) EdMessageControl));

    c->AddType(new (ptr)
                   EdRef("Float", "Inv Message Val", (int)offsetof(EdShootable, InvMessageVal), 0, 0, new (ptr) EdFloatControl(0, 100)));

    c->AddType(new (ptr)
                   EdRef("Float", "Max Target Range", (int)offsetof(EdShootable, MaxTargetRange), 0, 0, new (ptr) EdFloatControl(0, 300)));

    c->AddType(new (ptr) EdRef("String*", "ForceField", (int)offsetof(EdShootable, ForceFieldName), 0x20, 0, new (ptr) EdControl));

    c->AddType(new (ptr) EdRef("Int", "MinPickups", (int)offsetof(EdShootable, MinLegoPickups), 0, 0, new (ptr) EdIntControl(0, 100)));

    c->AddType(new (ptr) EdRef("Int", "MaxPickups", (int)offsetof(EdShootable, MaxLegoPickups), 0, 0, new (ptr) EdIntControl(0, 100)));

    c->AddType(new (ptr) EdRef("Int", "NotVulnerable", (int)offsetof(EdShootable, NotVulnerable), 0, 0, new (ptr) EdIntControl(0, 1)));

    c->AddType(new (ptr) EdRef("Int", "InitialHits", (int)offsetof(EdShootable, InitialHits), 0, 0, new (ptr) EdIntControl(0, 1000)));

    c->AddType(new (ptr) EdRef("Float", "HealthPickupChance", (int)offsetof(EdShootable, HealthPickupChance), 0, 0,
                               new (ptr) EdFloatControl(0, 1000)));

    c->AddType(new (ptr)
                   EdRef("String*", "SpecialObject0", (int)offsetof(EdShootable, Objs[0].Name), 0x20, 0, new (ptr) EdObjectNameControl));

    c->AddType(new (ptr) EdRef("String*", "SpecialObject1", (int)offsetof(EdShootable, Objs[1].Name), 0x20, 0,
                               new (ptr) EdSpecialObjectNameControl));

    c->AddType(new (ptr) EdRef("String*", "SpecialObject2", (int)offsetof(EdShootable, Objs[2].Name), 0x20, 0,
                               new (ptr) EdSpecialObjectNameControl));

    c->AddType(new (ptr) EdRef("String*", "SpecialObject3", (int)offsetof(EdShootable, Objs[3].Name), 0x20, 0,
                               new (ptr) EdSpecialObjectNameControl));

    c->AddType(new (ptr) EdRef("String*", "SpecialObject4", (int)offsetof(EdShootable, Objs[4].Name), 0x20, 0,
                               new (ptr) EdSpecialObjectNameControl));

    c->AddType(new (ptr) EdRef("String*", "SpecialObject5", (int)offsetof(EdShootable, Objs[5].Name), 0x20, 0,
                               new (ptr) EdSpecialObjectNameControl));

    c->AddType(new (ptr) EdRef("String*", "SpecialObject6", (int)offsetof(EdShootable, Objs[6].Name), 0x20, 0,
                               new (ptr) EdSpecialObjectNameControl));

    c->AddType(new (ptr) EdRef("String*", "SpecialObject7", (int)offsetof(EdShootable, Objs[7].Name), 0x20, 0,
                               new (ptr) EdSpecialObjectNameControl));

    c->AddType(new (ptr) EdRef("Int", "BlastDamage", (int)offsetof(EdShootable, BlastDamage), 0, 0, new (ptr) EdIntControl(0, 1000)));

    c->AddType(new (ptr) EdRef("Float", "BlastRadius", (int)offsetof(EdShootable, BlastRadius), 0, 0, new (ptr) EdFloatControl(0, 1000)));

    c->AddType(new (ptr) EdRef("Float", "Wobble Scale", (int)offsetof(EdShootable, WobbleScale), 0, 0, new (ptr) EdFloatControl(0, 1000)));

    c->AddType(new (ptr) EdRef("Float", "Collision Radius", (int)offsetof(EdShootable, CollRadius), 0, 2, new (ptr) EdFloatControl(0, 50)));

    c->AddType(new (ptr) EdRef("Float", "ColRadius Y Scale", (int)offsetof(EdShootable, CollRadiusYScale), 0, 16,
                               new (ptr) EdFloatControl(0, 50)));

    c->AddType(new (ptr)
                   EdRef("Float", "Colision Vec X", (int)offsetof(EdShootable, CollRadiusVec.x), 0, 0, new (ptr) EdFloatControl(0, 50)));

    c->AddType(new (ptr)
                   EdRef("Float", "Colision Vec Y", (int)offsetof(EdShootable, CollRadiusVec.y), 0, 0, new (ptr) EdFloatControl(0, 50)));

    c->AddType(new (ptr)
                   EdRef("Float", "Colision Vec Z", (int)offsetof(EdShootable, CollRadiusVec.z), 0, 0, new (ptr) EdFloatControl(0, 50)));

    c->AddType(new (ptr)
                   EdRef("Int", "ShootAttribs", (int)offsetof(EdShootable, bits), 0, 0, new (ptr) EdBitToggleControl(ShootAttribBits)));

    c->AddType(new (ptr) EdRef("Int", "Vulnerability", (int)offsetof(EdShootable, Vulnerable), 0, 0,
                               new (ptr) EdBitToggleControl(VulnerabilityBits)));
}
