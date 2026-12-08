#ifndef PHARAOH_COMMERCE_MARKET_SELECTION_H
#define PHARAOH_COMMERCE_MARKET_SELECTION_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The bazaar inventory is the WORD array at building +0x56, indexed by the
   market slot; the slot being fetched is BYTE +0xAC. */
typedef struct PharaohMarketSelectionContext {
    uint8_t *buildings;          /* 0x007999D8, stride 0x108 */
    const int32_t *food_count;   /* 0x00F53DD8 */
    const int32_t *foods;        /* 0x00F53DDC */
} PharaohMarketSelectionContext;

typedef struct PharaohBazaarImage {
    bool in_use;
    int32_t id;
    int32_t x;
    int32_t y;
    int32_t size;
    int32_t grid_offset;
} PharaohBazaarImage;

bool pharaoh_market_update_image(const PharaohBazaarImage *bazaar,
    const int8_t *desirability, int8_t fancy_threshold,
    int32_t normal_image, int32_t fancy_image,
    void (*place_tiles)(void *, const PharaohBazaarImage *, int32_t),
    void *user_data);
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
