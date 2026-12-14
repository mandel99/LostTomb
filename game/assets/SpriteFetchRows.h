#pragma once
#include "runtime/FileReadPart.h"

typedef struct SpriteFetchRowsContext {
    const FileReadPartContext *files;
    int16_t sourceWidth;
    const int32_t *pixelMode;
    uint8_t *const *cachePixels;
} SpriteFetchRowsContext;

/* Native0053F7D0. The filename is relative to data\\; the native555 extension
 * replacement and file/media fallback order are retained. Paths must fit260. */
int32_t SpriteFetchRows(const SpriteFetchRowsContext *context,
    const char *name,uint8_t *destination,int32_t rowBytes,
    int32_t rows,int32_t fileOffset);
