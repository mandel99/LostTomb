#ifndef PHARAOH_RUNTIME_FRAME_PIXEL_EFFECT_LIVE_H
#define PHARAOH_RUNTIME_FRAME_PIXEL_EFFECT_LIVE_H
#include <stddef.h>
#include <stdint.h>
#include "pharaoh/core/static_objects.h"
#include "pharaoh/runtime/random_generator.h"
/* The effect runs over the screen fade object 0x006DE518 itself. */
typedef PharaohScreenFade PharaohFramePixelEffect;
_Static_assert(offsetof(PharaohFramePixelEffect,pixels)==0x24 || sizeof(void*)!=4,"x86 surface table");
typedef struct PharaohFramePixelEffectContext {
    const PharaohRandomGeneratorContext *random; /* pool and seeds at D3B1C4/D3B364 */
    const int32_t *alternate_width; /* 0x00F53F60 */
    const int32_t *normal_width;    /* 0x00F53F64 */
    const int32_t *alternate_mode;  /* 0x00F53F78 */
} PharaohFramePixelEffectContext;
/* 0x004D0650; surface_index must refer to a valid native buffer slot. */
void pharaoh_frame_pixel_effect_live(PharaohFramePixelEffect *effect,
    const PharaohFramePixelEffectContext *c,int32_t surface_index);
#endif
