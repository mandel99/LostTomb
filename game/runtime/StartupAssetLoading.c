#include "runtime/StartupAssetLoading.h"

#include "runtime/TextLoading.h"

#include <stdbool.h>

enum {
    StartupCampaignSelection = 16,
    StartupPixelBytesPerPixel = 2
};

static const char *const startupSpriteLibraryNames[
    StartupSpriteLibraryCount] = {
    "Pharaoh_Unloaded", "SprMain", "Hyksos", "Pharaoh_General",
    "Pharaoh_Terrain", "SPHINX1A", "SPHINX1B", "SPHINX1C", "SPHINX1D",
    "SPHINX_EXTRA", "TEMPLE_NILE", "empire", "SprAmbient", "Pharaoh_Fonts",
    "Egyptian", "SprMain2", "expansion", "PyramidDummy", "CaesareumDummy",
    "LtHouseDummy", "LibMainDummy", "LibMainDummy", "LibMainDummy",
    "LibExtra", "MausCarryoverDummy", "TombThutDummy", "AbuSimbelDummy",
    "TombTutDummy", "TombSetiDummy", "TombRamDummy"
};

static uint32_t StartupPixelBufferBytes(uint32_t width, uint32_t height)
{
    const uint32_t byteCount = width * height *
        StartupPixelBytesPerPixel;
    const bool signedResultIsNegative = (byteCount & 0x80000000u) != 0u;
    if (signedResultIsNegative || byteCount <
            StartupPixelBufferMinimumTest) {
        return StartupPixelBufferMinimumBytes;
    }
    return byteCount;
}

void LoadingScreenDrawStage(
    const StartupAssetLoadContext *context, int32_t stageIndex)
{
    if (stageIndex == 0) {
        context->operations->clearLoadingSurface(
            context->operations->userData);
    }
    context->operations->drawSprite(context->operations->userData,
        context->loadingStageImageBase + (uint32_t)stageIndex,
        context->loadingImageX, context->loadingImageY);
    context->state->loadingProgressPercent = 100;
}

void LoadingScreenDrawBackground(
    const StartupAssetLoadContext *context)
{
    context->operations->drawSprite(context->operations->userData,
        context->loadingBackgroundImage, context->loadingImageX,
        context->loadingImageY);
    context->state->loadingProgressPercent = 100;
}

static void DrawStartupText(const StartupAssetLoadContext *context,
                              int32_t entry)
{
    TextSelect(context->textSelection,
        StartupTextGroup, entry);
    context->operations->drawStatusText(context->operations->userData,
        context->textSelection->current);
}

static void DrawStartupStage(const StartupAssetLoadContext *context,
                               int32_t stageIndex, int32_t textEntry)
{
    LoadingScreenDrawStage(context, stageIndex);
    DrawStartupText(context, textEntry);
    context->operations->processLoadingUpdates(
        context->operations->userData, 1);
    /* The native redraws the selected text without selecting it again. */
    context->operations->drawStatusText(context->operations->userData,
        context->textSelection->current);
}

int32_t StartupAssetSetup(
    const StartupAssetLoadContext *context)
{
    (void)LoadGameData(context->gameData, "Pharaohmap.inf",
        context->state->mapInfoFileBuffer, 0);
    context->state->selectedCampaignId =
        StartupCampaignSelection;
    context->state->startupAssetSetupFlag = 1;
    context->operations->createDirectory(context->operations->userData,
        "Save", NULL);
    context->operations->createDirectory(context->operations->userData,
        "Maps", NULL);

    const uint32_t pixelBufferBytes = StartupPixelBufferBytes(
        context->screenWidth, context->screenHeight);
    context->state->screenPixelBuffer = (uint8_t *)
        context->operations->allocate(context->operations->userData,
            pixelBufferBytes);

    (void)SpriteLibrariesLoadOne(context->spriteLibraries,
        startupSpriteLibraryNames);
    DrawStartupStage(context, 0,
        StartupTextFirstEntry);
    if (context->state->screenPixelBuffer == NULL) {
        return 1;
    }

    (void)SpriteLibrariesLoadOne(context->spriteLibraries,
        startupSpriteLibraryNames);
    DrawStartupStage(context, 1,
        StartupTextFirstEntry + 1);

    (void)SpriteLibrariesLoadOne(context->spriteLibraries,
        startupSpriteLibraryNames);
    DrawStartupStage(context, 2,
        StartupTextFirstEntry + 2);

    for (uint32_t library = 0; library < 5; ++library) {
        (void)SpriteLibrariesLoadOne(context->spriteLibraries,
            startupSpriteLibraryNames);
    }
    DrawStartupStage(context, 3,
        StartupTextFirstEntry + 3);

    SpriteLibrariesLoadAll(context->spriteLibraries,
        startupSpriteLibraryNames);
    LoadingScreenDrawStage(context, 3);
    DrawStartupText(context, StartupTextFirstEntry + 4);
    context->operations->processLoadingUpdates(
        context->operations->userData, 1);
    context->operations->drawStatusText(context->operations->userData,
        context->textSelection->current);
    LoadingScreenDrawBackground(context);
    context->operations->processLoadingUpdates(
        context->operations->userData, 1);
    context->operations->writeStartupStatus(context->operations->userData,
        "OK :Setup loaded DAT files.");
    return 0;
}
