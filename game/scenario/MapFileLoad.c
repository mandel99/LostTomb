#include "scenario/MapFileLoad.h"

int32_t MapFileLoad(
    const MapFileLoadContext *context, const char *path, int32_t mode)
{
    const FileSizeOperations *const files =
        context->files->operations;
    const MapFileLoadOperations *const operations =
        context->operations;
    int32_t fileHandle;

    operations->restoreApplicationDirectory(operations->userData);
    operations->loadScenarioSettings(operations->userData);
    fileHandle = files->openFile(context->files->userData, path,
        FileOpenFlagsNative8000);
    if (fileHandle == -1) return 1;

    operations->parseMapFile(operations->userData, fileHandle);
    (void)files->closeFile(context->files->userData, fileHandle);
    *context->currentMapEnvironment =
        (int32_t)*context->selectedEnvironment;
    if (mode == 0) {
        operations->initializeMapAssets(operations->userData);
    }
    if (*context->ratingUpdateEnabled == 1) {
        *context->storedMonumentRating = operations->calculateMonumentRating(
            operations->userData, 1);
    }
    return 0;
}
