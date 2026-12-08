#ifndef PHARAOH_COMMERCE_MARKET_SELECTION_H
#define PHARAOH_COMMERCE_MARKET_SELECTION_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "pharaoh/building/type_queries.h"
#include "pharaoh/map/surface_tiles.h"

/* The bazaar inventory is the WORD array at building +0x56, indexed by the
   market slot; the slot being fetched is BYTE +0xAC. */
typedef struct PharaohMarketSelectionContext {
    uint8_t *buildings;          /* 0x007999D8, stride 0x108 */
    const int32_t *food_count;   /* 0x00F53DD8 */
    const int32_t *foods;        /* 0x00F53DDC */
} PharaohMarketSelectionContext;

/* Bazaar image refresh: building records, desirability grid and the two
   bazaar sprite group bases. */
typedef struct PharaohMarketImageContext {
    PharaohMapSurfaceContext *surface;
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const int8_t *desirability; /* 0x00AC2D4C */
    const int32_t *fancy_image; /* 0x00F56584 */
    const int32_t *normal_image; /* 0x00F564CC */
} PharaohMarketImageContext;

/* Native 0x004673C0 (building). Places the fancy bazaar when desirability
   exceeds 30; AL is 1 only for the fancy image. */
uint8_t pharaoh_market_update_image(const PharaohMarketImageContext *c,
    int32_t building_id); /* 0x004673C0 */
/* Native 0x00455CA0 takes (item, dead word, list) and always scans four
   items; its callers pass a four-item list. */
bool pharaoh_market_list_contains(int32_t item, const int32_t *list,
    size_t item_count);
/* Native 0x00455E00 (building, counts, items): up to four food slots, first
   the empty ones, then those below 600. */
void pharaoh_market_food_items(const PharaohMarketSelectionContext *c,
    int32_t building_id, const int32_t *counts, int32_t *items);
/* Native 0x004561E0 (building, counts, nearest). */
int32_t pharaoh_market_food_destination(const PharaohMarketSelectionContext *c,
    int32_t building_id, const int32_t *counts, const int32_t *nearest);
/* Native 0x00456070 (building, counts, items): goods slots 8..11, first the
   empty ones, then those below 100. */
void pharaoh_market_goods_items(const PharaohMarketSelectionContext *c,
    int32_t building_id, const int32_t *counts, int32_t *items);
/* Native 0x004565F0 (building, counts, nearest). */
int32_t pharaoh_market_goods_destination(const PharaohMarketSelectionContext *c,
    int32_t building_id, const int32_t *counts, const int32_t *nearest);

#endif
