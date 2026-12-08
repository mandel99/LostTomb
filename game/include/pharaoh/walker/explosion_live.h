#ifndef PHARAOH_EXPLOSION_LIVE_H
#define PHARAOH_EXPLOSION_LIVE_H
#include "pharaoh/walker/record_queries.h"

/* Walker type 6: the dust cloud of a collapse or fire. A large cloud
   (field +0x15C set) plays sprite group 589 for 20 frames at one or two
   ticks a frame by walker parity; a small one plays group 582 for 15
   frames at three ticks a frame. It drifts cross country and dies when the
   animation ends. */
typedef struct PharaohExplosionLive {
    void *user_data;
    int32_t (*move_cross_country)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *image_groups; /* 0x00F55BB4, 8-byte entries */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohExplosionLive;

void pharaoh_walker_explosion_action_live(const PharaohExplosionLive *c); /* 0x0048C200 */
#endif
