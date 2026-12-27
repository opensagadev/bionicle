// from matohero src/gameapi/DynoSDK/VuVec.cpp
extern "C" {
#include "nu2api/numath/nuvec.h"
}
#include "gameapi/DynoSDK/VuVec.h"

/* The vector's length (SSE inline assembly on PC; the PS2 uses the VU). */
float VuVec::Magnitude() const {
    return VuVecMagnitude(this);
}

void VuVec::Normalise() {
    NuVecNorm((NUVEC *)this, (NUVEC *)this);
    w = 1.0f;
}
