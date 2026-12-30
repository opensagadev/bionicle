// from matohero src/game/creaturedata.cpp
/* The function pointer types, formed while Creature is incomplete, which makes them 16 bytes. */
struct CREATUREATTACKDATA;
struct Creature;
struct ATTACKINFO;
typedef void (Creature::*AttackFn)(ATTACKINFO *Info, CREATUREATTACKDATA *Data, int Flags);
typedef void (Creature::*MovmentFn)();
typedef int (Creature::*MovmentAnimationFn)();

/* A config keyword's callbacks, with the function the creature gets (the PS2's
 * ATTACKFUNCNAMETOFUNC, MOVEFUNCNAMETOFUNC, MOVEANIMFUNCNAMETOFUNC). */
struct ATTACKFUNCNAMETOFUNC {
    char *name;
    AttackFn func;
};

struct MOVEFUNCNAMETOFUNC {
    char *name;
    MovmentFn func;
};

struct MOVEANIMFUNCNAMETOFUNC {
    char *name;
    MovmentAnimationFn func;
};

#include "nu2api/nucore/nutypes.h"
#include <stddef.h>
#include "game/lev.h"

extern "C" {
#include <string.h>
}

extern "C" {
#include "nu2api/nucore/nustring.h"
#include "nu2api/nucore/nufpar.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/nu3d/nuspecial.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/vfx/vfx_sys.h"
}

#include "gameapi/charsys/charbase.h"
#include "game/gamesys.h"
#include "game/support.h"
#include "game/scenemgr.h"
#include "game/WeaponManager.h"

extern "C" int sprintf(char *buffer, const char *format, ...);

#include "game/creature.h"

/* Placeholder globals of other game files. */
extern char *DAT_006509e8;
extern float CALCPOW_0_1f;
extern NAMEID ColourList[18];
extern VARIPTR *ParseBufferPtr;
extern VARIPTR ParseBufferEnd;
void NuEmptyFolded();

#define LEV ((leveldata_s *)DAT_006509e8)

/* A copy of a member function pointer. */
struct MEMFN16 {
    int w[4];
};

#define MEMFN_COPY(dst, src) (*(MEMFN16 *)(dst) = *(MEMFN16 *)&(src))

struct INVULNERABLEDATA {
    float MaxAlpha;
    int PoiChannel;
};

typedef char SizeCheck_creaturedata[sizeof(creaturedata_s) == 0x7a0 ? 1 : -1];
typedef char SizeCheck_attackdata[sizeof(CREATUREATTACKDATA) == 0x38 ? 1 : -1];
typedef char SizeCheck_lookjoint[sizeof(LOOKJOINTDATA) == 0x28 ? 1 : -1];
typedef char SizeCheck_subtarget[sizeof(SUBTARGET) == 0x48 ? 1 : -1];
typedef char SizeCheck_collider[sizeof(COLLIDERDATA) == 0x20 ? 1 : -1];
typedef char SizeCheck_funcnametofunc[sizeof(ATTACKFUNCNAMETOFUNC) == 0x18 ? 1 : -1];
typedef char SizeCheck_creaturedatatab[sizeof(CreatureData) == 0x190 ? 1 : -1];
typedef char check_Walk[offsetof(creaturedata_s, WALKSPEED) == 0x18 ? 1 : -1];
typedef char check_Flags[offsetof(creaturedata_s, IsBoss) == 0x2a8 ? 1 : -1];
typedef char check_Friendly[offsetof(creaturedata_s, IsFriendly) == 0x2b0 ? 1 : -1];
typedef char check_Rigid[offsetof(creaturedata_s, RigidExplosionName) == 0x2b8 ? 1 : -1];
typedef char check_Shield[offsetof(creaturedata_s, ShieldVFX) == 0x2d0 ? 1 : -1];
typedef char check_Anims[offsetof(creaturedata_s, Anims) == 0x30c ? 1 : -1];
typedef char check_Jumps[offsetof(creaturedata_s, Jumps) == 0x474 ? 1 : -1];
typedef char check_Attacks[offsetof(creaturedata_s, Attacks) == 0x570 ? 1 : -1];
typedef char check_Charge[offsetof(creaturedata_s, ChargeAttack) == 0x730 ? 1 : -1];
typedef char check_Glass[offsetof(creaturedata_s, GlassFadeTime) == 0x750 ? 1 : -1];
typedef char check_MoveFn[offsetof(creaturedata_s, MoveFn) == 0x760 ? 1 : -1];
typedef char check_Remap[offsetof(creaturedata_s, DiffRemapIndxA) == 0x788 ? 1 : -1];
typedef char check_BossContact[offsetof(creaturedata_s, BossContactDamage) == 0x798 ? 1 : -1];

int CreatureConsoleId = -1;

CREATUREANIMINFO CreatureData::m_Anims[21] = {
    {"none", 0},          {"idle", 0},         {"walk", 0},         {"walk_backwards", 0}, {"run", 0},
    {"run_backwards", 0}, {"strafe_left", 0},  {"strafe_right", 0}, {"defend", 3},         {"hit", 2},
    {"death", 4},         {"attack", 1},       {"climb", 1},        {"fall", 1},           {"turn_right", 0},
    {"turn_left", 0},     {"jump_forward", 1}, {"jump_back", 1},    {"jump_left", 1},      {"jump_right", 1},
    {"constraction", 4},
};

static char *m_PoiNames[3] = {
    "none",
    "weapon1",
    "head",
};

static char *m_JointNames[3] = {
    "none",
    "chest",
    "head",
};

static void xInclude(NUFPAR *Fp);
static void xCharacter(NUFPAR *Fp);
static void xWalkSpeed(NUFPAR *Fp);
static void xRunSpeed(NUFPAR *Fp);
static void xChargeSpeed(NUFPAR *Fp);
static void xFlyingSpeed(NUFPAR *Fp);
static void xTurnSpeed(NUFPAR *Fp);
static void xViewAngle(NUFPAR *Fp);
static void xViewRange(NUFPAR *Fp);
static void xHearDistance(NUFPAR *Fp);
static void xMaxViewheight(NUFPAR *Fp);
static void xMinViewheight(NUFPAR *Fp);
static void xMinRange(NUFPAR *Fp);
static void xMaxRange(NUFPAR *Fp);
static void xShortRange(NUFPAR *Fp);
static void xLongRange(NUFPAR *Fp);
static void xRadius(NUFPAR *Fp);
static void xPushPriority(NUFPAR *Fp);
static void xMass(NUFPAR *Fp);
static void xScale(NUFPAR *Fp);
static void xYOffset(NUFPAR *Fp);
static void xVengeance(NUFPAR *Fp);
static void xSubTargetName(NUFPAR *Fp);
static void xSubTargetRadius(NUFPAR *Fp);
static void xSubTargetYScale(NUFPAR *Fp);
static void xSubTargetHealth(NUFPAR *Fp);
static void xSubTargetMaxShotDamage(NUFPAR *Fp);
static void xSubTargetMtlId(NUFPAR *Fp);
static void xSubTargetSetMessage(NUFPAR *Fp);
static void xSubTargetIncMessage(NUFPAR *Fp);
static void xSubTargetDecMessage(NUFPAR *Fp);
static void xSubTargetScriptState(NUFPAR *Fp);
static void xSubTargetDamageMul(NUFPAR *Fp);
static void xSubTargetHitAnim(NUFPAR *Fp);
static void xSubTargetDeathAnim(NUFPAR *Fp);
static void xSubTarget(NUFPAR *Fp);
static void xColliderName(NUFPAR *Fp);
static void xColliderRadius(NUFPAR *Fp);
static void xColliderYScale(NUFPAR *Fp);
static void xColliderContactDamage(NUFPAR *Fp);
static void xCollider(NUFPAR *Fp);
static void xLookJointName(NUFPAR *Fp);
static void xLookJointLookX(NUFPAR *Fp);
static void xLookJointLookY(NUFPAR *Fp);
static void xLookJointSeekX(NUFPAR *Fp);
static void xLookJointSeekY(NUFPAR *Fp);
static void xLookJointBaseX(NUFPAR *Fp);
static void xLookJointBaseY(NUFPAR *Fp);
static void xLookJointType(NUFPAR *Fp);
static void xLookJointAnimFlag(NUFPAR *Fp);
static void xLookJointAng(NUFPAR *Fp);
static void xLookJoint(NUFPAR *Fp);
static void xHealth(NUFPAR *Fp);
static void xInvulnerability(NUFPAR *Fp);
static void xDieWait(NUFPAR *Fp);
static void xResurection(NUFPAR *Fp);
static void xVsElemental(NUFPAR *Fp);
static void xCharWallStuff(NUFPAR *Fp);
static void xEdgeCollision(NUFPAR *Fp);
static void xTargetHeight(NUFPAR *Fp);
static void xTerrainMode(NUFPAR *Fp);
static void xSuspendDist(NUFPAR *Fp);
static void xNoShockwaveImpulse(NUFPAR *Fp);
static void xAbilityTarget(NUFPAR *Fp);
static void xAutoConstractOffPath(NUFPAR *Fp);
static void xGoldFreeze(NUFPAR *Fp);
static void xGoldDamage(NUFPAR *Fp);
static void xFxBright(NUFPAR *Fp);
static void xPriority(NUFPAR *Fp);
static void xFriendly(NUFPAR *Fp);
static void xBossMask(NUFPAR *Fp);
static void xHitDelay(NUFPAR *Fp);
static void xEndCreature(NUFPAR *Fp);
static void xFootstepSFX(NUFPAR *Fp);
static void xAttack(NUFPAR *Fp);
static void xAttackFunc(NUFPAR *Fp);
static void xAttackAnim(NUFPAR *Fp);
static void xAttackAnimSet(NUFPAR *Fp);
static void xAttackBullet(NUFPAR *Fp);
static void xAttackAccuracy(NUFPAR *Fp);
static void xAttackCycle(NUFPAR *Fp);
static void xAttackReload(NUFPAR *Fp);
static void xAttackDuration(NUFPAR *Fp);
static void xAttackNumShots(NUFPAR *Fp);
static void xChargeAttack(NUFPAR *Fp);
static void xChargeAttackAnim(NUFPAR *Fp);
static void xChargeAttackRange(NUFPAR *Fp);
static void xChargeAttackPauseTime(NUFPAR *Fp);
static void xChargeAttackScaleAnim(NUFPAR *Fp);
static void xChargeAttackDamage(NUFPAR *Fp);
static void xChargeAttackShake(NUFPAR *Fp);
static void xGlass(NUFPAR *Fp);
static void xJumpAnim(NUFPAR *Fp);
static void xHitAnim(NUFPAR *Fp);
static void xHitAnimState(NUFPAR *Fp);
static void xHitAnimSet(NUFPAR *Fp);
static void xHitWeight(NUFPAR *Fp);
static void xHitDamage(NUFPAR *Fp);
static void xDeathAnim(NUFPAR *Fp);
static void xDeathAnimState(NUFPAR *Fp);
static void xDeathFallAnim(NUFPAR *Fp);
static void xDeathAnimSet(NUFPAR *Fp);
static void xDeathWeight(NUFPAR *Fp);
static void xDeathStart(NUFPAR *Fp);
static void xDeathEnd(NUFPAR *Fp);
static void xDeathDamage(NUFPAR *Fp);
static void xMove(NUFPAR *Fp);
static void xMoveAnim(NUFPAR *Fp);
static void xHealthPickup(NUFPAR *Fp);
static void xLegoPickups(NUFPAR *Fp);
static void xLegoRigidParts(NUFPAR *Fp);
static void xZamorspheres(NUFPAR *Fp);
static void xBossKamikazee(NUFPAR *Fp);
static void xMask(NUFPAR *Fp);
static void xBossIcon(NUFPAR *Fp);
static void xNoShadow(NUFPAR *Fp);
static void xBossContactDamage(NUFPAR *Fp);
static void xLegoParts(NUFPAR *Fp);
static void xShieldVFX(NUFPAR *Fp);
static void xShieldHitVFX(NUFPAR *Fp);
static void xDeathVFX(NUFPAR *Fp);
static void xDeathSFX(NUFPAR *Fp);
static void xHitSFX(NUFPAR *Fp);
static void xMutterSFX(NUFPAR *Fp);
static void xBounceSFX(NUFPAR *Fp);
static void xNumCutscene(NUFPAR *Fp);
static void xCutScene(NUFPAR *Fp);
static void xEndAppData(NUFPAR *Fp, void *ctx);
static void xAttachSound(NUFPAR *Fp, void *ctx);

