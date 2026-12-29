// from matohero src/gameapi/edlevel/edbase.h
#ifndef MEMORYBUFFER_H
#define MEMORYBUFFER_H

extern "C" {
#include "nu2api/nucore/nutypes.h"
#include "nu2api/nucore/nustring.h"
#include <string.h>
}
#include <new>

/* A buffer carved up from a VARIPTR pair; the pointers are shared with the owner (PS2: MemoryBuffer). */
class MemoryBuffer {
  public:
    VARIPTR *MemPtr;
    VARIPTR *MemEnd;
    int Allocated;
    int Remaining;

    MemoryBuffer() {
        MemPtr = NULL;
        MemEnd = NULL;
    }

    MemoryBuffer(VARIPTR *Ptr, VARIPTR *End) {
        MemPtr = Ptr;
        MemEnd = End;
        Allocated = 0;
        Remaining = (int)(End->intaddr - Ptr->intaddr);
    }

    void Initialise(VARIPTR *Ptr, VARIPTR *End) {
        MemPtr = Ptr;
        MemEnd = End;
        Allocated = 0;
        Remaining = (int)(MemEnd->intaddr - MemPtr->intaddr);
    }

    VARIPTR *GetPtr() {
        return MemPtr;
    }

    VARIPTR *GetEnd() {
        return MemEnd;
    }

    __forceinline void *MemAlloc(unsigned int Size, int Align = 16, int Clear = 1) {
        void *Mem = NULL;

        if (Size < MemEnd->intaddr - MemPtr->intaddr) {
            MemPtr->intaddr = (MemPtr->intaddr + (Align - 1)) & ~(Align - 1);
            Mem = MemPtr->voidptr;
            MemPtr->intaddr += Size;
            if (Clear) {
                memset(Mem, 0, Size);
            }
            Allocated += Size;
            Remaining -= Size;
        }
        return Mem;
    }

    int GetRemaining() {
        return Remaining;
    }

    char *MemAllocString(char *String);
};

inline char *MemoryBuffer::MemAllocString(char *String) {
    char *Mem = (char *)MemAlloc(NuStrLen(String) + 1, 1);

    if (Mem != NULL) {
        NuStrCpy(Mem, String);
    }
    return Mem;
}

/* An object of any type in the buffer; NULL if it has no room. */
template <class T> inline T *CreateObject(MemoryBuffer &Mem) {
    T *Object = NULL;
    void *Data = Mem.MemAlloc(sizeof(T));

    if (Data != NULL) {
        Object = new (Data) T;
    }
    return Object;
}

#endif
