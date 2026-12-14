/* The SG3 library reader 0x0053DFF0, kept apart from the manager methods
   0x0053DB60..0x0053DD90 that call it. */
#include "assets/SpriteLibraries.h"

#include "assets/SpritePixelLoading.h"
#include "assets/SpritePixelConversion.h"

#include <stddef.h>
#include <string.h>

enum {
    Sg3GroupCount = 300,
    Sg3ImageRecordCount = 13224,
    Sg3SystemImageCount = 200,
    Sg3SystemPixelBytes = 0x992E,
    SpriteDataPathBytes = 260
};

/* The part of an .sg3 file the reader loads (0xD8928 bytes). */
typedef struct Sg3File {
    uint8_t reserved00[0x10];
    uint32_t imageCount;
    uint32_t bitmapCount;
    uint8_t reserved18[0x50 - 0x18];
    int16_t groupFirstImages[Sg3GroupCount];
    /* each bitmap record begins with the bitmap file name */
    char bitmapRecords[SpriteLibraryBitmapCount]
        [SpriteLibraryBitmapNameBytes];
    SpriteImageRecordContext unusedImage;
    SpriteImageRecordContext images[Sg3ImageRecordCount];
} Sg3File;

_Static_assert(offsetof(Sg3File, imageCount) == 0x10 &&
    offsetof(Sg3File, groupFirstImages) == 0x50 &&
    offsetof(Sg3File, bitmapRecords) == 0x2a8 &&
    offsetof(Sg3File, images) == 0x9f28 &&
    sizeof(Sg3File) == 0xd8928,
    "SG3 metadata keeps the native file layout");

static char *AppendString(char *destination, const char *source)
{
    while (*destination != '\0') {
        ++destination;
    }
    while ((*destination = *source) != '\0') {
        ++destination;
        ++source;
    }
    return destination;
}

static void CopyString(char *destination, const char *source)
{
    while ((*destination = *source) != '\0') {
        ++destination;
        ++source;
    }
}

uint8_t SpriteLibraryRead(
    const SpriteLibraryReadContext *context,
    SpriteLibrary *library, const char *name, int32_t libraryIndex,
    SpriteImageRecordContext *images, uint32_t firstImage,
    SpriteTagRecord *tags, uint32_t firstTag)
{
    Sg3File metadata;
    char path[SpriteDataPathBytes] = "data\\";
    uint32_t previousImageCount = library->imageCount;
    uint32_t systemImageSkip = 0;
    uint32_t pixelSkip = 0;
    uint32_t cursor;
    uint8_t loaded;

    if (library->pixels != NULL) {
        context->pixels->memoryOperations->release(
            context->pixels->memoryUserData, library->pixels);
        library->pixels = NULL;
    }
    library->name[0] = '\0';
    library->pixelBytes = 0;
    library->imageCount = 0;
    library->tagCount = 0;
    AppendString(library->name, name);
    AppendString(path, name);
    AppendString(path, ".sg3");
    library->firstImage = firstImage;
    library->firstTag = firstTag;

    /* The native failure path reads fields from an uninitialized stack buffer.
       This typed reader processes metadata only when the SG3 read succeeds. */
    if (LoadGameData(context->gameData, path, &metadata, 0) != 0) {
        const uint32_t fileImageCount = metadata.imageCount;
        const uint32_t bitmapCount = metadata.bitmapCount;

        if (libraryIndex != 0 &&
            strcmp(metadata.bitmapRecords[0], "system.bmp") == 0) {
            systemImageSkip = Sg3SystemImageCount;
            pixelSkip = Sg3SystemPixelBytes;
        }

        library->imageCount = fileImageCount - systemImageSkip;
        memcpy(images, &metadata.images[systemImageSkip],
            (size_t)library->imageCount * sizeof(*images));

        for (uint32_t group = 0; group < Sg3GroupCount; ++group) {
            const int32_t imageNumber =
                (int32_t)metadata.groupFirstImages[group] - (int32_t)systemImageSkip;
            if (imageNumber <= 0) {
                continue;
            }

            const uint32_t tagIndex = library->tagCount++;
            const uint16_t tagId = (uint16_t)(firstTag + tagIndex);
            tags[tagIndex].libraryIndex = (uint32_t)libraryIndex;
            tags[tagIndex].imageIndex =
                (uint32_t)imageNumber + firstImage - 1u;
            memcpy(&images[imageNumber - 1].tagId, &tagId,
                sizeof(tagId));
        }

        for (uint32_t file = 0; file < bitmapCount; ++file) {
            CopyString(library->bitmapNames[file], metadata.bitmapRecords[file]);
        }
    }

    library->pixelBytes = SpriteLoadPixels(context->pixels, name,
        &library->pixels, 0, 0, 0, 0, pixelSkip);
    loaded = (uint8_t)(library->pixelBytes != 0);
    if (loaded != 0) {
        cursor = (uint32_t)sizeof(uint32_t);
        *context->pixelCursor = cursor;
        for (uint32_t index = 0; index < library->imageCount; ++index) {
            SpriteImageRecordContext *image = &images[index];
            image->libraryIndex = (uint32_t)libraryIndex;
            if (image->isExternal != 0) {
                if (image->pixelOffset == 0) {
                    image->pixelOffset = 1;
                }
                continue;
            }

            image->pixelOffset = cursor;
            cursor += image->pixelBytes;
            if ((int32_t)image->pixelBytes <= 0) {
                continue;
            }

            uint8_t *pixelData = library->pixels + image->pixelOffset;
            if (image->drawType == 30) {
                if (image->hasIsometricTop == 0) {
                    SpriteConvertRaw555To565(
                        context->pixels->pixelMode, pixelData,
                        (int32_t)image->pixelBytes);
                } else {
                    SpriteConvertRaw555To565(
                        context->pixels->pixelMode, pixelData,
                        (int32_t)image->isometricTopBytes);
                    SpriteConvertCompressed555To565(
                        context->pixels->pixelMode,
                        pixelData + image->isometricTopBytes,
                        (int32_t)(image->pixelBytes -
                            image->isometricTopBytes));
                }
            } else {
                image->hasIsometricTop = 0;
                if (image->isCompressed != 0) {
                    SpriteConvertCompressed555To565(
                        context->pixels->pixelMode, pixelData,
                        (int32_t)image->pixelBytes);
                } else {
                    SpriteConvertRaw555To565(
                        context->pixels->pixelMode, pixelData,
                        (int32_t)image->pixelBytes);
                }
            }
        }
        *context->pixelCursor = cursor;
    }

    if ((int32_t)library->imageCount <= (int32_t)previousImageCount) {
        library->imageCount = previousImageCount;
    }
    return loaded;
}