/* The parser's state: the cutscene being read, the sounds the character attaches, and what
 * the section being read is filling in. */
static int parCDataCS;

static i16 CreatureSFX[32];

CreatureData *CreatureData::m_ParThis;

static int NumCreatureSFX;

int CreatureData::ms_iQuitParser;

static creaturedata_s *parCData;

static SUBTARGET *parSubTarget;

static COLLIDERDATA *parCollider;

static CREATUREATTACKDATA *parAttack;

static CHARGEATTACKDATA *parChargeAttack;

static LOOKJOINTDATA *parLookJoint;

static HITANIM *parHitAnim;

static DEATHANIM *parDeathAnim;

CreatureData CData;

static NUFPCOMJMP char_tab[3] = {
    {"INCLUDE", xInclude},
    {"CREATURE", CreatureData::xCreature},
    {0, 0},
};

static NUFPCOMJMP creat_tab[75] = {
    {"INCLUDE", readcfgInclude},
    {"CHARACTER", xCharacter},
    {"WALKSPEED", xWalkSpeed},
    {"RUNSPEED", xRunSpeed},
    {"CHARGESPEED", xChargeSpeed},
    {"FLYINGSPEED", xFlyingSpeed},
    {"TURNSPEED", xTurnSpeed},
    {"VIEWANGLE", xViewAngle},
    {"VIEWRANGE", xViewRange},
    {"HEARDISTANCE", xHearDistance},
    {"MAXVIEWHEIGHT", xMaxViewheight},
    {"MINVIEWHEIGHT", xMinViewheight},
    {"MINRANGE", xMinRange},
    {"MAXRANGE", xMaxRange},
    {"SHORTRANGE", xShortRange},
    {"LONGRANGE", xLongRange},
    {"RADIUS", xRadius},
    {"PUSHPRIORITY", xPushPriority},
    {"MASS", xMass},
    {"SCALE", xScale},
    {"FOOTSTEPSFX", xFootstepSFX},
    {"VENGEANCE", xVengeance},
    {"SUBTARGET", xSubTarget},
    {"COLLIDER", xCollider},
    {"LOOKJOINT", xLookJoint},
    {"YOFFSET", xYOffset},
    {"HEALTH", xHealth},
    {"INVULNERABILITY", xInvulnerability},
    {"DIEWAIT", xDieWait},
    {"RESURECTION", xResurection},
    {"VS_ELEMENTAL", xVsElemental},
    {"CHARWALLSTUFF", xCharWallStuff},
    {"LEGOPARTS", xLegoParts},
    {"LEGOPICKUPS", xLegoPickups},
    {"HEALTHPICKUP", xHealthPickup},
    {"LEGORIGIDPARTS", xLegoRigidParts},
    {"ZAMORSPHERES", xZamorspheres},
    {"SPAWNMASK", xMask},
    {"BOSSKAMIKAZEE", xBossKamikazee},
    {"SHIELDVFX", xShieldVFX},
    {"SHIELDHITVFX", xShieldHitVFX},
    {"DEATHVFX", xDeathVFX},
    {"DEATHSFX", xDeathSFX},
    {"HITSFX", xHitSFX},
    {"MUTTERSFX", xMutterSFX},
    {"BOUNCESFX", xBounceSFX},
    {"NUMCUTSCENES", xNumCutscene},
    {"CUTSCENE", xCutScene},
    {"ATTACK", xAttack},
    {"CHARGEATTACK", xChargeAttack},
    {"GLASS", xGlass},
    {"JUMPANIM", xJumpAnim},
    {"HITANIM", xHitAnim},
    {"DEATHANIM", xDeathAnim},
    {"MOVE", xMove},
    {"MOVEANIM", xMoveAnim},
    {"EDGECOLLISION", xEdgeCollision},
    {"TARGETHEIGHT", xTargetHeight},
    {"TERRAINMODE", xTerrainMode},
    {"SUSPENDDIST", xSuspendDist},
    {"NOSHOCKWAVEIMPULSE", xNoShockwaveImpulse},
    {"ABILITYTARGET", xAbilityTarget},
    {"AUTOCONSTRACTOFFPATH", xAutoConstractOffPath},
    {"GOLDFREEZE", xGoldFreeze},
    {"GOLDDAMAGE", xGoldDamage},
    {"FxBright", xFxBright},
    {"Priority", xPriority},
    {"HitDelay", xHitDelay},
    {"BossIcon", xBossIcon},
    {"NoShadow", xNoShadow},
    {"BossContactDamage", xBossContactDamage},
    {"BossMask", xBossMask},
    {"Friendly", xFriendly},
    {"ENDCREATURE", xEndCreature},
    {0, 0},
};

static int ATTACKFUNCNAMETOFUNCSIZE = 3;

static int MOVEFUNCNAMETOFUNCSIZE = 4;

static int MOVEANIMFUNCNAMETOFUNCSIZE = 3;

static NUFPCOMJMP subtarget_tab[14] = {
    {"NAME", xSubTargetName},
    {"RADIUS", xSubTargetRadius},
    {"YSCALE", xSubTargetYScale},
    {"HEALTH", xSubTargetHealth},
    {"MAXSHOTDAMAGE", xSubTargetMaxShotDamage},
    {"MTLID", xSubTargetMtlId},
    {"SETMESSAGE", xSubTargetSetMessage},
    {"INCMESSAGE", xSubTargetIncMessage},
    {"DECMESSAGE", xSubTargetDecMessage},
    {"SCRIPT", xSubTargetScriptState},
    {"DAMAGEMUL", xSubTargetDamageMul},
    {"HITANIM", xSubTargetHitAnim},
    {"DEATHANIM", xSubTargetDeathAnim},
    {0, 0},
};

static NUFPCOMJMP colliderdata_tab[5] = {
    {"NAME", xColliderName}, {"RADIUS", xColliderRadius}, {"YSCALE", xColliderYScale}, {"CONTACTDAMAGE", xColliderContactDamage}, {0, 0},
};

static NUFPCOMJMP lookjoint_tab[11] = {
    {"JOINT", xLookJointName},
    {"LOOKX", xLookJointLookX},
    {"LOOKY", xLookJointLookY},
    {"SEEKX", xLookJointSeekX},
    {"SEEKY", xLookJointSeekY},
    {"BASEX", xLookJointBaseX},
    {"BASEY", xLookJointBaseY},
    {"TYPE", xLookJointType},
    {"ANIMFLAG", xLookJointAnimFlag},
    {"ANG", xLookJointAng},
    {0, 0},
};

static NUFPCOMJMP attack_tab[11] = {
    {"FUNC", xAttackFunc},
    {"ANIM", xAttackAnim},
    {"ANIMSET", xAttackAnimSet},
    {"BULLET", xAttackBullet},
    {"ACCURACY", xAttackAccuracy},
    {"RATE", xAttackCycle},
    {"CYCLE", xAttackCycle},
    {"RELOAD", xAttackReload},
    {"DURATION", xAttackDuration},
    {"NUMSHOTS", xAttackNumShots},
    {0, 0},
};

static NUFPCOMJMP chargeattack_tab[7] = {
    {"ANIM", xChargeAttackAnim},
    {"RANGE", xChargeAttackRange},
    {"PAUSETIME", xChargeAttackPauseTime},
    {"SCALEANIM", xChargeAttackScaleAnim},
    {"DAMAGE", xChargeAttackDamage},
    {"SHAKE", xChargeAttackShake},
    {0, 0},
};

