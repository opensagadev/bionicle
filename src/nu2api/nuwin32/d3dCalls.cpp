// from matohero src/nu2api/nuwin32/d3dCalls.cpp
#define NU_FILE ".\\d3dCalls.cpp"

#include "nu2api/nuwin32/d3dCalls.h"
#include "nu2api/nu3d/d3dx9_api.h"
#include "nu2api/nucore/pcdisplay.h"

extern "C" {
#include "nu2api/nucore/numem.h"
#include "nu2api/nu3d/numtl.h"
    extern NUMTL *nurndr_forced_mtl;
    extern NUMTL **nurndr_forced_mtl_table;
#include <string.h>

    /* nufile (not its header: that declares the folded functions without prototypes). */
    int NuFileSize(char *fname);
    void *NuFileLoad(char *fname);
}

/* pcapi: the frame critical section around the file loaders. */
extern "C" {
    void PCFrameLock(void);
    void PCFrameUnlock(void);
}

int d3d_result;

IDirect3DDevice9 *d3d_device;

/* Creates the Direct3D device into d3d_device. */
void d3dCreateDevice(IDirect3D9 *d3d, UINT adapter, DWORD device_type, HWND window, DWORD flags, void *params) {
    d3d_result = d3d->CreateDevice(adapter, device_type, window, flags, params, &d3d_device);
    NuPCEmptyFolded(d3d_result, "d3dCreateDevice");
}

/* True when there is no device. */
int PCDeviceIsAbsent(void) {
    if (d3d_device == NULL) {
        return 1;
    }
    return 0;
}

/* Releases the device. */
void d3dReleaseDevice(void) {
    if (d3d_device != NULL) {
        d3d_device->Release();
        d3d_device = NULL;
    }
}

/* The device. */
IDirect3DDevice9 *d3dGetDevice(void) {
    return d3d_device;
}

/* Wraps BeginScene. */
void d3dBeginScene(void) {
    d3d_result = d3d_device->BeginScene();
    NuPCEmptyFolded(d3d_result, "d3dBeginScene");
}

/* Wraps Clear. */
void d3dClear(DWORD count, const void *rects, DWORD flags, DWORD colour, float z, DWORD stencil) {
    d3d_result = d3d_device->Clear(count, rects, flags, colour, z, stencil);
    NuPCEmptyFolded(d3d_result, "d3dClear");
}

/* Buffers are created for software vertex processing when there are no shaders. */
void d3dCreateIndexBuffer(UINT length, DWORD usage, DWORD format, DWORD pool, void **ib, HANDLE *shared) {
    if (shader_model == 0) {
        usage |= D3DUSAGE_SOFTWAREPROCESSING;
    }
    d3d_result = d3d_device->CreateIndexBuffer(length, usage, format, pool, ib, shared);
    NuPCEmptyFolded(d3d_result, "d3dCreateIndexBuffer");
}

/* Wraps CreatePixelShader. */
void d3dCreatePixelShader(const DWORD *function, void **shader) {
    d3d_result = d3d_device->CreatePixelShader(function, shader);
    NuPCEmptyFolded(d3d_result, "d3dCreatePixelShader");
}

/* Wraps CreateTexture. */
void d3dCreateTexture(UINT width, UINT height, UINT levels, DWORD usage, DWORD format, DWORD pool, void **tex) {
    d3d_result = d3d_device->CreateTexture(width, height, levels, usage, format, pool, (IDirect3DTexture9 **)tex, NULL);
    NuPCEmptyFolded(d3d_result, "d3dCreateTexture");
}

/* Wraps CreateVertexBuffer. */
void d3dCreateVertexBuffer(UINT length, DWORD usage, DWORD fvf, DWORD pool, void **vb) {
    if (shader_model == 0) {
        usage |= D3DUSAGE_SOFTWAREPROCESSING;
    }
    d3d_result = d3d_device->CreateVertexBuffer(length, usage, fvf, pool, vb, NULL);
    NuPCEmptyFolded(d3d_result, "d3dCreateVertexBuffer");
}

/* Wraps CreateVertexDeclaration. */
void d3dCreateVertexDeclaration(const void *elements, void **decl) {
    d3d_result = d3d_device->CreateVertexDeclaration(elements, decl);
    NuPCEmptyFolded(d3d_result, "d3dCreateVertexDeclaration");
}

/* Wraps CreateVertexShader. */
void d3dCreateVertexShader(const DWORD *function, void **shader) {
    d3d_result = d3d_device->CreateVertexShader(function, shader);
    NuPCEmptyFolded(d3d_result, "d3dCreateVertexShader");
}

/* Counts the draw calls. */
void d3dDrawIndexedPrimitive(DWORD type, int base_vertex, UINT min_vertex, UINT num_vertices, UINT start_index, UINT prim_count) {
    draw_indexed_primitive_count++;
    d3d_result = d3d_device->DrawIndexedPrimitive(type, base_vertex, min_vertex, num_vertices, start_index, prim_count);
    NuPCEmptyFolded(d3d_result, "d3dDrawIndexedPrimitive");
}

/* Wraps DrawPrimitive. */
void d3dDrawPrimitive(DWORD type, UINT start_vertex, UINT prim_count) {
    draw_primitive_count++;
    d3d_result = d3d_device->DrawPrimitive(type, start_vertex, prim_count);
    NuPCEmptyFolded(d3d_result, "d3dDrawPrimitive");
}

/* Wraps DrawPrimitiveUP. */
void d3dDrawPrimitiveUP(DWORD type, UINT prim_count, const void *vertices, UINT stride) {
    draw_primitive_up_count++;
    d3d_result = d3d_device->DrawPrimitiveUP(type, prim_count, vertices, stride);
    NuPCEmptyFolded(d3d_result, "d3dDrawPrimitiveUP");
}

/* Wraps EndScene. */
void d3dEndScene(void) {
    d3d_result = d3d_device->EndScene();
    NuPCEmptyFolded(d3d_result, "d3dEndScene");
}

/* Wraps GetBackBuffer. */
void d3dGetBackBuffer(UINT swap_chain, UINT back_buffer, DWORD type, IDirect3DSurface9 **surface) {
    d3d_result = d3d_device->GetBackBuffer(swap_chain, back_buffer, type, surface);
    NuPCEmptyFolded(d3d_result, "d3dGetBackBuffer");
}

/* Wraps GetDepthStencilSurface. */
void d3dGetDepthStencilSurface(IDirect3DSurface9 **surface) {
    d3d_result = d3d_device->GetDepthStencilSurface(surface);
    NuPCEmptyFolded(d3d_result, "d3dGetDepthStencilSurface");
}

/* Wraps GetDeviceCaps. */
void d3dGetDeviceCaps(D3DCAPS9 *caps) {
    d3d_result = d3d_device->GetDeviceCaps(caps);
    NuPCEmptyFolded(d3d_result, "d3dGetDeviceCaps");
}

int PCDeviceCheckFormat(DWORD format, DWORD resource_type, DWORD usage) {
    int result;
    D3DDISPLAYMODE displayMode;
    D3DCAPS9 caps;
    IDirect3D9 *d3d;

    result = 0;
    d3d = NULL;
    d3d_device->GetDirect3D(&d3d);
    d3d_device->GetDeviceCaps(&caps);
    d3d->GetAdapterDisplayMode(caps.AdapterOrdinal, &displayMode);
    result = d3d->CheckDeviceFormat(caps.AdapterOrdinal, caps.DeviceType, displayMode.Format, usage, resource_type, format);
    d3d->Release();
    d3d = NULL;
    return result;
}

/* Wraps GetRenderState. */
void d3dGetRenderState(DWORD state, DWORD *value) {
    d3d_result = d3d_device->GetRenderState(state, value);
    NuPCEmptyFolded(d3d_result, "d3dGetRenderState");
}

/* Wraps GetViewport. */
void d3dGetViewport(void *viewport) {
    d3d_result = d3d_device->GetViewport(viewport);
    NuPCEmptyFolded(d3d_result, "d3dGetViewport");
}

/* Wraps Present. */
void d3dPresent(const RECT *src, const RECT *dest, HWND window, const void *dirty) {
    d3d_result = d3d_device->Present(src, dest, window, dirty);
    NuPCEmptyFolded(d3d_result, "d3dPresent");
}

/* Wraps Reset. */
int d3dReset(void *params) {
    d3d_result = d3d_device->Reset(params);
    NuPCEmptyFolded(d3d_result, "d3dReset");
    return d3d_result;
}

/* Wraps SetDepthStencilSurface. */
void d3dSetDepthStencilSurface(IDirect3DSurface9 *surface) {
    d3d_result = d3d_device->SetDepthStencilSurface(surface);
    NuPCEmptyFolded(d3d_result, "d3dSetDepthStencilSurface");
}

/* Wraps SetIndices. */
void d3dSetIndices(void *ib) {
    d3d_result = d3d_device->SetIndices(ib);
    NuPCEmptyFolded(d3d_result, "d3dSetIndices");
}

/* Wraps SetPixelShader. */
void d3dSetPixelShader(void *shader) {
    d3d_result = d3d_device->SetPixelShader(shader);
    NuPCEmptyFolded(d3d_result, "d3dSetPixelShader");
}

/* Wraps SetPixelShaderConstantF. */
void d3dSetPixelShaderConstantF(UINT reg, const float *data, UINT count) {
    d3d_result = d3d_device->SetPixelShaderConstantF(reg, data, count);
    NuPCEmptyFolded(d3d_result, "d3dSetPixelShaderConstantF");
}

/* Wraps SetRenderState. */
void d3dSetRenderState(DWORD state, DWORD value) {
    d3d_result = d3d_device->SetRenderState(state, value);
    NuPCEmptyFolded(d3d_result, "d3dSetRenderState");
}

