// from matohero src/game/creature_roodaka.cpp

#include "game/creatureboss.h"
#include "game/gameai.h"
#include "game/target.h"
#include "gameapi/DynoSDK/Entities/RigidBody.h"
#include "gameapi/DynoSDK/Engine/RigidMass.h"

extern float FRAMETIME;

/* PS2: statics of RoodakaMove. */
static float fJumpTime;
static float fJumpStart;
static float fJumpEnd;

int Creature::RoodakaMoveAnim() {
    VuVec vDir;
    VuMtx &m = *(VuMtx *)&TERRCHAR(this).Mtx;

    if (CPad.strafe != 0) {
        vDir.Set(CPad.movedir.x, 0.0f, CPad.movedir.z);
        VuVec vRight;
        vRight.Set(m.m[0][0], m.m[0][1], m.m[0][2]);
        float fDot = vRight.y * vDir.y + vRight.x * vDir.x + vDir.z * vRight.z;
        if (fDot > 0.0f) {
            return 6;
        }
        return 7;
    }
    return 1;
}

/* Turns Mtx's forward axis from the named spline towards Pos. */
static __forceinline void FaceSpline(char *name, VuVec &Pos, VuMtx &Mtx) {
    BIOSPLINE *Spline = NULL;
    ((GameAI *)DAT_0064dc80)->GetAllSplinePaths(name, &Spline, 1);
    if (Spline != NULL) {
        VuVec vSplinePos;
        float fKVal = FindBestSplineKVal3d(Spline, &Pos);
        FindBestSplinePoint(Spline, fKVal, &vSplinePos, 0);
        *(VuVec *)&Mtx.m[2][0] = Pos - vSplinePos;
        NuVecNorm((NUVEC *)&Mtx.m[2][0], (NUVEC *)&Mtx.m[2][0]);
    } else {
        Mtx.m[2][0] = 1.0f;
        Mtx.m[2][1] = 0.0f;
        Mtx.m[2][2] = 0.0f;
    }
}

void Creature::RoodakaMove() {
    VuMtx NewMtx;

    DropLegoOnDamage = Invulnerable == 0;
    ((TargetInfo *)Target)->ForceWeaponReflect = Invulnerable;
    if (TERRCHAR(this).CanWalkOnWalls != 0) {
        if (ai_action_pos.x != 0.0f) {
            fJumpStart = ai_action_pos.x;
        }
        if (ai_action_pos.z != 0.0f) {
            fJumpEnd = ai_action_pos.z;
        }
        float fStart = fJumpStart;
        float fJumpDelay = ai_action_pos.y;
        float fEnd = fJumpEnd;
        AimUp.Set(0.0f, 1.0f, 0.0f);
        VuVec vSource = GetFootPos();
        if (fJumpDelay > 0.0f) {
            fJumpTime = 0.0f;
            *(VuVec *)&NewMtx.m[3][0] = TERRCHAR(this).OldPos;
        } else if (fEnd - fStart <= fJumpTime) {
            AIGravityAccel = -19.6f;
            *(VuVec *)&NewMtx.m[3][0] = TERRCHAR(this).OldPos;
            TerrainCharacter *Terr = &TERRCHAR(this);
            Terr->Velocity.x = 0.0f;
            Terr->Velocity.y = 0.0f;
            Terr->Velocity.z = 0.0f;
            Terr->Velocity.w = 1.0f;
        } else {
            fJumpTime = fJumpTime + FRAMETIME;
            TERRCHAR(this).Velocity += ((*(VuVec *)&v010) * AIGravityAccel) * FRAMETIME;
            *(VuVec *)&NewMtx.m[3][0] = TERRCHAR(this).OldPos + TERRCHAR(this).Velocity * FRAMETIME;
        }
        FaceSpline("spathRoodakaCentre", vSource, NewMtx);
        NewMtx.m[2][3] = 1.0f;
        NewMtx.m[1][0] = 0.0f;
        NewMtx.m[1][1] = 1.0f;
        NewMtx.m[1][2] = 0.0f;
        NewMtx.m[1][3] = 1.0f;
        NuVecCross((NUVEC *)&NewMtx.m[0][0], (NUVEC *)&NewMtx.m[1][0], (NUVEC *)&NewMtx.m[2][0]);
        NuVecNorm((NUVEC *)&NewMtx.m[0][0], (NUVEC *)&NewMtx.m[0][0]);
        NewMtx.m[0][3] = 1.0f;
        NuVecCross((NUVEC *)&NewMtx.m[2][0], (NUVEC *)&NewMtx.m[0][0], (NUVEC *)&NewMtx.m[1][0]);
        TERRCHAR(this).SetMtx(NewMtx, 1);
        TERRCHAR(this).OldPos = *(VuVec *)&NewMtx.m[3][0];
        if (TERRCHAR(this).Body != NULL) {
            VuMtx &T = TERRCHAR(this).Body->GetTransform();
            NuMtxCopy((NUMTX *)&T, (NUMTX *)&TERRCHAR(this).Mtx);
            TERRCHAR(this).InputVelocity = TERRCHAR(this).Body->MyRigidMass->LinearVelocity;
        }
    } else {
        NewDefaultMove();
    }
}