static NUFPCOMJMP hit_tab[5] = {
    {"ANIM", xHitAnimState}, {"SET", xHitAnimSet}, {"WEIGHT", xHitWeight}, {"DAMAGE", xHitDamage}, {0, 0},
};

static NUFPCOMJMP death_tab[8] = {
    {"ANIM", xDeathAnimState}, {"FALLANIM", xDeathFallAnim}, {"SET", xDeathAnimSet},   {"WEIGHT", xDeathWeight},
    {"MIN", xDeathStart},      {"MAX", xDeathEnd},           {"DAMAGE", xDeathDamage}, {0, 0},
};

static NUFPCOMJMPCTX appdata_jmptab[3] = {
    {"ENDAPPDATA", xEndAppData},
    {"ATTACHSOUND", xAttachSound},
    {0, 0},
};

/* The functions the config can pick for an attack, a move and a move animation (the unnamed
 * members are the PC's names for the PS2's DefaultMove and friends). */
static MOVEANIMFUNCNAMETOFUNC MoveAnimFuncs[3] = {
    {"DefaultMoveAnim", &Creature::DefaultMoveAnim},
    {"NidhikiMoveAnim", &Creature::NidhikiMoveAnim},
    {"RoodakaMoveAnim", &Creature::RoodakaMoveAnim},
};

static ATTACKFUNCNAMETOFUNC attackFuncs[3] = {
    {"DefaultAttack", &Creature::DefaultAttack},
    {"SweapAttack", &Creature::SweepAttack},
    {"SweepAttack", &Creature::SweepAttack},
};

static MOVEFUNCNAMETOFUNC MoveFuncs[4] = {
    {"DefaultMove", &Creature::NewDefaultMove},
    {"NewMove", &Creature::NewDefaultMove},
    {"NidhikiMove", &Creature::NidhikiMove},
    {"RoodakaMove", &Creature::RoodakaMove},
};

/* The point-of-interest channels: each hands its data to the creature (Data). */
void Creature::PoiAttackCallback(CHARINST *i, NUMTX *lmtx, void *Data, CHARANIMPOIINFO *poi) {
    if (Data != NULL) {
        ((Creature *)Data)->PoiAttack(lmtx, poi);
    }
}

void Creature::PoiAttackMidPtCallback(CHARINST *i, NUMTX *lmtx, void *Data, CHARANIMPOIINFO *poi) {
    if (Data != NULL) {
        ((Creature *)Data)->PoiAttackMidPt(lmtx, poi);
    }
}

void Creature::PoiAttackSrcCallback(CHARINST *i, NUMTX *lmtx, void *Data, CHARANIMPOIINFO *poi) {
    if (Data != NULL) {
        ((Creature *)Data)->PoiAttackSrc(lmtx, poi);
    }
}

void Creature::PoiTargetCallback(CHARINST *i, NUMTX *lmtx, void *Data, CHARANIMPOIINFO *poi) {
    if (Data != NULL) {
        ((Creature *)Data)->PoiTarget(lmtx, poi);
    }
}

void Creature::PoiColliderCallback(CHARINST *i, NUMTX *lmtx, void *Data, CHARANIMPOIINFO *poi) {
    if (Data != NULL) {
        ((Creature *)Data)->PoiCollider(lmtx, poi);
    }
}

void Creature::PoiTurnCallback(CHARINST *i, NUMTX *lmtx, void *Data, CHARANIMPOIINFO *poi) {
    if (Data != NULL) {
        ((Creature *)Data)->PoiTurn(lmtx, poi);
    }
}

void Creature::PoiObjectCallback(CHARINST *i, NUMTX *lmtx, void *Data, CHARANIMPOIINFO *poi) {
    if (Data != NULL) {
        ((Creature *)Data)->PoiObject(lmtx, poi);
    }
}

void Creature::PoiIncMessageCallback(CHARINST *i, NUMTX *lmtx, void *Data, CHARANIMPOIINFO *poi) {
    if (Data != NULL) {
        ((Creature *)Data)->PoiIncMessage(lmtx, poi);
    }
}

void Creature::PoiAbilityHaloCallback(CHARINST *i, NUMTX *lmtx, void *Data, CHARANIMPOIINFO *poi) {
    if (Data != NULL) {
        ((Creature *)Data)->PoiAbilityHalo(lmtx, poi);
    }
}

void Creature::PoiCameraShakeCallback(CHARINST *i, NUMTX *lmtx, void *Data, CHARANIMPOIINFO *poi) {
    if (Data != NULL) {
        ((Creature *)Data)->PoiCameraShake(lmtx, poi);
    }
}

void Creature::PoiAttachmentCallback(CHARINST *i, NUMTX *lmtx, void *Data, CHARANIMPOIINFO *poi) {
    if (Data != NULL) {
        ((Creature *)Data)->PoiAttachment(lmtx, poi);
    }
}

void Creature::SetInvulnerabilityCallback(CHARINST *i, NUMTX *lmtx, void *Data, CHARANIMPOIINFO *poi) {
    if (Data != NULL) {
        ((Creature *)Data)->SetInvulnerability(poi, lmtx);
    }
}

void Creature::SetShieldEffectCallback(CHARINST *i, NUMTX *lmtx, void *Data, CHARANIMPOIINFO *poi) {
    if (Data != NULL) {
        ((Creature *)Data)->SetShieldEffect(poi, lmtx);
    }
}

void Creature::SetDoDamageCallback(CHARINST *i, NUMTX *lmtx, void *Data, CHARANIMPOIINFO *poi) {
    if (Data != NULL) {
        ((Creature *)Data)->ContactDamage = (POIDODAMAGEDATA *)poi->data;
    }
}

int CreatureData::ReadCData(char *name) {
    NUFPAR *fp;

    m_ParThis = this;
    fp = NuFParCreate(name);
    if (fp != NULL) {
        NuFParPushCom(fp, char_tab);
        while (NuFParGetLine(fp) != 0) {
            NuFParGetWord(fp);
            NuFParInterpretWord(fp);
        }
        NuFParDestroy(fp);
        return 1;
    }
    return 0;
}

static void xInclude(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    NuFParSuspend(Fp);
    CreatureData::m_ParThis->ReadCData(Fp->wbuff);
    NuFParResume(Fp);
}

void CreatureData::xCreature(NUFPAR *Fp) {
    int i;

    parCDataCS = 0;
    if (CreatureConsoleId < 0) {
        CreatureConsoleId = -1;
    }
    parCData = (creaturedata_s *)AllocMem16(sizeof(creaturedata_s));
    memset(parCData, 0, sizeof(creaturedata_s));
    m_ParThis->m_CData[m_ParThis->m_NumCData] = parCData;
    m_ParThis->m_CData[m_ParThis->m_NumCData]->id = m_ParThis->m_NumCData;
    m_ParThis->m_NumCData++;
    parCData->name = "default";
    parCData->CharDef = NULL;
    parCData->DiffRemapIndxA = -1;
    parCData->DiffRemapIndxB = -1;
    parCData->WALKSPEED = 2.0f;
    parCData->RUNSPEED = 4.0f;
    parCData->CHARGESPEED = 12.0f;
    parCData->FLYINGSPEED = 8.0f;
    parCData->TURNSPEED = 32768.0f;
    parCData->VIEWANGLE = 0x8000;
    parCData->COSVIEWANGLE = NU_COS_LUT(parCData->VIEWANGLE);
    parCData->VIEWDISTANCE = 100.0f;
    parCData->VIEWDISTANCE2 = 10000.0f;
    parCData->HEARDISTANCE = 50.0f;
    parCData->HEARDISTANCE2 = 2500.0f;
    parCData->MAX_VIEWHEIGHT = 10.0f;
    parCData->MIN_VIEWHEIGHT = -10.0f;
    parCData->MINRANGE = 5.0f;
    parCData->MAXRANGE = 100.0f;
    parCData->SHORTRANGE = 10.0f;
    parCData->LONGRANGE = 25.0f;
    parCData->RADIUS = 1.0f;
    parCData->PUSHPRIORITY = 0;
    parCData->MASS = 40.0f;
    parCData->SCALE = 1.0f;
    parCData->VENGEANCE = 0.5f;
    parCData->HEALTH = 100;
    parCData->INVULNERABILITY = 0;
    parCData->DIEWAIT[0] = 10.0f;
    parCData->DIEWAIT[1] = 10.0f;
    parCData->RigidExplosionId = -1;
    parCData->SUSPENDDIST = 50.0f;
    parCData->SUSPENDDISTSQR = 2500.0f;
    parCData->SUSPENDDIST2SQR = 10000.0f;
    parCData->RESUMEDIST = 45.0f;
    parCData->RESUMEDIST2SQR = 8100.0f;
    parCData->TERRAINMODE = 1;
    parCData->FXBRIGHT = 1.0f;
    parCData->HITDELAYTIME = 2.0f;
    for (i = 0; i < 4; i++) {
        parCData->LookJoints[i].InitialSeekY = &CALCPOW_0_1f;
        parCData->LookJoints[i].InitialSeekX = &CALCPOW_0_1f;
    }
    for (i = 0; i < 11; i++) {
        parCData->SfxIdFootSteps[i] = -1;
    }
    for (i = 0; i < 16; i++) {
        parCData->VS_ELEMENTAL[i] = 1.0f;
    }
    parCData->ChargeAttack.Anim1 = -1;
    parCData->ChargeAttack.Anim2 = -1;
    MEMFN_COPY(parCData->MoveFn, MoveFuncs[0].func);
    MEMFN_COPY(parCData->MoveAnimFn, MoveAnimFuncs[0].func);
    parCData->ShieldPoi = -1;
    NuFParPushCom(Fp, creat_tab);
    NumCreatureSFX = 0;
}

