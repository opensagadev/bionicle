// from matohero src/game/jiggy.cpp
extern "C" {
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/gamelib/gcutscn.h"
}
#include <string.h>
#include "game/jiggy.h"
#include "game/lev.h"
#include "game/support.h"

extern float FRAMETIME;
int qrand();

JiggyManager *TheJiggyManager;

static float DAT_00603f90 = 8.0f;
static float HOPMUL = 0.75f;

static int UPDATEFREECOUNT;

/* A row of a matrix, normalised (the PS2's inline VuMtx method; one copy in the exe, the
 * vector in both esi and eax). */
static void NormaliseRow(VuVec *dst, VuVec *src) {
    NuVecNorm((NUVEC *)dst, (NUVEC *)src);
    dst->w = 1.0f;
}

JIGGY *JiggyManager::FindJiggy(int Id) {
    JIGGY *Jig;
    int i;

    Jig = Jiggys;
    for (i = 0; i < NumJiggys; i++, Jig++) {
        if (Id == Jig->Id) {
            return Jig;
        }
    }
    Jig = Jiggys;
    for (i = 0; i < NumJiggys; i++, Jig++) {
        if (Jig->Id == 0) {
            Jig->Bit = NULL;
            return Jig;
        }
    }
    return NULL;
}

void JiggyManager::FreeBitList(JIGGYBIT **Pntr) {
    JIGGYBIT *Last;

    if (*Pntr != NULL) {
        Last = *Pntr;
        while (Last->Next != NULL) {
            FreeJiggyBitCount++;
            Last = Last->Next;
        }
        FreeJiggyBitCount++;
        Last->Next = FreeJiggyBits;
        FreeJiggyBits = *Pntr;
    }
}

JIGGYBIT *JiggyManager::GetFreeBit() {
    JIGGYBIT *Ret;

    Ret = FreeJiggyBits;
    if (Ret != NULL) {
        FreeJiggyBits = Ret->Next;
        Ret->Next = NULL;
        FreeJiggyBitCount--;
    }
    return Ret;
}

void JiggyManager::Initialise(int SoftReset, VARIPTR *Buffer, VARIPTR *BufferEnd) {
    int i;

    if (SoftReset == 0) {
        NumJiggys = 12;
        NumJiggyBits = 144;
        Jiggys = (JIGGY *)((Buffer->intaddr + 15) & ~15);
        Buffer->intaddr = (Buffer->intaddr + 15) & ~15;
        Buffer->intaddr += NumJiggys * sizeof(JIGGY);
        memset(Jiggys, 0, NumJiggys * sizeof(JIGGY));
        JiggyBits = (JIGGYBIT *)((Buffer->intaddr + 15) & ~15);
        Buffer->intaddr = (Buffer->intaddr + 15) & ~15;
        Buffer->intaddr += NumJiggyBits * sizeof(JIGGYBIT);
        memset(JiggyBits, 0, NumJiggyBits * sizeof(JIGGYBIT));
    }
    for (i = 0; i < NumJiggyBits - 1; i++) {
        JiggyBits[i].Next = &JiggyBits[i + 1];
    }
    FreeJiggyBits = JiggyBits;
    JiggyBits[NumJiggyBits - 1].Next = NULL;
    for (i = 0; i < NumJiggys; i++) {
        Jiggys[i].Id = 0;
    }
    MinRequestVal = 0.0f;
    MaxRequestFail = 0.0f;
    FreeJiggyBitCount = NumJiggyBits;
    Frame = 100;
}

void JiggyManager::RemoveJiggy(PUZZLESEGMENT *PuzzleSegment) {
    JIGGY *Jiggy;

    Jiggy = FindJiggy((int)PuzzleSegment);
    if (Jiggy->Id != 0) {
        Jiggy->Id = 0;
        FreeBitList(&Jiggy->Bit);
    }
}

static __forceinline void JiggyIncCount(int &n) {
    n++;
}