/* Sets a render target; while the extra targets are in use, the back buffer is replaced by their surface. */
void d3dSetRenderTarget(DWORD index, IDirect3DSurface9 *surface) {
    IDirect3DSurface9 *target;

    if (rendertarget_cache_enabled && rendertarget_cache_active) {
        if (surface == pc_display.GetBackBuffer()) {
            target = rendertarget_cache_surface;
        } else {
            target = surface;
        }
    } else {
        target = surface;
    }
    d3d_result = d3d_device->SetRenderTarget(index, target);
    NuPCEmptyFolded(d3d_result, "d3dSetRenderTarget");
}

/* Wraps SetSamplerState. */
void d3dSetSamplerState(DWORD sampler, DWORD type, DWORD value) {
    d3d_result = d3d_device->SetSamplerState(sampler, type, value);
    NuPCEmptyFolded(d3d_result, "d3dSetSamplerState");
}

/* Wraps SetSoftwareVertexProcessing. */
void d3dSetSoftwareVertexProcessing(BOOL software) {
    d3d_result = d3d_device->SetSoftwareVertexProcessing(software);
    NuPCEmptyFolded(d3d_result, "d3dSetSoftwareVertexProcessing");
}

/* Wraps SetStreamSource. */
void d3dSetStreamSource(UINT stream, void *vb, UINT offset, UINT stride) {
    d3d_result = d3d_device->SetStreamSource(stream, vb, offset, stride);
    NuPCEmptyFolded(d3d_result, "d3dSetStreamSource");
}

/* Wraps SetTexture. */
void d3dSetTexture(DWORD stage, IDirect3DBaseTexture9 *tex) {
    d3d_result = d3d_device->SetTexture(stage, tex);
    NuPCEmptyFolded(d3d_result, "d3dSetTexture");
}

/* Wraps SetTextureStageState. */
void d3dSetTextureStageState(DWORD stage, DWORD type, DWORD value) {
    d3d_result = d3d_device->SetTextureStageState(stage, type, value);
    NuPCEmptyFolded(d3d_result, "d3dSetTextureStageState");
}

/* Wraps SetTransform. */
void d3dSetTransform(DWORD state, const D3DMATRIX *m) {
    d3d_result = d3d_device->SetTransform(state, m);
    NuPCEmptyFolded(d3d_result, "d3dSetTransform");
}

/* Wraps SetVertexDeclaration. */
void d3dSetVertexDeclaration(void *decl) {
    d3d_result = d3d_device->SetVertexDeclaration(decl);
    NuPCEmptyFolded(d3d_result, "d3dSetVertexDeclaration");
}

/* Wraps SetVertexShader. */
void d3dSetVertexShader(void *shader) {
    d3d_result = d3d_device->SetVertexShader(shader);
    NuPCEmptyFolded(d3d_result, "d3dSetVertexShader");
}

/* Wraps SetVertexShaderConstantF. */
void d3dSetVertexShaderConstantF(UINT reg, const float *data, UINT count) {
    d3d_result = d3d_device->SetVertexShaderConstantF(reg, data, count);
    NuPCEmptyFolded(d3d_result, "d3dSetVertexShaderConstantF");
}

/* Wraps SetViewport. */
void d3dSetViewport(const void *viewport) {
    d3d_result = d3d_device->SetViewport(viewport);
    NuPCEmptyFolded(d3d_result, "d3dSetViewport");
}

/* Wraps ShowCursor. */
int d3dShowCursor(BOOL show) {
    d3d_result = d3d_device->ShowCursor(show);
    NuPCEmptyFolded(d3d_result, "d3dShowCursor");
    return 0;
}

/* Wraps StretchRect. */
void d3dStretchRect(IDirect3DSurface9 *src, const RECT *src_rect, IDirect3DSurface9 *dest, const RECT *dest_rect, DWORD filter) {
    d3d_result = d3d_device->StretchRect(src, src_rect, dest, dest_rect, filter);
    NuPCEmptyFolded(d3d_result, "d3dStretchRect");
}

/* Wraps the call. */
int PCDeviceTestCooperativeLevel(void) {
    return d3d_device->TestCooperativeLevel();
}

/* Loads a file and creates a texture from it. */
void d3dCreateTextureFromFile(char *fname, void **tex) {
    int size;
    void *data;

    PCFrameLock();
    size = NuFileSize(fname);
    if (size > 0) {
        data = NuFileLoad(fname);
        if (data != NULL) {
            d3d_result = D3DXCreateTextureFromFileInMemory(d3d_device, data, size, tex);
            NuPCEmptyFolded(d3d_result, "d3dxCreateTextureFromFile");
            NuMemFreeAt(data, 1028);
        }
    }
    PCFrameUnlock();
}

/* Wraps D3DXCreateFontA. */
void d3dxCreateFont(int height, UINT width, UINT weight, UINT mip_levels, BOOL italic, DWORD charset, DWORD precision, DWORD quality,
                    DWORD pitch_and_family, const char *face_name, void **font) {
    d3d_result = D3DXCreateFontA(d3d_device, height, width, weight, mip_levels, italic, charset, precision, quality, pitch_and_family,
                                 face_name, font);
    NuPCEmptyFolded(d3d_result, "d3dxCreateFont");
}

/* Wraps D3DXCreateTextureFromFileInMemory. */
void d3dCreateTextureFromMemory(const void *data, UINT size, void **tex) {
    d3d_result = D3DXCreateTextureFromFileInMemory(d3d_device, data, size, tex);
    NuPCEmptyFolded(d3d_result, "d3dxCreateTextureFromFileInMemory");
}

/* Wraps D3DXCreateCubeTextureFromFileInMemory. */
void d3dCreateCubeTextureFromMemory(const void *data, UINT size, void **tex) {
    d3d_result = D3DXCreateCubeTextureFromFileInMemory(d3d_device, data, size, tex);
    NuPCEmptyFolded(d3d_result, "d3dxCreateCubeTextureFromFileInMemory");
}

/* Loads a file and creates a cube texture from it. */
void d3dCreateCubeTextureFromFile(char *fname, void **tex) {
    int size;
    void *data;

    size = NuFileSize(fname);
    if (size > 0) {
        data = NuFileLoad(fname);
        if (data != NULL) {
            d3d_result = D3DXCreateCubeTextureFromFileInMemory(d3d_device, data, size, tex);
            NuPCEmptyFolded(d3d_result, "d3dxCreateCubeTextureFromFile");
            NuMemFreeAt(data, 1092);
        }
    }
}

/* Wraps D3DXCreateEffect. */
void d3dxCreateEffect(const void *src_data, UINT src_data_len, const void *defines, void *include, DWORD flags, void *pool, void **effect,
                      void **errors) {
    d3d_result = D3DXCreateEffect(d3d_device, src_data, src_data_len, defines, include, flags, pool, effect, errors);
    NuPCEmptyFolded(d3d_result, "d3dxCreateEffect");
}

/* Releases a COM object through a pointer to it and clears the pointer. */
void d3dRelease(IUnknown **obj) {
    if (*obj != NULL) {
        (*obj)->Release();
        *obj = NULL;
    }
}

/* Wraps Lock. */
void d3dVBLock(UINT offset, UINT size, void **data, DWORD flags, IDirect3DVertexBuffer9 *vb) {
    d3d_result = vb->Lock(offset, size, data, flags);
    NuPCEmptyFolded(d3d_result, "d3dVBLock");
}

/* Unlocks a vertex buffer (no error check). */
void d3dVBUnlock(IDirect3DVertexBuffer9 *vb) {
    vb->Unlock();
}

/* Part 2 */

/* The game window (defined with C++ linkage in dsplay_bink.cpp for now). */
extern HWND pc_hwnd;

extern "C" {
    int PcIsVistaOrLater(void);
    void PCReleaseRenderResources(void);
    void PCRecreateRenderResources(void);
    void PCSetVideoMode(int width, int height, int refresh, int windowed);
    extern int pc_app_active;
    extern int nurndr_pixel_width;
    extern int nurndr_pixel_height;
    extern int PS2_VCNTR_X;
    extern int PS2_VCNTR_Y;
    extern int pc_config_table[];
    void PCSetConfigValue(int index, int value);
    void PCStencilBuffers(int flag);
    void PCReleaseStencilBuffers(void);
    extern int pc_depth_texture_supported;
}

/* The listed display modes (pointers into the mode array) and their count (names ours). */
D3DDISPLAYMODE *pc_mode_list[256];

int pc_mode_format[256];

extern "C" int pc_mode_count;
int pc_mode_count;

/* The mode FindRefreshRate found (width, height, refresh rate, format). */
D3DDISPLAYMODE pc_found_mode;

/* Feature flags the display sets from the device caps (names ours): a supported flag, set
 * when the formats are there, and the matching enabled flag the options clear. */
int pc_depth_texture_supported;

extern "C" {
    int pc_depth_texture_enabled;
}

int pc_extra_targets_supported;

int pc_extra_targets_enabled;

extern "C" {
    int pc_shadow_map_supported;
}

int pc_shadow_map_enabled;

int pc_feature_3513e3c;

int pc_feature_3513dd0;

/* The multisample types tried, by index. */
int pc_multisample_table[4] = {0, 2, 4, 8};

/* The frame timer's last whole second and the frames counted since. */
float pc_frame_time;

unsigned int pc_frame_counter;

/* The ten effect slots. */
PCEFFECT pc_effects[10];

/* The identity matrix the draw calls give as the world transform (name ours). */
extern "C" D3DXMATRIX pc_unknown_351a510;
D3DXMATRIX pc_unknown_351a510;

/* The embedded compiled effects (.rdata) and two PC functions PCCreateEffects calls. */
extern "C" {
    int ShaderGenCompile(char *file, const void *info, char *buffer, int size);
    extern char pc_shader_buffer[];
    extern int pc_shader_count;
    extern const unsigned char pc_effect_1_data[];
    extern const unsigned char pc_effect_3_data[];
    extern const unsigned char pc_effect_8_data[];
    extern const unsigned char pc_effect_4_data[];
    extern const unsigned char pc_effect_5_data[];
    extern const unsigned char pc_effect_6_data[];
    void PCUnknown558090(void *matrix);
    void PCUnknown558510(void);
}

/* The quality level (the settings table below is indexed from it), and the values it
 * picks (names ours). */
float pc_quality_float = 20.0f;

