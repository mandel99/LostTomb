#ifndef PHARAOH_WALKER_FISHING_TRADE_LIVE_H
#define PHARAOH_WALKER_FISHING_TRADE_LIVE_H
#include "pharaoh/building/type_queries.h"
#include "pharaoh/ui/walker_phrase_live.h"

typedef struct PharaohFishingTradeLive {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const PharaohWalkerPhraseResource *resources; /* 0x0077AF00, stride 0x58 */
    const uint8_t *players; /* 0x00EA1870, stride 0x49D8 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    void *user;
    int32_t (*select_destination)(void *, int32_t x, int32_t y,
        uint8_t boat_kind, int32_t distance, uint8_t network); /* 0x00445670 */
} PharaohFishingTradeLive;
int32_t pharaoh_fishing_trade_select_destination(const PharaohFishingTradeLive *, int32_t building_id); /* 0x00495840 */
#endif