void JiggyManager::AddJiggy(PUZZLESEGMENT *PuzzleSegment, float HowMuch) {
    int NumBits;
    int Failed;
    JIGGY *Jiggy;
    JIGGYBIT *JiggyBit;
    NUGCUTRIGIDSYS *RigidSys;
    instNUGCUTRIGIDSYS *IRigidSys;
    NUGCUTRIGID *Rigid;
    instNUGCUTRIGID *IRigid;
    int i;

    if (!(HowMuch < MinRequestVal) && !(PuzzleSegment->HopScale < 0.1f) && PuzzleSegment->ICut != NULL &&
        ((instNUGCUTSCENE_s *)PuzzleSegment->ICut)->cutscene != NULL &&
        ((instNUGCUTSCENE_s *)PuzzleSegment->ICut)->cutscene->rigids != NULL &&
        ((instNUGCUTSCENE_s *)PuzzleSegment->ICut)->irigids != NULL) {
        PuzzleSegment->bJiggying = 1;
        Jiggy = FindJiggy((int)PuzzleSegment);
        if (Jiggy != NULL) {
            Failed = 0;
            if (Jiggy->Id == 0) {
                RigidSys = ((instNUGCUTSCENE_s *)PuzzleSegment->ICut)->cutscene->rigids;
                IRigidSys = ((instNUGCUTSCENE_s *)PuzzleSegment->ICut)->irigids;
                NumBits = RigidSys->nrigids;
                if (FreeJiggyBitCount >= NumBits) {
                    Jiggy->Id = (int)PuzzleSegment;
                    Jiggy->Parent.Pntr = PuzzleSegment;
                    Jiggy->Parent.Type = PARENT_PUZZLESEGMENT;
                    Jiggy->NumBits = 0;
                    Jiggy->HopScale = PuzzleSegment->HopScale;
                    Jiggy->HopAngScale = PuzzleSegment->HopAngScale;
                    Jiggy->HowMuch = HowMuch;
                    for (i = 0; i < NumBits; i++) {
                        Rigid = &RigidSys->rigids[i];
                        IRigid = &IRigidSys->irigids[i];
                        if (NuSpecialExistsFn(&IRigid->special) != 0 && NuStrNICmp("NoJib", NuSpecialGetName(&IRigid->special), -1) != 0) {
                            JiggyBit = GetFreeBit();
                            if (JiggyBit != NULL) {
                                JiggyIncCount(Jiggy->NumBits);
                                JiggyBit->Next = Jiggy->Bit;
                                Jiggy->Bit = JiggyBit;
                                if (Rigid->flags & CUTRIGID_IS_INSTANCE) {
                                    JiggyBit->Instanced = 1;
                                } else {
                                    JiggyBit->Instanced = 0;
                                }
                                JiggyBit->Obj = &IRigid->special;
                                JiggyBit->BaseMtx = *(VuMtx *)NuSpecialGetMtx(&IRigid->special);
                                NormaliseRow((VuVec *)&JiggyBit->BaseMtx.m[0][0], (VuVec *)&JiggyBit->BaseMtx.m[0][0]);
                                NormaliseRow((VuVec *)&JiggyBit->BaseMtx.m[1][0], (VuVec *)&JiggyBit->BaseMtx.m[1][0]);
                                NormaliseRow((VuVec *)&JiggyBit->BaseMtx.m[2][0], (VuVec *)&JiggyBit->BaseMtx.m[2][0]);
                            } else {
                                Failed = 1;
                            }
                        }
                    }
                } else {
                    Failed = 1;
                }
            } else if (Jiggy->Frame != Frame || HowMuch > Jiggy->HowMuch) {
                Jiggy->HowMuch = HowMuch;
            }
            Jiggy->Frame = Frame;
            if (!Failed) {
                return;
            }
        }
        if (HowMuch > MaxRequestFail) {
            MaxRequestFail = HowMuch;
        }
    }
}

JiggyManager::~JiggyManager() {
    if (TheJiggyManager == this) {
        TheJiggyManager = NULL;
    }
}

void JiggyManager::Reset() {
    Initialise(1, NULL, NULL);
}

