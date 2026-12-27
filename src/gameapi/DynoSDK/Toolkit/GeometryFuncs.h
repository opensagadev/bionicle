// from matohero src/gameapi/DynoSDK/Toolkit/GeometryFuncs.h
#ifndef DYNO_GEOMETRYFUNCS_H
#define DYNO_GEOMETRYFUNCS_H

#include "gameapi/DynoSDK/VuVec.h"

/* gameapi/DynoSDK/Toolkit/GeometryFuncs.cpp. */

float RayCastAABB(VuVec &Min, VuVec &Max, VuVec &Origin, VuVec &Dir);

float RayCastTri(VuVec &A, VuVec &B, VuVec &C, VuVec &Origin, VuVec &Dir, VuVec &Normal);

float RayCastSphere(VuVec &Origin, VuVec &Direction, VuVec &SpherePos, float Radius);

float RayCastCapsule(VuVec &Origin, VuVec &Norm, VuVec &C0, VuVec &C1, float Radius);

void ClosestPointOnLine(VuVec &P, VuVec &A, VuVec &B, VuVec &Out);

#endif
