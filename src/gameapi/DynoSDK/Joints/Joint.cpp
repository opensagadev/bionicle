// from matohero src/gameapi/DynoSDK/Joints/Joint.cpp
#include <math.h>
#include "gameapi/DynoSDK/Engine/Island.h"

/* PS2: gameapi/DynoSDK/Joints/Joint.cpp. */

static __forceinline float Abs(float f) {
    float r;

    *(int *)&r = *(int *)&f & 0x7fffffff;
    return r;
}

void Joint::PlaneSpace(VuVec &N, VuVec &P, VuVec &Q) {
    if (Abs(N[2]) > 0.70710677f) {
        float a = N[1] * N[1] + N[2] * N[2];
        float k = 1.0f / (float)sqrt(a);
        P.Set(0.0f, -N[2] * k, N[1] * k);
        Q.Set(a * k, -N[0] * P[2], N[0] * P[1]);
    } else {
        float a = N[0] * N[0] + N[1] * N[1];
        float k = 1.0f / (float)sqrt(a);
        P.Set(-N[1] * k, N[0] * k, 0.0f);
        Q.Set(-N[2] * P[1], N[2] * P[0], a * k);
    }
}
