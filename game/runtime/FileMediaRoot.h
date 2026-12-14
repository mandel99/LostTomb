#pragma once

#include <stdint.h>

#include "runtime/CrtErrorTranslation.h"
#include "runtime/FilePathState.h"

typedef struct FileMediaRootContext {
    FilePathState *pathState;
    char mediaDriveLetter; /* 0x00E38E62 */
    CrtErrorState *crtErrorState;
} FileMediaRootContext;

/* Native entry 0x004CE100. Selects the media-drive root only for WAV, SMK,
   and 555 paths. The extension and 40-byte fallback path are persistent
   native scratch state and must be shared by all callers. */
int32_t FileChangeToMediaRoot(
    FileMediaRootContext *context, const char *path);
