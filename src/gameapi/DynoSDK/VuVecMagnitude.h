// from matohero src/gameapi/DynoSDK/VuVec.cpp
#ifndef DYNO_VUVECMAGNITUDE_H
#define DYNO_VUVECMAGNITUDE_H

/* The vector's length, w not counted. The PC version has SSE code in place of the PS2's VU0 code. It is alone in its file
 * because tools/manifest.py pins the whole of it. */
__inline float VuVecMagnitude(const VuVec *v) {
    float result;

    __asm {
        mov eax, v
        movaps xmm0, [eax]
        mulps xmm0, xmm0
        movaps xmm1, xmm0
        shufps xmm1, xmm1, 0x55
        addss xmm0, xmm1
        movhlps xmm1, xmm0
        addss xmm0, xmm1
        sqrtss xmm0, xmm0
        movss result, xmm0
    }
    return result;
}

#endif