static void xCharacter(NUFPAR *Fp) {
    CHARDEF *cd;
    VARIPTR *ptr;
    VARIPTR end;

    ptr = NULL;
    end.intaddr = 0;
    NuFParGetWord(Fp);
    cd = charbaseDefineCharacterByName(Fp, Fp->wbuff, ptr, end);
    parCData->name = cd->text_base + cd->name;
    parCData->CharDef = cd;
}

static void xWalkSpeed(NUFPAR *Fp) {
    parCData->WALKSPEED = NuFParGetFloat(Fp);
}

static void xRunSpeed(NUFPAR *Fp) {
    parCData->RUNSPEED = NuFParGetFloat(Fp);
}

static void xChargeSpeed(NUFPAR *Fp) {
    parCData->CHARGESPEED = NuFParGetFloat(Fp);
}

static void xFlyingSpeed(NUFPAR *Fp) {
    parCData->FLYINGSPEED = NuFParGetFloat(Fp);
}

static void xTurnSpeed(NUFPAR *Fp) {
    parCData->TURNSPEED = (float)(int)(NuFParGetFloat(Fp) * 182.04445f);
}

static void xViewAngle(NUFPAR *Fp) {
    parCData->VIEWANGLE = (int)(NuFParGetFloat(Fp) * 182.04445f);
    parCData->COSVIEWANGLE = NU_COS_LUT(parCData->VIEWANGLE);
}

static void xViewRange(NUFPAR *Fp) {
    float f;

    f = NuFParGetFloat(Fp);
    parCData->VIEWDISTANCE = f;
    parCData->VIEWDISTANCE2 = f * f;
}

static void xHearDistance(NUFPAR *Fp) {
    float f;

    f = NuFParGetFloat(Fp);
    parCData->HEARDISTANCE = f;
    parCData->HEARDISTANCE2 = f * f;
}

static void xMaxViewheight(NUFPAR *Fp) {
    parCData->MAX_VIEWHEIGHT = NuFParGetFloat(Fp);
}

static void xMinViewheight(NUFPAR *Fp) {
    parCData->MIN_VIEWHEIGHT = NuFParGetFloat(Fp);
}

static void xMinRange(NUFPAR *Fp) {
    parCData->MINRANGE = NuFParGetFloat(Fp);
}

static void xMaxRange(NUFPAR *Fp) {
    parCData->MAXRANGE = NuFParGetFloat(Fp);
}

static void xShortRange(NUFPAR *Fp) {
    parCData->SHORTRANGE = NuFParGetFloat(Fp);
}

static void xLongRange(NUFPAR *Fp) {
    parCData->LONGRANGE = NuFParGetFloat(Fp);
}

static void xRadius(NUFPAR *Fp) {
    parCData->RADIUS = NuFParGetFloat(Fp);
}

static void xPushPriority(NUFPAR *Fp) {
    parCData->PUSHPRIORITY = NuFParGetInt(Fp);
}

static void xMass(NUFPAR *Fp) {
    parCData->MASS = NuFParGetFloat(Fp);
}

static void xScale(NUFPAR *Fp) {
    parCData->SCALE = NuFParGetFloat(Fp);
}

static void xYOffset(NUFPAR *Fp) {
    parCData->YOFFSET = NuFParGetFloat(Fp);
}

static void xVengeance(NUFPAR *Fp) {
    parCData->VENGEANCE = NuFParGetFloat(Fp);
}

static void xSubTargetName(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parSubTarget->Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

static void xSubTargetRadius(NUFPAR *Fp) {
    parSubTarget->Radius = NuFParGetFloat(Fp);
}

static void xSubTargetYScale(NUFPAR *Fp) {
    parSubTarget->YScale = NuFParGetFloat(Fp);
}

static void xSubTargetHealth(NUFPAR *Fp) {
    parSubTarget->InitialHealth = NuFParGetInt(Fp);
}

static void xSubTargetMaxShotDamage(NUFPAR *Fp) {
    parSubTarget->MaxShotDamage = NuFParGetInt(Fp);
}

static void xSubTargetMtlId(NUFPAR *Fp) {
    int *n;

    n = &parSubTarget->NumMtlIds;
    parSubTarget->MtlIds[*n] = NuFParGetInt(Fp);
    (*n)++;
}

static void xSubTargetSetMessage(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parSubTarget->MessageName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    parSubTarget->MessageMode = 0;
    parSubTarget->MessageVal = NuFParGetFloat(Fp);
}

static void xSubTargetIncMessage(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parSubTarget->MessageName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    parSubTarget->MessageMode = 1;
    parSubTarget->MessageVal = NuFParGetFloat(Fp);
}

static void xSubTargetDecMessage(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parSubTarget->MessageName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    parSubTarget->MessageMode = -1;
    parSubTarget->MessageVal = NuFParGetFloat(Fp);
}

static void xSubTargetScriptState(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parSubTarget->ScriptState = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    parSubTarget->ScriptHealthDrop = NuFParGetInt(Fp);
}

static void xSubTargetDamageMul(NUFPAR *Fp) {
    parSubTarget->DamageMultiplyer = NuFParGetFloat(Fp);
}

static void xSubTargetHitAnim(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parSubTarget->HitAnim = charbaseFindAnimStateByDef(parCData->CharDef, Fp->wbuff);
}

static void xSubTargetDeathAnim(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parSubTarget->DeathAnim = charbaseFindAnimStateByDef(parCData->CharDef, Fp->wbuff);
}

static void xSubTarget(NUFPAR *Fp) {
    if (parCData->SubTargets == NULL) {
        parCData->SubTargets = (SUBTARGET *)((ParseBufferPtr->intaddr + 3) & 0xfffffffc);
        ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 3) & 0xfffffffc;
        ParseBufferPtr->intaddr += 10 * sizeof(SUBTARGET);
        memset(parCData->SubTargets, 0, 10 * sizeof(SUBTARGET));
    }
    parSubTarget = &parCData->SubTargets[parCData->NumSubTargets++];
    parSubTarget->Radius = 1.0f;
    parSubTarget->YScale = 1.0f;
    parSubTarget->DamageMultiplyer = 1.0f;
    parSubTarget->Name = "none";
    parSubTarget->HitAnim = -1;
    parSubTarget->DeathAnim = -1;
    parSubTarget->ScriptState = NULL;
    NuFParPushCom(Fp, subtarget_tab);
    NuFParGetWord(Fp);
    while (Fp->wbuff[0] != '\0' && Fp->wbuff[0] != ';') {
        NuFParInterpretWord(Fp);
        NuFParGetWord(Fp);
    }
    NuFParPopCom(Fp);
    parSubTarget = NULL;
}

static void xColliderName(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parCollider->Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

static void xColliderRadius(NUFPAR *Fp) {
    parCollider->Radius = NuFParGetFloat(Fp);
}

static void xColliderYScale(NUFPAR *Fp) {
    parCollider->YScale = NuFParGetFloat(Fp);
}

static void xColliderContactDamage(NUFPAR *Fp) {
    parCollider->Damage.DamageAmount = NuFParGetInt(Fp);
    parCollider->Damage.DamageHits = NuFParGetInt(Fp);
    parCollider->Damage.DamageDelay = NuFParGetFloat(Fp);
    parCollider->Damage.CameraShake = NuFParGetFloat(Fp);
    parCollider->Damage.DamageType = GetDamageType(Fp);
}

static void xCollider(NUFPAR *Fp) {
    if (parCData->ColliderData == NULL) {
        parCData->ColliderData = (COLLIDERDATA *)((ParseBufferPtr->intaddr + 3) & 0xfffffffc);
        ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 3) & 0xfffffffc;
        ParseBufferPtr->intaddr += 8 * sizeof(COLLIDERDATA);
        memset(parCData->ColliderData, 0, 8 * sizeof(COLLIDERDATA));
    }
    parCollider = &parCData->ColliderData[parCData->NumColliderData++];
    parCollider->Name = "none";
    parCollider->Radius = 1.0f;
    parCollider->YScale = 1.0f;
    parCollider->Damage.DamageAmount = 0;
    parCollider->Damage.DamageType = 0;
    parCollider->Damage.DamageHits = 0;
    parCollider->Damage.DamageDelay = 0.0f;
    parCollider->Damage.CameraShake = 0.0f;
    NuFParPushCom(Fp, colliderdata_tab);
    NuFParGetWord(Fp);
    while (Fp->wbuff[0] != '\0' && Fp->wbuff[0] != ';') {
        NuFParInterpretWord(Fp);
        NuFParGetWord(Fp);
    }
    NuFParPopCom(Fp);
    parCollider = NULL;
}

static void xLookJointName(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parLookJoint->JointId = charbaseFindJointByDef(parCData->CharDef, Fp->wbuff);
}

static void xLookJointLookX(NUFPAR *Fp) {
    parLookJoint->InitialLookX = NuFParGetFloat(Fp);
}

static void xLookJointLookY(NUFPAR *Fp) {
    parLookJoint->InitialLookY = NuFParGetFloat(Fp);
}

static void xLookJointSeekX(NUFPAR *Fp) {
    parLookJoint->InitialSeekX = GetLiveCalcPowAddress(Fp->wbuff);
    if (parLookJoint->InitialSeekX == NULL) {
        parLookJoint->InitialSeekX = &CALCPOW_0_1f;
    }
}

static void xLookJointSeekY(NUFPAR *Fp) {
    parLookJoint->InitialSeekY = GetLiveCalcPowAddress(Fp->wbuff);
    if (parLookJoint->InitialSeekY == NULL) {
        parLookJoint->InitialSeekY = &CALCPOW_0_1f;
    }
}

static void xLookJointBaseX(NUFPAR *Fp) {
    parLookJoint->BaseAngX = (int)(NuFParGetFloat(Fp) * 182.04445f);
}

static void xLookJointBaseY(NUFPAR *Fp) {
    parLookJoint->BaseAngY = (int)(NuFParGetFloat(Fp) * 182.04445f);
}

