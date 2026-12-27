// from matohero src/gameapi/DynoSDK/Gjk/GjkSimplex.h
#ifndef DYNO_GJKSIMPLEX_H
#define DYNO_GJKSIMPLEX_H

#include "gameapi/DynoSDK/VuVec.h"

struct GjkConvex;

struct GjkSimplex {
    float DetCache[16][4];
    VuVec EdgeCache[4][4];
    float NormCache[4][4];
    VuVec SupportA[4];
    VuVec SupportB[4];
    VuVec Simplex[4];
    float MaxLengthSqr;
    char PointMap;
    char SimplexMap;
    char LastPoint;
    char LastPointIndex;

    bool ContainsPoint(VuVec &v);
    void GetClosestPoints(VuVec &Pa, VuVec &Pb);
    bool ValidSet(char s);
    void ComputeVector(char s, VuVec &v);
    void UpdateEdgeCache();
    void ComputeDeterminants();

    void AddVertex(VuVec &v);
    bool GetClosestPoint(VuVec &v);
    char GetSimplex(VuVec *p, VuVec *q, VuVec *y);
    bool penDepth(GjkConvex &a, GjkConvex &b, VuVec &v, VuVec &pa, VuVec &pb);
};

extern GjkSimplex Simplex;

#endif
