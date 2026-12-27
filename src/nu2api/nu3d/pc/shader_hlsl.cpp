// from matohero src/nu2api/nu3d/pc/shader_hlsl.cpp
#include "nu2api/nu3d/d3dx9_api.h"
extern "C" {
#include "nu2api/nucore/numem.h"
}
#include "nu2api/nu3d/shadercompiler.h"

/* The Direct3D 9 shader builder (names after opensagadev/saga-pc's shader_compiler.cpp,
 * written from our own assembly). */

/* Compiles the source to an effect's code and copies it to the buffer (returning its size). */
int ShaderCompilerBase::CompileToBuffer(const char *source, int length, NUSHADER_INTPTR a, int b) {
    ID3DXBuffer *code;
    ID3DXEffectCompiler *compiler;
    DWORD size;

    D3DXCreateBuffer(0x80, &code);
    D3DXCreateEffectCompiler(source, length, NULL, NULL, 0, &compiler, NULL);
    compiler->CompileEffect(0, &code, NULL);
    size = code->GetBufferSize();
    NuMemMove((void *)a, code->GetBufferPointer(), size);
    code->Release();
    if (compiler != NULL) {
        compiler->Release();
    }
    return size;
}

/* Makes a filter view of the description and has Configure fill the dictionary for it. */
void ShaderCompilerBase::Prepare(struct nushadermtldesc_s *desc, ShaderCompilerDictionary *definitions) {
    PC_SHADER_MATERIAL_FILTER_VIEW view;

    view.Initialize(desc, 0, 0, 0);
    Configure(&view, definitions);
}

void ShaderCompilerHLSLPc::Configure(PC_SHADER_MATERIAL_FILTER_VIEW *filter, ShaderCompilerDictionary *definitions) {
    ShaderCompilerBase::Configure(filter, definitions);
    definitions->AddDefinition("BUILD_VERTEX_SHADER", NULL, 0);
    definitions->AddDefinition("BUILD_PIXEL_SHADER", NULL, 0);
    definitions->AddDefinition("HLSL_LANGUAGE", NULL, 0);
    definitions->AddDefinition("COLOR_FACTOR", "2.0", 1);
}

void ShaderCompilerHLSLPc::Build(PC_SHADER_MATERIAL_FILTER_VIEW *filter, NUSHADER_INTPTR a, int *result, int c, int d) {
    int length = 0;
    const char *source = CompileEffect(filter, &length);

    if (result != NULL) {
        *result = 0;
    }
    if (a != 0 && result != NULL) {
        *result = CompileToBuffer(source, length, a, c);
    }
}
