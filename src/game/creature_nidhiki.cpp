// from matohero src/game/creature_nidhiki.cpp

#include "game/creatureboss.h"

/* The boss statics (PS2: statics of Creature_Nidhiki.cpp). */

static AISYS *AiSys;
static AIPACKET *AiPacket;
static int Phase;
static int SubPhase;
static int Unused6487d0;
static int CutsceneHold;
static VuVec SavedPos;
static char locator_name[16];
static int GotLocator;
static int ShotCount;
static int Summoned;

static int Difficulty = -1;
static int BossWave = 1;
static int BossWaveCount = -1;
static int BossWaveOffset = -1;
static int BossFinalWave = -1;
static int ConstractionDmg = -1;
static int ShotDmg = -1;
static int DAT_005f9b98 = -1;
static int DeathThroesState = -1;
static int RearUpState = -1;
static int KnockDownState = -1;
static int BossLocators = -1;
static int AttackAnim = -1;
static float Timer = -1.0f;
static float RandomLocatorDistanceForAttack = 5.0f;

void Nidhiki_MoveToLocator(AILOCATOR *locator, float range) {
    VuVec locator_pos;
    NUVEC &vIn = locator->pos;

    locator_pos.x = vIn.x;
    locator_pos.y = vIn.y;
    locator_pos.z = vIn.z;
    locator_pos.w = 1.0f;
    if (VuVecDistSqr(&locator_pos, &CurrentBoss->GetPos()) < range * range) {
        SubPhase++;
        return;
    }
    AIMoveInstruction(AiPacket, &vIn, 0.0f, &locator->pathinfo, 1, 0.0f);
    CurrentBoss->ai_facepos = &CurrentBoss->ai_goalp;
}

void Nidhiki_MoveToRandomAttackLocator() {
    int current_subphase;
    float range;
    AILOCATOR *locator;

    if (GotLocator == 0) {
        sprintf(locator_name, "NidAttack_%i", (int)(NuRandFloat() * BossLocators));
        GotLocator = 1;
    }
    range = RandomLocatorDistanceForAttack;
    current_subphase = SubPhase;
    locator = AIPathFindLocator(AiSys, locator_name);
    Nidhiki_MoveToLocator(locator, range);
    if (current_subphase != SubPhase) {
        GotLocator = 0;
    }
}

