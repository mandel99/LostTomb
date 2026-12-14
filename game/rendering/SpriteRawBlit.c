#include "rendering/SpriteRawBlit.h"

#include <stddef.h>
#include <string.h>

enum { SpriteRawTransparentColor = 0xf81f };

static uint8_t *DestinationStart(const SpriteRawBlitTarget *target)
{
    return target->surfacePixels +
        (ptrdiff_t)target->y * target->surfacePitchBytes +
        (ptrdiff_t)target->x * (ptrdiff_t)sizeof(uint16_t);
}

static void CopyKeyedPixel(uint8_t *destination, const uint8_t *source)
{
    uint16_t pixel;
    memcpy(&pixel, source, sizeof(pixel));
    if (pixel != SpriteRawTransparentColor) {
        memcpy(destination, &pixel, sizeof(pixel));
    }
}

static void MaskKeyedPixel(
    uint8_t *destination, const uint8_t *source, uint16_t mask)
{
    uint16_t sourcePixel;
    uint16_t destinationPixel;
    memcpy(&sourcePixel, source, sizeof(sourcePixel));
    if (sourcePixel != SpriteRawTransparentColor) {
        memcpy(&destinationPixel, destination, sizeof(destinationPixel));
        destinationPixel &= mask;
        memcpy(destination, &destinationPixel, sizeof(destinationPixel));
    }
}

void SpriteRawBlitKeyed(
    const SpriteRawBlitTarget *target, const uint8_t *sourcePixels)
{
    uint8_t *destination = DestinationStart(target);
    const uint8_t *source = sourcePixels;
    int32_t rows = target->height;

    do {
        if (target->width == 0) {
            /* Native's four-pixel fast path writes a group when width is 0. */
            for (int32_t column = 0; column < 4; ++column) {
                CopyKeyedPixel(destination, source);
                destination += sizeof(uint16_t);
                source += sizeof(uint16_t);
            }
        } else {
            for (int32_t column = 0; column < target->width; ++column) {
                CopyKeyedPixel(destination, source);
                destination += sizeof(uint16_t);
                source += sizeof(uint16_t);
            }
        }
        destination += target->destinationRowSkipBytes;
        --rows;
    } while (rows > 0);
}

void SpriteRawBlitKeyedClipped(
    const SpriteRawBlitTarget *target, const uint8_t *sourcePixels)
{
    uint8_t *destination = DestinationStart(target);
    const uint8_t *source = sourcePixels;
    int32_t rows = target->height;

    do {
        int32_t columns = target->width > 0 ? target->width : 1;
        do {
            CopyKeyedPixel(destination, source);
            destination += sizeof(uint16_t);
            source += sizeof(uint16_t);
            --columns;
        } while (columns > 0);

        if (rows > 1) {
            source += target->sourceRowSkipBytes;
            destination += target->destinationRowSkipBytes;
        }
        --rows;
    } while (rows > 0);
}

void SpriteRawBlitClipped(
    const SpriteRawBlitTarget *target, const uint8_t *sourcePixels)
{
    uint8_t *destination = DestinationStart(target);
    const uint8_t *source = sourcePixels;
    int32_t rows = target->height;

    do {
        for (int32_t column = 0; column < target->width; ++column) {
            memcpy(destination, source, sizeof(uint16_t));
            destination += sizeof(uint16_t);
            source += sizeof(uint16_t);
        }

        if (rows > 1) {
            source += target->sourceRowSkipBytes;
            destination += target->destinationRowSkipBytes;
        }
        --rows;
    } while (rows > 0);
}

/* Complete C translation of Pharaoh.exe 0x0040FED0. */
void SpriteRawBlitMirrored(
    const SpriteRawBlitTarget *target, const uint8_t *sourcePixels)
{
    uint8_t *destination = DestinationStart(target);
    const uint8_t *source = sourcePixels;
    const int32_t widthBytes = target->width * (int32_t)sizeof(uint16_t);
    int32_t row;
    if (target->height <= 0) return;
    for (row = 0; row < target->height; ++row) {
        int32_t column = 0;
        destination += widthBytes;
        while (column < target->width) {
            CopyKeyedPixel(destination, source);
            destination -= sizeof(uint16_t);
            source += sizeof(uint16_t);
            ++column;
        }
        destination += target->destinationRowSkipBytes + widthBytes;
    }
}

/* Complete C translation of Pharaoh.exe 0x0040FF50. */
void SpriteRawBlitMirroredClipped(
    const SpriteRawBlitTarget *target, const uint8_t *sourcePixels)
{
    uint8_t *destination = DestinationStart(target);
    const uint8_t *source = sourcePixels;
    const uint32_t widthBytes = (uint32_t)target->width * sizeof(uint16_t);
    uint32_t rows = (uint32_t)target->height;
    if (rows == 0) return;
    do {
        uint32_t columns = (uint32_t)target->width;
        destination += widthBytes;
        while (columns != 0) {
            CopyKeyedPixel(destination, source);
            destination -= sizeof(uint16_t);
            source += sizeof(uint16_t);
            --columns;
        }
        source += target->sourceRowSkipBytes;
        destination += target->destinationRowSkipBytes + widthBytes;
        --rows;
    } while (rows != 0);
}

