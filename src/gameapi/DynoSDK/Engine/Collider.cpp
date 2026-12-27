// from matohero src/gameapi/DynoSDK/Engine/Collider.cpp
extern "C" {
#include "nu2api/nu3d/nurndr.h"
}
#include "gameapi/DynoSDK/Engine/DynoScene.h"

/* A geom's entry in the broad phase (PS2: gameapi/DynoSDK/Engine/Collider.cpp). */

Collider::Collider(Geom *shape) {
    Scene = 0;
    Shape = shape;
    Counter = 0;
    PointIndex[0][0] = -1;
}

void Collider::GetMinMax(VuVec &Min, VuVec &Max) {
    float *lo = &Min.x;
    float *hi = &Max.x;
    for (int i = 0; i < 3; i++) {
        int MinIndex = PointIndex[i][0];
        int MaxIndex = PointIndex[i][1];
        lo[i] = Scene->PointList[i].Points[MinIndex].Pos;
        hi[i] = Scene->PointList[i].Points[MaxIndex].Pos;
    }
}

void Collider::SetMinMax(VuVec &Min, VuVec &Max) {
    if (Scene && PointIndex[0][0] != -1) {
        float *lo = &Min.x;
        float *hi = &Max.x;
        for (int i = 0; i < 3; i++) {
            int MinIndex = PointIndex[i][0];
            int MaxIndex = PointIndex[i][1];
            if (lo[i] > Scene->PointList[i].Points[MaxIndex].Pos) {
                Scene->PointList[i].MovePoint(MaxIndex, hi[i], 1);
                Scene->PointList[i].MovePoint(MinIndex, lo[i], 0);
            } else {
                Scene->PointList[i].MovePoint(MinIndex, lo[i], 0);
                Scene->PointList[i].MovePoint(MaxIndex, hi[i], 1);
            }
        }
    }
}

void Collider::Render() {
    VuVec Min;
    VuVec Max;
    GetMinMax(Min, Max);
    NuRndrWireBox((NUVEC *)&Min, (NUVEC *)&Max, 0, 0xffffffff);
}
