#pragma once

#include <stdint.h>

typedef struct SpriteRleBlitTarget {
    uint8_t *surfacePixels;
    int32_t surfacePitchBytes;
    int32_t x;
    int32_t y;
    int32_t imageWidth;
    int32_t visibleHeight;
    int32_t sourceRowsToSkip;
    int32_t destinationRowSkipBytes;
    int32_t leftClipBytes;
    int32_t rightVisibleWidth;
    uint16_t solidColor;
} SpriteRleBlitTarget;

void ImageBlitCompressed(
    const SpriteRleBlitTarget *target, const uint8_t *pixels);
void ImageBlitCompressedLeft(
    const SpriteRleBlitTarget *target, const uint8_t *pixels);
void ImageBlitCompressedRight(
    const SpriteRleBlitTarget *target, const uint8_t *pixels);
void ImageBlitCompressedMask(
    const SpriteRleBlitTarget *target, const uint8_t *pixels,
    uint16_t mask);
void ImageBlitCompressedMaskLeft(
    const SpriteRleBlitTarget *target, const uint8_t *pixels,
    uint16_t mask);
void ImageBlitCompressedMaskRight(
    const SpriteRleBlitTarget *target, const uint8_t *pixels,
    uint16_t mask);
void ImageBlitCompressedColor(
    const SpriteRleBlitTarget *target, const uint8_t *pixels);
void ImageBlitCompressedColorLeft(
    const SpriteRleBlitTarget *target, const uint8_t *pixels);
void ImageBlitCompressedColorRight(
    const SpriteRleBlitTarget *target, const uint8_t *pixels);
void ImageBlitCompressedMirrored(
    const SpriteRleBlitTarget *target, const uint8_t *pixels);
void ImageBlitCompressedMirroredLeft(
    const SpriteRleBlitTarget *target, const uint8_t *pixels);
void ImageBlitCompressedMirroredRight(
    const SpriteRleBlitTarget *target, const uint8_t *pixels);
