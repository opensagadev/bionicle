// from matohero src/nu2api/nucore/numemblk.h
#ifndef NUMEMBLK_H
#define NUMEMBLK_H

#include "nu2api/nucore/nutypes.h"

/* Fixed-size block pools carved from a caller's buffer. */
typedef struct numemblk_s {
    void **free;
    int blksize;
    int blkcnt;
    i16 flags;
    i16 blkfree;
} NUMEMBLK;

NUMEMBLK *NuMemBlkCreateEx(int size, int cnt, int mask, void *buff);
int NuMemBlkSize(int size, int cnt, int mask);
void *NuMemBlkAlloc(NUMEMBLK *memblk);
void NuMemBlkFree(NUMEMBLK *memblk, void *ptr);

#endif
