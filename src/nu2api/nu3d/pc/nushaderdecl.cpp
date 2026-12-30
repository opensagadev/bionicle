// from matohero src/nu2api/nu3d/pc/nushaderdecl.cpp
#include "nu2api/nucore/nutypes.h"
#include "nu2api/nuwin32/d3dCalls.h"
extern "C" {
#include "nu2api/nu3d/numtl.h"
}

/* The vertex declarations the shaders use, one per combination of the vertex's parts (its
 * normal, tangent, binormal, colours, UV sets, skinning weights and second position) that a
 * material's shader flags select; made when first asked for. */

#define D3DDECLTYPE_UBYTE4 5
#define D3DDECLTYPE_UBYTE4N 8

/* [unlit][normal][tangent][binormal][colour0][colour1][uvsets][weights][indices][position2] */
void *pc_vertex_declarations_by_flags[2][3][3][3][2][2][5][3][3][2];

/* Fills one element of a vertex declaration (name ours). */
static __inline void SetElement(D3DVERTEXELEMENT9 *Element, int Stream, int Offset, int Type, int Usage, int UsageIndex) {
    Element->Stream = Stream;
    Element->Offset = Offset;
    Element->Type = Type;
    Element->Method = 0;
    Element->Usage = Usage;
    Element->UsageIndex = UsageIndex;
}

/* The declaration for a material's shader flags. */
extern "C" void *NuPCShaderLookup(unsigned int flags) {
    int unlit = ~flags & 1;
    int normal;
    int tangent;
    int binormal;
    int colour0;
    int colour1;
    int uvsets;
    int weights;
    int indices;
    int position2;
    void **slot;
    int n;
    i16 offset;
    int i;
    D3DVERTEXELEMENT9 el[20];

    normal = ((flags & 8) || (flags & 0x880000)) ? 2 : (flags >> 2) & 1;
    tangent = ((flags & 0x20) || (flags & 0x1000000)) ? 2 : (flags >> 4) & 1;
    binormal = (flags & 0x80) ? 2 : (flags >> 6) & 1;
    colour0 = (flags >> 8) & 1;
    colour1 = (flags & 0x600) != 0;
    uvsets = (flags >> 11) & 7;
    weights = (flags & 0x8000) ? 2 : (flags >> 14) & 1;
    indices = (flags & 0x20000) ? 2 : (flags >> 16) & 1;
    position2 = (flags >> 22) & 1;
    slot = &pc_vertex_declarations_by_flags[unlit][normal][tangent][binormal][colour0][colour1][uvsets][weights][indices][position2];
    if (*slot == NULL) {
        SetElement(&el[0], 0, 0, D3DDECLTYPE_FLOAT3, D3DDECLUSAGE_POSITION, 0);
        n = 1;
        offset = 12;
        switch (normal) {
            case 1:
                SetElement(&el[n], 0, offset, D3DDECLTYPE_FLOAT3, D3DDECLUSAGE_NORMAL, 0);
                n++;
                offset += 12;
                break;
            case 2:
                SetElement(&el[n], 0, offset, D3DDECLTYPE_UBYTE4N, D3DDECLUSAGE_NORMAL, 0);
                n++;
                offset += 4;
                break;
        }
        switch (tangent) {
            case 1:
                SetElement(&el[n], 0, offset, D3DDECLTYPE_FLOAT3, D3DDECLUSAGE_TANGENT, 0);
                n++;
                offset += 12;
                break;
            case 2:
                SetElement(&el[n], 0, offset, D3DDECLTYPE_UBYTE4N, D3DDECLUSAGE_TANGENT, 0);
                n++;
                offset += 4;
                break;
        }
        switch (binormal) {
            case 1:
                SetElement(&el[n], 0, offset, D3DDECLTYPE_FLOAT3, D3DDECLUSAGE_BINORMAL, 0);
                n++;
                offset += 12;
                break;
            case 2:
                SetElement(&el[n], 0, offset, D3DDECLTYPE_UBYTE4N, D3DDECLUSAGE_BINORMAL, 0);
                n++;
                offset += 4;
                break;
        }
        if (colour0) {
            SetElement(&el[n], 0, offset, D3DDECLTYPE_D3DCOLOR, D3DDECLUSAGE_COLOR, 0);
            n++;
            offset += 4;
        }
        if (colour1) {
            SetElement(&el[n], 0, offset, D3DDECLTYPE_D3DCOLOR, D3DDECLUSAGE_COLOR, 1);
            n++;
            offset += 4;
        }
        for (i = 0; i < uvsets; i++) {
            SetElement(&el[n], 0, offset, D3DDECLTYPE_FLOAT2, D3DDECLUSAGE_TEXCOORD, i);
            n++;
            offset += 8;
        }
        switch (weights) {
            case 1:
                SetElement(&el[n], 0, offset, D3DDECLTYPE_FLOAT2, D3DDECLUSAGE_BLENDWEIGHT, 0);
                n++;
                offset += 8;
                break;
            case 2:
                SetElement(&el[n], 0, offset, D3DDECLTYPE_UBYTE4N, D3DDECLUSAGE_BLENDWEIGHT, 0);
                n++;
                offset += 4;
                break;
        }
        switch (indices) {
            case 1:
                SetElement(&el[n], 0, offset, D3DDECLTYPE_FLOAT3, D3DDECLUSAGE_BLENDINDICES, 0);
                n++;
                break;
            case 2:
                SetElement(&el[n], 0, offset, D3DDECLTYPE_UBYTE4, D3DDECLUSAGE_BLENDINDICES, 0);
                n++;
                break;
        }
        switch (position2) {
            case 1:
                SetElement(&el[n], 1, 0, D3DDECLTYPE_FLOAT3, D3DDECLUSAGE_POSITION, 1);
                n++;
                break;
        }
        SetElement(&el[n], 0xff, 0, D3DDECLTYPE_UNUSED, 0, 0);
        d3dCreateVertexDeclaration(el, slot);
    }
    return *slot;
}
