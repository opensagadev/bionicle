// from matohero src/nu2api/nucore/pc/nutime_pc.c
#include <windows.h>

#include "nu2api/nucore/nutime.h"

/* PC tick counter: QueryPerformanceCounter, read with the process pinned to the first
 * CPU (multi-core counters weren't guaranteed to agree in 2006). Names follow later Nu2
 * engines (opensagadev/saga); the file name and statics are ours. */

static LARGE_INTEGER pc_frequency;

static LARGE_INTEGER pc_base;

unsigned int NuTimeGetTime(void) {
    NUTIME t;

    NuTimeGet(&t);
    return (unsigned int)(t.low / 1000i64);
}

void NuTimeGetTicksPS(unsigned int *low, unsigned int *high) {
    DWORD_PTR process_mask = 1;
    DWORD_PTR system_mask = 1;
    LARGE_INTEGER now;
    __int64 ticks;

    if (!GetProcessAffinityMask(GetCurrentProcess(), &process_mask, &system_mask)) {
        process_mask = 1;
    }
    SetProcessAffinityMask(GetCurrentProcess(), 1);
    QueryPerformanceCounter(&now);
    SetProcessAffinityMask(GetCurrentProcess(), process_mask);
    if (now.QuadPart > pc_base.QuadPart) {
        now.QuadPart -= pc_base.QuadPart;
    } else {
        now.QuadPart += 0x7fffffffffffffffi64 - pc_base.QuadPart;
    }
    ticks = now.QuadPart;
    *low = (unsigned int)ticks;
    *high = (unsigned int)(ticks >> 32);
}

void NuTimeGetTicksPerSecondPS(unsigned int *low, unsigned int *high) {
    *low = (unsigned int)pc_frequency.QuadPart;
    *high = (unsigned int)(pc_frequency.QuadPart >> 32);
}

void NuTimeInitPS(void) {
    DWORD_PTR process_mask = 1;
    DWORD_PTR system_mask = 1;

    if (!GetProcessAffinityMask(GetCurrentProcess(), &process_mask, &system_mask)) {
        process_mask = 1;
    }
    SetProcessAffinityMask(GetCurrentProcess(), 1);
    QueryPerformanceCounter(&pc_base);
    QueryPerformanceFrequency(&pc_frequency);
    SetProcessAffinityMask(GetCurrentProcess(), process_mask);
}
