// from matohero src/nu2api/nuwin32/d3dCalls.cpp
/* The effect class and the extra render targets. In the exe their code and variables come after cpuid.cpp's, so they were not
 * in d3dCalls.cpp; the file's name is ours. */

#include "nu2api/nuwin32/d3dCalls.h"
#include "nu2api/nu3d/d3dx9_api.h"
#include "nu2api/nucore/pcdisplay.h"

extern "C" {
#include "nu2api/nu3d/numtl.h"
#include <string.h>
    int ShaderGenCompile(char *file, const void *info, char *buffer, int size);
    extern char pc_shader_buffer[];
    extern int pc_shader_count;
    extern D3DXMATRIX pc_unknown_351a510;
}

extern unsigned char pc_extra_flag;

/* The extra render targets (names ours): the first holds the scene when the back buffer is
 * redirected (the surface is rendertarget_cache_surface), the others are a chain of
 * smaller targets and a few tiny ones. */
IDirect3DSurface9 *rendertarget_cache_surface;

IDirect3DTexture9 *pc_extra_texture;

IDirect3DTexture9 *pc_small_textures[4];

IDirect3DTexture9 *pc_chain_textures[8];

IDirect3DSurface9 *pc_chain_surfaces[8];

IDirect3DSurface9 *pc_small_surfaces[4];

IDirect3DSurface9 *pc_readback_surface;

IDirect3DTexture9 *pc_readback_texture;

int pc_chain_count;

unsigned char pc_small_flag;

unsigned char rendertarget_cache_enabled;

unsigned char rendertarget_cache_active;

int pc_extra_disable;

int pc_extra_mode = -1;
float DAT_00619df4 = 1.0f;
int DAT_00619df8 = 1;

PCEFFECT::PCEFFECT(void) {
    memset(this, 0, sizeof(PCEFFECT));
}

/* Releases the effect (not for type 9). */
PCEFFECT::~PCEFFECT(void) {
    if (type != 9 && effect != NULL) {
        effect->Release();
        effect = NULL;
    }
}

/* Sets one of the effect's vector parameters. */
void PCEFFECT::SetVector(int index, const void *vector) {
    if (params[index].handle != NULL) {
        effect->SetVector(params[index].handle, vector);
    }
}

/* Creates the effect (from the compiled data, or a shader generated for the info), finds
 * its parameters by their semantic names and its techniques. */
