// from matohero src/game/creature_brutaka.cpp

#include "game/creatureboss.h"

/* The boss statics (PS2: statics of Creature_Brutaka.cpp). */

static AISYS *AiSys;
static AIPACKET *AiPacket;
static int Phase;
static int SubPhase;
static int Unused734;
static VuVec SavedPos;
static char locator_name[16];
static int GotLocator;
static int PhaseAcquired;
static int ShotCount;

static int Difficulty = -1;
static int BossWave = 1;
static int DAT_005f9ae4 = -1;
static int BossWaveOffset = -1;
static int DAT_005f9aec = -1;
static int ConstractionDmg = -1;
static int ShotDmg = -1;
static int DAT_005f9af8 = -1;
static int DeathState = -1;
static int GroundSmashState = -1;
static int KnockDownState = -1;
static int BossLocators = -1;
static int AttackAnim = -1;
static float Timer = -1.0f;
static float RandomLocatorDistanceForAttack = 5.0f;
static float HideTime = 10.0f;
static char *locator_names[3] = {"Bridge1", "Bridge2", "Bridge3"};
static char *hit_locator_names[3] = {"Bridge1_2", "Bridge2_3", "Bridge3_1"};

void Brutaka_MoveToLocator(AILOCATOR *locator, float range, int teleport) {
    VuVec locator_pos;
    NUVEC &vIn = locator->pos;
    int id;
    int key;

    locator_pos.x = vIn.x;
    locator_pos.y = vIn.y;
    locator_pos.z = vIn.z;
    locator_pos.w = 1.0f;
    if (teleport != 0) {
        range = 1.0f;
        locator_pos.y = TERRCHAR(CurrentBoss).ScaleY * TERRCHAR(CurrentBoss).Radius + locator_pos.y;
    }
    if (VuVecDistSqr(&locator_pos, &CurrentBoss->GetPos()) < range * range) {
        if (teleport != 0) {
            id = LookupDebrisEffectPage("BrutakaVanish", 0);
            if (id != -1) {
                key = -1;
                AddFiniteShotDebrisEffect(&key, id, &CurrentBoss->ApiPos, 1);
            }
        }
        SubPhase++;
        return;
    }
    if (teleport != 0) {
        id = LookupDebrisEffectPage("BrutakaVanish", 0);
        if (id != -1) {
            key = -1;
            AddFiniteShotDebrisEffect(&key, id, &CurrentBoss->ApiPos, 1);
        }
        CurrentBoss->GetPos() = locator_pos;
        return;
    }
    AIMoveInstruction(AiPacket, &vIn, 0.0f, &locator->pathinfo, 1, 0.0f);
}

void Brutaka_MoveToRandomAttackLocator(char *name, int teleport) {
    int current_subphase;
    float range;
    AILOCATOR *locator;

    if (PhaseAcquired != Phase) {
        GotLocator = 0;
    }
    if (GotLocator == 0) {
        sprintf(locator_name, "%s_%i", name, (int)(NuRandFloat() * BossLocators));
        PhaseAcquired = Phase;
        GotLocator = 1;
    }
    range = RandomLocatorDistanceForAttack;
    current_subphase = SubPhase;
    locator = AIPathFindLocator(AiSys, locator_name);
    Brutaka_MoveToLocator(locator, range, teleport);
    if (current_subphase != SubPhase) {
        GotLocator = 0;
    }
}

