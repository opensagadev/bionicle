// from matohero src/nu2api/nucore/numemblk.c
#include "nu2api/nucore/numemblk.h"

#include <string.h>

#include "nu2api/nucore/nutypes.h"

/* Block pools: a header, then cnt blocks of size rounded up to the mask, chained into a
 * free list. Freed blocks are filled with 0xfe, allocated ones with 0xff. Names and
 * locals from the PS2 prototype; the PC exe only has CreateEx, Size, Alloc and Free. */

typedef struct NUMEMBLKLINK {
    struct NUMEMBLKLINK *next;
} NUMEMBLKLINK;

NUMEMBLK *NuMemBlkCreateEx(int size, int cnt, int mask, void *buff) {
    NUMEMBLKLINK *link;
    int i;
    int hdrsize;
    int step;
    int blksize;
    NUMEMBLK *memblk;
    unsigned int addr;

    if (size < sizeof(NUMEMBLKLINK)) {
        size = sizeof(NUMEMBLKLINK);
    }
    blksize = (size + mask) & ~mask;
    memblk = (NUMEMBLK *)buff;
    addr = (unsigned int)memblk;
    addr += ((sizeof(NUMEMBLK) + mask) & ~mask);
    memblk->blksize = blksize;
    memblk->blkcnt = cnt;
    memblk->blkfree = cnt;
    memblk->flags = 1;
    if (cnt != 0) {
        memblk->free = (void **)addr;
        step = blksize / sizeof(void *);
        link = (NUMEMBLKLINK *)memblk->free;
        for (i = 0; i < cnt - 1; i++) {
            link->next = (NUMEMBLKLINK *)((void **)link + step);
            link = link->next;
        }
        link->next = NULL;
    } else {
        memblk->free = NULL;
    }
    return memblk;
}

int NuMemBlkSize(int size, int cnt, int mask) {
    int hdrsize;
    int blksize;

    blksize = (size + mask) & ~mask;
    hdrsize = (sizeof(NUMEMBLK) + mask) & ~mask;
    return blksize * cnt + hdrsize;
}

void *NuMemBlkAlloc(NUMEMBLK *memblk) {
    void *ptr;

    ptr = memblk->free;
    if (ptr > NULL) {
        memblk->free = *(void **)ptr;
        memblk->blkfree--;
        memset(ptr, 0xff, memblk->blksize);
    }
    return ptr;
}

void NuMemBlkFree(NUMEMBLK *memblk, void *ptr) {
    memblk->blkfree++;
    memset(ptr, 0xfe, memblk->blksize);
    *(void **)ptr = memblk->free;
    memblk->free = ptr;
}
