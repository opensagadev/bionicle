#ifndef NU3D_PC_SHADER_SOURCE_H
#define NU3D_PC_SHADER_SOURCE_H

/* The text of the game's shaders (HLSL with the shader builder's own #pragma nu2_...), one text in two pieces: the
 * compiler takes no literal over 64 KB. Names ours. */
typedef struct nushadersource_s {
    char stages[58416];
    char functions[57810 + 1];
} NUSHADERSOURCE;

#define NU_SHADER_SOURCE_SIZE (sizeof(NUSHADERSOURCE) - 1)

#ifdef __cplusplus
extern "C"
#else
extern
#endif
    NUSHADERSOURCE nu_shader_source;

#endif
