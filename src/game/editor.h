// from matohero src/game/editor.h
#ifndef EDITOR_H
#define EDITOR_H

#include "game/shootable.h"
#include "game/edshootable.h"
#include "gameapi/edlevel/edclass.h"
#include "gameapi/edlevel/edcontrol.h"

/* A table of free-list pools of 32-byte steps over a MemoryBuffer (PS2: MemoryManager, 0x204).
 * Only the allocation is here. */
class MemoryManager {
  public:
    MemoryBuffer *Memory;
    void *Pools[128];

    void *PoolAlloc(unsigned int Size, int Flag);
};

class EdShootable;

/* A shootable description the editor places (PS2: EdShootable, 0x630). Its names are
 * 32-byte strings in the editor's memory. */
class EdShootable : public SHOOTABLEINIT, public CSListLink<EdShootable> {
  public:
    VuVec EditorPos;
    SpecialInstance EdSpecInst[8];

    EdShootable();
    ~EdShootable();

    static void *operator new(size_t size, MemoryManager *Memory) {
        return Memory->PoolAlloc(size, 1);
    }

    static void operator delete(void *, MemoryManager *) {
    }
};

typedef char SizeCheck_EdShootable[sizeof(EdShootable) == 0x630 ? 1 : -1];
/* next is in the CSListLink base: see FPSPlayer's checks (player.h). */
typedef char OffsetCheck_EdShootable_next[(int)&((EdShootable *)0)->next == 0x190 ? 1 : -1];
typedef char OffsetCheck_EdShootable_pos[(int)&((EdShootable *)0)->EditorPos == 0x1a0 ? 1 : -1];
typedef char OffsetCheck_EdShootable_special[(int)&((EdShootable *)0)->EdSpecInst == 0x1b0 ? 1 : -1];

__inline void EdShootableList::Append(EdShootable *link) {
    link->next = 0;
    link->prev = tail;
    if (tail) {
        tail->next = link;
    }
    tail = link;
    if (!head) {
        head = link;
    }
    m_count++;
}

/* Picks an AI message's name for a string member. */
class EdMessageControl : public EdStringControl {
  public:
    EdMessageControl() {
    }

    virtual void AddMenuItem(EDUIMENU *menu, EdRef *Ref, void *Object);
};

/* Picks a part of the debris system. */
class EdPartControl : public EdStringControl {
  public:
    EdPartControl() {
    }

    virtual void AddMenuItem(EDUIMENU *menu, EdRef *Ref, void *Object);
};

/* Picks a VFX effect. */
class EdEffectControl : public EdStringControl {
  public:
    EdEffectControl() {
    }

    virtual void AddMenuItem(EDUIMENU *menu, EdRef *Ref, void *Object);
};

/* Picks a cut-scene (the list is empty on PC). */
class EdCutSceneControl : public EdStringControl {
  public:
    EdCutSceneControl() {
    }

    virtual void AddMenuItem(EDUIMENU *menu, EdRef *Ref, void *Object);
};

void InitEditorClasses();

#endif
