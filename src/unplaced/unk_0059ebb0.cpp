// from matohero src/stubs/0x59ebb0.cpp
#include "gameapi/DynoSDK/Geoms/Geom.h"

/* Fails (`xor al, al; ret 0xc`); the other four casts are folded into it. */
bool Geom::RayCast(DynoRay &R, RayResult &Result, RayFlags Flags) {
    return false;
}
