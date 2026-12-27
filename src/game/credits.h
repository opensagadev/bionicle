// from matohero src/game/credits.h
#ifndef CREDITS_H
#define CREDITS_H

#include <stddef.h>

extern "C" {
#include "nu2api/nucore/nutypes.h"
#include "nu2api/numath/numath.h"
}
#include "gameapi/DynoSDK/VuVec.h"
#include "game/things.h"

struct gamepad_s;

struct Credits : Thing {
    /* 0x08 */ int MAX_CREDITS;
    /* 0x0c */ float m_TimePassed;
    /* 0x10 */ float m_ScrollSpeed;
    /* 0x14 */ float m_ScrollLength;
    /* 0x18 */ float m_ScrollOffset;
    /* 0x1c */ float m_CamDist;
    /* 0x20 */ int m_FadingOut;
    char pad_024[0x30 - 0x24];

    /* 0x30 */ VuVec CursorPosition;
    /* 0x40 */ VuMtx CameraMtx;
    /* 0x80 */ int CamRotate;
    /* 0x84 */ int *m_CreditStyle;
    /* 0x88 */ NUWCHAR **m_CreditText;
    /* 0x8c */ int m_CreditCount;

    static void operator delete(void *mem) {
    }

    /* Thing::operator new(size, clear)'s placement delete: declaring only the one above would
     * hide Thing's, and AddLevelExtraThing would lose the EH states around `new Credits`. */
    static void operator delete(void *mem, int clear) {
    }

    Credits(VARIPTR *Buffer, VARIPTR *BufferEnd);
    virtual ~Credits();
    virtual void BeginLevel(leveldata_s *Lev, VARIPTR *Pntr, VARIPTR *End);
    virtual void Process(gamepad_s *GamePad, NUPAD **Pad);
    virtual void Reset();
};

typedef char chk_Credits_Fading[offsetof(Credits, m_FadingOut) == 0x20 ? 1 : -1];
typedef char chk_Credits_Cursor[offsetof(Credits, CursorPosition) == 0x30 ? 1 : -1];
typedef char chk_Credits_Mtx[offsetof(Credits, CameraMtx) == 0x40 ? 1 : -1];
typedef char chk_Credits_Rot[offsetof(Credits, CamRotate) == 0x80 ? 1 : -1];
typedef char chk_Credits_Count[offsetof(Credits, m_CreditCount) == 0x8c ? 1 : -1];
typedef char chk_Credits_Size[sizeof(Credits) == 0x90 ? 1 : -1];

#endif