int PCEFFECT::Create(const void *data, UINT size, int fx_type, void *pool, const PCEFFECTINFO *effect_info) {
    int generated_size;

    if (effect_info) {
        info = *effect_info;
        default_info = *effect_info;
    } else {
        info.flags = 0;
        default_info.flags = 0;
    }
    if (!effect_info && !data) {
        NuPCEmptyFolded("No shader parameters");
    }
    if (!data) {
        generated_size = ShaderGenCompile(NULL, effect_info, pc_shader_buffer, 0x4000);
        if (generated_size > 0x4000) {
            NuPCEmptyFolded("Shader data buffer too small");
        }
        pc_shader_count++;
        d3dxCreateEffect(pc_shader_buffer, generated_size, NULL, NULL, 0, pool, (void **)&effect, NULL);
    } else {
        d3dxCreateEffect(data, size, NULL, NULL, 0, pool, (void **)&effect, NULL);
    }
    type = fx_type;
    if (effect == NULL) {
        NuPCEmptyFolded("Failed to create shader <fxtype><%i>", fx_type);
        return 0;
    }
    effect->GetDesc(description);
    params[PCFX_TEXTUREDIFFUSE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREDIFFUSE");
    params[PCFX_MTXWORLD].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXWORLD");
    params[PCFX_MTXVIEWPROJECTION].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXVIEWPROJECTION");
    params[PCFX_AMBIENTCOLOR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_AMBIENTCOLOR");
    params[PCFX_DIRLIGHT0].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_DIRLIGHT0");
    params[PCFX_COLORLIGHT0].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_COLORLIGHT0");
    params[PCFX_DIRLIGHT1].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_DIRLIGHT1");
    params[PCFX_COLORLIGHT1].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_COLORLIGHT1");
    params[PCFX_DIRLIGHT2].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_DIRLIGHT2");
    params[PCFX_COLORLIGHT2].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_COLORLIGHT2");
    params[PCFX_MATERIALCOLOR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MATERIALCOLOR");
    params[PCFX_ALPHAANIMUV].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_ALPHAANIMUV");
    params[PCFX_BUMPANIMUV].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_BUMPANIMUV");
    params[PCFX_TEXTUREENVIROMENTCUBE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREENVIROMENTCUBE");
    params[PCFX_TEXTUREENVCUBE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREENVCUBE");
    params[PCFX_TEXTUREBUMP].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREBUMP");
    params[PCFX_PLAYERPOSITION].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_PLAYERPOSITION");
    params[PCFX_LEGOPARAMETERS].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_LEGOPARAMETERS");
    params[PCFX_MTXSKINMATRIX].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXSKINMATRIX");
    params[PCFX_CAMERAPOSITION].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_CAMERAPOSITION");
    params[PCFX_MTXSPECULARMATRIX].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXSPECULARMATRIX");
    params[PCFX_SPECULARSTRENGTH].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_SPECULARSTRENGTH");
    params[PCFX_TEXTURESPECULAR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTURESPECULAR");
    params[PCFX_SPECULARPOWER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_SPECULARPOWER");
    params[PCFX_TEXTURE_FLOORBACKBUFFER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTURE_FLOORBACKBUFFER");
    params[PCFX_TEXTURE_ENVBACKBUFFER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTURE_ENVBACKBUFFER");
    params[PCFX_TEXTURE_GLASSWATERBACKBUFFER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTURE_GLASSWATERBACKBUFFER");
    params[PCFX_ENVIROMENTMAPSTRENGTH].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_ENVIROMENTMAPSTRENGTH");
    params[PCFX_FRESNELBIAS].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_FRESNELBIAS");
    params[PCFX_FRESNELSCALE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_FRESNELSCALE");
    params[PCFX_FRESNELPOWER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_FRESNELPOWER");
    params[PCFX_MTXWATERTABLE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXWATERTABLE");
    params[PCFX_REFRACTSTRENGTH].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_REFRACTSTRENGTH");
    params[PCFX_TEXTUREGLASSFALLOFF].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREGLASSFALLOFF");
    params[PCFX_MTXSHADOWMAPTRANSFORM1].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXSHADOWMAPTRANSFORM1");
    params[PCFX_MTXSHADOWLIGHTWORLD1].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXSHADOWLIGHTWORLD1");
    params[PCFX_SHADOWMAP].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_SHADOWMAP");
    params[PCFX_SHADOWATTENMAP].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_SHADOWATTENMAP");
    params[PCFX_GLASSSTRENGTH].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_GLASSSTRENGTH");
    params[PCFX_TEXTURERTY].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTURERTY");
    params[PCFX_BLOOMINTENSITY].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_BLOOMINTENSITY");
    params[PCFX_TEXTUREWATER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREWATER");
    params[PCFX_MTXVIEW].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXVIEW");
    params[PCFX_MTXPROJECTION].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXPROJECTION");
    params[PCFX_FLOORLEVELY].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_FLOORLEVELY");
    params[PCFX_HDRLIGHT1].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_HDRLIGHT1");
    params[PCFX_HDRLIGHTFALLOFF1].handle = effect->GetParameterBySemantic(NULL, "SEMANTRIC_HDRLIGHTFALLOFF1");
    params[PCFX_MTXENVIRONMENT].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXENVIRONMENT");
    params[PCFX_MORPHBLENDFACTOR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MORPHBLENDFACTOR");
    params[PCFX_MORPHCOLOR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MORPHCOLOR");
    params[PCFX_MORPHINSTANCEWORLDMTX].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MORPHINSTANCEWORLDMTX");
    params[PCFX_WATERATTRIBUTES].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_WATERATTRIBUTES");
    params[PCFX_TEXTUREDIFFUSEA].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREDIFFUSEA");
    params[PCFX_TEXTUREDIFFUSEB].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREDIFFUSEB");
    params[PCFX_TEXTUREDIFFUSEC].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREDIFFUSEC");
    params[PCFX_TEXTUREDIFFUSED].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREDIFFUSED");
    params[PCFX_SHADOWBLENDFACTORS].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_SHADOWBLENDFACTORS");
    params[PCFX_TEXTUREHEIGHT].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREHEIGHT");
    params[PCFX_TEXTURENORMAL].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTURENORMAL");
    params[PCFX_TIME].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TIME");
    params[PCFX_WAVEAMPLITUDE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_WAVEAMPLITUDE");
    params[PCFX_WAVEFREQUENCY].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_WAVEFREQUENCY");
    params[PCFX_LIGHTFALLOFFDISTTABLE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_LIGHTFALLOFFDISTTABLE");
    params[PCFX_LIGHTFALLOFFSLOPETABLE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_LIGHTFALLOFFSLOPETABLE");
    params[PCFX_LIGHTATTENUATIONTABLE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_LIGHTATTENUATIONTABLE");
    params[PCFX_LIGHTCOLOURTABLE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_LIGHTCOLOURTABLE");
    params[PCFX_LIGHTPOSITIONTABLE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_LIGHTPOSITIONTABLE");
    params[PCFX_KDIFFUSE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_KDIFFUSE");
    params[PCFX_KOPACITY].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_KOPACITY");
    params[PCFX_KNORMAL].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_KNORMAL");
    params[PCFX_KPARALLAX].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_KPARALLAX");
    params[PCFX_KSPECULAR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_KSPECULAR");
    params[PCFX_KCOSPOWER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_KCOSPOWER");
    params[PCFX_AMBIENTCOLOUR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_AMBIENTCOLOUR");
    params[PCFX_GAUSSIAN0].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_GAUSSIAN0");
    params[PCFX_GAUSSIAN1].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_GAUSSIAN1");
    params[PCFX_HIPASS].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_HIPASS");
    if (!data) {
        technique_b = effect->GetTechniqueByName("TECHNIQUE_BUILTSHADER");
        technique_a = NULL;
        technique_c = NULL;
        technique_d = NULL;
    } else {
        technique_a = effect->GetTechniqueByName("TECHNIQUE_TEXTURE");
        technique_c = effect->GetTechniqueByName("TECHNIQUE_NOTEXTURE");
        technique_d = effect->GetTechniqueByName("TECHNIQUE_SPECIAL0");
        technique_b = NULL;
    }
    return 1;
}

/* The empty function of the PC platform layer (src/nu2api/nucore/folded.h), into which the
 * original's linker folded every empty function of these /Od files: `push ebp; mov ebp, esp;
 * pop ebp; ret`, between this file's functions. It was a STUB in pc/folded_pc.c, built /O2 as a
 * bare `ret`, which /OPT:ICF folded into the empty `ret` body (NuEmptyFolded's) and so lost its
 * pair; defined here it compiles to the original's bytes (2026-12-22). */
void NuPCEmptyFolded(...) {
}

int PCEFFECT::ReturnOne(NURNDRITEM *item, void *arg) {
    return 1;
}

/* Starts drawing an item with the effect: the cull mode, the technique, the world matrix.
 * dummy is never used: the original's frame has a slot for it. */
int PCEFFECT::Begin(NURNDRITEM *item, void *arg) {
    NUMTL *material;
    int dummy;
    unsigned char textured;

    material = NULL;
    if (effect == NULL) {
        return 2;
    }
    if (shader_model == 0) {
        return ReturnOne(item, arg);
    }
    if (item->unknown_20) {
        if (item->unknown_34->mtl) {
            material = item->unknown_34->mtl;
        } else {
            material = item->unknown_20->mtl;
        }
    }
    textured = 0;
    if (item->unknown_20) {
        if (material->tid) {
            textured = 1;
        } else if (item->unknown_24) {
            if (item->unknown_24->mtl->tid) {
                textured = 1;
            }
        }
    }
    if (item->unknown_34->unknown_1a8) {
        if (info.flags & 4) {
            PCSetShadowTarget(1, 0);
        }
        if (item->unknown_20) {
            if (material->attrib.cull == 0) {
                d3dSetRenderState(D3DRS_CULLMODE, 2);
            } else if (material->attrib.cull == 1) {
                d3dSetRenderState(D3DRS_CULLMODE, 3);
            } else {
                d3dSetRenderState(D3DRS_CULLMODE, 1);
            }
        } else {
            if (item->unknown_24->mtl->attrib.cull == 0) {
                d3dSetRenderState(D3DRS_CULLMODE, 2);
            } else if (item->unknown_24->mtl->attrib.cull == 1) {
                d3dSetRenderState(D3DRS_CULLMODE, 3);
            } else {
                d3dSetRenderState(D3DRS_CULLMODE, 1);
            }
        }
    }
    if (technique_a) {
        effect->SetTechnique(technique_a);
    } else if (technique_b) {
        effect->SetTechnique(technique_b);
    }
    if (params[PCFX_MTXVIEWPROJECTION].handle) {
        effect->SetMatrix(params[PCFX_MTXVIEWPROJECTION].handle, (D3DMATRIX *)((char *)item->unknown_34 + 0x80));
    }
    if (item->unknown_24) {
        effect->SetMatrixTranspose(params[PCFX_MTXWORLD].handle, &pc_unknown_351a510);
        return 1;
    }
    NuPCEmptyFolded("Should not get here");
    return 1;
}

/* Ends drawing an item with the effect: no shaders, the cull mode back. */
int PCEFFECT::End(NURNDRITEM *item, void *arg) {
    if (shader_model == 0) {
        return ReturnOne(item, arg);
    }
    d3dSetVertexShader(NULL);
    d3dSetPixelShader(NULL);
    if (shader_model == 0 && item && item->unknown_20 && item->unknown_20->mtl->attrib.lighting != 2) {
        d3dSetSoftwareVertexProcessing(0);
    }
    if (item->unknown_34->unknown_1a8) {
        if (info.flags & 4) {
            PCSetShadowTarget(0, 0);
        }
        if (item->unknown_20) {
            if (item->unknown_20->mtl->attrib.cull == 0) {
                d3dSetRenderState(D3DRS_CULLMODE, 3);
            } else if (item->unknown_20->mtl->attrib.cull == 1) {
                d3dSetRenderState(D3DRS_CULLMODE, 2);
            } else {
                d3dSetRenderState(D3DRS_CULLMODE, 1);
            }
        } else {
            if (item->unknown_24->mtl->attrib.cull == 0) {
                d3dSetRenderState(D3DRS_CULLMODE, 3);
            } else if (item->unknown_24->mtl->attrib.cull == 1) {
                d3dSetRenderState(D3DRS_CULLMODE, 2);
            } else {
                d3dSetRenderState(D3DRS_CULLMODE, 1);
            }
        }
    }
    return 1;
}

void PCEFFECT::OnResetDevice(void) {
    if (effect) {
        effect->OnResetDevice();
    }
}

void PCEFFECT::OnLostDevice(void) {
    if (effect) {
        effect->OnLostDevice();
    }
}

/* Makes the extra render target (half float) and its surface. */
int PCCreateExtraTargets(void) {
    int unused_1; /* never used: the original's frame has two slots */
    int unused_2;

    if (rendertarget_cache_surface != NULL) {
        rendertarget_cache_surface->Release();
        rendertarget_cache_surface = NULL;
    }
    if (pc_extra_texture != NULL) {
        pc_extra_texture->Release();
        pc_extra_texture = NULL;
    }
    d3dCreateTexture(pc_display.pp.BackBufferWidth, pc_display.pp.BackBufferHeight, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A16B16G16R16F,
                     D3DPOOL_DEFAULT, (void **)&pc_extra_texture);
    if (pc_extra_texture != NULL) {
        pc_extra_texture->GetSurfaceLevel(0, &rendertarget_cache_surface);
    }
    return 0;
}

/* Makes the chain of 256x256 (and each quarter of the size before) targets, four 1x1
 * targets and a system memory one. */
int PCCreateExtraTargetChain(void) {
    int i;
    int size;

    pc_chain_count = 0;
    size = 256;
    do {
        d3dCreateTexture(size, size, 1, D3DUSAGE_RENDERTARGET, D3DFMT_G16R16F, D3DPOOL_DEFAULT,
                         (void **)&pc_chain_textures[pc_chain_count]);
        pc_chain_textures[pc_chain_count]->GetSurfaceLevel(0, &pc_chain_surfaces[pc_chain_count]);
        pc_chain_count++;
        size >>= 2;
    } while (size >= 1);
    for (i = 0; i < 4; i++) {
        d3dCreateTexture(1, 1, 1, D3DUSAGE_RENDERTARGET, D3DFMT_G16R16F, D3DPOOL_DEFAULT, (void **)&pc_small_textures[i]);
        pc_small_textures[i]->GetSurfaceLevel(0, &pc_small_surfaces[i]);
        pc_small_flag = 0;
    }
    d3dCreateTexture(1, 1, 1, 0, D3DFMT_G16R16F, 2, (void **)&pc_readback_texture);
    pc_readback_texture->GetSurfaceLevel(0, &pc_readback_surface);
    return 0;
}

/* Releases the extra targets. */
int PCReleaseExtraTargets(void) {
    int i;

    if (rendertarget_cache_surface != NULL) {
        rendertarget_cache_surface->Release();
        rendertarget_cache_surface = NULL;
    }
    if (pc_extra_texture != NULL) {
        pc_extra_texture->Release();
        pc_extra_texture = NULL;
    }
    for (i = 0; i < pc_chain_count; i++) {
        if (pc_chain_surfaces[i] != NULL) {
            pc_chain_surfaces[i]->Release();
            pc_chain_surfaces[i] = NULL;
        }
        if (pc_chain_textures[i] != NULL) {
            pc_chain_textures[i]->Release();
            pc_chain_textures[i] = NULL;
        }
    }
    for (i = 0; i < 4; i++) {
        if (pc_small_surfaces[i] != NULL) {
            pc_small_surfaces[i]->Release();
            pc_small_surfaces[i] = NULL;
        }
        if (pc_small_textures[i] != NULL) {
            pc_small_textures[i]->Release();
            pc_small_textures[i] = NULL;
        }
    }
    if (pc_readback_surface != NULL) {
        pc_readback_surface->Release();
        pc_readback_surface = NULL;
    }
    if (pc_readback_texture != NULL) {
        pc_readback_texture->Release();
        pc_readback_texture = NULL;
    }
    return 0;
}

/* Switches rendering into the extra target on (the scene goes into it) or off (back to the
 * back buffer). */
void PCRestoreBackBufferTarget(unsigned char enable) {
    if (pc_extra_disable) {
        enable = 0;
    }
    if (enable && !rendertarget_cache_enabled) {
        rendertarget_cache_enabled = 1;
        if (pc_extra_mode != 1) {
            pc_extra_flag = 1;
        } else {
            pc_extra_flag = 0;
        }
    } else if (!enable && rendertarget_cache_enabled) {
        rendertarget_cache_active = 0;
        d3dSetRenderTarget(0, pc_display.GetBackBuffer());
        rendertarget_cache_active = 1;
        rendertarget_cache_enabled = 0;
        pc_extra_flag = 0;
    }
    rendertarget_cache_active = 1;
}
