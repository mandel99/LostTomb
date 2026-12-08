#ifndef PHARAOH_SLED_LIVE_H
#define PHARAOH_SLED_LIVE_H
#include "pharaoh/walker/record_queries.h"

typedef struct PharaohSledLive {
    void *user_data;
    int32_t (*sled_of_puller)(void *,int32_t,int32_t *); /* 0x004A34F0 */
    void (*follow_closely)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004B23C0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    const int32_t *image_groups; /* 0x00F55BB4, 8-byte entries */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohSledLive;
void pharaoh_walker_sled_action_live(const PharaohSledLive *c); /* 0x004AB980 */
#endif
