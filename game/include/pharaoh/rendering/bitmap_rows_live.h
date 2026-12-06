#ifndef PHARAOH_RENDERING_BITMAP_ROWS_LIVE_H
#define PHARAOH_RENDERING_BITMAP_ROWS_LIVE_H
#include "pharaoh/runtime/crt_heap_alloc.h"
typedef struct PharaohBitmapRowsLive {
    int32_t *width; /* 0x00E92E3C */
    int32_t *height; /* 0x00E92E40 */
    uint32_t *size; /* 0x00E92E44 */
    PharaohCrtHeapAllocContext *heap;
    PharaohCrtSmallHeapFreeContext *heap_free;
} PharaohBitmapRowsLive;
/* Native assumes a valid BMP buffer and sufficient pixel payload. */
int32_t pharaoh_bitmap_reverse_rows(const PharaohBitmapRowsLive *,uint8_t *bitmap); /* 0x004CEE00 */
#endif
