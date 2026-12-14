#include "rendering/SpriteRleBlit.h"
#include "rendering/SpriteRawBlit.h"

#include <stddef.h>
#include <string.h>

enum {
    RleClipNone = 0,
    RleClipLeft = 1,
    RleClipRight = 2,
    RleCopy = 0,
    RleMask = 1,
    RleSolid = 2
};

static uint8_t *RleDestinationStart(
    const SpriteRleBlitTarget *target)
{
    return target->surfacePixels +
        (ptrdiff_t)target->y * target->surfacePitchBytes +
        (ptrdiff_t)target->x * (ptrdiff_t)sizeof(uint16_t);
}

static void RleWritePixel(uint8_t *destination, const uint8_t *source,
    int32_t operation, uint16_t value)
{
    if (operation == RleCopy) {
        memcpy(destination, source, sizeof(uint16_t));
    } else if (operation == RleMask) {
        uint16_t destinationPixel;
        memcpy(&destinationPixel, destination, sizeof(destinationPixel));
        destinationPixel &= value;
        memcpy(destination, &destinationPixel, sizeof(destinationPixel));
    } else {
        memcpy(destination, &value, sizeof(value));
    }
}

static void RleBlit(const SpriteRleBlitTarget *target,
    const uint8_t *pixels, int32_t clip, int32_t operation, uint16_t value)
{
    const uint8_t *source = GraphicsRleSkipRows(pixels,
        target->sourceRowsToSkip, target->imageWidth);
    uint8_t *rowDestination = RleDestinationStart(target);
    int32_t rows = target->visibleHeight;

    do {
        int32_t remaining = target->imageWidth;
        int32_t cutoff = clip == RleClipLeft
            ? target->leftClipBytes / 2
            : target->rightVisibleWidth;
        uint8_t *destination = clip == RleClipLeft
            ? rowDestination - (ptrdiff_t)cutoff * 2
            : rowDestination;

        while (remaining > 0) {
            uint32_t run = *source++;
            if (run == 0xffu) {
                run = *source++;
                destination += run * 2u;
                if (clip != RleClipNone) cutoff -= (int32_t)run;
                remaining -= (int32_t)run;
                continue;
            }

            if (clip == RleClipNone && (run < 1u || run > 16u))
                run = 15u;
            else if (clip != RleClipNone && run == 0u)
                run = 1u;

            for (uint32_t i = 0; i < run; ++i) {
                if (clip == RleClipNone ||
                    (clip == RleClipLeft ? cutoff <= 0 : cutoff > 0)) {
                    RleWritePixel(destination, source, operation, value);
                }
                source += 2;
                destination += 2;
                if (clip != RleClipNone) --cutoff;
                --remaining;
            }
        }

        rowDestination = clip == RleClipNone
            ? destination + target->destinationRowSkipBytes
            : rowDestination + target->surfacePitchBytes;
    } while (--rows > 0);
}

/* Complete one-callee C translations of Pharaoh.exe 0x00410230,
 * 0x004105C0, 0x00410660, 0x00410700, 0x004109D0, 0x00410A70,
 * 0x00410B10, 0x00410DE0 and 0x00410E80. */
void ImageBlitCompressed(
    const SpriteRleBlitTarget *target, const uint8_t *pixels)
{ RleBlit(target, pixels, RleClipNone, RleCopy, 0); }

void ImageBlitCompressedLeft(
    const SpriteRleBlitTarget *target, const uint8_t *pixels)
{ RleBlit(target, pixels, RleClipLeft, RleCopy, 0); }

void ImageBlitCompressedRight(
    const SpriteRleBlitTarget *target, const uint8_t *pixels)
{ RleBlit(target, pixels, RleClipRight, RleCopy, 0); }

void ImageBlitCompressedMask(
    const SpriteRleBlitTarget *target, const uint8_t *pixels,
    uint16_t mask)
{ RleBlit(target, pixels, RleClipNone, RleMask, mask); }