void Nidhiki_AttackOpponent(int shots_requested) {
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
        CurrentBoss->AttackMode = (NuFloatRand(NULL) < 0.5f) ? 0 : 1;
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

int Nidhiki_Summon() {
    if (Timer == -1.0f) {
        CurrentBoss->AllowedToTurnWhilstAnimLocked = 1;
        charbaseSetAnim(CurrentBoss->CharInst, RearUpState, 3);
        Timer = 0.0f;
    }
    if (CurrentBoss->CharInst->cur_state.cycle_time > 0.99f) {
        Timer = -1.0f;
        SubPhase++;
        SetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWave", 0.0f, NULL);
        CurrentBoss->Invulnerable = 1;
        CurrentBoss->AllowedToTurnWhilstAnimLocked = 0;
        return 1;
    }
    if (CurrentBoss->CharInst->cur_state.cycle_time > 0.5f) {
        SetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWave", (float)BossWave, NULL);
    }
    return 0;
}

void Nidhiki_ProcessPreConstraction() {
    int wave;

    if (GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWave", NULL) == 0.0f) {
        wave = BossWave + BossWaveOffset;
        if (!(wave > 0 && wave < 33 && theCreatureManager->CreatureSet_NumActive(wave) >= 2)) {
            if (DAT_00652cbc->CanGoGold == 0 && DAT_00652cbc->GoldMode == 0 && CurrentBoss->LastHitBy != NULL) {
                BossWave++;
                if (BossWave > BossWaveCount) {
                    BossWave = 1;
                }
                SubPhase = 2;
                Summoned = 1;
                Timer = -1.0f;
                goto next;
            }
        }
    }
    SetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWave", 0.0f, NULL);
    CurrentBoss->LastHitBy = NULL;
next:
    CurrentBoss->Invulnerable = 1;
    switch (SubPhase) {
        case 0:
            Nidhiki_MoveToRandomAttackLocator();
            break;
        case 1:
            Nidhiki_AttackOpponent(3);
            break;
        case 2:
            if (Nidhiki_Summon() != 0) {
                Summoned = 0;
            }
            break;
    }
    if ((SubPhase == 2 && Summoned == 0) || SubPhase == 3) {
        SubPhase = 0;
    }
    if (GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossConstraction", NULL) == 1.0f) {
        Phase++;
        SubPhase = 0;
        SetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWave", 0.0f, NULL);
    }
}

/* Nidhiki stops at 2, not at 1. */
static __inline int SetNidhikiMinHealth(int health) {
    if (health < 3) {
        CurrentBoss->MinHealth = 2;
        return 1;
    }
    CurrentBoss->MinHealth = health;
    return 0;
}

void Nidhiki_ProcessConstraction() {
    AILOCATOR *locator;
    int health;

    locator = AIPathFindLocator(AiSys, "NidHitPos");
    Nidhiki_MoveToLocator(locator, 5.0f);
    if (GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossConstraction", NULL) == 2.0f) {
        BossDamageMessage();
        Phase++;
        CurrentBoss->Health = CurrentBoss->Health - ConstractionDmg;
        health = CurrentBoss->Health - ShotDmg;
        SubPhase = 0;
        if (SetNidhikiMinHealth(health)) {
            CurrentBoss->LastHitBy = NULL;
            Phase = 6;
            Timer = -1.0f;
        }
    }
}

void Nidhiki_ProcessDeathThroes() {
    if (Timer == -1.0f) {
        Timer = 0.0f;
        CurrentBoss->LastHitBy = NULL;
        CurrentBoss->Invulnerable = 0;
        SetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWave", -1.0f, NULL);
        CurrentBoss->cdata->TARGETHEIGHT = CurrentBoss->cdata->TARGETHEIGHT - 5.0f;
    }
    charbaseSetAnim(CurrentBoss->CharInst, DeathThroesState, 1);
    if (Timer == 0.0f && CurrentBoss->LastHitBy != NULL) {
        BossDamageMessage();
        Phase = 7;
    }
}

int Creature::NidhikiProcess(AISYS_s *ai_system, AIPACKET_s *ai_packet) {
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
        BossWaveCount = (int)GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWaveCount", NULL);
        BossFinalWave = (int)GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossFinalWave", NULL);
        BossLocators = (int)GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossLocators", NULL);
        Unused6487d0 = 0;
        DeathThroesState = charbaseFindAnimStateByDef(cdata->CharDef, "Death_Throws");
        RearUpState = charbaseFindAnimStateByDef(cdata->CharDef, "Rear_up");
        KnockDownState = charbaseFindAnimStateByDef(cdata->CharDef, "Knock_Down");
        Timer = -1.0f;
        CurrentBoss->Health = CurrentBoss->MaxHealth;
        CutsceneHold = 0;
        CurrentBoss->MinHealth = CurrentBoss->Health;
        CurrentBoss->IgnoreHitAnim = 1;
        SavedPos = CurrentBoss->GetPos();
        theCreatureManager->SetBossCreature(CurrentBoss);
        CurrentBoss->cdata->TARGETHEIGHT = 1.3f;
        CurrentBoss->LastHitBy = CurrentBoss;
    }
    ConstractionDmg = (int)GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "ConstractionDmg", NULL);
    ShotDmg = (int)GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "ShotDmg", NULL);
    if (BOSS_CINEMATIC(theCutSceneManager)) {
        CutsceneHold = 1;
        return 0;
    }
    if (CutsceneHold != 0) {
        if (VuVecMagnitude(&SavedPos) > 0.0f) {
            GetPos() = SavedPos;
            CutsceneHold = 0;
        }
    }
    SavedPos = CurrentBoss->GetPos();
    Game.ForcePlayerOpponent = 1;
    if (DAT_00652cbc != NULL) {
        Opponent = (Creature *)((char *)DAT_00652cbc + 0x10);
    }
    CurrentBoss->ai_facepos = (NUVEC *)((char *)CurrentBoss->Opponent + 0x3c);
    switch (Phase) {
        case 0:
        case 2:
        case 4:
            Nidhiki_ProcessPreConstraction();
            return 0;
        case 1:
        case 3:
        case 5:
            Nidhiki_ProcessConstraction();
            return 0;
        case 6:
            Nidhiki_ProcessDeathThroes();
    }
    return 0;
}
