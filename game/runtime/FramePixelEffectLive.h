#pragma once
#include <stddef.h>
#include <stdint.h>
#include "core/StaticObjects.h"
#include "runtime/RandomGenerator.h"
/* The effect runs over the screen fade object 0x006DE518 itself. */
typedef ScreenFade FramePixelEffect;
_Static_assert(offsetof(FramePixelEffect,pixels)==0x24 || sizeof(void*)!=4,"x86 surface table");
typedef struct FramePixelEffectContext {
    const RandomGeneratorContext *random; /* pool and seeds at D3B1C4/D3B364 */
    const int32_t *alternateWidth; /* 0x00F53F60 */
    const int32_t *normalWidth;    /* 0x00F53F64 */
    const int32_t *alternateMode;  /* 0x00F53F78 */
} FramePixelEffectContext;
/* 0x004D0650; surfaceIndex must refer to a valid native buffer slot. */
void FramePixelEffectLive(FramePixelEffect *effect,
    const FramePixelEffectContext *c,int32_t surfaceIndex);
