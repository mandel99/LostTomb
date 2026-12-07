#ifndef PHARAOH_COMMERCE_MARKET_STORAGE_SEARCH_H
#define PHARAOH_COMMERCE_MARKET_STORAGE_SEARCH_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/commerce/market_selection.h"
#include "pharaoh/commerce/storage_source.h"

typedef struct PharaohMarketStorageSearchContext {
    PharaohBuildingTypeRecord *buildings;
    const PharaohStorageSourceSlot *slots;   /* 0x007900BC */
    const int32_t *slot_count;               /* 0x0078D788 */
    const uint8_t *players;                  /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;          /* 0x00EAAC28 */
    const int32_t *kingdom_supplies_grain;   /* 0x00784BBC */
    int32_t *distance_x, *distance_y;        /* 0x00D3B4FC/0x00D3B4F8 */
    int32_t *counts;                         /* 0x0096E644, 27 slots */
    int32_t *tiles;                          /* 0x0089B744, 27 x 4000 */
    int32_t *storages;                       /* 0x00904EC4, 27 x 4000 */
    int32_t *nearest;                        /* 0x0089B6D8, 27 slots */
    const int32_t *grid_start;               /* 0x00BCA2D8 */
    const int32_t *route_distance;           /* 0x00EED760 */
    void (*calculate_distances)(void *user_data, int32_t x, int32_t y); /* 0x00519A30 */
    void *user_data;
    const int32_t *food_count;               /* 0x00F53DD8 */
    const int32_t *foods;                    /* 0x00F53DDC */
} PharaohMarketStorageSearchContext;

/* Complete typed C translation of Pharaoh.exe 0x00456FC0: collect granary and
   storage yard sources within 40 tiles of the bazaar, keep the nearest routed
   one per market slot and choose the food (goods: goods) destination. */
int32_t pharaoh_market_find_storage_destination(PharaohMarketStorageSearchContext *c,
    int32_t bazaar_id, uint8_t goods, int32_t items[4], uint8_t *routes_ready);

#endif
