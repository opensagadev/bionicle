// from matohero src/game/credits.cpp
extern "C" {
#include "nu2api/nucore/nufpar.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/nucore/nupad.h"
}
#include "game/credits.h"
#include "game/gamesys.h"
#include "gameapi/gui/guimaker/guimaker.h"

extern int DAT_00648c40;
extern float FRAMETIME;
extern NUPAD *jpad[2];
#define TheCredits ((Credits *)DAT_00648c40)

// Credits::`scalar deleting destructor'

Credits::~Credits() {
    if (TheCredits == this) {
        DAT_00648c40 = 0;
    }
    if (theGuiMaker != NULL) {
        theGuiMaker->ActivateWindow("Credits", 0);
        theGuiMaker->SetSuppressControls(0);
    }
}

void Credits::Reset() {
    m_ScrollOffset = 480.0f;
    CamRotate = 0;
    if (theGuiMaker != NULL) {
        theGuiMaker->ActivateWindow("Credits", 1);
        theGuiMaker->ActivateWindow("Fadein", 1);
    }
}

void Credits::BeginLevel(leveldata_s *Lev, VARIPTR *Pntr, VARIPTR *End) {
    NUFPAR *fp;

    m_CreditStyle = (int *)((Pntr->intaddr + 0xf) & 0xfffffff0);
    Pntr->intaddr = (Pntr->intaddr + 0xf) & 0xfffffff0;
    Pntr->intaddr += MAX_CREDITS * 4;
    m_CreditText = (NUWCHAR **)((Pntr->intaddr + 0xf) & 0xfffffff0);
    Pntr->intaddr = (Pntr->intaddr + 0xf) & 0xfffffff0;
    Pntr->intaddr += MAX_CREDITS * 4;
    m_CreditCount = 0;
    fp = NuFParCreate("gui/Bionicle_english_credits.txt");
    if (fp != NULL) {
        while (NuFParGetLine(fp) != 0) {
            m_CreditStyle[m_CreditCount] = NuFParGetInt(fp);
            NuFParGetWord(fp);
            m_CreditText[m_CreditCount] = (NUWCHAR *)((Pntr->intaddr + 0xf) & 0xfffffff0);
            Pntr->intaddr = (Pntr->intaddr + 0xf) & 0xfffffff0;
            Pntr->intaddr += NuStrLen(fp->wbuff) * 2 + 2;
            NuUTF8ToUnicode((NUWCHAR16 *)m_CreditText[m_CreditCount], (NUWCHAR8 *)fp->wbuff);
            m_CreditCount++;
        }
        NuFParDestroy(fp);
    }
    m_ScrollLength = (float)m_CreditCount * 40.0f;
    if (theGuiMaker != NULL) {
        theGuiMaker->ActivateWindow("Fadein", 1);
    }
}

void Credits::Process(gamepad_s *GamePad, NUPAD **Pad) {
    VuVec campos;

    if (m_TimePassed < 600.0f) {
        m_TimePassed = FRAMETIME + m_TimePassed;
    }
    m_ScrollOffset = 480.0f - TheCredits->m_ScrollSpeed * TheCredits->m_TimePassed;
    if (m_ScrollOffset < -m_ScrollLength || (Game.GenFlags[0x9e] == 0 && jpad[0]->paddata != 0)) {
        m_FadingOut = 1;
        theGuiMaker->ActivateWindow("Fadeout", 1);
    }
    CamRotate += (int)(FRAMETIME * 910.0f);
    NuMtxSetRotationY((NUMTX *)&CameraMtx, CamRotate);
    campos.x = -m_CamDist * NU_SIN_LUT(CamRotate);
    campos.z = -m_CamDist * NU_COS_LUT(CamRotate);
    campos.y = 0.0f;
    campos += CursorPosition;
    CameraMtx[3] += campos;
}

Credits::Credits(VARIPTR *Buffer, VARIPTR *BufferEnd) {
    Type = TT_CREDITS;
    DAT_00648c40 = (int)this;
    MAX_CREDITS = 1000;
    m_TimePassed = 0.0f;
    m_ScrollSpeed = 50.0f;
    m_ScrollLength = 0.0f;
    m_CamDist = 20.0f;
    m_FadingOut = 0;
    CursorPosition.x = 0.0f;
    CursorPosition.y = 2.0f;
    CursorPosition.z = 0.0f;
    Game.QuitFlag3c8 = 0;
    Game.DemoPan = 0;
    if (theGuiMaker != NULL) {
        theGuiMaker->SetSuppressControls(1);
    }
    CamRotate = 0;
    m_ScrollOffset = 480.0f;
}
