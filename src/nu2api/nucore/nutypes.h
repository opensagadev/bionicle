// from matohero src/nu2api/nucore/nutypes.h
#ifndef NUTYPES_H
#define NUTYPES_H

typedef signed char i8;
typedef unsigned char u8;
typedef short i16;          // NOLINT(google-runtime-int)
typedef unsigned short u16; // NOLINT(google-runtime-int)
typedef signed int i32;
typedef unsigned int u32;
typedef unsigned __int64 u64; // NOLINT(google-runtime-int)

/* Pointer into a buffer being carved up (PS2 names; the PS2 union also has members for
 * engine types and PS2 hardware registers). */
typedef union variptr_u {
    void *voidptr;
    unsigned char *u8;
    char *s8;
    unsigned short *u16; // NOLINT(google-runtime-int)
    i16 *s16;
    unsigned int *u32;
    int *s32;
    float *f32;
    struct numtx_s *mtx44;
    struct numtl_s *mtl;
    struct nudisplaylistitem_s *item;
    unsigned int intaddr;
} VARIPTR;

#undef NULL
#define NULL 0

#endif