int pc_quality_value = 60;

int pc_quality_level = 20;

int pc_quality_table_a[12] = {2, 6, 10, 14, 18, 20, 26, 32, 40, 48, 58, 70};

int pc_quality_table_b[12] = {120, 110, 100, 90, 80, 70, 60, 50, 40, 30, 20, 10};

/* The shadow map targets (names ours). */
IDirect3DSurface9 *shadow_surface;

IUnknown *shadow_unknown_314;

IUnknown *shadow_unknown_318;

IDirect3DTexture9 *shadow_texture;

IUnknown *shadow_unknown_7a8;

IUnknown *shadow_unknown_7ac;

/* The offscreen render targets and textures (names ours). */
int pc_feature_3513e1c;

IDirect3DTexture9 *pc_offscreen_768;

IDirect3DTexture9 *pc_shadow_atten_texture;

IDirect3DTexture9 *pc_white_texture;

IDirect3DTexture9 *pc_debris_glass_texture;

IDirect3DTexture9 *pc_target_full_texture;

IDirect3DSurface9 *pc_target_full_surface;

IDirect3DTexture9 *pc_target_quarter_texture;

IDirect3DSurface9 *pc_target_quarter_surface;

IDirect3DTexture9 *pc_target_half_texture;

extern "C" {
    IDirect3DSurface9 *pc_target_half_surface;
}

IDirect3DVertexBuffer9 *pc_offscreen_vb;

IUnknown *pc_effect_pool;

/* The GPU vendor and device the display found (names ours). */
UINT pc_adapter_count;

int pc_gpu_detected;

PCGPURECORD *pc_gpu_record;

UINT pc_vendor_id = 0xffffffff;

UINT pc_device_id = 0xffffffff;

