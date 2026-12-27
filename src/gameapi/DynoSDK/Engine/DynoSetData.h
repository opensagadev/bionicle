// from matohero src/gameapi/DynoSDK/Engine/DynoSetData.h
#ifndef DYNO_DYNOSETDATA_H
#define DYNO_DYNOSETDATA_H

#include "nu2api/nucore/nutypes.h"
#include "gameapi/DynoSDK/VuVec.h"

/* The physics data the level file carries (NUGSCN's DynoBlock2; PS2 names and layouts,
 * PS2 DynoSDK/Engine). DynoScene's loaders and CreateShape read it. */
struct dynoRigidBody {
    float mass;
    float Damping;
    char *Name;
    char passive;
    char Hibernating;
    i16 specialIndex;
    float LocalCom[3];
};

struct dynoConstraint {
    int type;
    float pos[3];
    float axis[3];
    int rigidBodyIdx[2];
};

struct dynoGeom {
    char Type;
    i16 specialIndex;
    i16 TransformIndex;
    float Extents[3];
};

struct dynoPlatform {
    VuVec *Verts;
    u16 *Indecies;
    u16 NumVerts;
    u16 NumTris;
    i16 specialIndex;
};

struct dynoPolygon {
    u16 NumPoints;
    u16 IndeciesIndex;
};

struct dynoConvexMesh {
    i16 specialIndex;
    i16 TransformIndex;
    VuVec *Verts;
    dynoPolygon *Polys;
    u16 *Indecies;
    u16 NumPolys;
    u16 NumVerts;
    u16 NumIndecies;
};

struct DynoSetData {
    int Version;
    int NumBodies;
    dynoRigidBody *Bodies;
    int NumConstraints;
    dynoConstraint *Constraints;
    int NumGeoms;
    dynoGeom *Geoms;
    int NumPlatforms;
    dynoPlatform *Platforms;
    int NumMeshes;
    dynoConvexMesh *MeshGeoms;
    int NumTransforms;
    VuMtx *Transforms;
};

#endif
