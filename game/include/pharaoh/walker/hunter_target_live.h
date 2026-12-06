#ifndef PHARAOH_HUNTER_TARGET_LIVE_H
#define PHARAOH_HUNTER_TARGET_LIVE_H
#include "pharaoh/map/terrain_queries.h"
#include "pharaoh/core/crt_random.h"
typedef struct PharaohHunterRule {int32_t delay,radius;uint8_t reserved[40];} PharaohHunterRule;
typedef struct PharaohHunterTargetContext {
    PharaohWalkerQueryRecord *walkers; /* BCD5F8 */
    const int16_t *difficulty; /* 784B94 */
    const uint32_t *mode; /* 784CB0 */
    const PharaohHunterRule *rules; /* 5E4CD0 */
    PharaohCrtRandom *random; /* 0x00604950 */
    const PharaohMapRingActorSearch *search;
    PharaohMapRingTileCallback callback; /* 004EAE20 */
    void *user;
    uint32_t (*time_ms)(void *);
} PharaohHunterTargetContext;
uint32_t pharaoh_walker_hunter_target_live(PharaohHunterTargetContext *c,int32_t id);
#endif
