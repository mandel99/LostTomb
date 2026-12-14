#pragma once

#include <stdint.h>

enum {
    SpritePixelModeRgb565 = 2
};

void SpriteConvertRaw555To565(int32_t pixelMode,
    uint8_t *pixels, int32_t byteCount);
void SpriteConvertCompressed555To565(int32_t pixelMode,
    uint8_t *pixels, int32_t byteCount);
