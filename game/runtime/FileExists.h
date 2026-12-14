#pragma once

#include <stdint.h>

#include "runtime/FileDirectoryReset.h"
#include "runtime/FileSize.h"

/* Native entry 0x004CE450. Restores the saved directory before probing the
   filename and returns one only when the native open helper returns >= 0. */
int32_t FileExists(const FileSizeContext *files,
                            const FileDirectoryResetContext *directory,
                            const char *filename);
