// from matohero src/nu2api/nu3d/pc/nushaderobject_pc.cpp
#include <string.h>

#include "nu2api/nuwin32/d3dCalls.h"
#include "nu2api/nu3d/nushader.h"

extern "C" {
#include "nu2api/nu3d/numtl.h"
#include "nu2api/numath/numtx.h"
}

void BuildWaterTable(PCSHADEROBJECT *obj, NUMTL *mtl);
extern IDirect3DTexture9 *pc_target_half_texture;
extern "C" {
    extern void *nutex_cubemap;
    extern void *nutex_phongmap;
}

/* The PC's shader object: the parameter registers and the shader pair (names after
 * opensagadev/saga-pc's nushaderobject_pc.cpp, written from our own assembly). */

void PC_SHADER_PARAMETER_LOCAL::SetVector(float v) {
    if (vs == 1) {
        d3dSetVertexShaderConstantF(reg, &v, 1);
    } else {
        d3dSetPixelShaderConstantF(reg, &v, 1);
    }
}

void PC_SHADER_PARAMETER_LOCAL::SetMatrix(const float *m) {
    float t[16];

    memcpy(t, m, sizeof(t));
    NuMtxTranspose((NUMTX *)t, (NUMTX *)t);
    if (vs == 1) {
        d3dSetVertexShaderConstantF(reg, t, 4);
    } else {
        d3dSetPixelShaderConstantF(reg, t, 4);
    }
}

void PC_SHADER_PARAMETER_LOCAL::SetMatrixElement(int offset, const float *m) {
    float t[16];

    memcpy(t, m, sizeof(t));
    NuMtxTranspose((NUMTX *)t, (NUMTX *)t);
    if (vs == 1) {
        d3dSetVertexShaderConstantF(reg + offset, t, 4);
    } else {
        d3dSetPixelShaderConstantF(reg + offset, t, 4);
    }
}

void PC_SHADER_PARAMETER_LOCAL::SetValues(const void *data) {
    switch (type) {
        case 1: {
            float v = *(const float *)data;

            if (vs == 1) {
                d3dSetVertexShaderConstantF(reg, &v, 1);
            } else {
                d3dSetPixelShaderConstantF(reg, &v, 1);
            }
            break;
        }
        case 2:
            if (vs == 1) {
                d3dSetVertexShaderConstantF(reg, (const float *)data, 1);
            } else {
                d3dSetPixelShaderConstantF(reg, (const float *)data, 1);
            }
            break;
        case 3:
            SetMatrix((const float *)data);
            break;
    }
}

void PC_SHADER_PARAMETER_LOCAL::SetValuesElement(int offset, const void *data) {
    switch (type) {
        case 1: {
            float v = *(const float *)data;

            if (vs == 1) {
                d3dSetVertexShaderConstantF(reg + offset, &v, 1);
            } else {
                d3dSetPixelShaderConstantF(reg + offset, &v, 1);
            }
            break;
        }
        case 2:
            if (vs == 1) {
                d3dSetVertexShaderConstantF(reg + offset, (const float *)data, 1);
            } else {
                d3dSetPixelShaderConstantF(reg + offset, (const float *)data, 1);
            }
            break;
        case 3:
            SetMatrixElement(offset, (const float *)data);
            break;
    }
}

void PC_SHADER_PARAMETER_LOCAL::SetScalarArray(const float *data) {
    if (vs == 1) {
        d3dSetVertexShaderConstantF(reg, data, 1);
    } else {
        d3dSetPixelShaderConstantF(reg, data, 1);
    }
}

/* Finds each of the engine's known shader parameters (the semantic table) in the shaders'
 * constant tables (the pixel shader's is in ebx, which makes this a static): records where
 * it lives, whether it is a float, vector, matrix or sampler, and chains the ones the shader
 * uses. Marks the semantic as found in the vertex or the pixel shader. */
