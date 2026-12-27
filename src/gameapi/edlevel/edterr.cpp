// from matohero src/gameapi/edlevel/edterr.cpp
#include "gameapi/edlevel/edcontrol.h"

extern "C" {
#include "nu2api/numath/nuvec.h"
}
#include "gameapi/DynoSDK/DynoTerrain.h"
#include "gameapi/DynoSDK/Geoms/KdTerrain.h"
#include "gameapi/gamelib/NewTerrain.h"

/* The level editor's view of the terrain (PS2: edlevel/edterr.cpp, which has EdTerrShadow
 * and EdTerrInit; the setters are the PC's). */

static KdTerrain *edterrain;

static KdTerrain *edrayterrain;

/* Sets the editor's base terrain (name ours). */
void EdTerrainSetTerrain(KdTerrain *terrain) {
    edterrain = terrain;
}

/* Sets the terrain the editor's height ray casts against (PS2: EdTerrInit). */
void EdTerrainSetRayTerrain(KdTerrain *terrain) {
    edrayterrain = terrain;
}

/* The height of the terrain below pos: a ray cast down from pos.y + ytol against the editor's
 * terrain, or NewShadow's when it has none; 2000000 when nothing is hit. */
float EdTerrShadow(NUVEC *pos, float size, float ytol, int mask) {
    float Height;
    RayResult Result;
    DynoRay Ray;

    if (edrayterrain != NULL) {
        float z = pos->z;
        float y = pos->y;
        float x = pos->x;
        Ray.Origin.x = x;
        Ray.Origin.y = y + ytol;
        Ray.Origin.z = z;
        Ray.Origin.w = 1.0f;
        Ray.Normal.x = 0.0f;
        Ray.Normal.y = -1.0f;
        Ray.Normal.z = 0.0f;
        Ray.Normal.w = 1.0f;
        Ray.Length = 1000.0f;
        Ray.MinTime = 0.0f;
        Ray.MaxTime = 1000.0f;
        if (edrayterrain->RayCast(Ray, Result, RAY_DEFAULT) && Result.Tofi < 1000.0f) {
            Height = Ray.Normal.y * Result.Tofi + Ray.Origin.y;
        } else {
            Height = 2000000.0f;
        }
        return Height;
    }
    Height = NewShadow(pos, size, ytol, mask);
    return Height;
}
