// from matohero src/game/creature_vorahk.cpp

#include "game/creatureboss.h"
#include <math.h>

/* The boss statics (PS2: statics of Creature_Vorahk.cpp). */

static AISYS *AiSys;
static AIPACKET *AiPacket;
static int Phase;
static int SubPhase;
static int InDeathThroes;
static int CutsceneHold;
static VuVec SavedPos;
static char locator_name[16];
static int GotLocator;
static int ShotCount;

static int Difficulty = -1;
static int BossWave = 1;
static int BossWaveCount = -1;
static int BossWaveOffset = -1;
static int BossFinalWave = -1;
static int ConstractionDmg = -1;
static int ShotDmg = -1;
static int ToDeathThroesState = -1;
static int DeathThroesState = -1;
static int TauntState = -1;
static int HitState = -1;
static int BossLocators = -1;
static int AttackAnim = -1;
static float Timer = -1.0f;
static float LongRangeAttackDistance = 14.0f;
static float RandomLocatorDistanceForAttack = 5.0f;
static float LocatorDistanceForAttack = 5.0f;
static float TauntVulnerableTime = 2.5f;

void Vorahk_MoveToLocator(AILOCATOR *locator, float range) {
    VuVec locator_pos;
    NUVEC &vIn = locator->pos;

    locator_pos.x = vIn.x;
    locator_pos.y = vIn.y;
    locator_pos.z = vIn.z;
    locator_pos.w = 1.0f;
    float d = locator_pos.y - CurrentBoss->GetPos().y;
    float result;
    *(int *)&result = *(int *)&d & 0x7fffffff;
    if (result > 5.0f) {
        CurrentBoss->GetPos() = locator_pos;
    }
    if (VuVecDistSqr(&locator_pos, &CurrentBoss->GetPos()) < range * range) {
        SubPhase++;
        return;
    }
    AIMoveInstruction(AiPacket, &vIn, 0.0f, &locator->pathinfo, 1, 0.0f);
    CurrentBoss->ai_facepos = &CurrentBoss->ai_goalp;
}

void Vorahk_MoveToRandomAttackLocator() {
    int current_subphase;
    float range;
    AILOCATOR *locator;
    int locator_num;

    if (GotLocator == 0) {
        locator_num = (int)(NuRandFloat() * BossLocators);
        if (locator_num == 0) {
            sprintf(locator_name, "BossAttack");
        } else {
            sprintf(locator_name, "BossAttack_%i", locator_num);
        }
        GotLocator = 1;
    }
    range = RandomLocatorDistanceForAttack;
    current_subphase = SubPhase;
    locator = AIPathFindLocator(AiSys, locator_name);
    Vorahk_MoveToLocator(locator, range);
    if (current_subphase != SubPhase) {
        GotLocator = 0;
    }
}

void Vorahk_MoveToAttackLocator(char *name) {
    float range;
    AILOCATOR *locator;

    range = LocatorDistanceForAttack;
    locator = AIPathFindLocator(AiSys, name);
    Vorahk_MoveToLocator(locator, range);
}

void Vorahk_TauntOpponent(float vulnerable_time) {
    if (Timer == -1.0f) {
        SetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWave", (float)BossFinalWave, NULL);
        Timer = vulnerable_time;
        CurrentBoss->Invulnerable = 0;
        CurrentBoss->LastHitBy = NULL;
        charbaseSetAnim(CurrentBoss->CharInst, TauntState, 3);
    } else if (Timer > 0.0f && ProcessTimer(Timer) != 0) {
        CurrentBoss->Invulnerable = 1;
    }
    if (CurrentBoss->LastHitBy != NULL && CurrentBoss->Invulnerable == 0) {
        CurrentBoss->LastHitBy = NULL;
        CurrentBoss->Invulnerable = 1;
        charbaseSetAnim(CurrentBoss->CharInst, HitState, 3);
    }
    if (CurrentBoss->Invulnerable != 0) {
        charbaseSetAnim(CurrentBoss->CharInst, HitState, 1);
    } else {
        charbaseSetAnim(CurrentBoss->CharInst, TauntState, 1);
    }
    if (CurrentBoss->CharInst->cur_state.cycle_time > 0.99f && (Timer == 0.0f || CurrentBoss->CharInst->cur_state.state == HitState)) {
        SubPhase++;
        Timer = -1.0f;
        SetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWave", 0.0f, NULL);
        CurrentBoss->Invulnerable = 1;
    }
}

