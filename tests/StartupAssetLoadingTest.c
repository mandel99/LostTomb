#include "runtime/StartupAssetLoading.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

typedef struct StartupLoadFile {
    uint8_t bytes[64];
    size_t cursor;
} StartupLoadFile;

typedef struct StartupLoadProbe {
    StartupLoadFile file;
    uint8_t allocation[32];
    void *allocationResult;
    size_t allocationSize;
    unsigned int openCalls;
    unsigned int readCalls;
    unsigned int closeCalls;
    unsigned int directoryCalls;
    unsigned int clearCalls;
    unsigned int spriteCalls;
    unsigned int textCalls;
    unsigned int loadingUpdateCalls;
    unsigned int statusCalls;
    const char *directories[2];
    const char *texts[10];
    uint32_t imageIds[6];
} StartupLoadProbe;

static SpriteLibraryResetState spriteState;

static ReadOnlyFile *StartupFileOpen(void *userData,
                                              const char *filename)
{
    StartupLoadProbe *probe = (StartupLoadProbe *)userData;
    assert(strcmp(filename, "Pharaohmap.inf") == 0);
    ++probe->openCalls;
    return (ReadOnlyFile *)&probe->file;
}

static size_t StartupFileSize(void *userData, ReadOnlyFile *file)
{
    (void)userData;
    (void)file;
    return 64;
}

static size_t StartupFileRead(void *userData, void *destination,
                                size_t elementSize, size_t elementCount,
                                ReadOnlyFile *file)
{
    StartupLoadProbe *probe = (StartupLoadProbe *)userData;
    StartupLoadFile *source = (StartupLoadFile *)file;
    const size_t byteCount = elementSize * elementCount;
    assert(byteCount == sizeof(source->bytes));
    assert(source->cursor == 0);
    memcpy(destination, source->bytes, byteCount);
    source->cursor += byteCount;
    ++probe->readCalls;
    return elementCount;
}

static int32_t StartupFileSeek(void *userData, ReadOnlyFile *file,
                                 int32_t offset, int32_t origin)
{
    (void)userData;
    (void)file;
    assert(offset == 0);
    assert(origin == 0);
    return 0;
}

static void StartupFileClose(void *userData, ReadOnlyFile *file)
{
    StartupLoadProbe *probe = (StartupLoadProbe *)userData;
    (void)file;
    ++probe->closeCalls;
}

static void StartupCreateDirectory(void *userData, const char *path,
    void *securityAttributes)
{
    StartupLoadProbe *probe = (StartupLoadProbe *)userData;

    assert(securityAttributes == NULL);
    assert(probe->directoryCalls < 2);
    probe->directories[probe->directoryCalls++] = path;
}

static void *StartupAllocate(void *userData, size_t byteCount)
{
    StartupLoadProbe *probe = (StartupLoadProbe *)userData;
    probe->allocationSize = byteCount;
    return probe->allocationResult;
}

static void StartupClearSurface(void *userData)
{
    StartupLoadProbe *probe = (StartupLoadProbe *)userData;
    ++probe->clearCalls;
}

static void StartupDrawSprite(void *userData, uint32_t imageId,
                                int32_t x, int32_t y)
{
    StartupLoadProbe *probe = (StartupLoadProbe *)userData;
    assert(probe->spriteCalls < 6);
    assert(x == 17);
    assert(y == 29);
    probe->imageIds[probe->spriteCalls++] = imageId;
}

static void StartupDrawText(void *userData, const char *text)
{
    StartupLoadProbe *probe = (StartupLoadProbe *)userData;
    assert(probe->textCalls < 10);
    probe->texts[probe->textCalls++] = text;
}

static void StartupProcessLoadingUpdates(void *userData,
                                            int32_t forceUpdate)
{
    StartupLoadProbe *probe = (StartupLoadProbe *)userData;
    assert(forceUpdate == 1);
    ++probe->loadingUpdateCalls;
}

static void StartupWriteStatus(void *userData, const char *text)
{
    StartupLoadProbe *probe = (StartupLoadProbe *)userData;
    assert(strcmp(text, "OK :Setup loaded DAT files.") == 0);
    ++probe->statusCalls;
}

