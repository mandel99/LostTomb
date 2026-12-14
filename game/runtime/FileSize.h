#pragma once

#include <stdint.h>

enum { FileOpenFlagsNative8000 = 0x8000 };

typedef struct FileSizeOperations {
    int32_t (*openFile)(void *userData, const char *filename,
                         uint32_t nativeFlags); /* 0x00568EAB */
    int32_t (*getFileSize)(void *userData,
        int32_t fileHandle); /* 0x0056B1B6 */
    int32_t (*closeFile)(void *userData,
        int32_t fileHandle); /* 0x005647EB */
} FileSizeOperations;

typedef struct FileSizeContext {
    const FileSizeOperations *operations;
    void *userData;
} FileSizeContext;

/* Native entry 0x004CED50. The caller supplies the file backend used by the
   executable's open, length, and close helpers. */
int32_t FileSize(const FileSizeContext *context,
                          const char *filename);
