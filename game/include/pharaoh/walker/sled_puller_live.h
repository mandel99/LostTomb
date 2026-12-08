#ifndef PHARAOH_SLED_PULLER_LIVE_H
#define PHARAOH_SLED_PULLER_LIVE_H
#include "pharaoh/walker/record_queries.h"

typedef struct PharaohSledPullerLive {
    void *user_data;
    int32_t (*sled_of_puller)(void *,int32_t,int32_t *); /* 0x004A34F0 */
    void (*follow_closely)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004B23C0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    const int32_t *pull_image; /* 0x00F560B4 */
    const int32_t *walk_image; /* 0x00F560BC */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohSledPullerLive;
void pharaoh_walker_sled_puller_action_live(const PharaohSledPullerLive *c); /* 0x004AF2C0 */
#endif
