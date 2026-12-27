// from matohero src/gameapi/DynoSDK/Gjk/GjkConvex.h
#ifndef DYNO_GJKCONVEX_H
#define DYNO_GJKCONVEX_H

#include "gameapi/DynoSDK/Geoms/Geom.h"

/* gameapi/DynoSDK/Gjk/GjkConvex.cpp: the Minkowski difference A - B of two convex shapes,
 * a shape in its own right (TimeOfImpact builds one on the stack). */
struct MinkowskiDiff : GjkConvex {
    GjkConvex *ConvexA;
    GjkConvex *ConvexB;

    MinkowskiDiff(GjkConvex *a, GjkConvex *b) {
        ConvexA = a;
        ConvexB = b;
    }

    virtual VuVec SupportPoint(const VuVec &v);
};

#endif