/* The NVIDIA device table: PCI device id, unknown_04, two names; the rows of -1 end it. */
PCGPURECORD pc_gpu_table[269] = {
    {32, 0, "RIVA TNT", "RIVA TNT"},
    {40, 0, "RIVA TNT2/TNT2 Pro", "RIVA TNT2/TNT2 Pro"},
    {41, 0, "RIVA TNT2 Ultra", "RIVA TNT2 Ultra"},
    {44, 0, "Vanta/Vanta LT", "Vanta/Vanta LT"},
    {45, 0, "RIVA TNT2 Model 64/Model 64 Pro", "RIVA TNT2 Model 64/Model 64 Pro"},
    {160, 0, "Aladdin TNT2", "Aladdin TNT2"},
    {256, 0, "GeForce 256", "GeForce 256"},
    {257, 0, "GeForce DDR", "GeForce DDR"},
    {272, 0, "GeForce2 MX/MX 400", "GeForce2 MX/MX 400"},
    {273, 0, "GeForce2 MX 100/200", "GeForce2 MX 100/200"},
    {416, 0, "GeForce2 Integrated GPU", "GeForce2 Integrated GPU"},
    {336, 0, "GeForce2 GTS/GeForce2 Pro", "GeForce2 GTS/GeForce2 Pro"},
    {337, 0, "GeForce2 Ti", "GeForce2 Ti"},
    {338, 0, "GeForce2 Ultra", "GeForce2 Ultra"},
    {259, 0, "Quadro", "Quadro"},
    {339, 0, "Quadro2 Pro", "Quadro2 Pro"},
    {275, 0, "Quadro2 MXR/EX/Go", "Quadro2 MXR/EX/Go"},
    {274, 0, "GeForce2 Go", "GeForce2 Go"},
    {368, 0, "GeForce4 MX 460", "GeForce4 MX 460"},
    {369, 0, "GeForce4 MX 440", "GeForce4 MX 440"},
    {370, 0, "GeForce4 MX 420", "GeForce4 MX 420"},
    {371, 0, "GeForce4 MX 440-SE", "GeForce4 MX 440-SE"},
    {385, 0, "GeForce4 MX 440 with AGP8X", "GeForce4 MX 440 with AGP8X"},
    {386, 0, "GeForce4 MX 440SE with AGP8X", "GeForce4 MX 440SE with AGP8X"},
    {387, 0, "GeForce4 MX 420 with AGP8X", "GeForce4 MX 420 with AGP8X"},
    {496, 0, "GeForce4 MX Integrated GPU", "GeForce4 MX Integrated GPU"},
    {395, 0, "Quadro4 380 XGL", "Quadro4 380 XGL"},
    {376, 0, "Quadro4 550 XGL", "Quadro4 550 XGL"},
    {392, 0, "Quadro4 580 XGL", "Quadro4 580 XGL"},
    {378, 0, "Quadro NVS", "Quadro NVS"},
    {394, 0, "Quadro NVS with AGP8X", "Quadro NVS with AGP8X"},
    {396, 0, "Quadro NVS 50 PCI", "Quadro NVS 50 PCI"},
    {357, 0, "NVIDIA Quadro NVS 285", "NVIDIA Quadro NVS 285"},
    {512, 0, "GeForce3", "GeForce3"},
    {513, 0, "GeForce3 Ti 200", "GeForce3 Ti 200"},
    {514, 0, "GeForce3 Ti 500", "GeForce3 Ti 500"},
    {515, 0, "Quadro DCC", "Quadro DCC"},
    {594, 0, "NV25", "NV25"},
    {595, 0, "GeForce4 Ti 4200", "GeForce4 Ti 4200"},
    {640, 0, "GeForce4 Ti 4800", "GeForce4 Ti 4800"},
    {641, 0, "GeForce4 Ti 4200 with AGP8X", "GeForce4 Ti 4200 with AGP8X"},
    {642, 0, "GeForce4 Ti 4800 SE", "GeForce4 Ti 4800 SE"},
    {592, 0, "GeForce4 Ti 4600", "GeForce4 Ti 4600"},
    {593, 0, "GeForce4 Ti 4400", "GeForce4 Ti 4400"},
    {600, 0, "Quadro4 900 XGL", "Quadro4 900 XGL"},
    {601, 0, "Quadro4 750 XGL", "Quadro4 750 XGL"},
    {603, 0, "Quadro4 700 XGL", "Quadro4 700 XGL"},
    {648, 0, "Quadro4 980 XGL", "Quadro4 980 XGL"},
    {649, 0, "Quadro4 780 XGL", "Quadro4 780 XGL"},
    {769, 3, "GeForce FX 5800 Ultra", "GeForce FX 5800 Ultra"},
    {770, 3, "GeForce FX 5800", "GeForce FX 5800"},
    {776, 3, "Quadro FX 2000", "Quadro FX 2000"},
    {777, 3, "Quadro FX 1000", "Quadro FX 1000"},
    {778, 3, "ICE FX 2000", "ICE FX 2000"},
    {785, 3, "GeForce FX 5600 Ultra", "GeForce FX 5600 Ultra"},
    {786, 1, "GeForce FX 5600", "GeForce FX 5600"},
    {787, 1, "NV31", "NV31"},
    {788, 1, "GeForce FX 5600SE", "GeForce FX 5600SE"},
    {801, 1, "GeForce FX 5200 Ultra", "GeForce FX 5200 Ultra"},
    {802, 1, "GeForce FX 5200", "GeForce FX 5200"},
    {803, 1, "GeForce FX 5200LE", "GeForce FX 5200LE"},
    {833, 3, "GeForce FX 5700 Ultra", "GeForce FX 5700 Ultra"},
    {834, 3, "GeForce FX 5700", "GeForce FX 5700"},
    {835, 1, "GeForce FX 5700LE", "GeForce FX 5700LE"},
    {836, 1, "GeForce FX 5700VE", "GeForce FX 5700VE"},
    {837, 3, "NV36", "NV36"},
    {839, 3, "GeForce FX Go5700", "GeForce FX Go5700"},
    {840, 3, "GeForce FX Go5700", "GeForce FX Go5700"},
    {841, 3, "NV36M Pro", "NV36M Pro"},
    {843, 3, "NV36MAP", "NV36MAP"},
    {847, 3, "NV36GL", "NV36GL"},
    {810, 3, "NV34GL", "NV34GL"},
    {815, 3, "NV34GL", "NV34GL"},
    {816, 3, "GeForce FX 5900 Ultra", "GeForce FX 5900 Ultra"},
    {817, 3, "GeForce FX 5900", "GeForce FX 5900"},
    {818, 3, "GeForce FX 5900XT", "GeForce FX 5900XT"},
    {819, 3, "GeForce FX 5950 Ultra", "GeForce FX 5950 Ultra"},
    {818, 3, "GeForce FX 5900ZT", "GeForce FX 5900ZT"},
    {811, 3, "Quadro FX 500", "Quadro FX 500"},
    {815, 3, "Quadro FX 700", "Quadro FX 700"},
    {809, 3, "NV34MAP", "NV34MAP"},
    {824, 3, "Quadro FX 3000", "Quadro FX 3000"},
    {372, 0, "GeForce4 440 Go", "GeForce4 440 Go"},
    {373, 0, "GeForce4 420 Go", "GeForce4 420 Go"},
    {374, 0, "GeForce4 420 Go 32M", "GeForce4 420 Go 32M"},
    {375, 0, "GeForce4 460 Go", "GeForce4 460 Go"},
    {377, 0, "GeForce4 440 Go 64M", "GeForce4 440 Go 64M"},
    {381, 0, "GeForce4 410 Go 16M", "GeForce4 410 Go 16M"},
    {389, 0, "GeForce4 MX 4000", "GeForce4 MX 4000"},
    {390, 0, "GeForce4 448 Go", "GeForce4 448 Go"},
    {391, 0, "GeForce4 488 Go", "GeForce4 488 Go"},
    {397, 0, "GeForce4 448 Go", "GeForce4 448 Go"},
    {646, 0, "GeForce4 4200 Go", "GeForce4 4200 Go"},
    {380, 0, "Quadro4 500 GoGL", "Quadro4 500 GoGL"},
    {652, 0, "Quadro4 700 GoGL", "Quadro4 700 GoGL"},
    {794, 1, "GeForce FX Go5600", "GeForce FX Go5600"},
    {795, 1, "GeForce FX Go5650", "GeForce FX Go5650"},
    {804, 1, "GeForce FX Go5200", "GeForce FX Go5200"},
    {805, 1, "GeForce FX Go5250", "GeForce FX Go5250"},
    {806, 1, "GeForce FX 5500", "GeForce FX 5500"},
    {807, 1, "GeForce FX 5100", "GeForce FX 5100"},
    {808, 1, "GeForce FX Go5200 32M/64M", "GeForce FX Go5200 32M/64M"},
    {812, 1, "GeForce FX Go53xx", "GeForce FX Go53xx"},
    {813, 1, "GeForce FX Go5100", "GeForce FX Go5100"},
    {796, 1, "Quadro FX Go700", "Quadro FX Go700"},
    {844, 1, "Quadro FX Go1000", "Quadro FX Go1000"},
    {846, 1, "Quadro FX 1100", "Quadro FX 1100"},
    {790, 3, "NV31M", "NV31M"},
    {791, 3, "NV31M Pro", "NV31M Pro"},
    {797, 3, "NV31GLM", "NV31GLM"},
    {798, 3, "NV31GLM Pro", "NV31GLM Pro"},
    {799, 3, "NV31GLM Pro", "NV31GLM Pro"},
    {334, 1, "NVIDIA Quadro FX 540", "NVIDIA Quadro FX 540"},
    {78, 3, "NVIDIA Quadro FX 4000", "NVIDIA Quadro FX 4000"},
    {204, 3, "NVIDIA Quadro FX Go1400", "NVIDIA Quadro FX Go1400"},
    {205, 3, "NVIDIA Quadro FX 1400", "NVIDIA Quadro FX 1400"},
    {206, 3, "NVIDIA Quadro FX 3450/4000 SDI", "NVIDIA Quadro FX 3450/4000 SDI"},
    {248, 3, "NVIDIA Quadro FX 3400/4400", "NVIDIA Quadro FX 3400/4400"},
    {250, 3, "NVIDIA GeForce PCX 5750", "NVIDIA GeForce PCX 5750"},
    {251, 3, "NVIDIA GeForce PCX 5900", "NVIDIA GeForce PCX 5900"},
    {252, 1, "NVIDIA GeForce PCX 5300", "NVIDIA GeForce PCX 5300"},
    {253, 3, "NVIDIA Quadro PCI-E Series", "NVIDIA Quadro PCI-E Series"},
    {254, 1, "NVIDIA Quadro FX 1300", "NVIDIA Quadro FX 1300"},
    {255, 3, "NVIDIA GeForce PCX 4300", "NVIDIA GeForce PCX 4300"},
    {240, 67, "NVIDIA GeForce 6800 Ultra", "NVIDIA GeForce 6800 Ultra"},
    {64, 67, "NVIDIA GeForce 6800 Ultra", "NVIDIA GeForce 6800 Ultra"},
    {528, 67, "NVIDIA GeForce 6800", "NVIDIA GeForce 6800"},
    {529, 67, "NVIDIA GeForce 6800", "NVIDIA GeForce 6800"},
    {530, 67, "NVIDIA GeForce 6800 LE", "NVIDIA GeForce 6800 LE"},
    {533, 67, "NVIDIA GeForce 6800 GT", "NVIDIA GeForce 6800 GT"},
    {65, 67, "NVIDIA GeForce 6800", "NVIDIA GeForce 6800"},
    {66, 67, "NVIDIA GeForce 6800 LE", "NVIDIA GeForce 6800 LE"},
    {67, 67, "NVIDIA NV40", "NVIDIA GeForce 6800 LE"},
    {69, 67, "NVIDIA GeForce 6800 GT", "NVIDIA GeForce 6800 GT"},
    {73, 67, "NVIDIA NV40GL", "NVIDIA GeForce 6800 LE"},
    {192, 67, "NVIDIA GeForce 6800 ", "NVIDIA GeForce 6800 "},
    {193, 67, "NVIDIA GeForce 6800 ", "NVIDIA GeForce 6800 "},
    {194, 67, "NVIDIA GeForce 6800 LE", "NVIDIA GeForce 6800 LE"},
    {320, 67, "NVIDIA GeForce 6600 GT", "NVIDIA GeForce 6600 GT"},
    {321, 67, "NVIDIA GeForce 6600", "NVIDIA GeForce 6600"},
    {322, 67, "NVIDIA GeForce 6600 LE", "NVIDIA GeForce 6600 LE"},
    {323, 67, "NVIDIA NV43", "NVIDIA NV43"},
    {325, 67, "NVIDIA GeForce 6610 XL", "NVIDIA GeForce 6610 XL"},
    {331, 67, "NVIDIA NV43", "NVIDIA NV43"},
    {332, 67, "NVIDIA NV43GL", "NVIDIA NV43GL"},
    {333, 67, "NVIDIA NV43GL", "NVIDIA NV43GL"},
    {335, 67, "NVIDIA GeForce 6200", "NVIDIA GeForce 6200"},
    {241, 67, "NVIDIA GeForce 6600 GT ", "NVIDIA GeForce 6600 GT "},
    {242, 67, "NVIDIA GeForce 6600 ", "NVIDIA GeForce 6600 "},
    {242, 67, "NVIDIA GeForce 6200 ", "NVIDIA GeForce 6600 "},
    {249, 67, "NVIDIA GeForce 6800 Series GPU", "NVIDIA GeForce 6800 Series GPU"},
    {201, 67, "NVIDIA GeForce Go 6800 Ultra", "NVIDIA GeForce Go 6800 Ultra"},
    {200, 67, "NVIDIA GeForce Go 6800", "NVIDIA GeForce Go 6800"},
    {324, 67, "NVIDIA GeForce Go 6600", "NVIDIA GeForce Go 6600"},
    {326, 67, "NVIDIA GeForce Go 6600 TE", "NVIDIA GeForce Go 6600 TE"},
    {327, 67, "NVIDIA GeForce Go 6200 TE", "NVIDIA GeForce Go 6200 TE"},
    {328, 67, "NVIDIA GeForce Go 6600", "NVIDIA GeForce Go 6600"},
    {329, 67, "NVIDIA GeForce Go 6200 TE", "NVIDIA GeForce Go 6200 TE"},
    {352, 67, "NVIDIA GeForce Go 6200", "NVIDIA GeForce Go 6200"},
    {353, 67, "NVIDIA GeForce 6200 TurboCache(TM)", "NVIDIA GeForce 6200 TurboCache(TM)"},
    {354, 67, "NVIDIA GeForce 6200 TurboCache(TM)", "NVIDIA GeForce 6200 TurboCache(TM)"},
    {355, 67, "NV44", "NV44"},
    {356, 67, "NVIDIA GeForce Go 6290", "NVIDIA GeForce Go 6200"},
    {358, 67, "NVIDIA GeForce Go 6400", "NVIDIA GeForce Go 6400"},
    {359, 67, "NVIDIA GeForce Go 6200", "NVIDIA GeForce Go 6200"},
    {360, 67, "NVIDIA GeForce Go 6400", "NVIDIA GeForce Go 6400"},
    {544, 67, "NV44", "NV44"},
    {545, 67, "GeForce 6200", "GeForce 6200"},
    {546, 67, "NV44", "NV44"},
    {552, 67, "NV44M", "NV44M"},
    {361, 67, "NV44M", "NV44M"},
    {362, 67, "NV44GLM", "NV44GLM"},
    {363, 67, "NV44GLM", "NV44GLM"},
    {364, 67, "NV44GLM", "NV44GLM"},
    {365, 67, "NV44GLM", "NV44GLM"},
    {366, 67, "NV44GL", "NV44GL"},
    {367, 67, "NV44GLM", "NV44GLM"},
    {248, 67, "NVIDIA Other", "NVIDIA Other"},
    {248, 67, "NVIDIA Other", "NVIDIA Other"},
    {249, 67, "NVIDIA Other", "NVIDIA Other"},
    {249, 67, "NVIDIA Other", "NVIDIA Other"},
    {288, 67, "NVIDIA Other", "NVIDIA Other"},
    {289, 67, "NVIDIA Other", "NVIDIA Other"},
    {290, 67, "NVIDIA Other", "NVIDIA Other"},
    {291, 67, "NVIDIA Other", "NVIDIA Other"},
    {292, 67, "NVIDIA Other", "NVIDIA Other"},
    {293, 67, "NVIDIA Other", "NVIDIA Other"},
    {294, 67, "NVIDIA Other", "NVIDIA Other"},
    {295, 67, "NVIDIA Other", "NVIDIA Other"},
    {296, 67, "NVIDIA Other", "NVIDIA Other"},
    {297, 67, "NVIDIA Other", "NVIDIA Other"},
    {298, 67, "NVIDIA Other", "NVIDIA Other"},
    {299, 67, "NVIDIA Other", "NVIDIA Other"},
    {300, 67, "NVIDIA Other", "NVIDIA Other"},
    {301, 67, "NVIDIA Other", "NVIDIA Other"},
    {302, 67, "NVIDIA Other", "NVIDIA Other"},
    {303, 67, "NVIDIA Other", "NVIDIA Other"},
    {144, 67, "NVIDIA Other", "NVIDIA Other"},
    {145, 67, "NVIDIA Other", "NVIDIA Other"},
    {146, 67, "NVIDIA Other", "NVIDIA Other"},
    {147, 67, "NVIDIA Other", "NVIDIA Other"},
    {148, 67, "NVIDIA Other", "NVIDIA Other"},
    {149, 67, "NVIDIA Other", "NVIDIA Other"},
    {150, 67, "NVIDIA Other", "NVIDIA Other"},
    {151, 67, "NVIDIA Other", "NVIDIA Other"},
    {152, 67, "NVIDIA Other", "NVIDIA Other"},
    {153, 67, "NVIDIA Other", "NVIDIA Other"},
    {156, 67, "NVIDIA Other", "NVIDIA Other"},
    {157, 67, "NVIDIA Other", "NVIDIA Other"},
    {158, 67, "NVIDIA Other", "NVIDIA Other"},
    {159, 67, "NVIDIA Other", "NVIDIA Other"},
    {400, 67, "NVIDIA Other", "NVIDIA Other"},
    {401, 67, "NVIDIA Other", "NVIDIA Other"},
    {402, 67, "NVIDIA Other", "NVIDIA Other"},
    {403, 67, "NVIDIA Other", "NVIDIA Other"},
    {404, 67, "NVIDIA Other", "NVIDIA Other"},
    {413, 67, "NVIDIA Other", "NVIDIA Other"},
    {414, 67, "NVIDIA Other", "NVIDIA Other"},
    {415, 67, "NVIDIA Other", "NVIDIA Other"},
    {656, 67, "NVIDIA Other", "NVIDIA Other"},
    {657, 67, "NVIDIA Other", "NVIDIA Other"},
    {658, 67, "NVIDIA Other", "NVIDIA Other"},
    {659, 67, "NVIDIA Other", "NVIDIA Other"},
    {660, 67, "NVIDIA Other", "NVIDIA Other"},
    {669, 67, "NVIDIA Other", "NVIDIA Other"},
    {670, 67, "NVIDIA Other", "NVIDIA Other"},
    {671, 67, "NVIDIA Other", "NVIDIA Other"},
    {912, 67, "NVIDIA Other", "NVIDIA Other"},
    {913, 67, "NVIDIA Other", "NVIDIA Other"},
    {914, 67, "NVIDIA Other", "NVIDIA Other"},
    {915, 67, "NVIDIA Other", "NVIDIA Other"},
    {916, 67, "NVIDIA Other", "NVIDIA Other"},
    {925, 67, "NVIDIA Other", "NVIDIA Other"},
    {926, 67, "NVIDIA Other", "NVIDIA Other"},
    {927, 67, "NVIDIA Other", "NVIDIA Other"},
    {464, 3, "NVIDIA Other", "NVIDIA Other"},
    {465, 3, "NVIDIA Other", "NVIDIA Other"},
    {466, 3, "NVIDIA Other", "NVIDIA Other"},
    {467, 3, "NVIDIA Other", "NVIDIA Other"},
    {468, 3, "NVIDIA Other", "NVIDIA Other"},
    {469, 3, "NVIDIA Other", "NVIDIA Other"},
    {470, 3, "NVIDIA Other", "NVIDIA Other"},
    {471, 3, "NVIDIA Other", "NVIDIA Other"},
    {472, 3, "NVIDIA Other", "NVIDIA Other"},
    {473, 3, "NVIDIA Other", "NVIDIA Other"},
    {474, 3, "NVIDIA Other", "NVIDIA Other"},
    {475, 3, "NVIDIA Other", "NVIDIA Other"},
    {476, 3, "NVIDIA Other", "NVIDIA Other"},
    {477, 3, "NVIDIA Other", "NVIDIA Other"},
    {478, 3, "NVIDIA Other", "NVIDIA Other"},
    {479, 3, "NVIDIA Other", "NVIDIA Other"},
    {576, 3, "NVIDIA Other", "NVIDIA Other"},
    {577, 3, "NVIDIA Other", "NVIDIA Other"},
    {578, 3, "NVIDIA Other", "NVIDIA Other"},
    {579, 3, "NVIDIA Other", "NVIDIA Other"},
    {580, 3, "NVIDIA Other", "NVIDIA Other"},
    {581, 3, "NVIDIA Other", "NVIDIA Other"},
    {582, 3, "NVIDIA Other", "NVIDIA Other"},
    {583, 3, "NVIDIA Other", "NVIDIA Other"},
    {584, 3, "NVIDIA Other", "NVIDIA Other"},
    {585, 3, "NVIDIA Other", "NVIDIA Other"},
    {586, 3, "NVIDIA Other", "NVIDIA Other"},
    {587, 3, "NVIDIA Other", "NVIDIA Other"},
    {588, 3, "NVIDIA Other", "NVIDIA Other"},
    {589, 3, "NVIDIA Other", "NVIDIA Other"},
    {590, 3, "NVIDIA Other", "NVIDIA Other"},
    {591, 3, "NVIDIA Other", "NVIDIA Other"},
    {-1, 67, "NVIDIA NEW", "NVIDIA NEW"},
    {-1, 67, "NVIDIA NEW", "NVIDIA NEW"},
};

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

