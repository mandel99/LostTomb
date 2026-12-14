#include "assets/SpritePixelLoading.h"
#include "assets/SpritePixelConversion.h"

#include <string.h>

enum {
    SpritePathBytes = 260
};

static char *AppendText(char *destination, const char *source)
{
    while ((*destination = *source) != '\0') {
        ++destination;
        ++source;
    }
    return destination;
}

void SpriteReleasePixels(const SpritePixelLoadContext *context,
    uint8_t **pixels, uint8_t preserveSharedBuffer)
{
    uint8_t *allocation = *pixels;
    if (allocation == NULL) {
        return;
    }

    if (allocation == context->sharedPixelBuffer) {
        if (preserveSharedBuffer != 0) {
            *pixels = NULL;
        }
        return;
    }

    context->memoryOperations->release(context->memoryUserData, allocation);
    *pixels = NULL;
}

uint32_t SpriteLoadPixels(const SpritePixelLoadContext *context,
    const char *name, uint8_t **pixels, uint8_t convert,
    uint32_t byteCount, uint8_t compressed, int32_t destinationOffset,
    uint32_t fileOffset)
{
    char path[SpritePathBytes];
    static const char dataDirectory[] = "data\\";
    static const char spriteExtension[] = ".555";

    char *pathEnd = AppendText(path, dataDirectory);
    pathEnd = AppendText(pathEnd, name);
    (void)AppendText(pathEnd, spriteExtension);

    SpriteReleasePixels(context, pixels, 0);
    if (byteCount == 0) {
        byteCount = (uint32_t)GameDataFileSizeFromOffset(
            context->gameData, path, (int32_t)fileOffset);
    }

    if ((int32_t)byteCount > 0) {
        /* The native operator new contract does not return for allocation
           failure; the supplied allocator must preserve that contract. */
        *pixels = context->memoryOperations->allocate(
            context->memoryUserData, byteCount);
    }

    if ((int32_t)byteCount > 0) {
        uint8_t *destination = *pixels + destinationOffset;
        if (LoadGameData(context->gameData, path, destination,
                (int32_t)fileOffset) == 1 && convert != 0) {
            if (compressed != 0) {
                SpriteConvertCompressed555To565(
                    context->pixelMode, *pixels, (int32_t)byteCount);
                return byteCount;
            }
            SpriteConvertRaw555To565(context->pixelMode,
                *pixels, (int32_t)byteCount);
        }
    }

    return byteCount;
}
