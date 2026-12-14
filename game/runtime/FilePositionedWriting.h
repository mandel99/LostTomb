#pragma once

#include <stdint.h>

#include "runtime/FileWriting.h"

enum {
    FilePositionedWriteOpenFlags = 0x8101,
    FilePositionedWritePermissions = 0x0180,
    FileSeekFromEnd = 2
};

typedef struct FilePositionedWriteOperations {
    int32_t (*seek)(void *userData, int32_t descriptor,
                    int32_t offset, int32_t origin); /* 0x005662E3 */
} FilePositionedWriteOperations;

typedef struct FilePositionedWriteContext {
    const FileWriteContext *fileWriter;
    const FilePositionedWriteOperations *operations;
} FilePositionedWriteContext;

/* Native entry 0x004CE920. A failed seek returns zero and leaves the open
   descriptor unclosed, matching the executable's behavior. */
int32_t FileWritePart(
    const FilePositionedWriteContext *context, const char *path,
    const void *buffer, int32_t byteCount, int32_t offset);

/* Native entry 0x004CE980. Seeks to end with origin 2 before writing; a
   failed seek returns zero without closing the descriptor. */
int32_t FileAppend(
    const FilePositionedWriteContext *context, const char *path,
    const void *buffer, int32_t byteCount);
