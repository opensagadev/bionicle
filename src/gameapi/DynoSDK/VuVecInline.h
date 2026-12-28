#ifndef DYNO_VUVECINLINE_H
#define DYNO_VUVECINLINE_H

extern "C" {
#include "nu2api/numath/nuvec.h"
}
#include "gameapi/DynoSDK/VuVec.h"

__forceinline void VuVec::NormaliseFwd() {
    NuVecNorm((NUVEC *)this, (NUVEC *)this);
    w = 1.0f;
}

__forceinline void VuVec::MagnitudeFwd(float &Length) const {
    Length = VuVecMagnitude(this);
}

#endif