/* Complete C translation of Pharaoh.exe 0x004100F0. */
void SpriteRawMask(
    const SpriteRawBlitTarget *target, const uint8_t *sourcePixels,
    uint16_t mask)
{
    uint8_t *destination = DestinationStart(target);
    const uint8_t *source = sourcePixels;
    int32_t rows = target->height;
    do {
        uint32_t remaining = (uint32_t)target->width;
        int32_t index;
        if ((remaining & 3u) == 0u) {
            for (index = 0; index < 4; ++index) {
                MaskKeyedPixel(destination, source, mask);
                source += sizeof(uint16_t);
                destination += sizeof(uint16_t);
            }
            remaining -= 4u;
        } else {
            MaskKeyedPixel(destination, source, mask);
            source += sizeof(uint16_t);
            destination += sizeof(uint16_t);
            --remaining;
        }
        while ((int32_t)remaining > 0) {
            MaskKeyedPixel(destination, source, mask);
            source += sizeof(uint16_t);
            destination += sizeof(uint16_t);
            --remaining;
        }
        destination += target->destinationRowSkipBytes;
        --rows;
    } while (rows > 0);
}

/* Complete C translation of Pharaoh.exe 0x004101C0. */
void SpriteRawMaskClipped(
    const SpriteRawBlitTarget *target, const uint8_t *sourcePixels,
    uint16_t mask)
{
    uint8_t *destination = DestinationStart(target);
    const uint8_t *source = sourcePixels;
    int32_t rows = target->height;
    do {
        int32_t remaining = target->width;
        do {
            MaskKeyedPixel(destination, source, mask);
            source += sizeof(uint16_t);
            destination += sizeof(uint16_t);
            --remaining;
        } while (remaining > 0);
        source += target->sourceRowSkipBytes;
        destination += target->destinationRowSkipBytes;
        --rows;
    } while (rows > 0);
}

static void BlitOpaqueSquare(const SpriteRawBlitTarget *target,
    const uint8_t *sourcePixels, int32_t size)
{
    uint8_t *destination = DestinationStart(target);
    const uint8_t *source = sourcePixels;
    int32_t row;
    for (row = 0; row < size; ++row) {
        int32_t column;
        for (column = 0; column < size / 2; ++column) {
            uint32_t pixels;
            memcpy(&pixels, source, sizeof(pixels));
            memcpy(destination + column * sizeof(pixels),
                &pixels, sizeof(pixels));
            source += sizeof(pixels);
        }
        destination += target->surfacePitchBytes;
    }
}

/* Complete C translations of Pharaoh.exe 0x00410FB0, 0x004114A0 and
 * 0x00411FD0. */
void SpriteRawBlitSquare16(
    const SpriteRawBlitTarget *target, const uint8_t *sourcePixels)
{
    BlitOpaqueSquare(target, sourcePixels, 16);
}

void SpriteRawBlitSquare24(
    const SpriteRawBlitTarget *target, const uint8_t *sourcePixels)
{
    BlitOpaqueSquare(target, sourcePixels, 24);
}

void SpriteRawBlitSquare32(
    const SpriteRawBlitTarget *target, const uint8_t *sourcePixels)
{
    BlitOpaqueSquare(target, sourcePixels, 32);
}

/* Complete C translation of Pharaoh.exe 0x0040F920. */
void GraphicsAndBytes(
    uint32_t *data, int32_t byteCount, uint8_t mask)
{
    const uint32_t repeated = (uint32_t)mask * UINT32_C(0x01010101);
    uint8_t *bytes;
    while (byteCount > 63) {
        int32_t index;
        for (index = 0; index < 16; ++index) data[index] &= repeated;
        data += 16;
        byteCount -= 64;
    }
    bytes = (uint8_t *)data;
    while (byteCount > 0) {
        *bytes++ &= mask;
        --byteCount;
    }
}

/* Complete C translation of Pharaoh.exe 0x0040F9A0. The native width is
 * counted in eight-byte groups and the row loop executes once for height <= 1. */
void GraphicsDrawFromBuffer(
    const SpriteRawBlitTarget *target, const uint32_t *source,
    int32_t surfaceRowSkipBytes, int32_t bufferRowSkipBytes)
{
    uint8_t *destination = DestinationStart(target);
    int32_t rows = target->height;
    const size_t rowBytes = (size_t)target->width * 2u * sizeof(uint32_t);
    do {
        memcpy(destination, source, rowBytes);
        destination += rowBytes + surfaceRowSkipBytes;
        source = (const uint32_t *)((const uint8_t *)source +
            rowBytes + bufferRowSkipBytes);
        --rows;
    } while (rows > 0);
}

/* Complete C translation of Pharaoh.exe 0x0040F9F0. */
void GraphicsSaveToBuffer(
    const SpriteRawBlitTarget *target, uint32_t *destination,
    int32_t surfaceRowSkipBytes, int32_t bufferRowSkipBytes)
{
    const uint8_t *source = DestinationStart(target);
    int32_t rows = target->height;
    const size_t rowBytes = (size_t)target->width * 2u * sizeof(uint32_t);
    do {
        memcpy(destination, source, rowBytes);
        source += rowBytes + surfaceRowSkipBytes;
        destination = (uint32_t *)((uint8_t *)destination +
            rowBytes + bufferRowSkipBytes);
        --rows;
    } while (rows > 0);
}

/* Complete C translation of Pharaoh.exe 0x00410F20. */
const uint8_t *GraphicsRleSkipRows(
    const uint8_t *source, int32_t rowCount, int32_t rowWidth)
{
    while (rowCount > 0) {
        int32_t remaining = rowWidth;
        --rowCount;
        while (remaining > 0) {
            const uint32_t count = source[0];
            if (count == 0xffu) {
                remaining -= source[1];
                source += 2;
            } else {
                remaining -= (int32_t)count;
                source += count * 2u + 1u;
            }
        }
    }
    return source;
}
