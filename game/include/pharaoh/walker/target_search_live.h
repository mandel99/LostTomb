#ifndef PHARAOH_WALKER_TARGET_SEARCH_LIVE_H
#define PHARAOH_WALKER_TARGET_SEARCH_LIVE_H
#include "pharaoh/map/terrain_queries.h"
typedef struct PharaohWalkerTargetSearchContext {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const int16_t *scenario_index; /* 0x00784B94 */
    const uint32_t *scenario_mode; /* 0x00784CB0 */
    const uint8_t *range_table; /* 0x005E4CD4, stride 0x30 */
    const PharaohMapRingActorSearch *search;
    int32_t (*target_predicate)(uint32_t tile, uint32_t context); /* 0x004EAE20 */
    void (*fallback)(int32_t walker); /* 0x004EC7C0 */
} PharaohWalkerTargetSearchContext;
void pharaoh_walker_search_target(const PharaohWalkerTargetSearchContext *, int32_t); /* 0x004EC990 */
#endif