static void xLookJointType(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    if (NuStrICmp(Fp->wbuff, "Y_UP") == 0) {
        parLookJoint->Type = 0;
    }
    if (NuStrICmp(Fp->wbuff, "X_UP") == 0) {
        parLookJoint->Type = 1;
    }
    if (NuStrICmp(Fp->wbuff, "Z_UP") == 0) {
        parLookJoint->Type = 2;
    }
}

static void xLookJointAnimFlag(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parLookJoint->AnimFlag = charbaseAddAnimFlag(Fp->wbuff);
}

static void xLookJointAng(NUFPAR *Fp) {
    parLookJoint->Ang = (int)(NuFParGetFloat(Fp) * 182.04445f);
}

static void xLookJoint(NUFPAR *Fp) {
    if (parCData->NumLookJoints < 4 && parCData->CharDef != NULL) {
        parLookJoint = &parCData->LookJoints[parCData->NumLookJoints++];
        parLookJoint->AnimFlag = -1;
        parLookJoint->Ang = 0x2aaa;
        NuFParPushCom(Fp, lookjoint_tab);
        NuFParGetWord(Fp);
        while (Fp->wbuff[0] != '\0' && Fp->wbuff[0] != ';') {
            NuFParInterpretWord(Fp);
            NuFParGetWord(Fp);
        }
        NuFParPopCom(Fp);
        parLookJoint = NULL;
    }
}

static void xHealth(NUFPAR *Fp) {
    parCData->HEALTH = NuFParGetInt(Fp);
}

static void xInvulnerability(NUFPAR *Fp) {
    parCData->INVULNERABILITY = NuFParGetInt(Fp);
    parCData->ShieldPoi = NuFParGetInt(Fp);
}

static void xDieWait(NUFPAR *Fp) {
    parCData->DIEWAIT[0] = NuFParGetFloat(Fp);
    parCData->DIEWAIT[1] = NuFParGetFloat(Fp);
    if (parCData->DIEWAIT[1] < parCData->DIEWAIT[0]) {
        parCData->DIEWAIT[1] = parCData->DIEWAIT[0];
    }
}

static void xResurection(NUFPAR *Fp) {
    parCData->RESURECTION = NuFParGetFloat(Fp);
    parCData->RESURECTIONHEALTH = NuFParGetFloat(Fp);
    if (parCData->RESURECTIONHEALTH < 1.0f) {
        parCData->RESURECTIONHEALTH = 1.0f;
    }
}

static void xVsElemental(NUFPAR *Fp) {
    int i;

    for (i = 0; i < 16; i++) {
        parCData->VS_ELEMENTAL[i] = NuFParGetFloat(Fp);
        if (Fp->wbuff[0] == '\0') {
            parCData->VS_ELEMENTAL[i] = 1.0f;
            return;
        }
    }
}

static void xCharWallStuff(NUFPAR *Fp) {
    parCData->CharWallViewType = NuFParGetInt(Fp);
    parCData->CharWallCamDist = NuFParGetFloat(Fp);
    parCData->CharWallHeightOffset = NuFParGetFloat(Fp);
}

static void xEdgeCollision(NUFPAR *Fp) {
    parCData->EDGECOLLISION = 1;
}

static void xTargetHeight(NUFPAR *Fp) {
    parCData->TARGETHEIGHT = NuFParGetFloat(Fp);
}

static void xTerrainMode(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    if (NuStrICmp("LIGHT", Fp->wbuff) == 0) {
        parCData->TERRAINMODE = 2;
    }
    if (NuStrICmp("MEDIUM", Fp->wbuff) == 0) {
        parCData->TERRAINMODE = 1;
    }
    if (NuStrICmp("FULL", Fp->wbuff) == 0) {
        parCData->TERRAINMODE = 0;
    }
}

static void xSuspendDist(NUFPAR *Fp) {
    float d;

    parCData->SUSPENDDIST = NuFParGetFloat(Fp);
    parCData->RESUMEDIST = NuFParGetFloat(Fp);
    if (parCData->RESUMEDIST == 0.0f) {
        parCData->RESUMEDIST = parCData->SUSPENDDIST - parCData->SUSPENDDIST * 0.1f;
    }
    d = parCData->SUSPENDDIST;
    parCData->SUSPENDDISTSQR = d * d;
    d = parCData->SUSPENDDIST * 2.0f;
    parCData->SUSPENDDIST2SQR = d * d;
    d = parCData->RESUMEDIST * 2.0f;
    parCData->RESUMEDIST2SQR = d * d;
}

static void xNoShockwaveImpulse(NUFPAR *Fp) {
    parCData->NoShockwaveImpulse = 1;
}

static void xAbilityTarget(NUFPAR *Fp) {
    parCData->AbilityTarget = 1;
}

static void xAutoConstractOffPath(NUFPAR *Fp) {
    parCData->AutoConstractOffPath = 1;
    parCData->AutoConstractTime = NuFParGetFloat(Fp);
}

static void xGoldFreeze(NUFPAR *Fp) {
    parCData->GOLDFREEZE = 1;
}

static void xGoldDamage(NUFPAR *Fp) {
    parCData->GOLDDAMAGE = 1;
}

static void xFxBright(NUFPAR *Fp) {
    parCData->FXBRIGHT = 1.0f;
}

static void xPriority(NUFPAR *Fp) {
    parCData->PRIORITY = NuFParGetFloat(Fp);
}

static void xFriendly(NUFPAR *Fp) {
    parCData->IsFriendly = 1;
}

static void xBossMask(NUFPAR *Fp) {
    parCData->IsBossMask = 1;
}

static void xHitDelay(NUFPAR *Fp) {
    parCData->HITDELAYTIME = NuFParGetFloat(Fp);
}

static void xEndCreature(NUFPAR *Fp) {
    CHARDEF *cd;
    POITARGET *poitarget;
    POICOLLIDER *poicollider;
    int i;
    int j;
    int s;
    char state_name[128];
    int id;

    cd = parCData->CharDef;
    if (cd != NULL) {
        for (j = 0; j < 4; j++) {
            for (i = 0; i < 21; i++) {
                if (j == 0) {
                    parCData->Anims[j][i] = charbaseFindAnimStateByDef(cd, i >= 0 ? CreatureData::m_Anims[i].name : NULL);
                } else {
                    sprintf(state_name, "%s_set%d", i >= 0 ? CreatureData::m_Anims[i].name : NULL, j);
                    id = charbaseFindAnimStateByDef(cd, state_name);
                    parCData->Anims[j][i] = id;
                    if (id == -1) {
                        parCData->Anims[j][i] = parCData->Anims[0][i];
                    }
                }
            }
        }
        for (i = 0; i < 3; i++) {
            parCData->Pois[i] = charbaseFindPOIByDef(cd, i >= 0 ? m_PoiNames[i] : NULL);
        }
        for (i = 0; i < 3; i++) {
            parCData->Joints[i] = charbaseFindJointByDef(cd, 0 <= i ? m_JointNames[i] : NULL);
        }
    }
    if (cd != NULL) {
        CHARITERATOR iterator;
        CHARANIMENTRY *entry;

        cd->terr_r = parCData->SCALE * cd->terr_r;
        cd->terr_off.y = parCData->SCALE * cd->terr_off.y;
        memset(&iterator, 0, sizeof(iterator));
        while (charbaseIterateAnimEntries(cd, &iterator, &entry) != 0) {
            if (entry->speedrate_cycle) {
                entry->speedrate *= parCData->SCALE;
            }
        }
        memset(&iterator, 0, sizeof(iterator));
        while (charbaseIteratePOIData(cd, Creature::PoiTargetCallback, &iterator, (void **)&poitarget) != 0) {
            for (s = 0; s < parCData->NumSubTargets; s++) {
                if (NuStrICmp(poitarget->name, parCData->SubTargets[s].Name) == 0) {
                    poitarget->ix = s;
                    break;
                }
            }
        }
        memset(&iterator, 0, sizeof(iterator));
        while (charbaseIteratePOIData(cd, Creature::PoiColliderCallback, &iterator, (void **)&poicollider) != 0) {
            for (s = 0; s < parCData->NumColliderData; s++) {
                if (NuStrICmp(poicollider->name, parCData->ColliderData[s].Name) == 0) {
                    poicollider->ix = s;
                    break;
                }
            }
        }
    }
    NuFParPopCom(Fp);
    parCData = NULL;
}

static void xPoiObject(NUFPAR *Fp, CHARANIMPOIINFO *poiinfo) {
    POIOBJECT *poiobject;

    poiobject = (POIOBJECT *)((ParseBufferPtr->intaddr + 3) & 0xfffffffc);
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 3) & 0xfffffffc;
    ParseBufferPtr->intaddr += sizeof(POIOBJECT);
    poiinfo->data = poiobject;
    NuFParGetWord(Fp);
    poiobject->name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    poiobject->start = NuFParGetFloat(Fp);
    poiobject->end = NuFParGetFloat(Fp);
}

static void xPoiIncMessage(NUFPAR *Fp, CHARANIMPOIINFO *poiinfo) {
    POIINCMESSAGE *msg;

    msg = (POIINCMESSAGE *)((ParseBufferPtr->intaddr + 3) & 0xfffffffc);
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 3) & 0xfffffffc;
    ParseBufferPtr->intaddr += sizeof(POIINCMESSAGE);
    poiinfo->data = msg;
    NuFParGetWord(Fp);
    msg->name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    msg->value = NuFParGetFloat(Fp);
}

static void xFootstepSFX(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    if (NuStrICmp(Fp->wbuff, "DEFAULT") == 0) {
        NuFParGetWord(Fp);
        parCData->SfxIdFootSteps[0] = GetSfxId(Fp->wbuff);
    }
    if (NuStrICmp(Fp->wbuff, "GRASS") == 0) {
        NuFParGetWord(Fp);
        parCData->SfxIdFootSteps[1] = GetSfxId(Fp->wbuff);
    }
    if (NuStrICmp(Fp->wbuff, "WATER") == 0) {
        NuFParGetWord(Fp);
        parCData->SfxIdFootSteps[2] = GetSfxId(Fp->wbuff);
    }
    if (NuStrICmp(Fp->wbuff, "DIRT_TRACK") == 0) {
        NuFParGetWord(Fp);
        parCData->SfxIdFootSteps[4] = GetSfxId(Fp->wbuff);
    }
    if (NuStrICmp(Fp->wbuff, "GRAVEL") == 0) {
        NuFParGetWord(Fp);
        parCData->SfxIdFootSteps[5] = GetSfxId(Fp->wbuff);
    }
    if (NuStrICmp(Fp->wbuff, "ROCKY") == 0) {
        NuFParGetWord(Fp);
        parCData->SfxIdFootSteps[6] = GetSfxId(Fp->wbuff);
    }
}

