#include "runtime/FileLoading.h"
#include "runtime/GameDataLoading.h"
#include "runtime/SettingsIni.h"
#include "runtime/TextLoading.h"

#include <string.h>

enum {
    GameDataPathPrefixBytes = 3,
    SeekFromBeginning = 0
};

static ReadOnlyFile *OpenGameDataWithRetry(
    const GameDataLoadContext *context, const char *filename)
{
    const FileReadOperations *operations = context->files->operations;
    ReadOnlyFile *file = operations->open(context->files->userData,
        filename);
    if (file != NULL) {
        return file;
    }

    char *fallbackPath = context->state->fallbackPath;
    fallbackPath[0] = (char)context->settings->cdDriveLetter;
    fallbackPath[GameDataPathPrefixBytes] = '\0';
    const size_t filenameBytes = strlen(filename) + 1;
    memcpy(fallbackPath + GameDataPathPrefixBytes,
        filename, filenameBytes);

    file = operations->open(context->files->userData, fallbackPath);
    int32_t retryResult = 1;
    while (file == NULL) {
        if (retryResult != 1) {
            return NULL;
        }
        retryResult = FileLoadRetryPrompt(context->textSelection);
        file = operations->open(context->files->userData, fallbackPath);
    }
    return file;
}

int32_t GameDataFileSizeFromOffset(
    const GameDataLoadContext *context, const char *filename,
    int32_t offset)
{
    const FileReadOperations *operations = context->files->operations;
    ReadOnlyFile *file = OpenGameDataWithRetry(context, filename);
    if (file == NULL) {
        return 0;
    }

    const int32_t fileSize = (int32_t)operations->size(
        context->files->userData, file);
    operations->close(context->files->userData, file);
    return fileSize - offset;
}

int32_t LoadGameData(const GameDataLoadContext *context,
                               const char *filename, void *destination,
                               int32_t skipBytes)
{
    const FileReadOperations *operations = context->files->operations;
    ReadOnlyFile *file = OpenGameDataWithRetry(context, filename);
    if (file == NULL) {
        return 0;
    }

    const uint32_t fileSize = (uint32_t)operations->size(
        context->files->userData, file);
    (void)operations->seek(context->files->userData, file,
        (int32_t)skipBytes, SeekFromBeginning);
    const uint32_t bytesToRead = fileSize - (uint32_t)skipBytes;
    (void)operations->read(context->files->userData, destination, 1,
        bytesToRead, file);
    operations->close(context->files->userData, file);
    return 1;
}