void Brutaka_AttackOpponent(int shots_requested) {
    VuVec to_opp;
    float fMag;
    float fDot;

    if (Timer == -1.0f) {
        Timer = 0.0f;
    }
    if (AttackAnim != -1) {
        if (CurrentBoss->CharInst->cur_state.state == CurrentBoss->cdata->Attacks[CurrentBoss->AttackMode].Anim) {
            return;
        }
        if (CurrentBoss->CharInst->next_state.state == CurrentBoss->cdata->Attacks[CurrentBoss->AttackMode].Anim) {
            return;
        }
        AttackAnim = -1;
    }
    CurrentBoss->ai_facepos = (NUVEC *)((char *)CurrentBoss->Opponent + 0x3c);
    VuVec facing(*(VuVec *)&TERRCHAR(CurrentBoss).Mtx.m[2][0]);
    VuVec *op = &CurrentBoss->Opponent->GetPos();
    to_opp.x = CurrentBoss->GetPos().x - op->x;
    to_opp.y = CurrentBoss->GetPos().y - op->y;
    to_opp.z = CurrentBoss->GetPos().z - op->z;
    fMag = VuVecMagnitude(&to_opp);
    NuVecNorm((NUVEC *)&facing, (NUVEC *)&facing);
    facing.w = 1.0f;
    NuVecNorm((NUVEC *)&to_opp, (NUVEC *)&to_opp);
    to_opp.w = 1.0f;
    if (Timer > 0.0f) {
        ProcessTimer(Timer);
    }
    fDot = facing.x * to_opp.x + facing.y * to_opp.y + facing.z * to_opp.z;
    if (!(fDot < 0.9f) && Timer == 0.0f) {
        CurrentBoss->AttackMode = 1;
        if (ShotCount >= shots_requested) {
            ShotCount = 0;
            SubPhase++;
            CurrentBoss->AllowedToTurnWhilstAnimLocked = 0;
            Timer = -1.0f;
            return;
        }
        AttackAnim = CurrentBoss->cdata->Attacks[CurrentBoss->AttackMode].Anim;
        Timer = CurrentBoss->cdata->Attacks[CurrentBoss->AttackMode].Cycle;
        ShotCount++;
        CurrentBoss->AllowedToTurnWhilstAnimLocked = 1;
        CurrentBoss->CPad.attacks = 1 << CurrentBoss->AttackMode;
    }
}

void Brutaka_Summon() {
    if (Timer == -1.0f) {
        CurrentBoss->AllowedToTurnWhilstAnimLocked = 1;
        charbaseSetAnim(CurrentBoss->CharInst, GroundSmashState, 3);
        Timer = 0.0f;
    }
    if (CurrentBoss->CharInst->cur_state.cycle_time > 0.99f) {
        Timer = -1.0f;
        SubPhase++;
        CurrentBoss->AllowedToTurnWhilstAnimLocked = 0;
        return;
    }
    if (CurrentBoss->CharInst->cur_state.cycle_time > 0.5f) {
        SetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWave", (float)(Phase / 2) + 1.0f, NULL);
    }
}

void Brutaka_Hide() {
    CurrentBoss->AllowedToTurnWhilstAnimLocked = 1;
    SetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWave", 0.0f, NULL);
    if (Timer == -1.0f) {
        Timer = HideTime;
    }
    if (!(Timer > 0.0f) || ProcessTimer(Timer) == 0 || DAT_00652cbc->GoldMode != 0 || DAT_00652cbc->CanGoGold != 0) {
        if (theCreatureManager->CreatureSet_NumActive(BossWaveOffset + 1) >= 2) {
            return;
        }
        if (theCreatureManager->CreatureSet_NumActive(BossWaveOffset + 2) >= 2) {
            return;
        }
        if (theCreatureManager->CreatureSet_NumActive(BossWaveOffset + 3) >= 2) {
            return;
        }
    }
    CurrentBoss->AllowedToTurnWhilstAnimLocked = 0;
    Timer = -1.0f;
    SubPhase++;
}

void Brutaka_ProcessPreConstraction() {
    AILOCATOR *locator;

    CurrentBoss->Invulnerable = 1;
    CurrentBoss->AnimSet = 0;
    switch (SubPhase) {
        case 0:
            Brutaka_MoveToRandomAttackLocator(locator_names[Phase / 2], 1);
            break;
        case 1:
            Brutaka_Summon();
            break;
        case 2:
        case 3:
            CurrentBoss->AnimSet = 1;
            Brutaka_MoveToRandomAttackLocator(locator_names[Phase / 2], 0);
            break;
        case 4:
            Brutaka_AttackOpponent(4);
            break;
        case 5:
            locator = AIPathFindLocator(AiSys, "Test");
            Brutaka_MoveToLocator(locator, 5.0f, 1);
            break;
        case 6:
            Brutaka_Hide();
    }
    if (SubPhase == 7) {
        SubPhase = 0;
    }
    if (GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossConstraction", NULL) == 1.0f) {
        Phase++;
        SubPhase = 0;
        SetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWave", 0.0f, NULL);
    }
}