/* TARGET and COLLIDER share it: the exe folded the two. */
static void xPoiTarget(NUFPAR *Fp, CHARANIMPOIINFO *poiinfo) {
    POITARGET *poitarget;

    poitarget = (POITARGET *)((ParseBufferPtr->intaddr + 3) & 0xfffffffc);
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 3) & 0xfffffffc;
    ParseBufferPtr->intaddr += sizeof(POITARGET);
    poiinfo->data = poitarget;
    NuFParGetWord(Fp);
    poitarget->name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

static void xPoiTurn(NUFPAR *Fp, CHARANIMPOIINFO *poiinfo) {
    poiinfo->datatype = (i16)(int)(NuFParGetFloat(Fp) * 182.04445f);
}

void CreatureData::ReadPoiAttackList(NUFPAR *Fp, CHARANIMPOIINFO *poiinfo, int slot) {
    POIATTACK *attack;

    attack = (POIATTACK *)((ParseBufferPtr->intaddr + 3) & 0xfffffffc);
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 3) & 0xfffffffc;
    ParseBufferPtr->intaddr += sizeof(POIATTACK);
    poiinfo->data = attack;
    attack->slot = slot;
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 3) & 0xfffffffc;
    attack->list = (float *)ParseBufferPtr->intaddr;
    *(float *)ParseBufferPtr->intaddr = NuFParGetFloat(Fp);
    while (Fp->wbuff[0] != '\0') {
        ParseBufferPtr->intaddr += 4;
        *(float *)ParseBufferPtr->intaddr = NuFParGetFloat(Fp);
    }
    *(float *)ParseBufferPtr->intaddr = -1.0f;
    ParseBufferPtr->intaddr += 4;
}

static void xPoiAttackList(NUFPAR *Fp, CHARANIMPOIINFO *poiinfo) {
    int slot;

    slot = NuFParGetInt(Fp);
    CreatureData::ReadPoiAttackList(Fp, poiinfo, slot);
}

static void xPoiAttackSlot(NUFPAR *Fp, CHARANIMPOIINFO *poiinfo) {
    poiinfo->datatype = NuFParGetInt(Fp);
    NuFParGetWord(Fp);
    if (NuStrICmp(Fp->wbuff, "CONTINUE") == 0) {
        poiinfo->data = (void *)1;
    }
}

static void xPoiDoDamage(NUFPAR *Fp, CHARANIMPOIINFO *poiinfo) {
    POIDODAMAGEDATA *dmg;

    dmg = (POIDODAMAGEDATA *)((ParseBufferPtr->intaddr + 3) & 0xfffffffc);
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 3) & 0xfffffffc;
    ParseBufferPtr->intaddr += sizeof(POIDODAMAGEDATA);
    poiinfo->data = dmg;
    if (dmg != NULL) {
        dmg->DamageAmount = NuFParGetInt(Fp);
        dmg->DamageType = NuFParGetInt(Fp);
        dmg->DamageHits = NuFParGetInt(Fp);
        dmg->DamageDelay = NuFParGetFloat(Fp);
        dmg->CameraShake = NuFParGetFloat(Fp);
    }
}

/* INVULNERABLE and SHIELDEFFECT share it. */
static void xFuncInvulnerable(NUFPAR *Fp, CHARANIMPOIINFO *poiinfo) {
    INVULNERABLEDATA *inv;

    inv = (INVULNERABLEDATA *)((ParseBufferPtr->intaddr + 3) & 0xfffffffc);
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 3) & 0xfffffffc;
    ParseBufferPtr->intaddr += sizeof(INVULNERABLEDATA);
    poiinfo->data = inv;
    inv->MaxAlpha = NuFParGetFloat(Fp);
    inv->PoiChannel = NuFParGetInt(Fp);
    poiinfo->data = inv;
}

static void xAttackFunc(NUFPAR *Fp) {
    int i;

    NuFParGetWord(Fp);
    for (i = 0; i < ATTACKFUNCNAMETOFUNCSIZE; i++) {
        if (NuStrICmp(Fp->wbuff, attackFuncs[i].name) == 0) {
            MEMFN_COPY(parAttack->Fn, attackFuncs[i].func);
            return;
        }
    }
}

static void xAttackAnim(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parAttack->Anim = charbaseFindAnimStateByDef(parCData->CharDef, Fp->wbuff);
}

static void xAttackAnimSet(NUFPAR *Fp) {
    parAttack->AnimSet = NuFParGetInt(Fp);
}

static void xAttackBullet(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parAttack->BulletName = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

static void xAttackAccuracy(NUFPAR *Fp) {
    parAttack->Accuracy = NuFParGetFloat(Fp);
}

/* RATE and CYCLE share it. */
static void xAttackCycle(NUFPAR *Fp) {
    parAttack->Cycle = NuFParGetFloat(Fp);
}

static void xAttackReload(NUFPAR *Fp) {
    parAttack->Reload = NuFParGetFloat(Fp);
}

static void xAttackDuration(NUFPAR *Fp) {
    parAttack->Duration = NuFParGetFloat(Fp);
}

static void xAttackNumShots(NUFPAR *Fp) {
    parAttack->NumShots = NuFParGetInt(Fp);
}

static void xAttack(NUFPAR *Fp) {
    int slot;

    slot = NuFParGetInt(Fp);
    parAttack = &parCData->Attacks[slot];
    MEMFN_COPY(parAttack->Fn, attackFuncs[0].func);
    parAttack->Anim = -1;
    parAttack->AnimSet = -1;
    parAttack->BulletName = NULL;
    parAttack->BulletType = 0;
    parAttack->Accuracy = 1.0f;
    parAttack->Duration = 1.0f;
    parAttack->Cycle = 1.0f;
    parAttack->Reload = 0.0f;
    parAttack->NumShots = 0;
    NuFParPushCom(Fp, attack_tab);
    NuFParGetWord(Fp);
    while (Fp->wbuff[0] != '\0' && Fp->wbuff[0] != ';') {
        NuFParInterpretWord(Fp);
        NuFParGetWord(Fp);
    }
    NuFParPopCom(Fp);
    parAttack = NULL;
}

static void xChargeAttackAnim(NUFPAR *Fp) {
    int anim;

    NuFParGetWord(Fp);
    anim = charbaseFindAnimStateByDef(parCData->CharDef, Fp->wbuff);
    if (anim >= 0) {
        if (parChargeAttack->Anim1 < 0) {
            parChargeAttack->Anim1 = anim;
        } else {
            parChargeAttack->Anim2 = anim;
        }
    }
}

static void xChargeAttackRange(NUFPAR *Fp) {
    parChargeAttack->Range = NuFParGetFloat(Fp);
}

static void xChargeAttackPauseTime(NUFPAR *Fp) {
    parChargeAttack->PauseTime = NuFParGetFloat(Fp);
}

static void xChargeAttackScaleAnim(NUFPAR *Fp) {
    parChargeAttack->ScaleAnim = 1;
}

static void xChargeAttackDamage(NUFPAR *Fp) {
    parChargeAttack->Damage = NuFParGetInt(Fp);
}

static void xChargeAttackShake(NUFPAR *Fp) {
    parChargeAttack->Shake = NuFParGetFloat(Fp);
}

static void xChargeAttack(NUFPAR *Fp) {
    parChargeAttack = &parCData->ChargeAttack;
    parChargeAttack->Anim1 = -1;
    parChargeAttack->Anim2 = -1;
    parChargeAttack->PauseTime = 5.0f;
    parChargeAttack->Range = 10.0f;
    parChargeAttack->ScaleAnim = 0;
    parChargeAttack->Damage = 0;
    parChargeAttack->Shake = 0.0f;
    NuFParPushCom(Fp, chargeattack_tab);
    NuFParGetWord(Fp);
    while (Fp->wbuff[0] != '\0' && Fp->wbuff[0] != ';') {
        NuFParInterpretWord(Fp);
        NuFParGetWord(Fp);
    }
    NuFParPopCom(Fp);
    parChargeAttack = NULL;
}

static void xGlass(NUFPAR *Fp) {
    parCData->GlassFadeTime = NuFParGetFloat(Fp);
    parCData->GlassColR = NuFParGetFloat(Fp);
    parCData->GlassColG = NuFParGetFloat(Fp);
    parCData->GlassColB = NuFParGetFloat(Fp);
}

static void xIncCount(int &n) {
    n++;
}

static void xJumpAnim(NUFPAR *Fp) {
    JUMPDATA *jump;
    int ix;

    parCData->Jumps[parCData->NumJumps] = (JUMPDATA *)((ParseBufferPtr->intaddr + 3) & 0xfffffffc);
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 3) & 0xfffffffc;
    ParseBufferPtr->intaddr += sizeof(JUMPDATA);
    jump = parCData->Jumps[parCData->NumJumps];
    memset(jump, 0, sizeof(JUMPDATA));
    NuFParGetWord(Fp);
    ix = 0;
    while (Fp->wbuff[0] != '\0' && Fp->wbuff[0] != ';') {
        if (NuStrICmp(Fp->wbuff, "SET") == 0) {
            parCData->Jumps[parCData->NumJumps]->Set = NuFParGetInt(Fp);
        } else if (NuStrICmp(Fp->wbuff, "JUMPUP") == 0) {
            parCData->Jumps[parCData->NumJumps]->Flags |= 1;
        } else if (NuStrICmp(Fp->wbuff, "JUMPDOWN") == 0) {
            parCData->Jumps[parCData->NumJumps]->Flags |= 2;
        } else if (NuStrICmp(Fp->wbuff, "BOUNCE") == 0) {
            parCData->Jumps[parCData->NumJumps]->Flags |= 4;
        } else if (ix < 3) {
            parCData->Jumps[parCData->NumJumps]->Anim[ix] = charbaseFindAnimStateByDef(parCData->CharDef, Fp->wbuff);
            ix++;
        }
        NuFParGetWord(Fp);
    }
    if (parCData->Jumps[parCData->NumJumps]->Flags == 0) {
        parCData->Jumps[parCData->NumJumps]->Flags = 3;
    }
    parCData->ABILITIES |= 7;
    xIncCount(parCData->NumJumps);
}