void Vorahk_AttackOpponent(int shots_requested) {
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
        if (fMag < LongRangeAttackDistance) {
            if (Difficulty == 0 || Difficulty == 2) {
                CurrentBoss->AttackMode = 1;
            } else {
                CurrentBoss->AttackMode = 0;
            }
        } else if (Difficulty < 2) {
            CurrentBoss->AttackMode = 3;
            shots_requested = (int)((float)shots_requested * 1.5f);
        } else {
            CurrentBoss->AttackMode = 2;
        }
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

void Vorahk_ProcessPreConstraction() {
    int wave;

    if (GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWave", NULL) == 0.0f) {
        wave = BossWave + BossWaveOffset;
        if (!(wave > 0 && wave < 33 && theCreatureManager->CreatureSet_NumActive(wave) >= 2)) {
            if (DAT_00652cbc->CanGoGold == 0 && DAT_00652cbc->GoldMode == 0) {
                BossWave++;
                if (BossWave > BossWaveCount) {
                    BossWave = 1;
                }
                SetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWave", (float)BossWave, NULL);
                goto next;
            }
        }
    }
    SetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWave", 0.0f, NULL);
next:
    CurrentBoss->Invulnerable = 1;
    switch (SubPhase) {
        case 0:
            switch (Phase) {
                case 0:
                    Vorahk_MoveToAttackLocator("WindowLeft");
                    break;
                case 2:
                    Vorahk_MoveToAttackLocator("WindowRight");
                    break;
                case 4:
                    Vorahk_MoveToAttackLocator("WindowMiddle");
                    break;
                default:
                    goto after;
            }
            break;
        case 1:
            Vorahk_AttackOpponent(1);
            break;
    }
    if (SubPhase == 2) {
        SubPhase = 0;
    }
after:
    if (GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossConstraction", NULL) == 1.0f) {
        Phase++;
        SubPhase = 0;
        SetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWave", 0.0f, NULL);
    }
}

void Vorahk_ProcessConstraction() {
    int shot_damage;
    int health;

    Vorahk_AttackOpponent(1);
    if (GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossConstraction", NULL) == 2.0f) {
        BossDamageMessage();
        shot_damage = ShotDmg;
        Phase++;
        CurrentBoss->Health = CurrentBoss->Health - ConstractionDmg;
        health = CurrentBoss->Health - shot_damage;
        SubPhase = 0;
        if (health < 1) {
            CurrentBoss->MinHealth = 1;
            Phase = 8;
            CurrentBoss->LastHitBy = NULL;
        } else {
            CurrentBoss->MinHealth = health;
        }
    }
}

void Vorahk_ProcessStairs() {
    AILOCATOR *locator;

    switch (SubPhase) {
        case 0:
            locator = AIPathFindLocator(AiSys, "Upstairs");
            Vorahk_MoveToLocator(locator, 5.0f);
            break;
        case 1:
            locator = AIPathFindLocator(AiSys, "Downstairs");
            Vorahk_MoveToLocator(locator, 5.0f);
            break;
    }
    if (SubPhase == 2) {
        Phase++;
        SubPhase = 0;
    }
}

void Vorahk_ProcessPostConstraction() {
    int health;

    CurrentBoss->cdata->EDGECOLLISION = 1;
    TERRCHAR(CurrentBoss).EdgeCollision = 1;
    switch (SubPhase) {
        case 0:
            Vorahk_MoveToRandomAttackLocator();
            break;
        case 1:
            Vorahk_AttackOpponent(4);
            break;
        case 2:
            Vorahk_TauntOpponent(TauntVulnerableTime);
            break;
    }
    if (SubPhase == 3) {
        SubPhase = 0;
    }
    if (CurrentBoss->Health == CurrentBoss->MinHealth) {
        if (CurrentBoss->MinHealth == 1) {
            Phase = 8;
            CurrentBoss->LastHitBy = NULL;
            return;
        }
        health = CurrentBoss->Health - ShotDmg;
        if (health < 1) {
            CurrentBoss->MinHealth = 1;
            return;
        }
        CurrentBoss->MinHealth = health;
    }
}

void Vorahk_ProcessDeathThroes() {
    if (Timer == -1.0f) {
        Timer = 1.0f;
        SetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWave", -1.0f, NULL);
    } else if (Timer > 0.0f) {
        if (ProcessTimer(Timer) != 0) {
            CurrentBoss->LastHitBy = NULL;
            CurrentBoss->Invulnerable = 0;
        }
    }
    if (InDeathThroes == 0) {
        charbaseSetAnim(CurrentBoss->CharInst, ToDeathThroesState, 1);
        if (CurrentBoss->CharInst->cur_state.cycle_time > 0.99f) {
            InDeathThroes = 1;
        }
    } else {
        charbaseSetAnim(CurrentBoss->CharInst, DeathThroesState, 1);
    }
    if (Timer == 0.0f && CurrentBoss->LastHitBy != NULL) {
        BossDamageMessage();
        Phase = 9;
    }
}

int Creature::VorahkProcess(AISYS_s *ai_system, AIPACKET_s *ai_packet) {
    Creature *opponent = NULL;

    if (CurrentBoss != this) {
        AiSys = ai_system;
        AiPacket = ai_packet;
        Difficulty = TheProfile.LevelsCompleted[1] + TheProfile.LevelsCompleted[5] + TheProfile.LevelsCompleted[9] +
                     TheProfile.LevelsCompleted[13] + TheProfile.LevelsCompleted[17] + TheProfile.LevelsCompleted[21];
        Phase = 0;
        SubPhase = 0;
        BossWave = 1;
        CurrentBoss = this;
        BossWaveOffset = (int)GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWaveOffset", NULL);
        BossWaveCount = (int)GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossWaveCount", NULL);
        BossFinalWave = (int)GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossFinalWave", NULL);
        BossLocators = (int)GetAIMessage(GAMEAI_MSGSYS(DAT_0064dc80), "BossLocators", NULL);
        InDeathThroes = 0;
        ToDeathThroesState = charbaseFindAnimStateByDef(cdata->CharDef, "To_Death_Throes");
        DeathThroesState = charbaseFindAnimStateByDef(cdata->CharDef, "Death_Throes");
        TauntState = charbaseFindAnimStateByDef(cdata->CharDef, "Taunt");
        HitState = charbaseFindAnimStateByDef(cdata->CharDef, "Hit");
        CutsceneHold = 0;
        Timer = -1.0f;
        CurrentBoss->Health = CurrentBoss->MaxHealth;
        CurrentBoss->MinHealth = CurrentBoss->Health;
        CurrentBoss->IgnoreHitAnim = 1;
        SavedPos = CurrentBoss->GetPos();
        theCreatureManager->SetBossCreature(CurrentBoss);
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
    if (DAT_00652cbc != NULL) {
        opponent = (Creature *)((char *)DAT_00652cbc + 0x10);
    }
    Opponent = opponent;
    CurrentBoss->ai_facepos = (NUVEC *)((char *)CurrentBoss->Opponent + 0x3c);
    switch (Phase) {
        case 0:
        case 2:
        case 4:
            Vorahk_ProcessPreConstraction();
            return 0;
        case 1:
        case 3:
        case 5:
            Vorahk_ProcessConstraction();
            return 0;
        case 6:
            Vorahk_ProcessStairs();
            return 0;
        case 7:
            Vorahk_ProcessPostConstraction();
            return 0;
        case 8:
            Vorahk_ProcessDeathThroes();
    }
    return 0;
}
