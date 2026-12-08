#ifndef PHARAOH_FISHING_SPOT_LIVE_H
#define PHARAOH_FISHING_SPOT_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/runtime/random_generator.h"
#include "pharaoh/core/crt_random.h"

typedef struct PharaohFishingSpotLive {
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *spot_image; /* 0x00F56DFC */
    PharaohRandomGeneratorContext random; /* values 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    PharaohCrtRandom *crt_random; /* 0x00604950 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohFishingSpotLive;
void pharaoh_walker_fishing_spot_action_live(const PharaohFishingSpotLive *c); /* 0x004AF140 */
#endif