static void xHitAnimState(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parHitAnim->Anim = charbaseFindAnimStateByDef(parCData->CharDef, Fp->wbuff);
}

static void xHitAnimSet(NUFPAR *Fp) {
    parHitAnim->AnimSet = NuFParGetInt(Fp);
}

static void xHitWeight(NUFPAR *Fp) {
    parHitAnim->Weight = NuFParGetFloat(Fp);
}

static void xHitDamage(NUFPAR *Fp) {
    parHitAnim->DamageFlags = GetDamageType(Fp);
}

static void xHitAnim(NUFPAR *Fp) {
    parHitAnim = &parCData->HitAnims[parCData->NumHitAnims++];
    parHitAnim->Anim = 0;
    parHitAnim->AnimSet = -1;
    parHitAnim->Weight = 1.0f;
    parHitAnim->DamageFlags = 0;
    NuFParPushCom(Fp, hit_tab);
    NuFParGetWord(Fp);
    while (Fp->wbuff[0] != '\0' && Fp->wbuff[0] != ';') {
        NuFParInterpretWord(Fp);
        NuFParGetWord(Fp);
    }
    NuFParPopCom(Fp);
    parHitAnim = NULL;
}

static void xDeathAnimState(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parDeathAnim->Anim = charbaseFindAnimStateByDef(parCData->CharDef, Fp->wbuff);
}

static void xDeathFallAnim(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parDeathAnim->FallAnim = charbaseFindAnimStateByDef(parCData->CharDef, Fp->wbuff);
}

static void xDeathAnimSet(NUFPAR *Fp) {
    parDeathAnim->AnimSet = NuFParGetInt(Fp);
}

static void xDeathWeight(NUFPAR *Fp) {
    parDeathAnim->Weight = NuFParGetFloat(Fp);
}

static void xDeathStart(NUFPAR *Fp) {
    parDeathAnim->MinTime = NuFParGetFloat(Fp);
}

static void xDeathEnd(NUFPAR *Fp) {
    parDeathAnim->MaxTime = NuFParGetFloat(Fp);
}

static void xDeathDamage(NUFPAR *Fp) {
    parDeathAnim->DamageFlags = GetDamageType(Fp);
}

static void xDeathAnim(NUFPAR *Fp) {
    parDeathAnim = &parCData->DeathAnims[parCData->NumDeathAnims++];
    parDeathAnim->Anim = -1;
    parDeathAnim->FallAnim = -1;
    parDeathAnim->AnimSet = -1;
    parDeathAnim->DamageFlags = 0;
    parDeathAnim->Weight = 1.0f;
    parDeathAnim->MinTime = 0.0f;
    parDeathAnim->MaxTime = 0.0f;
    NuFParPushCom(Fp, death_tab);
    NuFParGetWord(Fp);
    while (Fp->wbuff[0] != '\0' && Fp->wbuff[0] != ';') {
        NuFParInterpretWord(Fp);
        NuFParGetWord(Fp);
    }
    NuFParPopCom(Fp);
    parDeathAnim = NULL;
}

static void xMove(NUFPAR *Fp) {
    int i;

    NuFParGetWord(Fp);
    for (i = 0; i < MOVEFUNCNAMETOFUNCSIZE; i++) {
        if (NuStrICmp(Fp->wbuff, MoveFuncs[i].name) == 0) {
            MEMFN_COPY(parCData->MoveFn, MoveFuncs[i].func);
            return;
        }
    }
}

static void xMoveAnim(NUFPAR *Fp) {
    int i;

    NuFParGetWord(Fp);
    for (i = 0; i < MOVEANIMFUNCNAMETOFUNCSIZE; i++) {
        if (NuStrICmp(Fp->wbuff, MoveAnimFuncs[i].name) == 0) {
            MEMFN_COPY(parCData->MoveAnimFn, MoveAnimFuncs[i].func);
            return;
        }
    }
}

static void xHealthPickup(NUFPAR *Fp) {
    parCData->HealthPickupChance = NuFParGetFloat(Fp);
    if (Game.GenFlags[0x2c] != 0) {
        parCData->HealthPickupChance = parCData->HealthPickupChance * 2.0f;
    }
    if (parCData->HealthPickupChance > 1.0f) {
        parCData->HealthPickupChance = 1.0f;
    }
}

static void xLegoPickups(NUFPAR *Fp) {
    parCData->MinLegoPickups = NuFParGetInt(Fp);
    parCData->MaxLegoPickups = NuFParGetInt(Fp);
    if (parCData->MaxLegoPickups < parCData->MinLegoPickups) {
        parCData->MaxLegoPickups = parCData->MinLegoPickups;
    }
    parCData->InstantCollect = 0;
    NuFParGetWord(Fp);
    while (Fp->wbuff[0] != '\0' && Fp->wbuff[0] != ';') {
        if (NuStrICmp(Fp->wbuff, "INSTANTCOLLECT") == 0) {
            parCData->InstantCollect = 1;
        } else if (NuStrICmp(Fp->wbuff, "NOINSTANTCOLLECT") == 0) {
            parCData->InstantCollect = -1;
        } else if (NuStrICmp(Fp->wbuff, "DROPLEGOONDAMAGE") == 0) {
            parCData->DropLegoOnDamage = 1;
        }
        NuFParGetWord(Fp);
    }
}

