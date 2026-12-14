#pragma once

#include "assets/SpriteLibraries.h"
#include "rendering/Primitives.h"

#include <stdint.h>

typedef struct UpperSpriteDrawContext {
    const SpriteImageRecordContext *images;
    const uint8_t *const *imagePixels;
    int32_t imageCount;
    SpriteClipState *clip;
    uint8_t *surfacePixels;
    int32_t surfacePitchBytes;
    uint16_t tintMask;
    const uint8_t **sourceCursor; /* shared native 0x00D3B5B8 output */
} UpperSpriteDrawContext;

int32_t ImageDrawIsometricTop(
    const UpperSpriteDrawContext *context,
    int32_t imageId, int32_t x, int32_t y);
