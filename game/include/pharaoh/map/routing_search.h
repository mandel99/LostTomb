#ifndef PHARAOH_MAP_ROUTING_SEARCH_H
#define PHARAOH_MAP_ROUTING_SEARCH_H

#include <stdint.h>

enum {
    PHARAOH_ROUTING_GRID_WIDTH = 228,
    PHARAOH_ROUTING_GRID_CELLS = 0xcb10
};

typedef int32_t (*PharaohRoutingTileQuery)(void *user_data,
    int32_t grid_offset);

typedef struct PharaohRoutingSearchState {
    int32_t *distance;              /* 0x00EED760 */
    int32_t *queue_items;           /* 0x00F203A0 */
    const int8_t *land_citizen;     /* 0x00EE0C50 */
    const uint32_t *terrain;        /* 0x00AF598C */
    int32_t grid_start;             /* 0x00BCA2D8 */
    int32_t source_offset;          /* 0x00EAE004 */
    int32_t queue_head;             /* 0x00EAE00C */
    int32_t queue_tail;             /* 0x00EAE008 */
    int32_t total_routes_calculated; /* 0x00EADFD4 */
    PharaohRoutingTileQuery no_fighting_friendly; /* 0x0051AFF0 */
    void *user_data;
} PharaohRoutingSearchState;

int32_t pharaoh_map_routing_citizen_find_first_of_any(
    PharaohRoutingSearchState *state, int32_t source_x, int32_t source_y,
    const int32_t *target_offsets, int32_t target_count);

#endif
