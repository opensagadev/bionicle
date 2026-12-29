// from matohero src/gameapi/DynoSDK/Joints/Constraint.h
#ifndef DYNO_CONSTRAINT_H
#define DYNO_CONSTRAINT_H

#include "gameapi/DynoSDK/VuVec.h"
#include "gameapi/DynoSDK/Engine/RigidMass.h"

/* One row of a joint's constraint system (PS2 layout; DynoScene::SolveConstraints
 * iterates them). The w words of the four J vectors hold lo, hi, 1/d and the friction
 * coefficient. */
struct Constraint {
    VuVec J1l;
    VuVec J1a;
    VuVec J2l;
    VuVec J2a;
    VuVec B1l;
    VuVec B1a;
    VuVec B2l;
    VuVec B2a;
    float n;
    float c;
    float Lamda;
    RigidMass *Body1;
    RigidMass *Body2;
    Constraint *Dependency;

    float &lo() {
        return J1l[3];
    }

    float &hi() {
        return J1a[3];
    }

    float &invd() {
        return J2l[3];
    }

    float &friction() {
        return J2a[3];
    }
};

#endif
