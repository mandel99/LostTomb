#ifndef PHARAOH_COMMERCE_GRANARY_SUPPLY_H
#define PHARAOH_COMMERCE_GRANARY_SUPPLY_H

#include "pharaoh/commerce/storage_queries.h"

typedef union PharaohGranarySupplyCandidates {
    uint32_t words[50];
    uint16_t building_ids[100];
} PharaohGranarySupplyCandidates;

typedef struct PharaohGranarySupplyContext {
    const PharaohBuildingTypeRecord *buildings;    /* 0x007999D8 */
    const PharaohBuildingStorageRecord *storages;  /* 0x007900B8 */
    const int32_t *highest_building;               /* 0x0078D790 */
    uint32_t *resource_totals;                     /* 0x0078D844, 36 DWORDs */
    PharaohGranarySupplyCandidates *candidates;    /* 0x0078D8D4 */
    uint32_t *candidate_count;                     /* 0x0078D9A0 */
} PharaohGranarySupplyContext;

void pharaoh_granary_supply_calculate(const PharaohGranarySupplyContext *c);

#endif
