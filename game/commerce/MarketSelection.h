#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "building/TypeQueries.h"
#include "map/SurfaceTiles.h"
#include "building/BuildingRecord.h"

/* The bazaar inventory is the WORD array at building +0x56, indexed by the
   market slot; the slot being fetched is BYTE +0xAC. */
typedef struct MarketSelectionContext {
    BuildingRecord *buildings;          /* 0x007999D8, stride 0x108 */
    const int32_t *foodCount;   /* 0x00F53DD8 */
    const int32_t *foods;        /* 0x00F53DDC */
} MarketSelectionContext;

/* Bazaar image refresh: building records, desirability grid and the two
   bazaar sprite group bases. */
typedef struct MarketImageContext {
    MapSurfaceContext *surface;
    const BuildingRecord *buildings; /* 0x007999D8 */
    const int8_t *desirability; /* 0x00AC2D4C */
    const int32_t *fancyImage; /* 0x00F56584 */
    const int32_t *normalImage; /* 0x00F564CC */
} MarketImageContext;

/* Native 0x004673C0 (building). Places the fancy bazaar when desirability
   exceeds 30; AL is 1 only for the fancy image. */
uint8_t MarketUpdateImage(const MarketImageContext *c,
    int32_t buildingId); /* 0x004673C0 */
/* Native 0x00455CA0 takes (item, dead word, list) and always scans four
   items; its callers pass a four-item list. */
bool MarketListContains(int32_t item, const int32_t *list,
    size_t itemCount);
/* Native 0x00455E00 (building, counts, items): up to four food slots, first
   the empty ones, then those below 600. */
void MarketFoodItems(const MarketSelectionContext *c,
    int32_t buildingId, const int32_t *counts, int32_t *items);
/* Native 0x004561E0 (building, counts, nearest). */
int32_t MarketFoodDestination(const MarketSelectionContext *c,
    int32_t buildingId, const int32_t *counts, const int32_t *nearest);
/* Native 0x00456070 (building, counts, items): goods slots 8..11, first the
   empty ones, then those below 100. */
void MarketGoodsItems(const MarketSelectionContext *c,
    int32_t buildingId, const int32_t *counts, int32_t *items);
/* Native 0x004565F0 (building, counts, nearest). */
int32_t MarketGoodsDestination(const MarketSelectionContext *c,
    int32_t buildingId, const int32_t *counts, const int32_t *nearest);
