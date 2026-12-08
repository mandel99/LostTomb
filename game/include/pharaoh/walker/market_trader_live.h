#ifndef PHARAOH_MARKET_TRADER_LIVE_H
#define PHARAOH_MARKET_TRADER_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"

typedef struct PharaohMarketTraderLive {
    void *user_data;
    int32_t (*food_stock)(void *, int32_t building); /* 0x004578B0 */
    int32_t (*goods_stock)(void *, int32_t building); /* 0x004579D0 */
    void (*roam)(void *); /* 0x00493610, its pushed argument is unused */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *walk_image; /* 0x00F55D7C */
    const int32_t *corpse_image; /* 0x00F55D84 */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohMarketTraderLive;
void pharaoh_walker_market_trader_action_live(const PharaohMarketTraderLive *c); /* 0x00493EC0 */
#endif
