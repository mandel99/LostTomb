#ifndef PHARAOH_SIMULATION_FLOOD_EDITOR_REFRESH_H
#define PHARAOH_SIMULATION_FLOOD_EDITOR_REFRESH_H

#include <stdint.h>

typedef struct PharaohFloodEditorRefreshOperations {
    void *user_data;
    void (*normalize_floodplain)(void *);                     /* 0x00478420 */
    void (*revalidate_water)(void *);                         /* 0x00486E70 */
    void (*refresh_tiles)(void *);                            /* 0x004DEA50 */
    void (*build_floods)(void *, int32_t x0, int32_t y0, int32_t x1, int32_t y1); /* 0x004BE160 */
    void (*refresh_fertility)(void *);                        /* 0x00489030 */
} PharaohFloodEditorRefreshOperations;

typedef struct PharaohFloodEditorRefreshState {
    const uint8_t *current_window;         /* 0x00E38DDA */
    const uint32_t *editor_active;         /* 0x00605A3C */
    const int32_t *map_width, *map_height; /* 0x00BCA2D0/0x00BCA2D4 */
} PharaohFloodEditorRefreshState;

/* Complete typed C translation of Pharaoh.exe 0x00406090: in the editor's city
   view, rebuild floodplain, water images, tiles, flood lists and fertility. */
void pharaoh_flood_editor_refresh(const PharaohFloodEditorRefreshState *s,
    const PharaohFloodEditorRefreshOperations *o);

#endif
