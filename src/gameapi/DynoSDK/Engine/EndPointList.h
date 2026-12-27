// from matohero src/gameapi/DynoSDK/Engine/EndPointList.h
#ifndef DYNO_ENDPOINTLIST_H
#define DYNO_ENDPOINTLIST_H

#include "nu2api/nucore/nutypes.h"
#include "gameapi/DynoSDK/Engine/Collider.h"
#include "gameapi/DynoSDK/Toolkit/NuSet.h"

/* gameapi/DynoSDK/Engine/EndPointList.cpp: one axis of the broad phase's sweep and prune.
 * PS2 names and layout. */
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

#endif
