#pragma once

#include <stdint.h>

#include "runtime/FileDirectoryReset.h"
#include "runtime/FileMediaRoot.h"
#include "runtime/FileSize.h"
#include "runtime/TextLoading.h"

typedef struct FileReadPartOperations {
    int32_t (*seekFile)(void *userData, int32_t fileHandle,
                         int32_t offset, int32_t origin);
    int32_t (*readFile)(void *userData, int32_t fileHandle,
                         void *destination, uint32_t byteCount);
} FileReadPartOperations;

typedef struct FileReadPartContext {
    const FileSizeContext *files;
    const FileReadPartOperations *operations;
    void *userData;
    FileMediaRootContext *mediaRoot;
    const FileDirectoryResetContext *directoryReset;
    TextSelection *retryTextSelection;
    /* Persistent native C:\\ buffer: bytes 1 and 2 are initialized to ":\\". */
    char *mediaPrefixedPath;
} FileReadPartContext;

/* Native entry 0x004CE480. Tries the path, the selected media drive, the
   optional 555\\ folder, then the media-root fallback before restoring the
   startup directory. The media-prefixed path is persistent caller storage. */
int32_t FileReadPart(const FileReadPartContext *context,
                               const char *path, void *destination,
                               int32_t byteCount, int32_t offset);