static void InitializeStartupContext(
    StartupAssetLoadContext *context,
    StartupAssetState *state,
    GameDataLoadContext *gameData,
    FileReadContext *files,
    TextSelection *selection,
    TextCatalog *catalog,
    SpriteLibraryLoadContext *spriteLoad,
    const FileReadOperations *fileOperations,
    const StartupAssetOperations *startupOperations,
    uint8_t *mapInfoBuffer, uint32_t screenWidth,
    uint32_t screenHeight)
{
    static char textEntries[] =
        "entry0\0entry1\0entry2\0entry3\0entry4\0entry5\0entry6\0"
        "entry7\0entry8\0entry9\0entry10\0entry11\0";
    static TextGroupIndex textIndex[TextPrimaryGroupCount];
    static SettingsFile settings;
    static GameDataLoadState loadState =
        GameDataLoadStateInitializer;

    textIndex[StartupTextGroup].textOffset = 0;
    catalog->primaryIndex[StartupTextGroup] =
        textIndex[StartupTextGroup];
    *catalog->primaryText = textEntries;
    selection->catalog = catalog;
    selection->current = textEntries;
    files->operations = fileOperations;
    files->userData = startupOperations->userData;
    gameData->files = files;
    gameData->settings = &settings;
    gameData->textSelection = selection;
    gameData->state = &loadState;
    spriteLoad->libraries = &spriteState;
    spriteLoad->images = spriteState.images;
    spriteLoad->tags = spriteState.tags;

    state->mapInfoFileBuffer = mapInfoBuffer;
    context->gameData = gameData;
    context->spriteLibraries = spriteLoad;
    context->textSelection = selection;
    context->state = state;
    context->operations = startupOperations;
    context->screenWidth = screenWidth;
    context->screenHeight = screenHeight;
    context->loadingImageX = 17;
    context->loadingImageY = 29;
    context->loadingStageImageBase = 100;
    context->loadingBackgroundImage = 55;
}

static void RunStartupSetup(int allocationSucceeds, uint32_t screenWidth,
                              uint32_t screenHeight)
{
    static const FileReadOperations fileOperations = {
        StartupFileOpen,
        StartupFileSize,
        StartupFileRead,
        StartupFileSeek,
        StartupFileClose
    };
    StartupLoadProbe probe = {0};
    StartupAssetOperations startupOperations = {
        &probe,
        StartupCreateDirectory,
        StartupAllocate,
        StartupClearSurface,
        StartupDrawSprite,
        StartupDrawText,
        StartupProcessLoadingUpdates,
        StartupWriteStatus
    };
    StartupAssetState state = {0};
    GameDataLoadContext gameData = {0};
    FileReadContext files = {0};
    TextSelection selection = {0};
    static TextCatalogStorage textStorage;
    TextCatalog catalog = {
        textStorage.primaryHeader, textStorage.primaryIndex,
        &textStorage.primaryText, textStorage.mediaIndex,
        &textStorage.mediaText
    };
    SpriteLibraryLoadContext spriteLoad = {0};
    StartupAssetLoadContext context = {0};
    uint8_t mapInfo[64] = {0};

    memset(&spriteState, 0, sizeof(spriteState));
    spriteState.loadedCount = StartupSpriteLibraryCount;
    probe.allocationResult = allocationSucceeds ? probe.allocation : NULL;
    InitializeStartupContext(&context, &state, &gameData, &files,
        &selection, &catalog, &spriteLoad, &fileOperations,
        &startupOperations, mapInfo, screenWidth, screenHeight);

    const int32_t result = StartupAssetSetup(&context);
    assert(probe.openCalls == 1);
    assert(probe.readCalls == 1);
    assert(probe.closeCalls == 1);
    assert(probe.directoryCalls == 2);
    assert(strcmp(probe.directories[0], "Save") == 0);
    assert(strcmp(probe.directories[1], "Maps") == 0);
    assert(probe.allocationSize == (allocationSucceeds ?
        1572864u : StartupPixelBufferMinimumBytes));
    assert(state.selectedCampaignId == 16);
    assert(state.startupAssetSetupFlag == 1);

    if (allocationSucceeds) {
        assert(result == 0);
        assert(state.screenPixelBuffer == probe.allocation);
        assert(probe.clearCalls == 1);
        assert(probe.spriteCalls == 6);
        assert(probe.imageIds[0] == 100u);
        assert(probe.imageIds[1] == 101u);
        assert(probe.imageIds[2] == 102u);
        assert(probe.imageIds[3] == 103u);
        assert(probe.imageIds[4] == 103u);
        assert(probe.imageIds[5] == 55u);
        assert(probe.textCalls == 10);
        assert(probe.loadingUpdateCalls == 6);
        assert(strcmp(probe.texts[0], "entry7") == 0);
        assert(strcmp(probe.texts[1], "entry7") == 0);
        assert(strcmp(probe.texts[2], "entry8") == 0);
        assert(strcmp(probe.texts[3], "entry8") == 0);
        assert(strcmp(probe.texts[4], "entry9") == 0);
        assert(strcmp(probe.texts[5], "entry9") == 0);
        assert(strcmp(probe.texts[6], "entry10") == 0);
        assert(strcmp(probe.texts[7], "entry10") == 0);
        assert(strcmp(probe.texts[8], "entry11") == 0);
        assert(strcmp(probe.texts[9], "entry11") == 0);
        assert(probe.statusCalls == 1);
    } else {
        assert(result == 1);
        assert(state.screenPixelBuffer == NULL);
        assert(probe.clearCalls == 1);
        assert(probe.spriteCalls == 1);
        assert(probe.imageIds[0] == 100u);
        assert(probe.textCalls == 2);
        assert(probe.loadingUpdateCalls == 1);
        assert(probe.statusCalls == 0);
    }
    assert(state.loadingProgressPercent == 100u);
}

int main(void)
{
    RunStartupSetup(1, 1024, 768);
    RunStartupSetup(0, 800, 600);
    return 0;
}
