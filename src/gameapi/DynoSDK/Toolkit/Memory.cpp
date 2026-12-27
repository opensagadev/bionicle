// from matohero src/gameapi/DynoSDK/Toolkit/Memory.cpp
#include <string.h>
#include "gameapi/DynoSDK/Toolkit/Memory.h"

/* The Dyno SDK's allocator (PS2: gameapi/DynoSDK/Toolkit/Memory.cpp). */

void Memory::Initialise(DynoVariPtr &PoolBegin, DynoVariPtr &_PoolEnd) {
    Memory_MemPool = &PoolBegin;
    Memory_PoolEnd = &_PoolEnd;
    memset(Memory_Pools, 0, sizeof(Memory_Pools));
}