static void PCShaderProbeHLSLConstants(PCSHADEROBJECT *obj, ID3DXConstantTable *vs_table, ID3DXConstantTable *ps_table) {
    const char *handle;
    ID3DXConstantTable *table;
    D3DXCONSTANT_DESC desc;
    UINT count;
    PC_SHADER_PARAMETER_ENTRY *entry;
    int i;

    obj->active = NULL;
    for (i = 0; i < 98; i++) {
        entry = &obj->params[i];
        handle = vs_table->GetConstantByName(NULL, pc_shader_semantics[i].name);
        if (handle != NULL) {
            if (pc_shader_semantics[i].unknown_10 >= 0) {
                pc_shader_semantics[i].flags |= 1;
            }
            entry->param.vs = 1;
            table = vs_table;
        } else if (ps_table != NULL && (handle = ps_table->GetConstantByName(NULL, pc_shader_semantics[i].name)) != NULL) {
            if (pc_shader_semantics[i].unknown_10 >= 0) {
                pc_shader_semantics[i].flags |= 2;
            }
            entry->param.vs = 2;
            table = ps_table;
        } else {
            continue;
        }
        count = 1;
        table->GetConstantDesc(handle, &desc, &count);
        if (desc.Type == 3) {
            if (desc.Class == 0) {
                entry->param.type = 1;
            } else if (desc.Class == 1) {
                entry->param.type = 2;
            } else if (desc.Class == 3 || desc.Class == 2) {
                entry->param.type = 3;
            }
        } else if (desc.Type == 10 || desc.Type == 11 || desc.Type == 12 || desc.Type == 13 || desc.Type == 14) {
            entry->param.type = 4;
        }
        entry->param.reg = desc.RegisterIndex;
        if (shader_model != 4 || pc_shader_semantics[i].unknown_10 < 0) {
            entry->next = obj->active;
            obj->active = entry;
        }
    }
}

/* Compiles a shader description's HLSL (the vertex shader, and the pixel shader if
 * has_pixel is set) for the shader model profile (1: vs_1_1/ps_1_1, 2: 2_0, 3: 2_a, else
 * 3_0) and creates the Direct3D shaders, then finds the parameters in the constant tables. */
