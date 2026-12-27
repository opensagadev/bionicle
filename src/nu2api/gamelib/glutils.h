// from matohero src/nu2api/gamelib/glutils.h
#ifndef GLUTILS_H
#define GLUTILS_H

#include "nu2api/nu3d/numtl.h"
#include "nu2api/nucore/nutypes.h"

/* Game library helpers (gamelib/glutils.c; on PC only CreateAlphaBlendTexture is left
 * of it). */

NUMTL *CreateAlphaBlendTexture(VARIPTR *buffer, VARIPTR buffend, char *filename, int uvmode, int alpha, int pri, int zmode);

#endif
