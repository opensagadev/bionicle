// from matohero src/nu2api/nucore/nutime.c
#include "nu2api/nucore/nutime.h"

#include "nu2api/nucore/nuapi.h"

/* Frame timing on top of the platform tick counter. Based on opensagadev/saga
 * src/nu2api/nucore/nutime.cpp (GPL-3.0); names from the PS2 prototype. */

float NuTimeGetFrameTime(void) {
    return nuapi.last_frame_time;
}

void NuTimeGet(NUTIME *t) {
    NuTimeGetTicksPS(&t->low, (unsigned int *)&t->high);
}

void NuTimeSub(NUTIME *t, NUTIME *a, NUTIME *b) {
    if (a->low >= b->low) {
        t->low = a->low - b->low;
        t->high = a->high - b->high;
    } else {
        t->low = a->low - b->low;
        t->high = a->high - b->high - 1;
    }
}

float NuTimeSeconds(NUTIME *t) {
    unsigned int low;
    unsigned int high;
    double ticks;
    double ticks_per_second;

    NuTimeGetTicksPerSecondPS(&low, &high);
    ticks = t->high * 4294967295.0 + t->low;
    ticks_per_second = high * 4294967295.0 + low;
    return ticks / ticks_per_second;
}
