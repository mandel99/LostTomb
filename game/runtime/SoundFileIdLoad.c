#include "runtime/SoundFileIdLoad.h"

#include <string.h>

enum {
    SoundFileFallbackPathCapacity = 260,
    SoundFileOpenFlags = 0x40
};

static const char soundFileBinaryReadMode[] = "rb";

uint32_t SoundFileIdLoad(
    const SoundFileIdLoadContext *context, const char *path)
{
    char fallbackPath[SoundFileFallbackPathCapacity];
    const char *registeredPath = path;
    void *file = context->fileOperations->openFile(
        context->fileOperations->userData, path,
        soundFileBinaryReadMode, SoundFileOpenFlags);
    int32_t copyPath = 0;
    int32_t fileId;

    if (file == NULL) {
        fallbackPath[0] = (char)context->fallbackDriveLetter;
        fallbackPath[1] = ':';
        fallbackPath[2] = '\\';
        memcpy(&fallbackPath[3], path, strlen(path) + 1u);

        file = context->fileOperations->openFile(
            context->fileOperations->userData, fallbackPath,
            soundFileBinaryReadMode, SoundFileOpenFlags);
        if (file == NULL) {
            return UINT32_MAX;
        }

        registeredPath = fallbackPath;
        copyPath = 1;
    }

    fileId = SoundFileTableAdd(context->table,
        registeredPath, copyPath, context->memory);
    context->fileOperations->closeFile(
        context->fileOperations->userData, file);
    return (uint32_t)fileId;
}
