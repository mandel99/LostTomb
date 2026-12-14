#pragma once

#include <stdint.h>
#include "commerce/StorageQueries.h"
#include "scenario/PlayerRecord.h"
#include "building/BuildingRecord.h"

typedef struct StorageGatheringOperations {
    void *userData;
    int32_t (*storageAmount)(void *, int32_t building, int32_t resource);     /* 0x0045D510 */
    int32_t (*gatheringSource)(void *, int32_t building, int32_t resource, int32_t flags); /* 0x0045BB50 */
} StorageGatheringOperations;

typedef struct StorageGatheringContext {
    const BuildingRecord *buildings;               /* 0x007999D8, stride 0x108 */
    const BuildingStorageRecord *storages; /* 0x007900B8 */
    const CityRecord *players;                 /* 0x00EA1870 */
    const uint32_t *currentPlayer;         /* 0x00EAAC28 */
    int32_t *roadX, *roadY;               /* 0x00D3B4E4/0x00D3B4E0, preserved */
    const int32_t *granaryCount;           /* 0x00F53DD8 */
    const int32_t *granaryResources;       /* 0x00F53DDC */
    const int32_t *yardCount;              /* 0x00F53E6C */
    const int32_t *yardResources;          /* 0x00F53E70 */
} StorageGatheringContext;

/* Complete typed C translation of Pharaoh.exe 0x0045B880: the two
   resources with the lowest fill percentage among those the granary or yard
   is set to get (policy 2) and that have a gathering source, shifting the
   previous best into the second slot. Outputs keep their inputs otherwise. */
void StorageGatheringRank(const StorageGatheringContext *c,
    const StorageGatheringOperations *o, int32_t building, int32_t *firstResource,
    int32_t *secondResource, int32_t *firstPercent, int32_t *secondPercent,
    int32_t *firstSource, int32_t *secondSource);
