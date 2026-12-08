#ifndef PHARAOH_CARAVAN_DONKEY_LIVE_H
#define PHARAOH_CARAVAN_DONKEY_LIVE_H
#include "pharaoh/walker/record_queries.h"

typedef struct PharaohCaravanDonkeyLive {
    void *user_data;
    int32_t (*caravan_leader)(void *, int32_t walker); /* 0x00492360 */
    void (*follow)(void *, int32_t walker, int32_t leader, int32_t steps); /* 0x004B22E0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *walk_image; /* 0x00F55E8C */
    const int32_t *corpse_image; /* 0x00F55E94 */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohCaravanDonkeyLive;
void pharaoh_walker_caravan_donkey_action_live(const PharaohCaravanDonkeyLive *c); /* 0x004923A0 */
#endif
