// from matohero src/gameapi/DynoSDK/Engine/EndPointList.cpp
#include "nu2api/nucore/nutypes.h"
#include <string.h>
#include "gameapi/DynoSDK/Engine/DynoScene.h"

/* One axis of the broad phase's sweep and prune (PS2: gameapi/DynoSDK/Engine/
 * EndPointList.cpp): the colliders' interval ends in order, each with a count of the
 * intervals stabbed at it. */

EndPointList::EndPointList() {
    MaxPoints = 0;
    Points = 0;
}

void EndPointList::Alloc(i16 axis, i16 numPoints) {
    Axis = axis;
    MaxPoints = numPoints;
    NumPoints = 0;
    Points = (EndPoint *)Memory::AllocLarge(numPoints * sizeof(EndPoint));
}

void EndPointList::RemovePoints(int MinIndex, int MaxIndex) {
    memmove(&Points[MinIndex], &Points[MinIndex + 1], (MaxIndex - MinIndex - 1) * sizeof(EndPoint));
    memmove(&Points[MaxIndex - 1], &Points[MaxIndex + 1], (NumPoints - MaxIndex - 1) * sizeof(EndPoint));
    NumPoints -= 2;
    for (i16 i = 0; i < NumPoints; i++) {
        Points[i].SetIndex(Axis, i);
    }
}

void EndPointList::AddInterval(EndPoint &Min, EndPoint &Max, ColliderList &List) {
    int MinIndex;
    int MaxIndex;
    Range(Min, Max, MinIndex, MaxIndex, List);
    int MinStab = MinIndex < NumPoints ? Points[MinIndex].StabCounter : 0;
    int MaxStab = MaxIndex < NumPoints ? Points[MaxIndex].StabCounter : 0;
    memmove(&Points[MaxIndex + 1], &Points[MaxIndex], (NumPoints - MaxIndex) * sizeof(EndPoint));
    Points[MaxIndex] = Max;
    NumPoints++;
    memmove(&Points[MinIndex + 1], &Points[MinIndex], (NumPoints - MinIndex) * sizeof(EndPoint));
    Points[MinIndex] = Min;
    NumPoints++;
    Points[MinIndex].StabCounter = MinStab;
    MaxIndex++;
    Points[MaxIndex].StabCounter = MaxStab;
    Points[MinIndex].SetIndex(Axis, MinIndex);
    for (int i = MinIndex + 1; i <= MaxIndex; i++) {
        Points[i].StabCounter++;
        Points[i].SetIndex(Axis, i);
    }
    for (int j = MaxIndex + 1; j < NumPoints; j++) {
        Points[j].SetIndex(Axis, j);
    }
}

void EndPointList::RemoveInterval(int MinIndex, int MaxIndex, ColliderList &List) {
    EndPoint Min = Points[MinIndex];
    EndPoint Max = Points[MaxIndex];
    RemovePoints(MinIndex, MaxIndex);
    MaxIndex--;
    int Last = MaxIndex;
    for (int i = MinIndex; i != Last; i++) {
        Points[i].StabCounter--;
        Points[i].SetIndex(Axis, i);
    }
    for (int j = Last; j < NumPoints; j++) {
        Points[j].SetIndex(Axis, j);
    }
    Range(Min, Max, MinIndex, MaxIndex, List);
}

void EndPointList::Encounter(EndPoint &A, EndPoint &B) {
    if (A.Type != B.Type) {
        Collider *C0 = A.Owner;
        Collider *C1 = B.Owner;
        BroadPhase *Scene = C0->Scene;
        if (A.Type == 1) {
            if ((Axis == 0 || Scene->Overlap(0, C0, C1)) && (Axis == 1 || Scene->Overlap(1, C0, C1)) &&
                (Axis == 2 || Scene->Overlap(2, C0, C1))) {
                ::Encounter *E = &Scene->EncounterList[Scene->NumEncounters++];
                E->C0 = C0;
                E->C1 = C1;
                E->Type = 0;
            }
            A.StabCounter++;
            B.StabCounter++;
        } else {
            if ((Axis == 0 || Scene->Overlap(0, C0, C1)) && (Axis == 1 || Scene->Overlap(1, C0, C1)) &&
                (Axis == 2 || Scene->Overlap(2, C0, C1))) {
                ::Encounter *E = &Scene->EncounterList[Scene->NumEncounters++];
                E->C0 = C0;
                E->C1 = C1;
                E->Type = 1;
            }
            A.StabCounter--;
            B.StabCounter--;
        }
        return;
    }
    if (A.Type == 1) {
        A.StabCounter--;
        B.StabCounter++;
    } else {
        A.StabCounter++;
        B.StabCounter--;
    }
}

void EndPointList::MovePoint(int Index, float NewPos, i16 PointType) {
    EndPoint Point = Points[Index];
    float Delta = NewPos - Point.Pos;
    if (Delta == 0.0f) {
        return;
    }
    Point.Pos = NewPos;
    Point.Type = PointType;
    if (Delta < 0.0f) {
        while (Index != 0 && Point < Points[Index - 1]) {
            Points[Index] = Points[Index - 1];
            Points[Index].SetIndex(Axis, Index);
            Encounter(Points[Index], Point);
            Index--;
        }
    } else {
        i16 N = NumPoints;
        while (Index < N - 1 && Points[Index + 1] < Point) {
            Points[Index] = Points[Index + 1];
            Points[Index].SetIndex(Axis, Index);
            Encounter(Point, Points[Index]);
            Index++;
        }
    }
    Points[Index] = Point;
    Points[Index].SetIndex(Axis, Index);
}

/* Whether the two colliders' boxes overlap along one axis (BroadPhase's, inline on the PS2). */
bool BroadPhase::Overlap(int Axis, Collider *A, Collider *B) {
    if (PointList[Axis].Points[B->PointIndex[Axis][1]].Pos < PointList[Axis].Points[A->PointIndex[Axis][0]].Pos) {
        return false;
    }
    if (PointList[Axis].Points[B->PointIndex[Axis][0]].Pos > PointList[Axis].Points[A->PointIndex[Axis][1]].Pos) {
        return false;
    }
    return true;
}
