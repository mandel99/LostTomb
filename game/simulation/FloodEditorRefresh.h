#pragma once

#include <stdint.h>

typedef struct FloodEditorRefreshOperations {
    void *userData;
    void (*normalizeFloodplain)(void *);                     /* 0x00478420 */
    void (*revalidateWater)(void *);                         /* 0x00486E70 */
    void (*refreshTiles)(void *);                            /* 0x004DEA50 */
    void (*buildFloods)(void *, int32_t x0, int32_t y0, int32_t x1, int32_t y1); /* 0x004BE160 */
    void (*refreshFertility)(void *);                        /* 0x00489030 */
} FloodEditorRefreshOperations;

typedef struct FloodEditorRefreshState {
    const uint8_t *currentWindow;         /* 0x00E38DDA */
    const uint32_t *editorActive;         /* 0x00605A3C */
    const int32_t *mapWidth, *mapHeight; /* 0x00BCA2D0/0x00BCA2D4 */
} FloodEditorRefreshState;

/* Complete typed C translation of Pharaoh.exe 0x00406090: in the editor's city
   view, rebuild floodplain, water images, tiles, flood lists and fertility. */
void FloodEditorRefresh(const FloodEditorRefreshState *s,
    const FloodEditorRefreshOperations *o);
