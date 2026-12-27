// from matohero src/nu2api/nu3d/pc/nushaderkey.cpp
#include "nu2api/nucore/nutypes.h"
extern "C" {
#include "nu2api/nu3d/numtl.h"
}
#include "nu2api/nu3d/nushader.h"

/* The CRC-16 table (poly 0x1021), filled at startup by crc16_table_init's constructor. */
unsigned int crc16_table[256];

/* A static object whose constructor fills crc16_table (name ours). The original keeps the
 * first unrolled step's `and edx, 0xffff`, which ours folds away (96%). */
struct Crc16TableInit {
    Crc16TableInit();
};

Crc16TableInit::Crc16TableInit() {
    int i;
    int j;
    int c;
    int crc;

    for (i = 0; i < 256; i++) {
        crc = 0;
        c = i << 8;
        for (j = 0; j < 8; j++) {
            if ((c ^ crc) & 0x8000) {
                crc = (crc << 1) ^ 0x1021;
            } else {
                crc <<= 1;
            }
            c <<= 1;
            crc &= 0xffff;
        }
        crc16_table[i] = crc;
    }
}

static Crc16TableInit crc16_table_init;

u16 Crc16(const unsigned char *data, int length) {
    int crc;

    crc = 0xffff;
    while (length > 0) {
        crc = (crc << 8 ^ crc16_table[(crc >> 8 ^ *data) & 0xff]) & 0xffff;
        data++;
        length--;
    }
    return crc;
}

i16 Crc16Reverse(const unsigned char *data, int length) {
    int crc;

    data += length;
    crc = 0xffff;
    while (length > 0) {
        data--;
        crc = (crc << 8 ^ crc16_table[(crc >> 8 ^ *data) & 0xff]) & 0xffff;
        length--;
    }
    return crc;
}
