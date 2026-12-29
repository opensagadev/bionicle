// from matohero src/gameapi/DynoSDK/Engine/EndPointList.h
#ifndef DYNO_ENDPOINTLIST_H
#define DYNO_ENDPOINTLIST_H

#include "nu2api/nucore/nutypes.h"
#include "gameapi/DynoSDK/Engine/Collider.h"
#include "gameapi/DynoSDK/Toolkit/NuSet.h"

/* gameapi/DynoSDK/Engine/EndPointList.cpp: one axis of the broad phase's sweep and prune.
 * PS2 names and layout.
 * UpperBound, Stab, Range and DistanceToInterval are inline here: the PS2 build inlines
 * them, and the PC build has them in front of BroadPhase.cpp's own functions. */
typedef NuSet<Collider *> ColliderList;

struct EndPoint {
    float Pos;
    Collider *Owner;
    i16 Type; /* 0: the minimum of the owner's interval, 1: its maximum */
    i16 StabCounter;

    /* Tells the owner where this point now sits in the axis's list. */
    void SetIndex(int Axis, i16 Index) {
        Owner->PointIndex[Axis][Type] = Index;
    }

    bool operator<=(const EndPoint &o) const {
        return Pos < o.Pos || (Pos == o.Pos && Type <= o.Type);
    }

    bool operator<(const EndPoint &o) const {
        return Pos < o.Pos || (Pos == o.Pos && Type < o.Type);
    }
};

struct EndPointList {
    i16 Axis;
    i16 NumPoints;
    i16 MaxPoints;
    EndPoint *Points;

    EndPointList();
    void Alloc(i16 axis, i16 numPoints);
    void RemovePoints(int MinIndex, int MaxIndex);
    void MovePoint(int Index, float NewPos, i16 PointType);
    void AddInterval(EndPoint &Min, EndPoint &Max, ColliderList &List);
    void RemoveInterval(int MinIndex, int MaxIndex, ColliderList &List);
    void Encounter(EndPoint &A, EndPoint &B);
    int UpperBound(EndPoint &Point);
    int Stab(EndPoint &Point, ColliderList &List);
    void Range(EndPoint &Min, EndPoint &Max, int &MinIndex, int &MaxIndex, ColliderList &List);
    float DistanceToInterval(int &Index, float Origin, float Extent, float Dir);
};

inline int EndPointList::UpperBound(EndPoint &Point) {
    int Left = 0;
    int Right = NumPoints;
    while (Left < Right) {
        int Mid = (Left + Right) / 2;
        if (Points[Mid] <= Point) {
            Left = Mid + 1;
        } else {
            Right = Mid;
        }
    }
    return Right;
}

inline int EndPointList::Stab(EndPoint &Point, ColliderList &List) {
    int Index = UpperBound(Point);
    if (Index != 0 && Index != NumPoints) {
        int Count = Points[Index].StabCounter;
        int i = Index - 1;
        while (Count > 0) {
            EndPoint &P = Points[i];
            i--;
            if (P.Type == 0) {
                Collider *C = P.Owner;
                if (Point < Points[C->PointIndex[Axis][1]]) {
                    C->Counter++;
                    List.Insert(C);
                    Count--;
                }
            }
        }
    }
    return Index;
}

inline void EndPointList::Range(EndPoint &Min, EndPoint &Max, int &MinIndex, int &MaxIndex, ColliderList &List) {
    MinIndex = Stab(Min, List);
    MaxIndex = UpperBound(Max);
    for (int i = MinIndex; i < MaxIndex; i++) {
        EndPoint &P = Points[i];
        if (P.Type == 0) {
            Collider *C = P.Owner;
            List.Insert(C);
            C->Counter++;
        }
    }
}

inline float EndPointList::DistanceToInterval(int &Index, float Origin, float Extent, float Dir) {
    if (Dir != 0.0f) {
        if (Dir < 0.0f) {
            if (Index > 0) {
                return (Points[--Index].Pos - (Origin - Extent)) / Dir;
            }
        } else if (Index < NumPoints) {
            EndPoint &P = Points[Index];
            Index++;
            return (P.Pos - (Origin + Extent)) / Dir;
        }
    }
    return 3.4028235e+38f;
}

#endif
