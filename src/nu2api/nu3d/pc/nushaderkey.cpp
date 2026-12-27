// from matohero src/nu2api/nu3d/pc/nushaderkey.cpp
#include "nu2api/nucore/nutypes.h"
#include <string.h>
extern "C" {
#include "nu2api/nu3d/numtl.h"
}
#include "nu2api/nu3d/nushader.h"

/* The key a shader is cached under (names after opensagadev/saga-pc's nushaderkey.cpp,
 * written from our own assembly). */

/* The key is the bytes of what the description has that selects a shader, written out one
 * byte at a time (the original serialises each word so the key doesn't depend on the
 * platform's byte order). */
static __inline void PutInt(unsigned char *p, int v) {
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
    p[2] = (unsigned char)(v >> 16);
    p[3] = (unsigned char)(v >> 24);
}

/* The same for a float, through its bytes. */
static __inline void PutFloat(unsigned char *p, float v) {
    p[0] = ((unsigned char *)&v)[0];
    p[1] = ((unsigned char *)&v)[1];
    p[2] = ((unsigned char *)&v)[2];
    p[3] = ((unsigned char *)&v)[3];
}

static __inline int LayerUsed(NUSHADERMTLDESC *d) {
    if (d->layer_tid[0] == -1 && d->layer_tid[1] == -1 && d->layer_tid[2] == -1 && d->layer_tid[3] == -1) {
        return 0;
    }
    return 1;
}

static __inline bool FlagsBit6(unsigned int f) {
    return f >> 6 & 1;
}

static __inline int Stage0Bit(PC_SHADER_MATERIAL_FILTER_VIEW *f, int n) {
    if (f->stage == 0) {
        return f->desc->flags >> n & 1;
    }
    return 0;
}

static __inline int Greater(int a, int b) {
    int r;

    r = a > b;
    return r;
}

static __inline bool Stage0Greater(PC_SHADER_MATERIAL_FILTER_VIEW *f) {
    return f->stage != 0 ? false : (f->desc->unknown_038[4] > f->parameter);
}

#define DESC_BYTE(d, off) (((unsigned char *)(d))[off])
#define DESC_INT(d, off) (*(int *)((unsigned char *)(d) + (off)))
#define DESC_FLOAT(d, off) (*(float *)((unsigned char *)(d) + (off)))

/* The key for a filter view: the high 16 bits are the CRC of the key bytes backwards, the
 * low 16 the CRC forwards. */
/* The bytes the key is the CRC of. */
struct SHADERKEYDATA {
    unsigned char bytes[0x91];

    SHADERKEYDATA() {
        memset(this, 0, sizeof(*this));
    }
};

void NuShaderObjectKeyGenerate3(unsigned int *key, PC_SHADER_MATERIAL_FILTER_VIEW *filter) {
    SHADERKEYDATA data;
    NUSHADERMTLDESC *desc;
    int i;

    desc = filter->desc;
    data.bytes[0xc] = 1;
    if (filter->stage == 0 && (desc->bits.flag6 || desc->bits.flag7)) {
        data.bytes[0x18] = (DESC_BYTE(desc, 0x47) != 0) + 1;
    } else {
        data.bytes[0x18] = 0;
    }
    PutInt(&data.bytes[0], filter->flags);
    PutInt(&data.bytes[8], filter->stage ? 0x1000 : (int)(desc->flags & 0xfffffe3f));
    PutInt(&data.bytes[4], filter->GetVertexFlags());
    if ((char)Stage0Bit(filter, 0) || (char)Stage0Bit(filter, 1)) {
        data.bytes[0xd] = DESC_BYTE(desc, 0xa9);
    } else {
        data.bytes[0xd] = 0;
    }
    if (Stage0Greater(filter)) {
        data.bytes[0xe] = DESC_BYTE(desc, 0xaa);
    } else {
        data.bytes[0xe] = 0;
    }
    data.bytes[0xf] = filter->HasDiffuse(0) != 0;
    data.bytes[0x10] = filter->HasDiffuse(1) ? DESC_BYTE(desc, 0xab) : 0;
    data.bytes[0x11] = filter->HasDiffuse(2) ? DESC_BYTE(desc, 0xac) : 0;
    data.bytes[0x12] = filter->HasDiffuse(3) ? DESC_BYTE(desc, 0xad) : 0;
    if ((char)Stage0Bit(filter, 13) || (char)Stage0Bit(filter, 14)) {
        data.bytes[0x13] = DESC_BYTE(desc, 0xae);
    } else {
        data.bytes[0x13] = 0;
    }
    data.bytes[0x14] = filter->HasLayer(1) ? DESC_BYTE(desc, 0x44) : 0;
    data.bytes[0x15] = filter->HasLayer(2) ? DESC_BYTE(desc, 0x45) : 0;
    data.bytes[0x16] = filter->HasLayer(3) ? DESC_BYTE(desc, 0x46) : 0;
    data.bytes[0x17] = (char)LayerUsed(filter->desc) != 0;
    if (FlagsBit6(filter->flags)) {
        for (i = 0; i < 4; i++) {
            PutInt(&data.bytes[0x19], DESC_INT(desc, 0x14 + i * 4));
            PutFloat(&data.bytes[0x29 + i * 4], DESC_FLOAT(desc, 0x24 + i * 4));
            PutFloat(&data.bytes[0x39 + i * 4], DESC_FLOAT(desc, 0x34 + i * 4));
        }
        PutFloat(&data.bytes[0x49], DESC_FLOAT(desc, 0x60));
        PutFloat(&data.bytes[0x4d], DESC_FLOAT(desc, 0x64));
        for (i = 0; i < 4; i++) {
            PutInt(&data.bytes[0x51 + i * 4], DESC_INT(desc, 0x68 + i * 4));
        }
        for (i = 0; i < 4; i++) {
            PutFloat(&data.bytes[0x61 + i * 4], DESC_FLOAT(desc, 0x78 + i * 4));
        }
        for (i = 0; i < 4; i++) {
            PutFloat(&data.bytes[0x71 + i * 4], DESC_FLOAT(desc, 0x88 + i * 4));
        }
        for (i = 0; i < 4; i++) {
            PutFloat(&data.bytes[0x81 + i * 4], DESC_FLOAT(desc, 0x98 + i * 4));
        }
    }
    *key = (Crc16Reverse(data.bytes, 0x91) << 16);
    *key |= Crc16(data.bytes, 0x91) & 0xffff;
}

/* The key for a description as the shader cache asks for it. */
void NuShaderObjectKeyGenerate4(unsigned int *key, NUSHADERMTLDESC *desc, NUSHADER_INTPTR material, unsigned int flags, int parameter) {
    PC_SHADER_MATERIAL_FILTER_VIEW filter;

    filter.Initialize(desc, material, flags, parameter);
    NuShaderObjectKeyGenerate3(key, &filter);
}
