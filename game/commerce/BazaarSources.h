#pragma once

#include <stdint.h>
#include "commerce/StorageQueries.h"
#include "scenario/PlayerRecord.h"
#include "building/BuildingRecord.h"
#include "walker/WalkerRecord.h"

typedef struct BazaarSourceOperations {
    void *userData;
    int32_t (*storageAmount)(void *, int32_t building, int32_t resource);    /* 0x0045D510 */
    int32_t (*nearestTile)(void *, int32_t x, int32_t y, const int32_t *tiles, int32_t count); /* 0x00519E30, 1-based */
    int32_t (*followLink)(void *, int32_t building);                         /* 0x00475B50 */
} BazaarSourceOperations;

typedef struct BazaarSourceContext {
    BuildingRecord *buildings;                  /* 0x007999D8, stride 0x108 */
    const WalkerRecord *walkers;              /* 0x00BCD5F8, stride 0x184, home WORD +0x5A */
    const BuildingStorageRecord *storages; /* 0x007900B8 */
    const int32_t *storageCount;        /* 0x0078D788 */
    const CityRecord *players;              /* 0x00EA1870 */
    const uint32_t *currentPlayer;      /* 0x00EAAC28 */
    /* editorActive is the platform binding's former name; drop it once
       that initializer uses kingdomSuppliesGrain. */
    union { const uint32_t *kingdomSuppliesGrain, *editorActive; }; /* 0x00784BBC */
    int32_t *distanceX, *distanceY;    /* 0x00D3B4FC/0x00D3B4F8 */
    const int32_t *mapGridStart;       /* 0x00BCA2D8 */
    int32_t *counts;                     /* 0x0096E644, [27] */
    int32_t (*tiles)[4000];              /* 0x0089B744, [27][4000] */
    int32_t (*sources)[4000];            /* 0x00904EC4, [27][4000] */
    int32_t *selected;                   /* 0x0089B6D8, [27] */
} BazaarSourceContext;

/* Complete typed C translation of Pharaoh.exe 0x00456760: lists, per good,
   the granaries and storage yards within 40 tiles of bazaar `building` (same
   network for granaries) that hold goods the bazaar accepts and lacks
   (< 20000), picks the nearest source of each, then drops the luxury goods
   whose buyer `walker` home countdown (+0x9E[4]) has expired. */
void BazaarFindSources(const BazaarSourceContext *c,
    const BazaarSourceOperations *o, int32_t walker, int32_t building);
