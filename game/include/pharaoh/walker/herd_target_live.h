#ifndef PHARAOH_HERD_TARGET_LIVE_H
#define PHARAOH_HERD_TARGET_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/map/route_targets_and_paths.h"
typedef struct PharaohHerdTargetContext {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *map_origin; /* 0x00BCA2D8 */
    int16_t *slot_walkers;
    const PharaohAnimalRoutingContext *routing;
} PharaohHerdTargetContext;
int32_t pharaoh_herd_find_reachable_target(const PharaohHerdTargetContext *c,int32_t x,int32_t y,int32_t maximum_length); /* 0x004A2320 */
#endif
