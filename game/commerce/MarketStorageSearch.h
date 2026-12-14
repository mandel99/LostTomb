#pragma once

#include <stddef.h>
#include <stdint.h>

#include "commerce/StorageQueries.h"
#include "commerce/MarketSelection.h"
#include "commerce/StorageSource.h"
#include "scenario/PlayerRecord.h"

typedef struct MarketStorageSearchContext {
    BuildingRecord *buildings;
    const BuildingStorageRecord *slots; /* 0x007900B8 */
    const int32_t *slotCount;               /* 0x0078D788 */
    const CityRecord *players;                  /* 0x00EA1870 */
    const uint32_t *currentPlayer;          /* 0x00EAAC28 */
    const int32_t *kingdomSuppliesGrain;   /* 0x00784BBC */
    int32_t *distanceX, *distanceY;        /* 0x00D3B4FC/0x00D3B4F8 */
    int32_t *counts;                         /* 0x0096E644, 27 slots */
    int32_t *tiles;                          /* 0x0089B744, 27 x 4000 */
    int32_t *storages;                       /* 0x00904EC4, 27 x 4000 */
    int32_t *nearest;                        /* 0x0089B6D8, 27 slots */
    const int32_t *gridStart;               /* 0x00BCA2D8 */
    const int32_t *routeDistance;           /* 0x00EED760 */
    void (*calculateDistances)(void *userData, int32_t x, int32_t y); /* 0x00519A30 */
    void *userData;
    const int32_t *foodCount;               /* 0x00F53DD8 */
    const int32_t *foods;                    /* 0x00F53DDC */
} MarketStorageSearchContext;

/* Complete typed C translation of Pharaoh.exe 0x00456FC0: collect granary and
   storage yard sources within 40 tiles of the bazaar, keep the nearest routed
   one per market slot and choose the food (goods: goods) destination. */
int32_t MarketFindStorageDestination(MarketStorageSearchContext *c,
    int32_t bazaarId, uint8_t goods, int32_t items[4], uint8_t *routesReady);