void JiggyManager::Process(gamepad_s *GamePad, NUPAD **Pad) {
    int MinFrame;
    VuMtx DrawMtx;
    JIGGY *Jig;
    JIGGYBIT *JiggyBit;
    float Chance;
    float Mul;
    int FreeUp;
    int CanFreeUp;
    int Ang;
    int i;

    MinFrame = Frame++;
    Jig = Jiggys;
    MinRequestVal = MaxRequestFail;
    MaxRequestFail = 0.0f;
    NumJigglesActive = 0;
    NumJiggleBitsActive = 0;
    for (i = 0; i < NumJiggys; i++, Jig++) {
        if (Jig->Id != 0) {
            FreeUp = Jig->Frame < MinFrame;
            CanFreeUp = 1;
            NumJigglesActive++;
            JiggyBit = Jig->Bit;
            while (JiggyBit != NULL) {
                NumJiggleBitsActive++;
                if (JiggyBit->WobbleTime > 0.0f) {
                    JiggyBit->WobbleTime -= FRAMETIME;
                } else if (!FreeUp) {
                    Chance = (HOPMUL * Jig->HowMuch + (1.0f - HOPMUL)) * (6536.0f - (float)Jig->NumBits * 131.0f);
                    if (Chance < 654.0f) {
                        Chance = 654.0f;
                    }
                    if (qrand() < (int)Chance) {
                        JiggyBit->WobbleTime = 0.2f;
                        JiggyBit->WobbleAxis = RandomInt(0, 5);
                    }
                }
                DrawMtx = *(VuMtx *)NuSpecialGetMtx(JiggyBit->Obj);
                if (JiggyBit->WobbleTime > 0.0f) {
                    CanFreeUp = 0;
                    Mul = JiggyBit->WobbleTime * 5.0f;
                    Ang = (int)(NU_SIN_LUT((int)((1.0f - Mul * Jig->HopAngScale) * 65536.0f)) * 3641.0f);
                    if (JiggyBit->WobbleAxis & 1) {
                        Ang = -Ang;
                    }
                    if (JiggyBit->WobbleAxis <= 1) {
                        NuMtxPreRotateX((NUMTX *)&DrawMtx,
                                        (int)((float)Ang * NU_SIN_LUT((int)((JiggyBit->BaseMtx.m[0][1] * 16384.0f) + 16384.0f))));
                    } else if (JiggyBit->WobbleAxis <= 3) {
                        NuMtxPreRotateY((NUMTX *)&DrawMtx,
                                        (int)((float)Ang * NU_SIN_LUT((int)((JiggyBit->BaseMtx.m[1][1] * 16384.0f) + 16384.0f))));
                    } else {
                        NuMtxPreRotateZ((NUMTX *)&DrawMtx,
                                        (int)((float)Ang * NU_SIN_LUT((int)((JiggyBit->BaseMtx.m[2][1] * 16384.0f) + 16384.0f))));
                    }
                    DrawMtx.m[3][1] += NU_SIN_LUT((int)(Mul * 32768.0f)) * Jig->HopScale * 0.05f;
                }
                if (JiggyBit->Instanced) {
                    VuVec *Pos = &((PUZZLESEGMENT *)Jig->Parent.Pntr)->Parent->Pos;
                    DrawMtx.m[3][0] += Pos->x;
                    DrawMtx.m[3][1] += Pos->y;
                    DrawMtx.m[3][2] += Pos->z;
                    JiggyBit->InstMtx = *(NUMTX *)&DrawMtx;
                } else {
                    NuSpecialSetDrawMtx(JiggyBit->Obj, (NUMTX *)&DrawMtx);
                }
                JiggyBit = JiggyBit->Next;
            }
            if (FreeUp && CanFreeUp) {
                Jig->Id = 0;
                FreeBitList(&Jig->Bit);
            }
        }
    }
    if (UPDATEFREECOUNT != 0) {
        NumJiggleBitsFree = 0;
        for (JiggyBit = FreeJiggyBits; JiggyBit != NULL; JiggyBit = JiggyBit->Next) {
            NumJiggleBitsFree++;
        }
    }
}

void JiggyManager::Render(int Flags) {
    JIGGY *Jig;
    JIGGYBIT *JiggyBit;
    int i;

    Jig = Jiggys;
    for (i = 0; i < NumJiggys; i++, Jig++) {
        if (Jig->Id != 0) {
            JiggyBit = Jig->Bit;
            if (JiggyBit != NULL && JiggyBit->Instanced) {
                for (; JiggyBit != NULL; JiggyBit = JiggyBit->Next) {
                    NuSpecialDrawAt(JiggyBit->Obj, &JiggyBit->InstMtx);
                }
            }
        }
    }
}

JiggyManager::JiggyManager(VARIPTR *Buffer, VARIPTR *BufferEnd) {
    Type = TT_JIGGYMANAGER;
    TheJiggyManager = this;
    Initialise(0, Buffer, BufferEnd);
}

void JiggyManager::ExitLevel(leveldata_s *Lev, int Completed) {
    Reset();
}