unsigned char pc_extra_flag;

/* Sets the gamma ramp of the swap chain. */
void PCDeviceSetGammaRamp(const void *ramp) {
    d3d_device->SetGammaRamp(0, 1, ramp);
}

void PCBuildResolutionList(D3DDISPLAYMODE *modes, int count, D3DDISPLAYMODE *modes2, int count2) {
    int i;
    int mode[256];
    int n;
    int x;

    if (PcIsVistaOrLater()) {
        mode[0] = PCFindDisplayMode(modes, count, 800, 600, 0, 0);
    } else {
        mode[0] = PCFindDisplayMode(modes, count, 640, 480, 0, 0);
    }
    n = 1;
    while (1) {
        i = PCFindDisplayMode(modes, count, modes[mode[n - 1]].Width, modes[mode[n - 1]].Height + 1, 1, 0);
        if (i < 0) {
            i = PCFindDisplayMode(modes, count, modes[mode[n - 1]].Width + 1, 0, 0, 0);
        }
        if (i == -1) {
            break;
        }
        mode[n] = i;
        n++;
    }
    for (i = 0; i < n; i++) {
        x = mode[i];
        pc_mode_list[i] = &modes[x];
    }
    pc_mode_count = n;
}

int PCFindDisplayMode(D3DDISPLAYMODE *modes, int count, int width, int height, int exact_width, int exact_height) {
    int height_ok;
    int wok;
    int bestHz;
    int modeHeight;
    int best_width;
    int best_height;
    int mode_width;
    int i;
    int bestIs;
    int hz;

    bestHz = 10000;
    best_width = 10000;
    best_height = 10000;
    bestIs = -1;
    for (i = 0; i < count; i++) {
        mode_width = modes[i].Width;
        modeHeight = modes[i].Height;
        hz = modes[i].RefreshRate;
        wok = exact_width ? (mode_width == width) : (mode_width >= width);
        height_ok = exact_height ? (modeHeight == height) : (modeHeight >= height);
        if (wok && height_ok) {
            if (hz == 75 || (hz <= bestHz && bestHz != 75)) {
                if (mode_width < best_width || (mode_width == best_width && modeHeight <= best_height)) {
                    bestHz = hz;
                    best_width = mode_width;
                    best_height = modeHeight;
                    bestIs = i;
                }
            }
        }
    }
    return bestIs;
}

/* Reads the size, refresh rate and format of listed resolution i. */
void PCGetResolution(int i, int *width, int *height, int *mode_format, int *format, int *refresh) {
    *width = pc_mode_list[i]->Width;
    *height = pc_mode_list[i]->Height;
    *refresh = pc_mode_list[i]->RefreshRate;
    *format = pc_mode_list[i]->Format;
    *mode_format = pc_mode_format[i];
}

/* The same, through another function. */
void PCGetResolutionEx(int i, int *width, int *height, int *mode_format, int *format, int *refresh) {
    PCGetResolution(i, width, height, mode_format, format, refresh);
}

/* Zeroes the display (no device yet; the multisample, fill mode and request defaults). */
PCDISPLAY::PCDISPLAY(void) {
    int i;

    d3d = NULL;
    memset(&caps, 0, sizeof(caps));
    font = NULL;
    memset(&pp, 0, sizeof(pp));
    memset(&desktop_mode, 0, sizeof(desktop_mode));
    memset(unknown_1a0, 0, sizeof(unknown_1a0));
    back_buffer = NULL;
    depth_surface = NULL;
    unknown_1fc = NULL;
    unknown_200 = NULL;
    render_surface = NULL;
    render_texture = NULL;
    modes16 = NULL;
    modes17 = NULL;
    force_software = 0;
    force_ref = 0;
    requested_windowed = 1;
    pp.Windowed = 1;
    multisample_type = 0;
    multisample_quality = 0;
    requested_multisample = 0;
    fill_mode = 3;
    created = 1;
    unknown_004 = 0;
    multisample_index = 0;
    for (i = 0; i < 4; i++) {
        multisample_types[i] = 0;
    }
    multithreaded = 0;
}

PCDISPLAY::~PCDISPLAY(void) {
    Shutdown();
}

/* Frees the mode lists and releases the surfaces, the font, the device and Direct3D. */
void PCDISPLAY::Shutdown(void) {
    if (modes16 != NULL) {
        delete modes16;
        modes16 = NULL;
    }
    if (modes17 != NULL) {
        delete modes17;
        modes17 = NULL;
    }
    if (unknown_200 != NULL) {
        unknown_200->Release();
        unknown_200 = NULL;
    }
    if (unknown_1fc != NULL) {
        unknown_1fc->Release();
        unknown_1fc = NULL;
    }
    if (back_buffer != NULL) {
        back_buffer->Release();
        back_buffer = NULL;
    }
    if (depth_surface != NULL) {
        depth_surface->Release();
        depth_surface = NULL;
    }
    if (font != NULL) {
        font->Release();
        font = NULL;
    }
    d3dReleaseDevice();
    if (d3d != NULL) {
        d3d->Release();
        d3d = NULL;
    }
}

/* Sets whether the display is requested windowed. */
void PCDISPLAY::SetRequestedWindowed(int windowed) {
    requested_windowed = windowed;
}

/* Sets the requested size and refresh rate. */
void PCDISPLAY::SetRequestedMode(int width, int height, int refresh) {
    requested_width = width;
    requested_height = height;
    requested_refresh = refresh;
}

/* Selects the multisample type by index (an out of range index selects none). */
void PCDISPLAY::SetMultisample(int index) {
    if (index >= 4) {
        index = 0;
    }
    multisample_type = multisample_types[index];
    requested_multisample = index;
}

