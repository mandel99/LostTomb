#pragma once
#include "runtime/CrtHeapAlloc.h"
typedef struct BitmapRowsLive {
    int32_t *width; /* 0x00E92E3C */
    int32_t *height; /* 0x00E92E40 */
    uint32_t *size; /* 0x00E92E44 */
    CrtHeapAllocContext *heap;
    CrtSmallHeapFreeContext *heapFree;
} BitmapRowsLive;
/* Native assumes a valid BMP buffer and sufficient pixel payload. */
int32_t BitmapReverseRows(const BitmapRowsLive *,uint8_t *bitmap); /* 0x004CEE00 */
