#pragma once

#include "commerce/StorageQueries.h"

typedef union GranarySupplyCandidates {
    uint32_t words[50];
    uint16_t buildingIds[100];
} GranarySupplyCandidates;

typedef struct GranarySupplyContext {
    const BuildingTypeRecord *buildings;    /* 0x007999D8 */
    const BuildingStorageRecord *storages;  /* 0x007900B8 */
    const int32_t *highestBuilding;               /* 0x0078D790 */
    uint32_t *resourceTotals;                     /* 0x0078D844, 36 DWORDs */
    GranarySupplyCandidates *candidates;    /* 0x0078D8D4 */
    uint32_t *candidateCount;                     /* 0x0078D9A0 */
} GranarySupplyContext;

void GranarySupplyCalculate(const GranarySupplyContext *c);