static void xLegoRigidParts(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parCData->RigidExplosionName[0] = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    NuFParGetWord(Fp);
    parCData->RigidExplosionName[1] = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    NuFParGetWord(Fp);
    parCData->RigidExplosionName[2] = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    NuFParGetWord(Fp);
    parCData->RigidExplosionName[3] = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
    NuFParGetWord(Fp);
    parCData->RigidExplosionName[4] = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

static void xZamorspheres(NUFPAR *Fp) {
    int i;
    int v;

    memset(parCData->NumZamorspheres, 0, sizeof(parCData->NumZamorspheres));
    for (i = 0; i < 6; i++) {
        v = NuFParGetInt(Fp);
        if (v > 0) {
            parCData->NumZamorspheres[i] = v;
            if (i < 3) {
                parCData->NumZamorspheres[i + 3] = v;
            }
        }
    }
}

static void xBossKamikazee(NUFPAR *Fp) {
    parCData->BossKamikazee = 1;
}

static void xMask(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parCData->LegoMaskPickup = ConvertNameToId(ColourList, Fp->wbuff) + 1;
}

static void xBossIcon(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parCData->BossMask = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

static void xNoShadow(NUFPAR *Fp) {
    parCData->NoShadow = 1;
}

static void xBossContactDamage(NUFPAR *Fp) {
    POIDODAMAGEDATA *dmg;

    dmg = (POIDODAMAGEDATA *)((ParseBufferPtr->intaddr + 3) & 0xfffffffc);
    ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 3) & 0xfffffffc;
    ParseBufferPtr->intaddr += sizeof(POIDODAMAGEDATA);
    parCData->BossContactDamage = dmg;
    if (dmg != NULL) {
        dmg->DamageAmount = NuFParGetInt(Fp);
        dmg->DamageHits = NuFParGetInt(Fp);
        dmg->DamageDelay = NuFParGetFloat(Fp);
        dmg->CameraShake = NuFParGetFloat(Fp);
        dmg->DamageType = GetDamageType(Fp);
    }
}

static void xLegoParts(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    while (Fp->wbuff[0] != '\0' && Fp->wbuff[0] != ';' && parCData->NumLegoParts < 16) {
        parCData->LegoParts[parCData->NumLegoParts].Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
        parCData->NumLegoParts++;
        NuFParGetWord(Fp);
    }
}

static void xShieldVFX(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parCData->ShieldVFX.Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

static void xShieldHitVFX(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parCData->ShieldHitVFX.Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

static void xDeathVFX(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parCData->DeathVFX.Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

static void xDeathSFX(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parCData->DeathSFX.Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

static void xHitSFX(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parCData->HitSFX.Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

static void xMutterSFX(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parCData->MutterSFX.Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

static void xBounceSFX(NUFPAR *Fp) {
    NuFParGetWord(Fp);
    parCData->BounceSFX.Name = readcfgStringAllocBuff(Fp->wbuff, ParseBufferPtr, ParseBufferEnd);
}

static void xNumCutscene(NUFPAR *Fp) {
    int NumCut;

    NumCut = NuFParGetInt(Fp);
    if (NumCut != 0) {
        parCData->CutScene = (charptrArray *)((ParseBufferPtr->intaddr + 15) & 0xfffffff0);
        ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 15) & 0xfffffff0;
        ParseBufferPtr->intaddr += NumCut * 4;
        parCData->Character = (charptrArray *)((ParseBufferPtr->intaddr + 15) & 0xfffffff0);
        ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 15) & 0xfffffff0;
        ParseBufferPtr->intaddr += NumCut * 4;
        parCData->Scene = (charptrArray *)((ParseBufferPtr->intaddr + 15) & 0xfffffff0);
        ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 15) & 0xfffffff0;
        ParseBufferPtr->intaddr += NumCut * 4;
        parCData->RefCutName = (charptrArray *)((ParseBufferPtr->intaddr + 15) & 0xfffffff0);
        ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 15) & 0xfffffff0;
        ParseBufferPtr->intaddr += NumCut * 4;
        memset(parCData->RefCutName, 0, NumCut * 4);
        memset(parCData->Scene, 0, NumCut * 4);
        memset(parCData->Character, 0, NumCut * 4);
        memset(parCData->CutScene, 0, NumCut * 4);
    }
    parCData->NumWeaponCutscenes = NumCut;
    parCDataCS = 0;
}

static void xCutScene(NUFPAR *Fp) {
    if (parCData != NULL && parCDataCS <= parCData->NumWeaponCutscenes) {
        NuFParGetWord(Fp);
        parCData->RefCutName[parCDataCS] = readcfgStringAlloc(Fp->wbuff);
        while (NuFParGetWord(Fp) != 0) {
            if (NuStrIStr(Fp->wbuff, ".gsc") != 0) {
                parCData->Scene[parCDataCS] = readcfgStringAlloc(Fp->wbuff);
            } else if (NuStrIStr(Fp->wbuff, ".ghg") != 0) {
                parCData->Character[parCDataCS] = readcfgStringAlloc(Fp->wbuff);
            } else if (NuStrIStr(Fp->wbuff, ".CU2") != 0) {
                parCData->CutScene[parCDataCS] = readcfgStringAlloc(Fp->wbuff);
            }
        }
        parCDataCS++;
    }
}

void CreatureData::Initialise() {
    AF_JUMP = charbaseAddAnimFlag("JUMP");
    AF_DONTDRAWGUN = charbaseAddAnimFlag("DONTDRAWGUN");
    AF_LOCKED = charbaseAddAnimFlag("Locked");
    charbaseAddPOIDataHandler("ATTACK", xPoiAttackSlot, Creature::PoiAttackCallback);
    charbaseAddPOIDataHandler("ATTACKMIDPT", xPoiAttackList, Creature::PoiAttackMidPtCallback);
    charbaseAddPOIDataHandler("ATTACKSRC", xPoiAttackList, Creature::PoiAttackSrcCallback);
    charbaseAddPOIDataHandler("CONTACTDAMAGE", xPoiDoDamage, Creature::SetDoDamageCallback);
    charbaseAddPOIDataHandler("TARGET", xPoiTarget, Creature::PoiTargetCallback);
    charbaseAddPOIDataHandler("COLLIDER", xPoiTarget, Creature::PoiColliderCallback);
    charbaseAddPOIDataHandler("TURN", xPoiTurn, Creature::PoiTurnCallback);
    charbaseAddPOIDataHandler("OBJECT", xPoiObject, Creature::PoiObjectCallback);
    charbaseAddPOIDataHandler("ABILITYHALO", NULL, Creature::PoiAbilityHaloCallback);
    charbaseAddPOIDataHandler("CAMERASHAKE", NULL, Creature::PoiCameraShakeCallback);
    charbaseAddPOIDataHandler("ATTACHMENT", NULL, Creature::PoiAttachmentCallback);
    charbaseAddPOIDataHandler("FOOTSTEP", (charbasepoidataparsefn *)NuEmptyFolded, Creature::FootstepPoiCB);
    charbaseAddPOIDataHandler("INCMESSAGE", xPoiIncMessage, Creature::PoiIncMessageCallback);
    charbaseAddPOIDataHandler("INVULNERABLE", xFuncInvulnerable, Creature::SetInvulnerabilityCallback);
    charbaseAddPOIDataHandler("SHIELDEFFECT", xFuncInvulnerable, Creature::SetShieldEffectCallback);
}

creaturedata_s *CreatureData::GetCData(char *name) {
    int i;

    for (i = 0; i < m_NumCData; i++) {
        if (NuStrICmp(name, m_CData[i]->name) == 0) {
            return m_CData[i];
        }
    }
    return NULL;
}

int CreatureData::GetID(char *name) {
    int i;
    int j;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 2; j++) {
            if (NuStrICmp(name, Game.CreatureDiffSimpleName[i][j]) == 0) {
                return Game.CreatureColourRemaps[j + i * 6]->id;
            }
        }
    }
    for (i = 0; i < m_NumCData; i++) {
        if (NuStrICmp(name, m_CData[i]->name) == 0) {
            return i;
        }
    }
    return -1;
}

void CreatureData::FixUpCreatureData(creaturedata_s *CData) {
    int i;
    CHARITERATOR iterator;
    POIOBJECT *poiobject;

    if (CData) {
        for (i = 0; i < 8; i++) {
            CData->Attacks[i].BulletType = TheWeaponManager->FindBulletType(CData->Attacks[i].BulletName);
            if (CData->Attacks[i].BulletType != 0 && TheWeaponManager) {
                EffectsManager::AddtoWeaponVFXLoadList(TheWeaponManager->GetBulletDef(CData->Attacks[i].BulletType), -1, NULL, NULL);
            } else if (CData->Attacks[i].BulletName) {
                EffectsManager::AddtoWeaponVFXLoadList(CData->Attacks[i].BulletName, 2, -1, NULL, NULL);
            }
        }
        if (CData->ShieldVFX.Name) {
            CData->ShieldVFX.Id = VFX_GetByName(CData->ShieldVFX.Name);
        }
        if (CData->ShieldHitVFX.Name) {
            CData->ShieldHitVFX.Id = VFX_GetByName(CData->ShieldHitVFX.Name);
        }
        CData->DeathVFX.Id = -1;
        if (CData->DeathVFX.Name) {
            CData->DeathVFX.Id = VFX_GetByName(CData->DeathVFX.Name);
        }
        if (CData->DeathVFX.Id < 0) {
            CData->DeathVFX.Id = VFX_GetByName("BLOWUP_ENEMY");
        } else {
            VFX_RequestCutscenes(CData->DeathVFX.Id, 0);
        }
        CData->DeathSFX.Id = -1;
        if (CData->DeathSFX.Name) {
            CData->DeathSFX.Id = GetSfxId(CData->DeathSFX.Name);
        }
        if (CData->DeathSFX.Id < 0) {
            CData->DeathSFX.Id = GetSfxId("en_dest_med");
        }
        CData->HitSFX.Id = -1;
        if (CData->HitSFX.Name) {
            CData->HitSFX.Id = GetSfxId(CData->HitSFX.Name);
        }
        CData->MutterSFX.Id = -1;
        if (CData->MutterSFX.Name) {
            CData->MutterSFX.Id = GetSfxId(CData->MutterSFX.Name);
        }
        CData->BounceSFX.Id = -1;
        if (CData->BounceSFX.Name) {
            CData->BounceSFX.Id = GetSfxId(CData->BounceSFX.Name);
        }
        for (i = 0; i < CData->NumLegoParts; i++) {
            CData->LegoParts[i].Id = TheEffectsManager->GetPartDebris(CData->LegoParts[i].Name);
        }
        memset(&iterator, 0, sizeof(iterator));
        while (charbaseIteratePOIData(CData->CharDef, Creature::PoiObjectCallback, &iterator, (void **)&poiobject) != 0) {
            if (NuSpecialFind(TheEffectsManager->GeneralScene, &poiobject->obj, poiobject->name, 0) == 0) {
                NuSpecialFind(LEV->Scene, &poiobject->obj, poiobject->name, 0);
            }
        }
    }
}

void CreatureData::LoadLevelCreatures() {
    int i;

    for (i = 0; i < LEV->NumLevelChars; i++) {
        FixUpCreatureData(LEV->LevelChars[i]);
    }
    charsfxSetConsoleId(CreatureConsoleId);
    charsfxFixup();
    charptlFixup();
    charvfxFixup();
}

void CreatureData::ReleaseLevelCreatures() {
    int i;

    for (i = 0; i < m_NumCData; i++) {
        if (m_CData[i]->CharDef != NULL && m_CData[i]->CharDef->refcnt > 0) {
            if (CData.GetCData(i)->DiffRemapIndxA == -1) {
                SafeCharBaseCloseCharDef(CData.GetCData(i)->CharDef);
            }
        }
    }
}

int CreatureData::GetAnimIdFromName(char *animname) {
    int i;
    int id;

    id = -1;
    for (i = 0; i < 21; i++) {
        if (NuStrICmp(animname, m_Anims[i].name) == 0) {
            id = i;
            break;
        }
    }
    return id;
}

void *CreatureData::AppDataAlloc() {
    CREATUREAPPDATA *appdata;

    appdata = NULL;
    if (parCData != NULL) {
        appdata = (CREATUREAPPDATA *)((ParseBufferPtr->intaddr + 3) & 0xfffffffc);
        ParseBufferPtr->intaddr = (ParseBufferPtr->intaddr + 3) & 0xfffffffc;
        ParseBufferPtr->intaddr += sizeof(CREATUREAPPDATA);
        memset(appdata, 0, sizeof(CREATUREAPPDATA));
    }
    return appdata;
}

static void xEndAppData(NUFPAR *Fp, void *ctx) {
    ((CREATUREAPPDATA *)((CHARDEF *)ctx)->appdata)->m_sounds.AttachSounds(CreatureSFX, (i16)NumCreatureSFX, ParseBufferPtr, ParseBufferEnd);
    CreatureData::ms_iQuitParser = 1;
}

static void xAttachSound(NUFPAR *Fp, void *ctx) {
    int id;

    if (NumCreatureSFX < 32) {
        NuFParGetWord(Fp);
        if (Fp->wbuff[0] != '\0') {
            id = GetSfxId(Fp->wbuff);
            if (id >= 0) {
                CreatureSFX[NumCreatureSFX++] = id;
            }
        }
    }
}

void CreatureData::AppDataParse(NUFPAR *fp, CHARDEF *cd) {
    ms_iQuitParser = 0;
    NuFParPushCom(fp, (NUFPCOMJMP *)appdata_jmptab);
    while (NuFParGetLine(fp) != 0) {
        NuFParGetWord(fp);
        NuFParInterpretWordCTX(fp, cd);
        if (ms_iQuitParser != 0) {
            break;
        }
    }
    NuFParPopCom(fp);
}