void ImageBlitCompressedMaskLeft(
    const SpriteRleBlitTarget *target, const uint8_t *pixels,
    uint16_t mask)
{ RleBlit(target, pixels, RleClipLeft, RleMask, mask); }

void ImageBlitCompressedMaskRight(
    const SpriteRleBlitTarget *target, const uint8_t *pixels,
    uint16_t mask)
{ RleBlit(target, pixels, RleClipRight, RleMask, mask); }

void ImageBlitCompressedColor(
    const SpriteRleBlitTarget *target, const uint8_t *pixels)
{ RleBlit(target, pixels, RleClipNone, RleSolid, target->solidColor); }

void ImageBlitCompressedColorLeft(
    const SpriteRleBlitTarget *target, const uint8_t *pixels)
{ RleBlit(target, pixels, RleClipLeft, RleSolid, target->solidColor); }

void ImageBlitCompressedColorRight(
    const SpriteRleBlitTarget *target, const uint8_t *pixels)
{ RleBlit(target, pixels, RleClipRight, RleSolid, target->solidColor); }

static void RleBlitMirrored(const SpriteRleBlitTarget *target,
    const uint8_t *pixels, int32_t clip)
{
    const uint8_t *source = GraphicsRleSkipRows(pixels,
        target->sourceRowsToSkip, target->imageWidth);
    uint8_t *rowBase = RleDestinationStart(target);
    int32_t rows = target->visibleHeight;

    if (rows <= 0) return;
    do {
        int32_t remaining = target->imageWidth;
        int32_t cutoff = 0;
        uint8_t *destination;

        if (clip == RleClipRight) {
            cutoff = remaining - target->rightVisibleWidth;
            destination = rowBase + (ptrdiff_t)target->imageWidth * 2;
        } else if (clip == RleClipLeft) {
            const uint32_t raw = (uint32_t)target->leftClipBytes;
            const int32_t clipPixels =
                (int32_t)((raw >> 1) | (raw & 0x80000000u));
            cutoff = remaining - clipPixels;
            destination = rowBase + (ptrdiff_t)target->imageWidth * 2 -
                target->leftClipBytes;
        } else {
            destination = rowBase + (ptrdiff_t)target->imageWidth * 2;
        }

        while (remaining > 0) {
            uint32_t run = *source++;
            if (run == 0xffu) {
                run = *source++;
                destination -= run * 2u;
                remaining -= (int32_t)run;
                if (clip != RleClipNone) cutoff -= (int32_t)run;
                continue;
            }
            while (run != 0u) {
                if (clip == RleClipNone && remaining == 0) break;
                if (clip == RleClipNone ||
                    (clip == RleClipLeft ? cutoff > 0 : cutoff <= 0)) {
                    memcpy(destination, source, sizeof(uint16_t));
                }
                destination -= 2;
                source += 2;
                --remaining;
                if (clip != RleClipNone) --cutoff;
                --run;
            }
        }

        rowBase = clip == RleClipNone
            ? destination + target->destinationRowSkipBytes +
                (ptrdiff_t)target->imageWidth * 2
            : clip == RleClipRight
            /* 0x0040FCF0 continues from where the row's writes ended. */
            ? destination + target->surfacePitchBytes
            : rowBase + target->surfacePitchBytes;
    } while (--rows != 0);
}

/* Complete one-callee C translations of Pharaoh.exe 0x0040FC40,
 * 0x0040FCF0 and 0x0040FDD0. */
void ImageBlitCompressedMirrored(
    const SpriteRleBlitTarget *target, const uint8_t *pixels)
{ RleBlitMirrored(target, pixels, RleClipNone); }

void ImageBlitCompressedMirroredLeft(
    const SpriteRleBlitTarget *target, const uint8_t *pixels)
{ RleBlitMirrored(target, pixels, RleClipLeft); }

void ImageBlitCompressedMirroredRight(
    const SpriteRleBlitTarget *target, const uint8_t *pixels)
{ RleBlitMirrored(target, pixels, RleClipRight); }
