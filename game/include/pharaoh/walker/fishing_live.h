#ifndef PHARAOH_WALKER_FISHING_LIVE_H
#define PHARAOH_WALKER_FISHING_LIVE_H
#include "pharaoh/map/ferry_routing.h"
typedef struct PharaohFishingContext {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const uint8_t *players; /* 0x00EA1870, stride 0x49D8 */
    int32_t *result_x; /* 0x00D3B4E4 */
    int32_t *result_y; /* 0x00D3B4E0 */
    PharaohFerryMapContext *map;
    int16_t *slot_walkers;
    void *user_data;
    int32_t (*select_destination)(void *, int32_t, int32_t, uint8_t, int32_t, uint8_t); /* 0x00445AC0 */
} PharaohFishingContext;
int32_t pharaoh_fishing_select_destination(const PharaohFishingContext *c, int32_t building_id); /* 0x00495950 */
void pharaoh_fishing_wait_at_building(const PharaohFishingContext *c, int32_t walker_id, int32_t building_id); /* 0x004A4770 */
#endif