void PCShaderCreateD3DShaders(PCSHADEROBJECT *obj, const int *key, int index, const char *source, int length, int profile, int has_pixel) {
    ID3DXBuffer *errors;
    ID3DXBuffer *vs_code;
    ID3DXBuffer *ps_code;
    ID3DXConstantTable *vs_table;
    ID3DXConstantTable *ps_table;
    int i;
    HRESULT hr;

    PC_SHADER_HEADER::Set(&obj->header, key, index);
    for (i = 0; i < 98; i++) {
        PC_SHADER_PARAMETER_ENTRY *e = &obj->params[i];
        e->param.reg = -1;
        e->param.type = 0;
        e->next = NULL;
    }
    obj->unknown_638 = profile;
    obj->unknown_63c = NULL;
    vs_code = NULL;
    ps_code = NULL;
    errors = NULL;
    vs_table = NULL;
    ps_table = NULL;
    switch (profile) {
        case 1:
            hr = D3DXCompileShader(source, length, NULL, NULL, "vertexProgram", "vs_1_1", 0x400, &vs_code, &errors, &vs_table);
            break;
        case 2:
            hr = D3DXCompileShader(source, length, NULL, NULL, "vertexProgram", "vs_2_0", 0x400, &vs_code, &errors, &vs_table);
            break;
        case 3:
            hr = D3DXCompileShader(source, length, NULL, NULL, "vertexProgram", "vs_2_a", 0x400, &vs_code, &errors, &vs_table);
            break;
        default:
            hr = D3DXCompileShader(source, length, NULL, NULL, "vertexProgram", "vs_3_0", 0x420, &vs_code, &errors, &vs_table);
            break;
    }
    if (hr != 0) {
        errors->GetBufferPointer();
        if (vs_code != NULL) {
            vs_code->Release();
            vs_code = NULL;
        }
        if (errors != NULL) {
            errors->Release();
            errors = NULL;
        }
        if (vs_table != NULL) {
            vs_table->Release();
        }
        return;
    }
    if (has_pixel != 0) {
        switch (profile) {
            case 1:
                hr = D3DXCompileShader(source, length, NULL, NULL, "fragmentProgram", "ps_1_1", 0x400, &ps_code, &errors, &ps_table);
                break;
            case 2:
                hr = D3DXCompileShader(source, length, NULL, NULL, "fragmentProgram", "ps_2_0", 0x400, &ps_code, &errors, &ps_table);
                break;
            case 3:
                hr = D3DXCompileShader(source, length, NULL, NULL, "fragmentProgram", "ps_2_a", 0x400, &ps_code, &errors, &ps_table);
                break;
            default:
                hr = D3DXCompileShader(source, length, NULL, NULL, "fragmentProgram", "ps_3_0", 0x400, &ps_code, &errors, &ps_table);
                break;
        }
        if (hr != 0) {
            errors->GetBufferPointer();
            if (vs_code != NULL) {
                vs_code->Release();
                vs_code = NULL;
            }
            if (ps_code != NULL) {
                ps_code->Release();
                ps_code = NULL;
            }
            if (errors != NULL) {
                errors->Release();
                errors = NULL;
            }
            if (ps_table != NULL) {
                ps_table->Release();
            }
            return;
        }
    }
    d3dCreateVertexShader((const DWORD *)vs_code->GetBufferPointer(), (void **)&obj->vertex_shader);
    if (has_pixel != 0) {
        d3dCreatePixelShader((const DWORD *)ps_code->GetBufferPointer(), (void **)&obj->pixel_shader);
    }
    PCShaderProbeHLSLConstants(obj, vs_table, ps_table);
    if (vs_code != NULL) {
        vs_code->Release();
        vs_code = NULL;
    }
    if (ps_code != NULL) {
        ps_code->Release();
        ps_code = NULL;
    }
    if (errors != NULL) {
        errors->Release();
        errors = NULL;
    }
    if (vs_table != NULL) {
        vs_table->Release();
        vs_table = NULL;
    }
    if (ps_table != NULL) {
        ps_table->Release();
    }
}

void NuShaderObjectCreate(PCSHADEROBJECT *obj) {
    PC_SHADER_HEADER::Reset(&obj->header);
    obj->vertex_shader = NULL;
    obj->pixel_shader = NULL;
    memset(obj->params, 0, sizeof(obj->params));
    obj->active = NULL;
    obj->unknown_63c = NULL;
}

void NuShaderObjectUnInit(PCSHADEROBJECT *obj) {
    if (obj->vertex_shader) {
        obj->vertex_shader->Release();
        obj->vertex_shader = NULL;
    }
    if (obj->pixel_shader) {
        obj->pixel_shader->Release();
        obj->pixel_shader = NULL;
    }
    memset(obj->params, 0, sizeof(obj->params));
    if (obj->unknown_63c) {
        obj->unknown_63c[1]--;
        obj->unknown_63c = NULL;
    }
    PC_SHADER_HEADER::SetRegisterIndexInvalid(&obj->header);
}

void PCShaderBind(PCSHADEROBJECT *obj) {
    d3dSetVertexShader(obj->vertex_shader);
    d3dSetPixelShader(obj->pixel_shader);
}

void NuShaderObjectDestroy(PCSHADEROBJECT *obj) {
    NuShaderObjectUnInit(obj);
    PC_SHADER_HEADER::ClearCount(&obj->header);
}

/* Unpacks a colour's four bytes (first byte first) into floats of 0..1. */
static float *PCShaderUnpackColour(float *out, int colour) {
    out[0] = (float)(colour & 0xff) * 0.003921569f;
    out[1] = (float)(colour >> 8 & 0xff) * 0.003921569f;
    out[2] = (float)(colour >> 16 & 0xff) * 0.003921569f;
    out[3] = (float)(colour >> 24 & 0xff) * 0.003921569f;
    return out;
}

