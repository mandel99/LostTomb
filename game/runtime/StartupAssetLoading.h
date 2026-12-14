#pragma once

#include "assets/SpriteLibraries.h"
#include "runtime/GameDataLoading.h"

#include <stddef.h>
#include <stdint.h>

enum {
    StartupSpriteLibraryCount = 30,
    StartupTextGroup = 11,
    StartupTextFirstEntry = 7,
    StartupPixelBufferMinimumBytes = 1200000,
    StartupPixelBufferMinimumTest = 1200001
};

typedef struct StartupAssetState {
    uint8_t *mapInfoFileBuffer;
    uint8_t *screenPixelBuffer; /* 0x00E92E1C */
    uint32_t loadingProgressPercent; /* 0x00F53F28 */
    int32_t selectedCampaignId;
    uint32_t startupAssetSetupFlag;
} StartupAssetState;

typedef struct StartupAssetOperations {
    void *userData;
    /* CreateDirectoryA through its import slot; the native passes no
       security attributes. */
    void (*createDirectory)(void *userData, const char *path,
        void *securityAttributes);                         /* 0x0056F078 */
    void *(*allocate)(void *userData, size_t byteCount); /* 0x00561B68 */
    void (*clearLoadingSurface)(void *userData); /* 0x004CF1C0 */
    void (*drawSprite)(void *userData, uint32_t imageId, int32_t x,
                        int32_t y); /* 0x0053E590 */
    void (*drawStatusText)(void *userData, const char *text); /* 0x004CF7B0 */
    void (*processLoadingUpdates)(void *userData,
        int32_t forceUpdate);                              /* 0x004D0280 */
    void (*writeStartupStatus)(void *userData, const char *text); /* 0x004CE6E0 */
} StartupAssetOperations;

typedef struct StartupAssetLoadContext {
    const GameDataLoadContext *gameData;
    const SpriteLibraryLoadContext *spriteLibraries;
    TextSelection *textSelection;
    StartupAssetState *state;
    const StartupAssetOperations *operations;
    uint32_t screenWidth;
    uint32_t screenHeight;
    int32_t loadingImageX; /* 0x00E38DA8 */
    int32_t loadingImageY; /* 0x00E38DA4 */
    uint32_t loadingStageImageBase; /* 0x00F55C3C */
    uint32_t loadingBackgroundImage; /* 0x00F5732C */
} StartupAssetLoadContext;

void LoadingScreenDrawStage(
    const StartupAssetLoadContext *context, int32_t stageIndex);
void LoadingScreenDrawBackground(
    const StartupAssetLoadContext *context);
int32_t StartupAssetSetup(
    const StartupAssetLoadContext *context);
