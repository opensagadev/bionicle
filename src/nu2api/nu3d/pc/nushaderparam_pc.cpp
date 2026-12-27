// from matohero src/nu2api/nu3d/pc/nushaderparam_pc.cpp
#include "nu2api/nu3d/nushader.h"

/* The parameter helpers NuShaderObjectCreate and its neighbours call. They are in a file of
 * their own because the original compiled their callers without having seen them: where
 * they share a file MSVC knows which registers they leave alone and keeps the object in a
 * scratch register across the call. */

void PC_SHADER_HEADER::Reset(PC_SHADER_HEADER *p) {
    p->index = -1;
    p->refcount = 0;
    p->key = 0;
}

void PC_SHADER_HEADER::ClearCount(PC_SHADER_HEADER *p) {
    p->refcount = 0;
}

void PC_SHADER_HEADER::Set(PC_SHADER_HEADER *p, const int *key, int index) {
    p->key = *key;
    p->index = index;
}

void PC_SHADER_HEADER::SetRegisterIndexInvalid(PC_SHADER_HEADER *p) {
    p->index = -1;
}
