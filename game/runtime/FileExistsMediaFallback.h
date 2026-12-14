#pragma once

#include <stdint.h>

#include "runtime/FileDirectoryReset.h"
#include "runtime/FileMediaRoot.h"
#include "runtime/FileSize.h"

typedef struct FileExistsMediaFallbackContext {
    const FileSizeContext *files;
    FileMediaRootContext *mediaRoot;
    const FileDirectoryResetContext *directoryReset;
} FileExistsMediaFallbackContext;

/* Native entry 0x004CE3F0. Probes in the current directory, changes to the
   selected media root after the first miss, retries, then restores startup
   directory state before returning the retry result. */
int32_t FileExistsWithMediaFallback(
    const FileExistsMediaFallbackContext *context,
    const char *filename);
