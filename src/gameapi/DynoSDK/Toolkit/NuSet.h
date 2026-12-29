// from matohero src/gameapi/DynoSDK/Toolkit/NuSet.h
#ifndef DYNO_NUSET_H
#define DYNO_NUSET_H

#include "nu2api/nucore/nutypes.h"
#include <string.h>
#include "gameapi/DynoSDK/Toolkit/Memory.h"

enum NuSetNoInit { NUSET_NOINIT };

/* The PS2's NuSet: a sorted array. */
template <class T> struct NuSet {
    u16 NumItems;
    u16 MaxItems;
    T *Data;

    /* A scratch set the caller fills in itself (a temporary on the stack). */
    NuSet(NuSetNoInit) {
    }

    NuSet() {
        NumItems = 0;
        MaxItems = 0;
        Data = 0;
    }

    void Alloc(u16 maxitems) {
        NumItems = 0;
        MaxItems = maxitems;
        Data = (T *)Memory::AllocLarge(maxitems * sizeof(T));
    }

    void Erase(int Index) {
        memmove(&Data[Index], &Data[Index + 1], (NumItems - Index) * sizeof(T));
        NumItems--;
    }

    T *Insert(T &Item);
    void Erase(T &Item);
};

template <class T> T *NuSet<T>::Insert(T &Item) {
    int Left = 0;
    int Right = NumItems - 1;
    while (Left <= Right) {
        int Mid = (Left + Right) / 2;
        if (Data[Mid] == Item) {
            return &Data[Mid];
        }
        if (Data[Mid] < Item) {
            Left = Mid + 1;
        } else {
            Right = Mid - 1;
        }
    }
    if (Left != NumItems) {
        if (Data[Left] == Item) {
            return &Data[Left];
        }
        memmove(&Data[Left + 1], &Data[Left], (NumItems - Left) * sizeof(T));
    }
    Data[Left] = Item;
    NumItems++;
    return &Data[Left];
}

#endif
