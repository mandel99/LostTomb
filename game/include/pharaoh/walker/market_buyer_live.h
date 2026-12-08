#ifndef PHARAOH_WALKER_MARKET_BUYER_LIVE_H
#define PHARAOH_WALKER_MARKET_BUYER_LIVE_H
#include <stdint.h>
#include "pharaoh/building/type_queries.h"
#include "pharaoh/walker/record_queries.h"

/* Live context of the bazaar buyer walker action, type 39. */
typedef struct PharaohMarketBuyerLive {
    void *user_data;
    void (*melee)(void *, int32_t);                                        /* 0x004B17D0 */
    void (*corpse_tick)(void *, int32_t);                                  /* 0x004B1D50 */
    void (*move)(void *, int32_t, int32_t);                                /* 0x004A5DA0 */
    void (*detach_slot)(void *, int32_t);                                  /* 0x004B3250 */
    uint8_t (*queued_for_ferry)(void *, int32_t);                          /* 0x004A35E0 */
    void (*shop)(void *, int32_t walker, int32_t bazaar, int32_t source);  /* 0x00496060 */
    const int32_t *current_walker;     /* 0x00D056F8 */
    const int32_t *orientation;        /* 0x00BCA2E0 */
    int32_t *image_direction;          /* 0x00E94E00 */
    const int32_t (*image_groups)[2];  /* 0x00F55BB4, stride 8 */
    const uint8_t *corpse_offsets;     /* 0x005D048C */
    const int32_t *walker_type_stats;  /* 0x007090D0, 56-byte entries */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers;          /* 0x00BCD5F8 */
} PharaohMarketBuyerLive;

void pharaoh_walker_market_buyer_action_live(const PharaohMarketBuyerLive *c); /* 0x00496140 */
#endif