void Brutaka_ProcessConstraction() {
    int health;
    int shot_damage;
    AILOCATOR *locator;
    char *name;

    name = hit_locator_names[(Phase - 1) / 2];
    locator = AIPathFindLocator(AiSys, name);
    Brutaka_MoveToLocator(locator, 5.0f, 1);
    if (GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossConstraction", NULL) == 2.0f) {
        SetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "ConstractionAllowed", 0.0f, NULL);
        BossDamageMessage();
        shot_damage = ShotDmg;
        Phase++;
        CurrentBoss->Health = CurrentBoss->Health - ConstractionDmg;
        health = CurrentBoss->Health - shot_damage;
        SubPhase = 1;
        if (SetBossMinHealth(health)) {
            Timer = -1.0f;
            Phase = 6;
            CurrentBoss->LastHitBy = NULL;
        }
    }
}

void Brutaka_ProcessDeathThroes() {
    AILOCATOR *locator;

    if (Timer == -1.0f) {
        Timer = 0.1f;
        locator = AIPathFindLocator(AiSys, "Test");
        Brutaka_MoveToLocator(locator, 1.0f, 1);
        SetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWave", -1.0f, NULL);
    } else if (Timer > 0.0f) {
        if (ProcessTimer(Timer) != 0) {
            CurrentBoss->LastHitBy = NULL;
            CurrentBoss->Invulnerable = 0;
        }
    }
    charbaseSetAnim(CurrentBoss->CharInst, DeathState, 1);
    if (Timer == 0.0f && CurrentBoss->LastHitBy != NULL) {
        BossDamageMessage();
        Phase = 7;
    }
}

int Creature::BrutakaProcess(AISYS_s *ai_system, AIPACKET_s *ai_packet) {
    Game.ForcePlayerOpponent = 1;
    if (DAT_00652cbc != NULL) {
        Opponent = (Creature *)((char *)DAT_00652cbc + 0x10);
    }
    if (CurrentBoss != this) {
        AiSys = ai_system;
        AiPacket = ai_packet;
        CurrentBoss = this;
        Difficulty = TheProfile.LevelsCompleted[1] + TheProfile.LevelsCompleted[5] + TheProfile.LevelsCompleted[9] +
                     TheProfile.LevelsCompleted[13] + TheProfile.LevelsCompleted[17] + TheProfile.LevelsCompleted[21];
        Phase = 0;
        SubPhase = 0;
        BossWave = 1;
        BossWaveOffset = (int)GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWaveOffset", NULL);
        BossLocators = (int)GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossLocators", NULL);
        DeathState = charbaseFindAnimStateByDef(cdata->CharDef, "death");
        GroundSmashState = charbaseFindAnimStateByDef(cdata->CharDef, "ground_smash");
        KnockDownState = charbaseFindAnimStateByDef(cdata->CharDef, "Knock_Down");
        Timer = -1.0f;
        CurrentBoss->Health = CurrentBoss->MaxHealth;
        CurrentBoss->MinHealth = CurrentBoss->Health;
        CurrentBoss->IgnoreHitAnim = 1;
        SavedPos = CurrentBoss->GetPos();
        Unused734 = 0;
        theCreatureManager->SetBossCreature(CurrentBoss);
    }
    CurrentBoss->Opponent = (Creature *)(DAT_00652cbc != NULL ? (char *)DAT_00652cbc + 0x10 : NULL);
    CurrentBoss->CPad.strafe = 1;
    ConstractionDmg = (int)GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "ConstractionDmg", NULL);
    ShotDmg = (int)GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "ShotDmg", NULL);
    CurrentBoss->ai_facepos = (NUVEC *)((char *)CurrentBoss->Opponent + 0x3c);
    switch (Phase) {
        case 0:
        case 2:
        case 4:
            Brutaka_ProcessPreConstraction();
            return 0;
        case 1:
        case 3:
        case 5:
            Brutaka_ProcessConstraction();
            return 0;
        case 6:
            Brutaka_ProcessDeathThroes();
    }
    return 0;
}
