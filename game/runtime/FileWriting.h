#pragma once

#include <stdint.h>

enum {
    FileWriteOpenFlags = 0x8301,
    FileWritePermissions = 0x0180
};

typedef struct FileWriteOperations {
    int32_t (*open)(void *userData, const char *path, uint32_t flags,
                    uint32_t permissions); /* 0x00568EAB */
    int32_t (*write)(void *userData, int32_t descriptor,
                     const void *buffer, uint32_t byteCount); /* 0x005664D5 */
    int32_t (*close)(void *userData, int32_t descriptor); /* 0x005647EB */
} FileWriteOperations;

typedef struct FileWriteContext {
    const FileWriteOperations *operations;
    void *userData;
} FileWriteContext;

/* Typed translation of native 0x004CED90. Write and close return values are
   intentionally ignored, matching the executable's caller-visible result. */
int32_t FileWriteAll(const FileWriteContext *context,
                               const char *path, const void *buffer,
                               uint32_t byteCount);
