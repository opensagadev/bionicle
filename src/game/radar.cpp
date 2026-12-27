// from matohero src/game/radar.cpp
#include <new>
#include "game/creature.h"
#include "game/gamesys.h"
#include "game/levelmgr.h"
#include "game/lev.h"
#include "game/player.h"
#include "game/download.h"
extern "C" {
#include "nu2api/numath/nutrig.h"
}

extern FPSPlayer *DAT_00652cbc;
extern LevelManager *DAT_006517c0;
extern char *DAT_006509e8;
extern float RadarFadeEnd;

NUMEMBLK *RadarBlip::memblk;

/* PS2: RadarManager::Process (the PS2's takes only the pad). */
void RadarManager::Process(gamepad_s *GamePad, NUPAD **Pad) {
    GameProgress *cur;
    VuVec *pos;
    RadarMap *map;

    cur = DAT_006517c0->GetCurrentProgressTask();
    prog = cur;
    show_all = Game.GenFlags[0x15] & 1;
    mask_required = -1;
    if (cur != NULL) {
        if (cur->Type == 1) {
            mask_required = ((ABILITYTRIGGER *)cur->Task)->Type - 1;
        } else if (cur->Type == 2) {
            mask_required = ((PUZZLE *)cur->Task)->Colour;
        }
    }
    if (DAT_00652cbc->CharacterDeathTime[mask_required] == 0.0f) {
        mask_required = -1;
    }
    pos = &DAT_00652cbc->GetPos();
    map = &radarMap;
    map->SetPosition(pos->x, pos->z, NuAtan2D(DAT_00652cbc->CameraMtx.m[2][0], -DAT_00652cbc->CameraMtx.m[2][2]));
    map->Process();
    if (found_hostile) {
        found_hostile = 0;
        hostiles_nearby = 1;
    } else {
        hostiles_nearby = 0;
    }
}

void RadarManager::BeginLevel(leveldata_s *Lev, VARIPTR *Pntr, VARIPTR *End) {
    suspended = 0;
}

/* PS2: RadarManager::ClearBlips, as the list's own loop. */
void RadarBlipList::Clear() {
    RadarBlip *link;
    RadarBlip *cur;

    link = head;
    while (link != NULL) {
        cur = link;
        link = link->next;
        NuMemBlkFree(RadarBlip::memblk, cur);
    }
    count = 0;
    head = NULL;
    tail = NULL;
}

void RadarManager::ClearBlips() {
    Blips.Clear();
}

// RadarManager::`scalar deleting destructor'

RadarManager::~RadarManager() {
    suspended = 1;
    Blips.Clear();
    theRadar = NULL;
}

void RadarManager::ExitLevel(leveldata_s *Lev, int Completed) {
    suspended = 1;
    Blips.Clear();
    radarMap.FreeMapSegments();
}

void RadarMapLoadCallback(DOWNLOADINFO *Info) {
    theRadar->radarMap.BGLoadMapSegment(Info->BGParamA, (RADARMEMSLOT *)Info->BGParamB);
}

void RadarMapLoadSegment(int id, RADARMEMSLOT *Slot) {
    DOWNLOADINFO Info;

    Info.BGAction = BG_LOADEXTERNAL;
    Info.BGParamA = id;
    Info.BGParamB = (int)Slot;
    Info.Func = RadarMapLoadCallback;
    DownloadBGPostRequest(1, &Info);
}

RadarManager::RadarManager(VARIPTR *Buffer, VARIPTR *BufferEnd) {
    int size;
    leveldata_s *lev;

    Type = TT_RADARMANAGER;
    theRadar = this;
    suspended = 1;
    m_HostileRange = 50.0f;
    size = NuMemBlkSize(0x30, 0x80, 0xf);
    Buffer->intaddr = (Buffer->intaddr + 15) & ~15;
    RadarBlip::memblk = NuMemBlkCreateEx(0x30, 0x80, 0xf, Buffer->voidptr);
    Buffer->intaddr += size;
    lev = (leveldata_s *)DAT_006509e8;
    if (lev->NumRadarLevels != 0 && Game.GenFlags[0x41] == 0) {
        theRadar->radarMap.Init(Buffer, BufferEnd, lev->Path, lev->SceneName, "", RadarMapLoadSegment, 0);
    } else {
        theRadar->radarMap.Init(Buffer, BufferEnd, NULL, NULL, NULL, NULL, 0);
    }
}

RadarBlip *RadarManager::AddBlipInternal(VuVec *vec, int critical) {
    VuVec target_pos;
    RadarBlip *blip;
    VuVec v;
    float fMagSqr;
    void *mem;

    if (suspended) {
        return NULL;
    }
    v = *vec - DAT_00652cbc->GetPos();
    target_pos = v;
    fMagSqr = target_pos.x * target_pos.x + target_pos.z * target_pos.z;
    if (critical != 0 || fMagSqr < RadarFadeEnd * RadarFadeEnd) {
        mem = NuMemBlkAlloc(RadarBlip::memblk);
        if (mem != NULL) {
            memset(mem, 0, sizeof(RadarBlip));
        }
        blip = new (mem) RadarBlip;
        if (blip != NULL) {
            VuVec *bp = &blip->pos;
            bp->x = target_pos.x;
            bp->y = 0.0f;
            bp->z = target_pos.z;
            bp->w = target_pos.w;
            blip->critical = critical;
            blip->range_sqr = fMagSqr;
            blip->next = NULL;
            blip->prev = Blips.tail;
            if (Blips.tail != NULL) {
                Blips.tail->next = blip;
            }
            Blips.tail = blip;
            if (Blips.head == NULL) {
                Blips.head = blip;
            }
            Blips.count++;
        }
        if (critical != 0 && NULL != DAT_006517c0) {
            DAT_006517c0->SetCurrentProgressPos(vec);
        }
        return blip;
    }
    return NULL;
}
