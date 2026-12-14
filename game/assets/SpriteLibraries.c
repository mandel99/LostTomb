#include "assets/SpriteLibraries.h"

#include "assets/SpritePixelLoading.h"

#include <stddef.h>

static const uint32_t tagLimits[SpriteLibraryCount] = {
    0x27, 0xfd, 0x10e, 0x1f2, 0x234, 0x235, 0x236, 0x237, 0x238, 0x239,
    0x240, 0x241, 0x27a, 0x282, 0x293, 0x2c7, 0x2f0, 0x2fc, 0x2fd, 0x2fe,
    0x2ff, 0x300, 0x301, 0x312, 0x317, 0x32c, 0x33c, 0x353, 0x370, 0x393
};

/* Complete one-callee C translation of Pharaoh.exe 0x0053D850. */
void SphinxLoadStageLibraries(
    const SpriteLibraryLoadContext *context, int16_t stage,
    const char *const stageNames[][3], const char *fixedName)
{
    SpriteLibraryLoadFile(context, stageNames[stage][0], 5);
    SpriteLibraryLoadFile(context, stageNames[stage][1], 6);
    SpriteLibraryLoadFile(context, stageNames[stage][2], 7);
    SpriteLibraryLoadFile(context, fixedName, 8);
}

void SpriteLibrariesReset(
    SpriteLibraryResetState *libraries,
    const SpritePixelLoadContext *pixelContext)
{
    SpriteReleasePixels(pixelContext,
        &libraries->alternatePixelBuffer, 0);
    SpriteReleasePixels(pixelContext,
        &libraries->scratchPixelBuffer, 0);

    for (uint32_t index = 0; index < SpriteLibraryCount; ++index) {
        SpriteLibrary *library = &libraries->items[index];
        if (library->pixels != NULL) {
            pixelContext->memoryOperations->release(
                pixelContext->memoryUserData, library->pixels);
            library->pixels = NULL;
        }

        library->name[0] = '\0';
        library->pixelBytes = 0;
        library->imageCount = 0;
        library->tagCount = 0;
        libraries->tagLimits[index] = tagLimits[index];
    }

    libraries->loadedCount = 0;
    libraries->nextTag = 1;
    libraries->nextImage = 1;
    libraries->pixelBytes = 0;
}

static uint8_t NamesEqualIgnoringAsciiCase(const char *left,
    const char *right)
{
    while (*left != '\0' && *right != '\0') {
        unsigned char a = (unsigned char)*left++;
        unsigned char b = (unsigned char)*right++;
        if (a >= 'A' && a <= 'Z') {
            a = (unsigned char)(a + ('a' - 'A'));
        }
        if (b >= 'A' && b <= 'Z') {
            b = (unsigned char)(b + ('a' - 'A'));
        }
        if (a != b) {
            return 0;
        }
    }
    return (uint8_t)(*left == *right);
}

uint8_t SpriteLibraryLoadFile(
    const SpriteLibraryLoadContext *context,
    const char *name, int32_t libraryIndex)
{
    SpriteLibraryResetState *libraries = context->libraries;
    SpriteLibrary *library;
    uint32_t firstImage;
    uint32_t firstTag;
    uint8_t isNew;
    uint8_t alreadyLoaded = 0;
    uint8_t result = 1;

    if (name == NULL) {
        return 0;
    }
    if (libraryIndex == -1) {
        libraryIndex = (int32_t)libraries->loadedCount;
    }

    library = &libraries->items[libraryIndex];
    isNew = (uint8_t)(library->imageCount == 0);
    if (isNew != 0) {
        firstTag = libraries->nextTag;
        firstImage = libraries->nextImage;
    } else {
        alreadyLoaded = NamesEqualIgnoringAsciiCase(name, library->name);
        firstImage = library->firstImage;
        firstTag = library->firstTag;
        libraries->pixelBytes -= library->pixelBytes;
    }

    if (alreadyLoaded == 0) {
        result = SpriteLibraryRead(context->reader, library, name,
            libraryIndex, context->images + firstImage, firstImage,
            context->tags + firstTag, firstTag);
        if (result != 0 && isNew != 0) {
            libraries->nextTag += library->tagCount;
            libraries->nextImage += library->imageCount;
            ++libraries->loadedCount;
        }
    }

    libraries->pixelBytes += library->pixelBytes;
    {
        const int32_t previousEnd = libraryIndex > 0
            ? (int32_t)libraries->tagLimits[libraryIndex - 1] - 1
            : 0;
        const int32_t expectedCount =
            ((int32_t)libraries->tagLimits[libraryIndex] - 1) -
            previousEnd;
        if ((int32_t)library->tagCount != expectedCount) {
            context->showTagSyncWarning(context->warningUserData,
                name, library->tagCount, (uint32_t)expectedCount);
        }
    }
    return result;
}

