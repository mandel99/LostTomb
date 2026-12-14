#pragma once

#include "assets/SpritePixelLoading.h"

#include <stddef.h>
#include <stdint.h>

enum {
    SpriteLibraryNameBytes = 260,
    SpriteLibraryCount = 30,
    SpriteLibraryBitmapCount = 200,
    /* the name width of an SG3 bitmap record */
    SpriteLibraryBitmapNameBytes = 200,
    /* a library keeps each bitmap name in a path-wide slot */
    SpriteLibraryBitmapSlotBytes = 260,
    SpriteImageRecordBytes = 64,
    SpriteManagerTagCount = 1000,
    SpriteManagerImageCount = 25500
};

/* One library record of the sprite manager 0x00F55BB0 (0xCC3C bytes). */
typedef struct SpriteLibrary {
    char name[SpriteLibraryNameBytes];
    char bitmapNames[SpriteLibraryBitmapCount]
        [SpriteLibraryBitmapSlotBytes];
    uint8_t *pixels;
    uint32_t pixelBytes;
    uint32_t imageCount;
    uint32_t tagCount;
    uint32_t firstImage;
    uint32_t firstTag;
} SpriteLibrary;

typedef struct SpriteImageRecordContext {
    uint32_t pixelOffset;
    uint32_t pixelBytes;
    uint32_t isometricTopBytes;
    uint32_t libraryIndex;
    union { uint32_t reserved10; int32_t linkedImageOffset; };
    int16_t width;
    int16_t height;
    uint32_t reserved18;
    uint16_t tagId;
    union { uint8_t reserved1e[20];
        struct { int16_t animationFrames; uint16_t reserved20;
            int16_t spriteOffsetX, spriteOffsetY; uint8_t reserved26[10];
            uint8_t animationCanReverse; /* +0x30 */ uint8_t reserved31; };
    };
    uint8_t drawType;
    uint8_t isCompressed;
    uint8_t isExternal;
    uint8_t hasIsometricTop;
    uint8_t reserved36[2];
    uint8_t bitmapId;
    union { uint8_t reserved39[7];
        struct { uint8_t linkedNative39, animationSpeedId; /* +0x3A */
            uint8_t linkedNative3b, previewAnimationFrame, /* +0x3C */
            linkedNative3d, hasLinkedVariant, linkedNative3f; };
    };
} SpriteImageRecordContext;

typedef struct SpriteTagRecord {
    uint32_t libraryIndex;
    uint32_t imageIndex;
} SpriteTagRecord;

/* Sprite tags (rows of the tag table 0x00F55BB4) whose first image the
   storage yard and its cart pushers draw. */
enum StorageSpriteTag {
    StorageEmptyTag = 352,        /* 0x00F566B4 */
    StoragePileTag = 353,         /* 0x00F566BC */
    StorageExtendedPileTag = 714  /* 0x00F57204 */
};

typedef struct SpriteGroupRecord {
    uint32_t imageCount;
    uint32_t firstImage;
} SpriteGroupRecord;

typedef struct SpriteLibraryReadContext {
    const GameDataLoadContext *gameData;
    const SpritePixelLoadContext *pixels;
    uint32_t *pixelCursor;
} SpriteLibraryReadContext;

_Static_assert(sizeof(SpriteImageRecordContext) ==
               SpriteImageRecordBytes,
               "sprite image records retain the native 64-byte format");
_Static_assert(offsetof(SpriteImageRecordContext, bitmapId) == 0x38,
               "external SG3 bitmap index retains its native record offset");

/* The sprite manager 0x00F55BB0 in its native layout: the tag table,
   the library records, the image records and the load counters. */
typedef struct SpriteLibraryResetState {
    SpriteTagRecord tags[SpriteManagerTagCount];
    SpriteLibrary items[SpriteLibraryCount];
    SpriteImageRecordContext images[SpriteManagerImageCount];
    uint32_t tagLimits[SpriteLibraryCount];
    uint8_t *scratchPixelBuffer;
    uint8_t *alternatePixelBuffer;
    uint32_t nextTag;
    uint32_t nextImage;
    uint32_t pixelBytes;
    uint32_t loadedCount;
} SpriteLibraryResetState;

