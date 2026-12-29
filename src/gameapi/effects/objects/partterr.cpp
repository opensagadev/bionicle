// from matohero src/gameapi/effects/objects/partterr.cpp
extern "C" {
#include "gameapi/effects/objects/part.h"
#include "nu2api/nucore/folded.h"
#include "nu2api/numath/nuvec.h"
}
#include "gameapi/DynoSDK/DynoTerrain.h"
#include "gameapi/DynoSDK/Engine/DynoScene.h"
#include "gameapi/gamelib/NewTerrain.h"

/* The parts' terrain collisions (PS2: effects/objects/partterr.cpp): ray casts through the
 * scene's Dyno terrain, and the move of a part that casts them. */

/* The normal at the last ray cast's hit. */
static NUVEC part_ray_normal;

static DynoScene *partterrscene;

static int partterrgroups;

extern "C" float PARTSCALEUPTIME;

/* Gives the parts the Dyno scene they collide with, and the groups of it (the PS2's
 * PartTerrInit; the PC game calls it EdTerrainSetScene). */
void PartTerrInit(DynoScene *scene, int groups) {
    partterrscene = scene;
    partterrgroups = groups;
}

/* Casts a sphere of the given size from vpos along vvel through the scene: 0 if it hits
 * nothing, 1 if it does, 0x11 if it starts embedded (the hit's distance is then pushed back
 * a little); keeps the hit's normal. */
extern "C" int PartRayCast(VuVec *vpos, VuVec *vvel, float size, int camignore) {
    RayResult *res;

    res = NewTerrainGetRayCastResult();
    VuVec v(vvel->x, vvel->y, vvel->z);
    VuVec o(vpos->x, vpos->y, vpos->z);
    DynoRay Ray(o, v);

    Ray.Radius = size;
    if (!partterrscene->RayCast(Ray, *res, RAY_DEFAULT, (u16)partterrgroups)) {
        return 0;
    }
    part_ray_normal = *(NUVEC *)&res->HitNormal;
    if (res->Tofi > 0.0f) {
        return 1;
    }
    res->Tofi = Ray.Radius * -0.1f;
    return 0x11;
}

/* Moves a part's collision along its momentum for `time`: casts for the part's sphere (and for
 * the growing or shrinking one while it scales), and on a hit makes it an impact (impact
 * point, normal, the time left). */
extern "C" void CastPart(PART *part, float time) {
    int hit;
    float mag;
    float radius;
    NUVEC v;
    NUVEC v0;
    part->impact = 0;
    part->time = time;
    v.x = part->mom.x * time;
    v.y = ((time * time) * part->gravity) * 0.5f + (part->mom.y * time);
    v.z = part->mom.z * time;
    if (part->mom.y > 0.0f && v.y <= 0.0f) {
        time = -part->mom.y / part->gravity;
        part->time = time;
        v.x = part->mom.x * time;
        v.y = ((time * time) * part->gravity) * 0.5f + (part->mom.y * time);
        v.z = part->mom.z * time;
    }
    mag = NuVecMagSqr(&v);
    if (mag < 0.001f) {
        part->hit_tertype = -1;
        return;
    }
    if (part->scaledir == 1) {
        radius = (time + part->scaletime) / PARTSCALEUPTIME * part->target_radius;
        if (radius > part->target_radius) {
            radius = part->target_radius;
        }
        v0 = v;
        hit = PartRayCast((VuVec *)&part->mtx._30, (VuVec *)&v0, radius, 0);
        if (hit != 0) {
            part->hit_tertype = (signed char)NewRayCastGetImpactTerrainType();
            if ((NewRayCastGetTOFI() > 0.0f || part_ray_normal.y > 0.5f) && (!(part->flags & 0x10000000) || NuZeroFolded() != 4)) {
                part->impacted_platform = 0;
                part->terrainId = -1;
                part->impact = 1;
                part->time *= NewRayCastGetTOFI();
                part->impact_pos.x = part->mtx._30 + v0.x;
                part->impact_pos.y = part->mtx._31 + v0.y;
                part->impact_pos.z = part->mtx._32 + v0.z;
                part->impact_norm = part_ray_normal;
                return;
            }
            if (hit > 0x10) {
                part->mtx._30 -= part_ray_normal.x * NewRayCastGetEmbedDist() * 1.05f;
                part->mtx._31 -= part_ray_normal.y * NewRayCastGetEmbedDist() * 1.05f;
                part->mtx._32 -= part_ray_normal.z * NewRayCastGetEmbedDist() * 1.05f;
            }
        } else {
            part->hit_tertype = -1;
            return;
        }
    }
    part->scaledir = 0;
    v0 = v;
    hit = PartRayCast((VuVec *)&part->mtx._30, (VuVec *)&v0, part->radius, 0);
    if (hit != 0) {
        part->hit_tertype = (signed char)NewRayCastGetImpactTerrainType();
        if ((NewRayCastGetTOFI() > 0.0f || part_ray_normal.y > 0.5f) && (!(part->flags & 0x10000000) || NuZeroFolded() != 4)) {
            part->impacted_platform = 0;
            part->terrainId = -1;
            part->impact = 1;
            part->time *= NewRayCastGetTOFI();
            part->impact_pos.x = part->mtx._30 + v0.x;
            part->impact_pos.y = part->mtx._31 + v0.y;
            part->impact_pos.z = part->mtx._32 + v0.z;
            part->impact_norm = part_ray_normal;
            return;
        }
        if (hit > 0x10) {
            part->mtx._30 -= part_ray_normal.x * NewRayCastGetEmbedDist() * 1.05f;
            part->mtx._31 -= part_ray_normal.y * NewRayCastGetEmbedDist() * 1.05f;
            part->mtx._32 -= part_ray_normal.z * NewRayCastGetEmbedDist() * 1.05f;
        }
    } else {
        part->hit_tertype = -1;
        return;
    }
    radius = (part->scaletime - time) / PARTSCALEUPTIME * part->target_radius;
    if (radius > 0.0f) {
        part->scaledir = 2;
        v0 = v;
        if (PartRayCast((VuVec *)&part->mtx._30, (VuVec *)&v0, radius, 0) != 0) {
            part->hit_tertype = (signed char)NewRayCastGetImpactTerrainType();
            if (!(part->flags & 0x10000000) || NuZeroFolded() != 4) {
                part->impacted_platform = 0;
                part->terrainId = -1;
                part->impact = 1;
                part->time *= NewRayCastGetTOFI();
                part->impact_pos.x = part->mtx._30 + v0.x;
                part->impact_pos.y = part->mtx._31 + v0.y;
                part->impact_pos.z = part->mtx._32 + v0.z;
                part->impact_norm = part_ray_normal;
            }
        } else {
            part->hit_tertype = -1;
        }
    }
}