uint8_t SpriteLibraryLoadNamed(
    const SpriteLibraryLoadContext *context, const char *name)
{
    return SpriteLibraryLoadFile(context, name, -1);
}

uint8_t SpriteLibrariesLoadOne(
    const SpriteLibraryLoadContext *context,
    const char *const names[SpriteLibraryCount])
{
    uint32_t index = context->libraries->loadedCount;
    if (index >= SpriteLibraryCount) {
        return 0;
    }

    const char *name = names[index];
    if (name == NULL || name[0] == '\0') {
        return 0;
    }
    return SpriteLibraryLoadNamed(context, name);
}

void SpriteLibrariesLoadAll(
    const SpriteLibraryLoadContext *context,
    const char *const names[SpriteLibraryCount])
{
    uint8_t result = 1;
    do {
        uint32_t index = context->libraries->loadedCount;
        if (index >= SpriteLibraryCount) {
            return;
        }

        const char *name = names[index];
        if (name != NULL && name[0] != '\0') {
            result = SpriteLibraryLoadNamed(context, name);
        }
    } while (result != 0);
}

/* Complete C translation of Pharaoh.exe 0x004381A0. */
uint32_t SpriteGroupFirstImage(
    const SpriteGroupRecord *groups, int32_t group)
{
    return groups[group].firstImage;
}

/* Complete C translation of Pharaoh.exe 0x00438180. */
const SpriteImageRecordContext *SpriteImageRecord(
    const SpriteImageRecordContext *images, int32_t imageCount,
    int32_t image)
{
    if (image >= imageCount) image = 0;
    return &images[image];
}

/* Complete logical-byte C translation of Pharaoh.exe 0x0053E530. */
uint8_t SpriteImageDimensions(
    const SpriteImageRecordContext *images, int32_t imageCount,
    int32_t image, int32_t *width, int32_t *height)
{
    *height = 0;
    *width = 0;
    if (image <= 0 || image >= 25500) return 0;
    if (image >= imageCount) image = 0;
    *width = images[image].width;
    *height = images[image].height;
    return 1;
}

/* Complete full-EAX C translation of Pharaoh.exe 0x0052F790. */
uint32_t SpriteAnimationNextFrame(
    const SpriteImageRecordContext *images, int32_t imageCount,
    const uint8_t *animationShouldAdvance, int32_t image,
    uint32_t frame)
{
    const SpriteImageRecordContext *record;
    int16_t frameCount;
    uint32_t next;
    if ((int32_t)frame < 1) frame = 1;
    record = &images[image >= imageCount ? 0 : image];
    /* 0x00605B38 holds one advance flag per animation speed (+0x3A). */
    if (animationShouldAdvance[record->animationSpeedId] == 0u)
        return frame;
    frameCount = record->animationFrames;
    if (record->animationCanReverse == 0u) {
        if ((int32_t)(frame + 1u) <= (int32_t)frameCount)
            return frame + 1u;
    } else if ((frame & 0x80u) == 0u) {
        next = (frame & 0x7fu) + 1u;
        if ((int32_t)next <= (int32_t)frameCount) return next;
        return (uint32_t)(int32_t)frameCount | 0x80u;
    } else {
        next = (frame & 0x7fu) - 1u;
        if ((int32_t)next > 0) return next | 0x80u;
    }
    return 1;
}
