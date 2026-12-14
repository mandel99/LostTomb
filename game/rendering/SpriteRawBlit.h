#pragma once

#include <stdint.h>

typedef struct SpriteRawBlitTarget {
    uint8_t *surfacePixels;
    int32_t surfacePitchBytes;
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
    int32_t sourceRowSkipBytes;
    int32_t destinationRowSkipBytes;
} SpriteRawBlitTarget;

/* Native 0x0040FFD0: full-width raw 565 copy with 0xF81F transparency. */
void SpriteRawBlitKeyed(
    const SpriteRawBlitTarget *target, const uint8_t *sourcePixels);

/* Native 0x00410090: clipped raw copy with 0xF81F transparency. */
void SpriteRawBlitKeyedClipped(
    const SpriteRawBlitTarget *target, const uint8_t *sourcePixels);

/* Native 0x0040FB60: clipped raw copy without a transparency key. */
void SpriteRawBlitClipped(
    const SpriteRawBlitTarget *target, const uint8_t *sourcePixels);
void SpriteRawBlitMirrored(
    const SpriteRawBlitTarget *target, const uint8_t *sourcePixels);
void SpriteRawBlitMirroredClipped(
    const SpriteRawBlitTarget *target, const uint8_t *sourcePixels);
void SpriteRawMask(
    const SpriteRawBlitTarget *target, const uint8_t *sourcePixels,
    uint16_t mask);
void SpriteRawMaskClipped(
    const SpriteRawBlitTarget *target, const uint8_t *sourcePixels,
    uint16_t mask);
void SpriteRawBlitSquare16(
    const SpriteRawBlitTarget *target, const uint8_t *sourcePixels);
void SpriteRawBlitSquare24(
    const SpriteRawBlitTarget *target, const uint8_t *sourcePixels);
void SpriteRawBlitSquare32(
    const SpriteRawBlitTarget *target, const uint8_t *sourcePixels);

void GraphicsAndBytes(
    uint32_t *data, int32_t byteCount, uint8_t mask);
/* Native 0x0040F9A0 and 0x0040F9F0 take the buffer and the two row skips;
   the surface, position and size come from the target. */
void GraphicsDrawFromBuffer(
    const SpriteRawBlitTarget *target, const uint32_t *source,
    int32_t surfaceRowSkipBytes, int32_t bufferRowSkipBytes);
void GraphicsSaveToBuffer(
    const SpriteRawBlitTarget *target, uint32_t *destination,
    int32_t surfaceRowSkipBytes, int32_t bufferRowSkipBytes);
const uint8_t *GraphicsRleSkipRows(
    const uint8_t *source, int32_t rowCount, int32_t rowWidth);