/* The value the water shader reads for parameter 0x61 (name ours). */
float pc_shader_param_61 = 50.0f;

/* Uploads the material's values to the shader: for each active parameter, by its index in
 * the table of known parameters, the material's field it comes from (a float, a colour, a
 * vector or a texture with its sampler state), then, unless the shader model is 4, the
 * parameter's default if it is a constant the material doesn't set. The material is
 * addressed by byte offset (its shader description starts at 0xb8, see NUMTL). */
void PCShaderSetMaterialParameters(PCSHADEROBJECT *obj, NUMTL *mtl) {
#define MTL_F(off) (*(float *)((char *)mtl + (off)))
#define DESC_F(off) (*(float *)(desc + (off)))
#define DESC_I(off) (*(int *)(desc + (off)))
#define DESC_U(off) (*(unsigned int *)(desc + (off)))
#define DESC_TEX(off) (((void **)mtl->anim_textures)[DESC_I(off) - 1])
    char *desc = (char *)mtl->desc;
    float vec48[4];
    float colour42[4];
    PC_SHADER_PARAMETER_ENTRY *entry;
    int idx;
    float v;
    float colour0[4];
    float colour41[4];
    float colour2[4];
    float colour43[4];
    float colour44[4];
    float colour4a[4];
    float colour4b[4];
    float vec46[4];
    float vec47[4];
    float vec58[4];
    float bias;
    PCSHADERSEMANTIC *sem;
    float vec60[4];

    entry = obj->active;
    void *tex;
    float vec45[4];
    if (entry != NULL) {
        do {
            idx = (int)(entry - obj->params);
            if (idx >= 0x34 && idx <= 0x39) {
                bias = -1.5f;
                d3dSetSamplerState(entry->param.reg, 8, *(DWORD *)&bias);
            }
            switch (idx) {
                case 0:
                    PCShaderUnpackColour(colour0, DESC_I(0x68));
                    entry->param.SetScalarArray(colour0);
                    break;
                case 2:
                    PCShaderUnpackColour(colour2, DESC_I(0x6c));
                    entry->param.SetScalarArray(colour2);
                    break;
                case 9:
                    v = -1.0f;
                    if (*(desc + 0x47) == 0) {
                        v = 1.0f;
                    }
                    entry->param.SetVector(v);
                    break;
                case 10:
                    entry->param.SetVector(DESC_F(0x80));
                    break;
                case 21:
                    entry->param.SetVector(DESC_F(0x64));
                    break;
                case 20:
                    entry->param.SetVector(DESC_F(0x60));
                    break;
                case 12:
                    entry->param.SetVector(DESC_F(0x7c));
                    break;
                case 13:
                    entry->param.SetVector(DESC_F(0x78));
                    break;
                case 14:
                    entry->param.SetVector(DESC_F(0x90));
                    break;
                case 15:
                    entry->param.SetVector(DESC_F(0x94));
                    break;
                case 16:
                    entry->param.SetVector(DESC_F(0x84));
                    break;
                case 17:
                    entry->param.SetVector(DESC_F(0x98));
                    break;
                case 18:
                    entry->param.SetVector(DESC_F(0x88));
                    break;
                case 19:
                    entry->param.SetVector(DESC_F(0x8c));
                    break;
                case 0x60:
                    vec60[0] = MTL_F(0x60);
                    vec60[1] = MTL_F(0x64);
                    vec60[2] = MTL_F(0x68);
                    vec60[3] = MTL_F(0x64) * MTL_F(0x68) * 0.2f;
                    entry->param.SetScalarArray(vec60);
                    break;
                case 31:
                    BuildWaterTable(obj, mtl);
                    break;
                case 0x34:
                    d3dSetTexture(entry->param.reg, (IDirect3DBaseTexture9 *)DESC_TEX(0x4));
                    d3dSetSamplerState(entry->param.reg, 1, 1);
                    d3dSetSamplerState(entry->param.reg, 2, 1);
                    break;
                case 0x35:
                    d3dSetTexture(entry->param.reg, (IDirect3DBaseTexture9 *)DESC_TEX(0x8));
                    d3dSetSamplerState(entry->param.reg, 1, 1);
                    d3dSetSamplerState(entry->param.reg, 2, 1);
                    break;
                case 0x36:
                    d3dSetTexture(entry->param.reg, (IDirect3DBaseTexture9 *)DESC_TEX(0xc));
                    d3dSetSamplerState(entry->param.reg, 1, 1);
                    d3dSetSamplerState(entry->param.reg, 2, 1);
                    break;
                case 0x37:
                    d3dSetTexture(entry->param.reg, (IDirect3DBaseTexture9 *)DESC_TEX(0x10));
                    d3dSetSamplerState(entry->param.reg, 1, 1);
                    d3dSetSamplerState(entry->param.reg, 2, 1);
                    break;
                case 0x38:
                    d3dSetTexture(entry->param.reg, (IDirect3DBaseTexture9 *)DESC_TEX(0x48));
                    d3dSetSamplerState(entry->param.reg, 1, 1);
                    d3dSetSamplerState(entry->param.reg, 2, 1);
                    break;
                case 0x39:
                    d3dSetTexture(entry->param.reg, (IDirect3DBaseTexture9 *)DESC_TEX(0x4c));
                    d3dSetSamplerState(entry->param.reg, 1, 1);
                    d3dSetSamplerState(entry->param.reg, 2, 1);
                    break;
                case 0x3b:
                    d3dSetTexture(entry->param.reg + 0x10, (IDirect3DBaseTexture9 *)DESC_TEX(0x58));
                    d3dSetSamplerState(entry->param.reg + 0x10, 1, 1);
                    d3dSetSamplerState(entry->param.reg + 0x10, 2, 1);
                    break;
                case 0x3f:
                    d3dSetTexture(entry->param.reg, (IDirect3DBaseTexture9 *)DESC_TEX(0x5c));
                    d3dSetSamplerState(entry->param.reg, 1, 1);
                    d3dSetSamplerState(entry->param.reg, 2, 1);
                    break;
                case 0x3c:
                    if (1 == shader_model && ((DESC_U(0x0) & 8) != 0 || (DESC_U(0x0) & 0x50000) != 0)) {
                        tex = nutex_phongmap;
                    } else if (1 != shader_model && (DESC_U(0x0) & 0x50000) != 0) {
                        tex = nutex_cubemap;
                    } else {
                        tex = DESC_TEX(0x50);
                    }
                    d3dSetTexture(entry->param.reg, (IDirect3DBaseTexture9 *)tex);
                    d3dSetSamplerState(entry->param.reg, 1, 3);
                    d3dSetSamplerState(entry->param.reg, 2, 3);
                    d3dSetSamplerState(entry->param.reg, 3, 3);
                    break;
                case 0x3e:
                    d3dSetTexture(entry->param.reg, (IDirect3DBaseTexture9 *)DESC_TEX(0x54));
                    d3dSetSamplerState(entry->param.reg, 1, 3);
                    d3dSetSamplerState(entry->param.reg, 2, 3);
                    break;
                case 0x41:
                    PCShaderUnpackColour(colour41, DESC_I(0x14));
                    entry->param.SetScalarArray(colour41);
                    break;
                case 0x42:
                    PCShaderUnpackColour(colour42, DESC_I(0x18));
                    entry->param.SetScalarArray(colour42);
                    break;
                case 0x43:
                    PCShaderUnpackColour(colour43, DESC_I(0x1c));
                    entry->param.SetScalarArray(colour43);
                    break;
                case 0x44:
                    PCShaderUnpackColour(colour44, DESC_I(0x20));
                    entry->param.SetScalarArray(colour44);
                    break;
                case 0x45:
                    vec45[0] = DESC_F(0x34);
                    vec45[1] = DESC_F(0x34);
                    vec45[2] = DESC_F(0x34);
                    vec45[3] = DESC_F(0x24);
                    entry->param.SetScalarArray(vec45);
                    break;
                case 0x46:
                    vec46[0] = DESC_F(0x38);
                    vec46[1] = DESC_F(0x38);
                    vec46[2] = DESC_F(0x38);
                    vec46[3] = DESC_F(0x28);
                    entry->param.SetScalarArray(vec46);
                    break;
                case 0x47:
                    vec47[0] = DESC_F(0x3c);
                    vec47[1] = DESC_F(0x3c);
                    vec47[2] = DESC_F(0x3c);
                    vec47[3] = DESC_F(0x2c);
                    entry->param.SetScalarArray(vec47);
                    break;
                case 0x48:
                    vec48[0] = DESC_F(0x40);
                    vec48[1] = DESC_F(0x40);
                    vec48[2] = DESC_F(0x40);
                    vec48[3] = DESC_F(0x30);
                    entry->param.SetScalarArray(vec48);
                    break;
                case 0x4a:
                    PCShaderUnpackColour(colour4a, DESC_I(0x74));
                    entry->param.SetScalarArray(colour4a);
                    break;
                case 0x4b:
                    PCShaderUnpackColour(colour4b, DESC_I(0x70));
                    colour4b[3] = DESC_F(0xa4);
                    entry->param.SetScalarArray(colour4b);
                    break;
                case 0x4c:
                    entry->param.SetVector(DESC_F(0x9c));
                    break;
                case 0x4d:
                    d3dSetTexture(entry->param.reg, (IDirect3DBaseTexture9 *)pc_target_half_texture);
                    d3dSetSamplerState(entry->param.reg, 1, 3);
                    d3dSetSamplerState(entry->param.reg, 2, 3);
                    break;
                case 0x50:
                    entry->param.SetScalarArray((float *)(desc + 0xe0));
                    break;
                case 0x51:
                    entry->param.SetScalarArray((float *)(desc + 0xe8));
                    break;
                case 0x52:
                    entry->param.SetScalarArray((float *)(desc + 0xf0));
                    break;
                case 0x53:
                    entry->param.SetScalarArray((float *)(desc + 0xf8));
                    break;
                case 0x58:
                    vec58[0] = 0.05f;
                    vec58[1] = 0.32f * mtl->power;
                    vec58[2] = 0.2f;
                    vec58[3] = 0.8f;
                    entry->param.SetScalarArray(vec58);
                    break;
                case 0x61:
                    entry->param.SetVector(pc_shader_param_61);
                    break;
            }
            if (obj->unknown_638 != 4) {
                sem = &pc_shader_semantics[idx];
                switch (idx) {
                    case 1:
                    case 3:
                    case 4:
                    case 5:
                    case 6:
                    case 7:
                    case 8:
                    case 0x16:
                    case 0x49:
                    case 0x54:
                    case 0x55:
                    case 0x5b:
                    case 0x5c:
                        if (1 == entry->param.vs) {
                            d3dSetVertexShaderConstantF(entry->param.reg, sem->value, 1);
                        } else {
                            d3dSetPixelShaderConstantF(entry->param.reg, sem->value, 1);
                        }
                        break;
                    case 0x17:
                    case 0x18:
                    case 0x1a:
                    case 0x59:
                    case 0x5d:
                        entry->param.SetMatrix(sem->value);
                        break;
                }
            }
            entry = entry->next;
        } while (entry != NULL);
    }
#undef MTL_F
#undef DESC_F
#undef DESC_I
#undef DESC_U
#undef DESC_TEX
}

void NuShaderObjectSetfv(PCSHADEROBJECT *obj, int index, const void *data) {
    if (obj->params[index].param.reg >= 0) {
        obj->params[index].param.SetValues(data);
    }
}

void NuShaderObjectSetElementfv(PCSHADEROBJECT *obj, int index, int offset, const void *data) {
    if (obj->params[index].param.reg >= 0) {
        obj->params[index].param.SetValuesElement(offset, data);
    }
}