void PCDISPLAY::CreateOrResetDevice(void) {
    int ks;
    int hr;
    int i;
    D3DDISPLAYMODE *mode;
    RECT rect;
    DWORD a;
    DWORD flags;
    int oks;
    D3DCAPS9 hwcaps;
    int devtype;

    oks = 1;
    d3d->GetDeviceCaps(0, D3DDEVTYPE_HAL, &hwcaps);
    pp.hDeviceWindow = pc_hwnd;
    pp.Windowed = requested_windowed;
    pp.EnableAutoDepthStencil = 1;
    pp.Flags = 0;
    pp.SwapEffect = 1;
    pp.BackBufferCount = 1;
    pp.PresentationInterval = 1;
    multisample_index = requested_multisample;
    pp.MultiSampleType = multisample_type;
    pp.MultiSampleQuality = multisample_quality;
    if (pp.Windowed) {
        rect.left = 0;
        rect.right = requested_width;
        rect.bottom = requested_height;
        rect.top = 0;
        AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, 0);
        rect.right -= rect.left;
        rect.left = 0;
        rect.bottom -= rect.top;
        rect.top = 0;
        MoveWindow(pc_hwnd, rect.left, rect.top, rect.right, rect.bottom, 1);
        pp.BackBufferFormat = 0;
        pp.BackBufferWidth = 0;
        pp.BackBufferHeight = 0;
        pp.FullScreen_RefreshRate = 0;
    } else if (PCDeviceIsAbsent()) {
        pp.BackBufferFormat = desktop_mode.Format;
        pp.BackBufferWidth = requested_width;
        pp.BackBufferHeight = requested_height;
        pp.FullScreen_RefreshRate = requested_refresh;
    } else {
        mode = FindRefreshRate(requested_width, requested_height);
        pp.BackBufferFormat = mode->Format;
        pp.BackBufferWidth = mode->Width;
        pp.BackBufferHeight = mode->Height;
        pp.FullScreen_RefreshRate = mode->RefreshRate;
        if (requested_refresh != 0) {
            pp.FullScreen_RefreshRate = requested_refresh;
        }
    }
    pp.AutoDepthStencilFormat = D3DFMT_D24S8;
    flags = 0;
    if (pc_display.multithreaded) {
        flags |= D3DCREATE_MULTITHREADED;
    }
    if (force_software) {
        flags |= D3DCREATE_SOFTWARE_VERTEXPROCESSING;
    } else if (hwcaps.VertexShaderVersion >= 0xfffe0101) {
        flags |= D3DCREATE_HARDWARE_VERTEXPROCESSING;
    } else if (hwcaps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT) {
        flags |= D3DCREATE_MIXED_VERTEXPROCESSING;
    } else {
        flags |= D3DCREATE_SOFTWARE_VERTEXPROCESSING;
    }
    devtype = D3DDEVTYPE_HAL;
    if (force_ref) {
        devtype = D3DDEVTYPE_REF;
    }
    a = 0;
    if (unknown_004 == 0) {
        for (i = 0; i < 4; i++) {
            if (pp.Windowed == 0) {
                oks = 1;
                if (d3d->CheckDeviceMultiSampleType(a, devtype, pp.BackBufferFormat, pp.Windowed, pc_multisample_table[i], NULL) < 0) {
                    oks = 0;
                } else if (d3d->CheckDeviceMultiSampleType(a, devtype, pp.AutoDepthStencilFormat, pp.Windowed, pc_multisample_table[i],
                                                           NULL) < 0) {
                    oks = 0;
                }
            } else {
                oks = 0;
            }
            if (oks) {
                multisample_types[i] = pc_multisample_table[i];
            } else {
                multisample_types[i] = 0;
            }
        }
        multisample_type = pc_multisample_table[multisample_index];
        pp.MultiSampleType = pc_multisample_table[multisample_index];
        unknown_004 = 1;
    }
    if (pp.MultiSampleType) {
        if (pp.Windowed == 0 && created) {
            oks = 1;
            if (d3d->CheckDeviceMultiSampleType(a, devtype, pp.BackBufferFormat, pp.Windowed, pp.MultiSampleType, NULL) < 0) {
                oks = 0;
            } else if (d3d->CheckDeviceMultiSampleType(a, devtype, pp.AutoDepthStencilFormat, pp.Windowed, pp.MultiSampleType, NULL) < 0) {
                oks = 0;
            }
        } else {
            oks = 0;
        }
        if (!oks) {
            pp.MultiSampleType = 0;
            multisample_type = 0;
            multisample_index = 0;
            requested_multisample = 0;
        }
    }
    if (PCDeviceIsAbsent()) {
        d3dCreateDevice(d3d, a, devtype, pp.hDeviceWindow, flags, &pp);
        if (PCDeviceIsAbsent()) {
            pp.BackBufferWidth = 640;
            pp.BackBufferHeight = 480;
            pp.FullScreen_RefreshRate = 60;
            d3dCreateDevice(d3d, a, devtype, pp.hDeviceWindow, flags, &pp);
            if (PCDeviceIsAbsent()) {
                switch (d3d_result) {
                    case 0x88760868:
                        PCGraphicsFatalDiagnostic(&PCNativeWarningDebugState, "Lost d3d device. Application will now exit");
                        break;
                    case 0x8876086a:
                        PCGraphicsFatalDiagnostic(&PCNativeWarningDebugState, "d3d device unavailable. Application will now exit");
                        break;
                    case 0x8876017c:
                        PCGraphicsFatalDiagnostic(&PCNativeWarningDebugState, "Out of Video Memory. Application will now exit");
                        break;
                    default:
                        PCGraphicsFatalDiagnostic(&PCNativeWarningDebugState,
                                                  "Failed to create d3d device. Application will now exit.\nError = 0x%x", d3d_result);
                        break;
                }
            }
            pc_display.pp.BackBufferWidth = 640;
            pc_display.pp.BackBufferHeight = 480;
            pc_config_table[0] = 640;
            pc_config_table[1] = 480;
            pc_config_table[2] = 60;
        }
        nurndr_pixel_width = pc_display.pp.BackBufferWidth;
        nurndr_pixel_height = pc_display.pp.BackBufferHeight;
        PS2_VCNTR_X = nurndr_pixel_width / 2;
        PS2_VCNTR_Y = nurndr_pixel_height / 2;
        CreateDefaultTargets();
    } else if (pc_app_active) {
        hr = PCDeviceTestCooperativeLevel();
        if (hr < 0) {
            switch (hr) {
                case 0x88760868:
                    break;
                case 0x88760869:
                    PCReleaseRenderResources();
                    d3dReset(&pp);
                    PCRecreateRenderResources();
                    break;
                case 0x88760827:
                    NuPCEmptyFolded("Internal driver error. Application will now shut down. Please restart");
                    SendMessageA(pc_hwnd, WM_CLOSE, 0, 0);
                    break;
                default:
                    NuPCEmptyFolded("Unknown Error. Aplication will now shut down. Please restart");
                    SendMessageA(pc_hwnd, WM_CLOSE, 0, 0);
                    break;
            }
        } else {
            PCReleaseRenderResources();
            d3dReset(&pp);
            nurndr_pixel_width = pc_display.pp.BackBufferWidth;
            nurndr_pixel_height = pc_display.pp.BackBufferHeight;
            PS2_VCNTR_X = nurndr_pixel_width / 2;
            PS2_VCNTR_Y = nurndr_pixel_height / 2;
            PCRecreateRenderResources();
        }
    } else {
        ReleaseDefaultTargets();
        CreateDefaultTargets();
    }
    d3dGetDeviceCaps(&caps);
    ReleaseDefaultPoolResources();
    d3dSetRenderTarget(0, GetBackBuffer());
    d3dClear(0, NULL, D3DCLEAR_TARGET, 0, 1.0f, 0);
    d3dPresent(NULL, NULL, NULL, NULL);
    DetectFeatureSupport();
    for (ks = 0; ks < 8; ks++) {
        d3dSetSamplerState(ks, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        d3dSetSamplerState(ks, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        d3dSetSamplerState(ks, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
    }
    d3dSetRenderState(D3DRS_FILLMODE, fill_mode);
    if (shader_model == 0) {
        d3dSetSoftwareVertexProcessing(0);
    }
}

/* Probes which render target and texture formats the device supports and turns off the
 * features (depth textures, the extra float targets) it can't do. */
void PCDISPLAY::DetectFeatureSupport(void) {
    if (PCDeviceCheckFormat(D3DFMT_D24S8, D3DRTYPE_TEXTURE, D3DUSAGE_DEPTHSTENCIL) < 0) {
        pc_depth_texture_supported = 0;
        pc_depth_texture_enabled = 0;
        pc_extra_targets_supported = 0;
        pc_extra_targets_enabled = 0;
        pc_shadow_map_supported = 0;
        pc_shadow_map_enabled = 0;
        pc_feature_3513e3c = 0;
        pc_feature_3513dd0 = 0;
    } else {
        if (PCDeviceCheckFormat(D3DFMT_A16B16G16R16F, D3DRTYPE_TEXTURE, D3DUSAGE_RENDERTARGET) < 0 ||
            PCDeviceCheckFormat(D3DFMT_A16B16G16R16F, D3DRTYPE_TEXTURE, D3DUSAGE_QUERY_FILTER) < 0 ||
            PCDeviceCheckFormat(D3DFMT_A16B16G16R16F, D3DRTYPE_TEXTURE, D3DUSAGE_QUERY_POSTPIXELSHADER_BLENDING) < 0) {
            pc_extra_targets_supported = 0;
            pc_extra_targets_enabled = 0;
        }
        if (PCDeviceCheckFormat(D3DFMT_G16R16F, D3DRTYPE_TEXTURE, D3DUSAGE_RENDERTARGET) < 0) {
            pc_extra_targets_supported = 0;
            pc_extra_targets_enabled = 0;
        }
    }
}

/* Creates Direct3D, then reads the device caps. */
void PCDISPLAY::InitializeFactory(void) {
    d3d = Direct3DCreate9(32);
    if (d3d == NULL) {
        PCGraphicsFatalDiagnostic(&PCNativeWarningDebugState, "Failed to initialize DirectX");
    }
    GetDeviceCaps();
}

/* Lists the display modes (formats 0x16 and 0x17), builds the resolution list, sets the
 * video mode and the base render states, and creates the debug font. */
void PCDISPLAY::InitializeAdapter(void) {
    int i;
    int j;

    d3d->GetAdapterDisplayMode(0, &desktop_mode);
    mode_count16 = pc_display.d3d->GetAdapterModeCount(0, D3DFMT_X8R8G8B8);
    mode_count17 = pc_display.d3d->GetAdapterModeCount(0, 0x17);
    modes16 = new D3DDISPLAYMODE[mode_count16];
    modes17 = new D3DDISPLAYMODE[mode_count17];
    for (i = 0; i < (int)mode_count16; i++) {
        d3d->EnumAdapterModes(0, D3DFMT_X8R8G8B8, i, &modes16[i]);
    }
    for (j = 0; j < (int)mode_count17; j++) {
        d3d->EnumAdapterModes(0, 0x17, j, &modes17[j]);
    }
    PCBuildResolutionList(modes16, mode_count16, modes17, mode_count17);
    PCSetVideoMode(requested_width, requested_height, 0, requested_windowed);
    d3dSetRenderState(D3DRS_ZENABLE, 1);
    d3dSetRenderState(D3DRS_LIGHTING, 0);
    d3dxCreateFont(14, 0, 0, 0, 0, 0, 0, 0, 0, "Arial", (void **)&font);
}

/* Releases the back buffer and depth surfaces and fetches them again from the device. */
void PCDISPLAY::ReleaseDefaultPoolResources(void) {
    if (back_buffer != NULL) {
        back_buffer->Release();
        back_buffer = NULL;
    }
    if (depth_surface != NULL) {
        depth_surface->Release();
        depth_surface = NULL;
    }
    if (unknown_200 != NULL) {
        unknown_200->Release();
        unknown_200 = NULL;
    }
    if (unknown_1fc != NULL) {
        unknown_1fc->Release();
        unknown_1fc = NULL;
    }
    d3dGetBackBuffer(0, 0, 0, &back_buffer);
    d3dGetDepthStencilSurface(&depth_surface);
}

/* Finds the highest refresh rate below 76 Hz the modes offer for a size (format 0x16, else
 * 0x17); the result is in pc_found_mode. Reports an error and returns NULL when there is none. */
D3DDISPLAYMODE *PCDISPLAY::FindRefreshRate(int width, int height) {
    int w;
    int h;
    UINT i;

    pc_found_mode.Width = width;
    pc_found_mode.Height = height;
    pc_found_mode.Format = D3DFMT_X8R8G8B8;
    pc_found_mode.RefreshRate = 0;
    w = width;
    h = height;
    for (i = 0; i < mode_count16; i++) {
        if (modes16[i].Width == w && modes16[i].Height == h && modes16[i].Format == D3DFMT_X8R8G8B8 &&
            pc_found_mode.RefreshRate < modes16[i].RefreshRate && modes16[i].RefreshRate < 76) {
            pc_found_mode.RefreshRate = modes16[i].RefreshRate;
        }
    }
    if (pc_found_mode.RefreshRate != 0) {
        return &pc_found_mode;
    }
    pc_found_mode.Format = 0x17;
    pc_found_mode.RefreshRate = 0;
    for (i = 0; i < mode_count17; i++) {
        if (modes17[i].Width == w && modes17[i].Height == h && modes17[i].Format == 0x17 &&
            pc_found_mode.RefreshRate < modes17[i].RefreshRate && modes17[i].RefreshRate < 76) {
            pc_found_mode.RefreshRate = modes17[i].RefreshRate;
        }
    }
    if (pc_found_mode.RefreshRate != 0) {
        return &pc_found_mode;
    }
    NuPCEmptyFolded("failed to find suitable refresh rate for current resolution");
    return NULL;
}

/* Lists the refresh rates (up to 95 Hz) the modes of that size offer; returns how many. */
int PCDISPLAY::GetRefreshRates(int width, int height, int *rates) {
    int n;
    UINT i;

    n = 0;
    for (i = 0; i < mode_count16; i++) {
        if (modes16[i].Width == width && modes16[i].Height == height && modes16[i].Format == D3DFMT_X8R8G8B8 &&
            modes16[i].RefreshRate <= 95) {
            rates[n] = modes16[i].RefreshRate;
            n++;
        }
    }
    return n;
}

/* The present parameters' full screen refresh rate. */
int PCDISPLAY::GetField188(void) {
    return pp.FullScreen_RefreshRate;
}

/* The back buffer, or the render texture's surface when the display isn't created. */
IDirect3DSurface9 *PCDISPLAY::GetBackBuffer(void) {
    if (IsCreated()) {
        return back_buffer;
    }
    return render_surface;
}

/* The back-buffer sized render target, unless the device is being created. */
IDirect3DTexture9 *PCDISPLAY::GetRenderTexture(void) {
    if (IsCreated()) {
        return NULL;
    }
    return render_texture;
}

/* Without a created display, makes the back-buffer sized render texture and its surface. */
void PCDISPLAY::CreateDefaultTargets(void) {
    if (!IsCreated()) {
        d3dCreateTexture(pp.BackBufferWidth, pp.BackBufferHeight, 1, D3DUSAGE_RENDERTARGET, pp.BackBufferFormat, D3DPOOL_DEFAULT,
                         (void **)&render_texture);
        if (render_texture != NULL) {
            render_texture->GetSurfaceLevel(0, &pc_display.render_surface);
        }
    }
}

void PCDISPLAY::ReleaseDefaultTargets(void) {
    if (render_surface != NULL) {
        render_surface->Release();
        render_surface = NULL;
    }
    if (render_texture != NULL) {
        render_texture->Release();
        render_texture = NULL;
    }
}

void PCDISPLAY::SetCreated(int value) {
    created = value;
}

int PCDISPLAY::IsCreated(void) {
    if (created == 0) {
        return 0;
    }
    return 1;
}

/* Selects a multisample type by index when the display is created. */
int PCDISPLAY::SetMultisampleChecked(int index) {
    if (index >= 4 || created == 0) {
        return 0;
    }
    SetMultisample(index);
    return 1;
}

/* Whether the multisample type of that index is supported (none always is). */
int PCDISPLAY::SupportsMultisample(int index) {
    if (index >= 4 || created == 0) {
        return 0;
    }
    if (index == 0) {
        return 1;
    }
    return multisample_types[index] != 0;
}

/* Reads the HAL device caps from Direct3D. */
void PCDISPLAY::GetDeviceCaps(void) {
    d3d->GetDeviceCaps(0, D3DDEVTYPE_HAL, &caps);
}

/* Restarts the frame timing. */
void PCDISPLAY::ResetFrameTimer(void) {
    LARGE_INTEGER counter;

    timer_234 = 0.0f;
    timer_23c = 0;
    timer_238 = 0.5f;
    timer_244 = 0.0f;
    frame_time = 0.0f;
    frame_rate = 0.0f;
    QueryPerformanceFrequency(&timer_frequency);
    QueryPerformanceCounter(&counter);
    timer_240 = (double)counter.QuadPart / timer_frequency.QuadPart;
    timer_230 = timer_240;
    timer_now = 1.0f / 60.0f;
    timer_delta = 1.0f / 60.0f;
    timer_fps = 1.0f;
    QueryPerformanceCounter(&timer_last);
    timer_244 = (double)counter.QuadPart / timer_frequency.QuadPart;
    UpdateFrameTimer();
}

void PCDISPLAY::UpdateFrameTimer(void) {
    float spt;
    LARGE_INTEGER delta;
    LARGE_INTEGER now;
    LARGE_INTEGER freq;

    QueryPerformanceFrequency(&freq);
    spt = 1.0f / freq.QuadPart;
    QueryPerformanceCounter(&now);
    delta.QuadPart = now.QuadPart - timer_last.QuadPart;
    timer_last = now;
    timer_now = now.QuadPart * spt;
    timer_delta = delta.QuadPart * spt;
    pc_frame_counter++;
    if (timer_now - pc_frame_time > 1.0f) {
        timer_fps = pc_frame_counter / (timer_now - pc_frame_time);
        pc_frame_time = timer_now;
        pc_frame_counter = 0;
    }
    frame_time = timer_delta;
    frame_rate = timer_fps;
}

/* Sets the quality level (also in the config table) and the two values taken from the
 * tables for it. */
void PCSetQualityLevel(int level) {
    int index;

    pc_quality_level = level;
    PCSetConfigValue(9, level);
    index = 11 - (level - 15);
    pc_quality_float = (float)pc_quality_table_a[index];
    pc_quality_value = pc_quality_table_b[index];
}

int PCGetQualityLevel(void) {
    return pc_quality_level;
}

void PCSetQualityLevelWrapper(int level) {
    PCSetQualityLevel(level);
}

int PCGetQualityLevelWrapper(void) {
    return PCGetQualityLevel();
}

/* Creates the shadow map render texture (back buffer sized) and its surface. */
void PCCreateShadowMap(void) {
    d3dCreateTexture(pc_display.pp.BackBufferWidth, pc_display.pp.BackBufferHeight, 1, D3DUSAGE_RENDERTARGET,
                     pc_display.pp.BackBufferFormat, D3DPOOL_DEFAULT, (void **)&shadow_texture);
    if (shadow_texture != NULL) {
        shadow_texture->GetSurfaceLevel(0, &shadow_surface);
    }
}

/* Sets (or clears) the second render target to the shadow surface. */
void PCSetShadowTarget(unsigned char shadow, unsigned char force) {
    if (NuRndrFxItemsDisabled()) {
        NuPCEmptyFolded("shadow map casting on reflective geoms");
    } else if (force) {
        d3dSetRenderTarget(1, shadow_surface);
    } else if (shadow) {
        if (pc_shadow_map_enabled) {
            d3dSetRenderTarget(1, shadow_surface);
        } else {
            d3dSetRenderTarget(1, NULL);
        }
    } else {
        d3dSetRenderTarget(1, NULL);
    }
}

/* Releases the shadow map targets. */
void PCReleaseShadowMap(void) {
    PCSetShadowTarget(0, 0);
    if (shadow_surface != NULL) {
        shadow_surface->Release();
        shadow_surface = NULL;
    }
    if (shadow_unknown_314 != NULL) {
        shadow_unknown_314->Release();
        shadow_unknown_314 = NULL;
    }
    if (shadow_unknown_318 != NULL) {
        shadow_unknown_318->Release();
        shadow_unknown_318 = NULL;
    }
    if (shadow_texture != NULL) {
        shadow_texture->Release();
        shadow_texture = NULL;
    }
    if (shadow_unknown_7a8 != NULL) {
        shadow_unknown_7a8->Release();
        shadow_unknown_7a8 = NULL;
    }
    if (shadow_unknown_7ac != NULL) {
        shadow_unknown_7ac->Release();
        shadow_unknown_7ac = NULL;
    }
}

/* Creates the offscreen render targets (full, quarter and half size), the quad vertex
 * buffer and the three textures loaded from the PC folder. */
int PCCreateOffscreenTargets(void) {
    if (pc_extra_targets_supported) {
        PCCreateExtraTargets();
    }
    if (pc_feature_3513e1c) {
        NuPCEmptyFolded(0);
    }
    if (pc_shadow_map_supported) {
        d3dCreateTexture(pc_display.pp.BackBufferWidth, pc_display.pp.BackBufferHeight, 1, D3DUSAGE_RENDERTARGET,
                         pc_display.pp.BackBufferFormat, D3DPOOL_DEFAULT, (void **)&pc_target_full_texture);
        pc_target_full_texture->GetSurfaceLevel(0, &pc_target_full_surface);
    }
    if (pc_shadow_map_supported) {
        PCReleaseShadowMap();
        PCCreateShadowMap();
    }
    PCStencilBuffers(0);
    if (pc_feature_3513e1c) {
        NuPCEmptyFolded(1);
    }
    d3dCreateTexture(pc_display.pp.BackBufferWidth >> 2, pc_display.pp.BackBufferHeight >> 2, 1, D3DUSAGE_RENDERTARGET,
                     pc_display.pp.BackBufferFormat, D3DPOOL_DEFAULT, (void **)&pc_target_quarter_texture);
    pc_target_quarter_texture->GetSurfaceLevel(0, &pc_target_quarter_surface);
    d3dCreateTexture(pc_display.pp.BackBufferWidth >> 1, pc_display.pp.BackBufferHeight >> 1, 1, D3DUSAGE_RENDERTARGET,
                     pc_display.pp.BackBufferFormat, D3DPOOL_DEFAULT, (void **)&pc_target_half_texture);
    pc_target_half_texture->GetSurfaceLevel(0, &pc_target_half_surface);
    d3dCreateVertexBuffer(0x5dc0, D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY, 0, D3DPOOL_DEFAULT, (void **)&pc_offscreen_vb);
    if (pc_extra_targets_supported) {
        PCCreateExtraTargetChain();
    }
    PCStencilBuffers(1);
    d3dCreateTextureFromFile("PC\\shadow_atten_map.dds", (void **)&pc_shadow_atten_texture);
    d3dCreateTextureFromFile("PC\\debrisglass.dds", (void **)&pc_debris_glass_texture);
    d3dCreateTextureFromFile("PC\\white.bmp", (void **)&pc_white_texture);
    return 1;
}

/* Releases the offscreen targets and textures. */
int PCReleaseOffscreenTargets(void) {
    if (pc_target_full_surface != NULL) {
        pc_target_full_surface->Release();
        pc_target_full_surface = NULL;
    }
    if (pc_target_full_texture != NULL) {
        pc_target_full_texture->Release();
        pc_target_full_texture = NULL;
    }
    if (pc_debris_glass_texture != NULL) {
        pc_debris_glass_texture->Release();
        pc_debris_glass_texture = NULL;
    }
    if (pc_offscreen_vb != NULL) {
        pc_offscreen_vb->Release();
        pc_offscreen_vb = NULL;
    }
    if (pc_offscreen_768 != NULL) {
        pc_offscreen_768->Release();
        pc_offscreen_768 = NULL;
    }
    if (pc_shadow_atten_texture != NULL) {
        pc_shadow_atten_texture->Release();
        pc_shadow_atten_texture = NULL;
    }
    if (pc_white_texture != NULL) {
        pc_white_texture->Release();
        pc_white_texture = NULL;
    }
    if (pc_target_quarter_surface != NULL) {
        pc_target_quarter_surface->Release();
        pc_target_quarter_surface = NULL;
    }
    if (pc_target_quarter_texture != NULL) {
        pc_target_quarter_texture->Release();
        pc_target_quarter_texture = NULL;
    }
    if (pc_target_half_surface != NULL) {
        pc_target_half_surface->Release();
        pc_target_half_surface = NULL;
    }
    if (pc_target_half_texture != NULL) {
        pc_target_half_texture->Release();
        pc_target_half_texture = NULL;
    }
    if (pc_shadow_map_supported) {
        PCReleaseShadowMap();
    }
    PCReleaseExtraTargets();
    NuPCEmptyFolded();
    PCReleaseStencilBuffers();
    return 1;
}

/* Releases the effect pool. */
int PCReleaseEffectPool(void) {
    if (pc_effect_pool != NULL) {
        pc_effect_pool->Release();
        pc_effect_pool = NULL;
    }
    return 1;
}

/* Tells every effect (but slot 9) the device was lost. */
void PCEffectsOnLostDevice(void) {
    int i;

    for (i = 0; i < 10; i++) {
        if (i != 9) {
            pc_effects[i].OnLostDevice();
        }
    }
}

/* Tells every effect (but slot 9) the device was reset. */
void PCEffectsOnResetDevice(void) {
    int i;

    for (i = 0; i < 10; i++) {
        if (i != 9) {
            pc_effects[i].OnResetDevice();
        }
    }
}

/* The effects (slot = type): the first has a name ("faceon"), the extra three need shader
 * model 2. Then the offscreen targets. */
int PCCreateEffects(void) {
    D3DXCreateEffectPool((void **)&pc_effect_pool);
    PCEFFECTINFO faceon = {"faceon", 2};

    pc_effects[2].Create(NULL, 0, 2, pc_effect_pool, &faceon);
    pc_effects[1].Create(pc_effect_1_data, 0xeb0, 1, pc_effect_pool, NULL);
    pc_effects[3].Create(pc_effect_3_data, 0xedc, 3, pc_effect_pool, NULL);
    pc_effects[8].Create(pc_effect_8_data, 0x6c8, 8, pc_effect_pool, NULL);
    if (shader_model >= 2) {
        pc_effects[4].Create(pc_effect_4_data, 0x22a4, 4, pc_effect_pool, NULL);
        pc_effects[5].Create(pc_effect_5_data, 0xb64, 5, pc_effect_pool, NULL);
        pc_effects[6].Create(pc_effect_6_data, 0xaf4, 6, pc_effect_pool, NULL);
    }
    PCUnknown558090(&pc_unknown_351a510);
    PCUnknown558510();
    PCCreateOffscreenTargets();
    NuPCEmptyFolded();
    return 1;
}

/* Ends the item's effect. */
int PCEffectEnd(NURNDRITEM *item, void *arg, void *unused) {
    if (item->effect) {
        return pc_effects[item->effect].End(item, arg);
    }
    return 2;
}

/* Begins the item's effect. */
int PCEffectBegin(NURNDRITEM *item, void *arg, void *unused) {
    if (item->effect) {
        return pc_effects[item->effect].Begin(item, arg);
    }
    return 2;
}

/* Picks the effect slot for an item: 2 for type 4, 9 for a material with fx 0x9d, else 0. */
int PCSelectEffect(NURNDRITEM *item) {
    NUMTL *mtl;

    if (item->type == 4) {
        return 2;
    }
    if (nurndr_forced_mtl) {
        mtl = nurndr_forced_mtl;
    } else if (nurndr_forced_mtl_table && item->unknown_20->mtl->special_id) {
        if (nurndr_forced_mtl_table[item->unknown_20->mtl->special_id]) {
            mtl = nurndr_forced_mtl_table[item->unknown_20->mtl->special_id];
        } else {
            mtl = item->unknown_20->mtl;
        }
    } else if (item->unknown_20) {
        mtl = item->unknown_20->mtl;
    } else {
        mtl = item->unknown_24->mtl;
    }
    if (mtl->fxid == 0x9d) {
        return 9;
    }
    return 0;
}

int PCDetectGpuVendor(void) {
    UINT adapter;
    D3DADAPTER_IDENTIFIER9 adapterId;
    int hr;
    int k;
    PCGPURECORD *record;

    record = NULL;
    hr = 0;
    pc_gpu_detected = 1;
    pc_adapter_count = pc_display.d3d->GetAdapterCount();
    if (pc_adapter_count > 0) {
        adapter = 0;
        hr = pc_display.d3d->GetAdapterIdentifier(adapter, 0, &adapterId);
        if (hr >= 0) {
            pc_vendor_id = adapterId.VendorId;
            pc_device_id = adapterId.DeviceId;
            if (pc_vendor_id == 0x10de && pc_device_id != 0xffffffff) {
                k = 0;
                while (pc_gpu_table[k].device_id != 0xffffffff && !record) {
                    if (pc_gpu_table[k].device_id == pc_device_id) {
                        record = &pc_gpu_table[k];
                    }
                    k++;
                }
                if (!record) {
                    record = &pc_gpu_table[268];
                }
            }
        }
    }
    pc_gpu_record = record;
    return hr;
}

PCGPURECORD *PCGetGpuRecord(void) {
    if (!pc_gpu_detected) {
        PCDetectGpuVendor();
    }
    return pc_gpu_record;
}

UINT PCGetAdapterVendorId(void) {
    if (!pc_gpu_detected) {
        PCDetectGpuVendor();
    }
    return pc_vendor_id;
}

UINT PCGetAdapterDeviceId(void) {
    if (!pc_gpu_detected) {
        PCDetectGpuVendor();
    }
    return pc_device_id;
}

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
