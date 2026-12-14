#include "assets/SpritePixelConversion.h"

#include <string.h>

static uint16_t ReadPixel(const uint8_t *bytes)
{
    uint16_t pixel;
    memcpy(&pixel, bytes, sizeof(pixel));
    return pixel;
}

static void WritePixel(uint8_t *bytes, uint16_t pixel)
{
    memcpy(bytes, &pixel, sizeof(pixel));
}

static uint16_t ConvertPixel(uint16_t pixel, uint16_t greenMask)
{
    return (uint16_t)(((uint32_t)(pixel & greenMask) << 1) |
        (pixel & UINT16_C(0x001f)));
}

void SpriteConvertRaw555To565(int32_t pixelMode,
    uint8_t *pixels, int32_t byteCount)
{
    if (pixelMode != SpritePixelModeRgb565) {
        return;
    }

    while (byteCount > 0) {
        const uint16_t pixel = ReadPixel(pixels);
        if (pixel != UINT16_C(0xf81f)) {
            WritePixel(pixels, ConvertPixel(pixel, UINT16_C(0xffe0)));
        }
        pixels += sizeof(uint16_t);
        byteCount -= (int32_t)sizeof(uint16_t);
    }
}

void SpriteConvertCompressed555To565(int32_t pixelMode,
    uint8_t *pixels, int32_t byteCount)
{
    if (pixelMode != SpritePixelModeRgb565) {
        return;
    }

    while (byteCount != 0 && byteCount >= 0) {
        const int8_t runLength = (int8_t)pixels[0];
        if (runLength == -1) {
            pixels += 2;
            byteCount -= 2;
        } else {
            ++pixels;
            --byteCount;
            for (int32_t remaining = runLength; remaining > 0; --remaining) {
                const uint16_t pixel = ReadPixel(pixels);
                WritePixel(pixels, ConvertPixel(pixel, UINT16_C(0x7fe0)));
                pixels += sizeof(uint16_t);
                byteCount -= (int32_t)sizeof(uint16_t);
            }
        }
    }
}
