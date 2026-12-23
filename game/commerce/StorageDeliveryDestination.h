#pragma once

#include <stdint.h>
#include "commerce/StorageQueries.h"
#include "building/ModelTypes.h"
#include "scenario/PlayerRecord.h"
#include "building/BuildingRecord.h"
#include "walker/WalkerRecord.h"

typedef struct StorageDestinationOperations {
    void *userData;
    int32_t (*followLink)(void *, int32_t building);                               /* 0x00475B50 */
    int32_t (*storageAmount)(void *, int32_t building, int32_t resource);          /* 0x0045D510 */
    /* 0x00480180: writes the road tile to 0x00D3B4E4 (x) and 0x00D3B4E0 (y). */
    int32_t (*roadAccess)(void *, int32_t x, int32_t y, int32_t size);
    int32_t (*nearest)(void *, uint32_t walker, const int32_t *tiles, int32_t count); /* 0x004B28F0, 1-based */
} StorageDestinationOperations;

typedef struct StorageDestinationContext {
    const BuildingRecord *buildings;            /* 0x007999D8, stride 0x108 */
    const int32_t *highestBuilding;     /* 0x0078D790 */
    const BuildingStorageRecord *storages; /* 0x007900B8 */
    const BuildingModelRecord *buildingModels; /* 0x00705EA4 */
    int32_t *understaffed;               /* 0x00D05628 */
    int32_t *roadX, *roadY;            /* 0x00D3B4E4/0x00D3B4E0 */
    const int32_t *mapGridStart;       /* 0x00BCA2D8 */
    int32_t *candidateCount;            /* 0x0096E6B0 */
    int32_t *candidateTiles;            /* 0x0096E6B4 */
    int32_t *candidateBuildings;        /* 0x00972534 */
} StorageDestinationContext;

/* Complete typed C translation of Pharaoh.exe 0x0045ACF0: the storage yard
   part (type 0x49) in `network` nearest to the walker that accepts
   `resource` (policy 0 or 2 below its limit, the source only with policy 2),
   is fully staffed and is empty or holds the same resource under 400. EAX is
   the part id (0 none); the road tile is left in 0x00D3B4E4/0x00D3B4E0. */
int32_t StorageDeliveryDestination(const StorageDestinationContext *c,
    const StorageDestinationOperations *o, int32_t source, uint32_t walker,
    int32_t resource, uint32_t network);

typedef struct FoodDestinationOperations {
    void *userData;
    /* 0x004806A0: writes the road tile to 0x00D3B4E4 (x) and 0x00D3B4E0 (y). */
    int32_t (*granaryRoadAccess)(void *, int32_t x, int32_t y);
    int32_t (*nearest)(void *, int32_t walker, const int32_t *tiles, int32_t count); /* 0x004B28F0 */
} FoodDestinationOperations;

typedef struct FoodDestinationContext {
    StorageDestinationContext base;   /* buildings, policies, workers, candidates */
    /* editorActive is the platform binding's former name; drop it once
       that initializer uses kingdomSuppliesGrain. */
    union { const uint32_t *kingdomSuppliesGrain, *editorActive; }; /* 0x00784BBC */
    const CityRecord *players;                  /* 0x00EA1870 */
    const uint32_t *currentPlayer;          /* 0x00EAAC28 */
    WalkerRecord *walkers;                        /* 0x00BCD5F8, stride 0x184, load WORD +0x74 */
    BuildingRecord *granaries;                      /* 0x007999D8 written view, pending +0x104/+0x106 */
} FoodDestinationContext;

/* Complete typed C translation of Pharaoh.exe 0x0045D9E0: the granary
   (0x47/0xBF) in `network` nearest to the walker that accepts food
   `resource` 1..8 (player stop flag +0x2A88 unless `force`): fully staffed,
   policy 0 or 2 below the limit including pending deliveries (+0x104 count,
   +0x106 amount) and WORD +0x56 >= 100. The chosen granary records the
   walker's load (+0x74) as pending; EAX is its id. */
int32_t FoodDeliveryDestination(const FoodDestinationContext *c,
    const FoodDestinationOperations *o, int32_t force, int32_t walker, int32_t resource,
    uint32_t network);
