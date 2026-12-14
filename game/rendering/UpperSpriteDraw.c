#include "rendering/UpperSpriteDraw.h"

#include "rendering/SpriteRleBlit.h"

static int32_t WrapAdd(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left + (uint32_t)right);
}

static SpriteRleBlitTarget RleTarget(
    const UpperSpriteDrawContext *context)
{
    const SpriteClipState *clip = context->clip;
    SpriteRleBlitTarget target;
    target.surfacePixels = context->surfacePixels;
    target.surfacePitchBytes = context->surfacePitchBytes;
    target.x = clip->drawX;
    target.y = clip->drawY;
    target.imageWidth = clip->imageWidth;
    target.visibleHeight = clip->visibleHeight;
    target.sourceRowsToSkip = clip->clippedTop;
    target.destinationRowSkipBytes = clip->destinationRowSkip;
    target.leftClipBytes = clip->clippedLeft * 2;
    target.rightVisibleWidth = clip->clippedRight;
    target.solidColor = 0;
    return target;
}

/* Complete typed C translation of Pharaoh.exe 0x0053F250. */
int32_t ImageDrawIsometricTop(
    const UpperSpriteDrawContext *context,
    int32_t imageId, int32_t x, int32_t y)
{
    const SpriteImageRecordContext *image;
    const uint8_t *pixels;
    SpriteClipState *clip;
    SpriteRleBlitTarget target;
    int32_t size;

    if (imageId < 1 || imageId >= 25500) return 0;
    image = &context->images[imageId >= context->imageCount ? 0 : imageId];
    if (image->hasIsometricTop == 0) return 0;
    pixels = context->imagePixels[
        imageId >= context->imageCount ? 0 : imageId];
    *context->sourceCursor = pixels;
    /* 0x0053F29C JG: the native rejects a pointer that is not positive as
       a signed DWORD, not only NULL. */
    if ((int32_t)(uintptr_t)pixels <= 0) return 0;
    pixels += image->isometricTopBytes;
    *context->sourceCursor = pixels;

    clip = context->clip;
    clip->imageWidth = image->width;
    switch (image->width) {
    case 358: size = 6; break;
    case 298: size = 5; break;
    case 238: size = 4; break;
    case 178: size = 3; break;
    case 118: size = 2; break;
    case 58: size = 1; break;
    default: size = 0; break;
    }
    if (size != 0) {
        clip->drawX = WrapAdd(x, -30 * (size - 1));
        clip->drawY = WrapAdd(
            WrapAdd(y, -(int32_t)image->height), 30 * size);
        clip->imageHeight = (int16_t)(image->height - (15 * size + 1));
    }

    GraphicsClipSpriteHorizontal(clip);
    GraphicsClipSpriteVertical(clip);
    if (clip->verticalClip == 5) return 1;

    target = RleTarget(context);
    if (clip->horizontalClip == 1) {
        (void)ImageBlitCompressedLeft(&target, pixels);
    } else if (clip->horizontalClip == 2) {
        (void)ImageBlitCompressedRight(&target, pixels);
    } else {
        ImageBlitCompressed(&target, pixels);
    }

    if (context->tintMask != 0) {
        if (clip->horizontalClip == 1) {
            ImageBlitCompressedMaskLeft(
                &target, pixels, context->tintMask);
        } else if (clip->horizontalClip == 2) {
            ImageBlitCompressedMaskRight(
                &target, pixels, context->tintMask);
        } else {
            ImageBlitCompressedMask(
                &target, pixels, context->tintMask);
        }
    }
    return 1;
}