_Static_assert(offsetof(SpriteLibrary, bitmapNames) == 0x104,
               "library bitmap names keep their native record offset");
#if UINTPTR_MAX == 0xFFFFFFFFu
_Static_assert(offsetof(SpriteLibrary, pixels) == 0xCC24 &&
               offsetof(SpriteLibrary, pixelBytes) == 0xCC28 &&
               offsetof(SpriteLibrary, imageCount) == 0xCC2C &&
               offsetof(SpriteLibrary, tagCount) == 0xCC30 &&
               offsetof(SpriteLibrary, firstImage) == 0xCC34 &&
               offsetof(SpriteLibrary, firstTag) == 0xCC38 &&
               sizeof(SpriteLibrary) == 0xCC3C,
               "library records retain the native 0xCC3C-byte layout");
_Static_assert(offsetof(SpriteLibraryResetState, items) == 0x1F40 &&
               offsetof(SpriteLibraryResetState, images) == 0x180E48 &&
               offsetof(SpriteLibraryResetState, tagLimits) == 0x30F548 &&
               offsetof(SpriteLibraryResetState, scratchPixelBuffer) == 0x30F5C0 &&
               offsetof(SpriteLibraryResetState, alternatePixelBuffer) == 0x30F5C4 &&
               offsetof(SpriteLibraryResetState, nextTag) == 0x30F5C8 &&
               offsetof(SpriteLibraryResetState, nextImage) == 0x30F5CC &&
               offsetof(SpriteLibraryResetState, pixelBytes) == 0x30F5D0 &&
               offsetof(SpriteLibraryResetState, loadedCount) == 0x30F5D4,
               "the sprite manager retains the native 0x00F55BB0 layout");
#endif

typedef void (*SpriteTagSyncWarningOperation)(
    void *userData, const char *libraryName, uint32_t actualTags,
    uint32_t expectedTags);

typedef struct SpriteLibraryLoadContext {
    SpriteLibraryResetState *libraries;
    const SpriteLibraryReadContext *reader;
    SpriteImageRecordContext *images;
    SpriteTagRecord *tags;
    SpriteTagSyncWarningOperation showTagSyncWarning;
    void *warningUserData;
} SpriteLibraryLoadContext;

void SpriteLibrariesReset(
    SpriteLibraryResetState *libraries,
    const SpritePixelLoadContext *pixelContext);
uint8_t SpriteLibrariesLoadOne(
    const SpriteLibraryLoadContext *context,
    const char *const names[SpriteLibraryCount]);
uint8_t SpriteLibraryLoadFile(
    const SpriteLibraryLoadContext *context,
    const char *name, int32_t libraryIndex);
uint8_t SpriteLibraryLoadNamed(
    const SpriteLibraryLoadContext *context, const char *name);
void SpriteLibrariesLoadAll(
    const SpriteLibraryLoadContext *context,
    const char *const names[SpriteLibraryCount]);
void SphinxLoadStageLibraries(
    const SpriteLibraryLoadContext *context, int16_t stage,
    const char *const stageNames[][3], const char *fixedName);
uint8_t SpriteLibraryRead(
    const SpriteLibraryReadContext *context,
    SpriteLibrary *library, const char *name, int32_t libraryIndex,
    SpriteImageRecordContext *images, uint32_t firstImage,
    SpriteTagRecord *tags, uint32_t firstTag);
uint32_t SpriteGroupFirstImage(
    const SpriteGroupRecord *groups, int32_t group);
/* The main sprite object 0x00F55BB0 holds its images at +0x180E48
 * (0x010D69F8) and their count at +0x30F5CC (0x0126517C). */
const SpriteImageRecordContext *SpriteImageRecord(
    const SpriteImageRecordContext *images, int32_t imageCount,
    int32_t image);
uint8_t SpriteImageDimensions(
    const SpriteImageRecordContext *images, int32_t imageCount,
    int32_t image, int32_t *width, int32_t *height);
uint32_t SpriteAnimationNextFrame(
    const SpriteImageRecordContext *images, int32_t imageCount,
    const uint8_t *animationShouldAdvance, int32_t image,
    uint32_t frame);
