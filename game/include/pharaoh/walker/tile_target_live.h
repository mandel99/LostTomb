#ifndef PHARAOH_TILE_TARGET_LIVE_H
#define PHARAOH_TILE_TARGET_LIVE_H
#include "pharaoh/walker/record_queries.h"

/* Ring-search predicate of the walker target search (Pharaoh.exe 0x004EAE20). */
typedef struct PharaohTileTargetLive {
    void *user_data;
    uint8_t (*is_boat)(void *,int32_t); /* 0x004EADA0 */
    const int16_t *walker_grid; /* 0x00B350DC */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohTileTargetLive;
int32_t pharaoh_walker_tile_target_live(const PharaohTileTargetLive *c,int32_t grid_offset,int32_t self_id); /* 0x004EAE20 */
#endif
