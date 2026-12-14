#pragma once

#include <stdint.h>
#include "building/BuildingRecord.h"

enum {
    BastBuildingCount = 4000,
    BastBuildingBytes = 0x108,
    BastHouseModelBytes = 0x58
};


typedef struct BastHouseModel {
    int32_t reserved[11];
    int32_t pottery;
    int32_t linen;
    int32_t jewelry;
    int32_t beer;
    int32_t reserved2[7];
} BastHouseModel;

/* The native walks all BastBuildingCount records (0x007999D8 up
   to 0x0089B6D8) and rereads the resource count on every pass. */
typedef struct BastBlessingState {
    BuildingRecord *buildings;               /* 0x007999D8 */
    const int32_t *availableResources;           /* 0x00F53E70 */
    const int32_t *availableResourceCount;      /* 0x00F53E6C */
    const BastHouseModel *houseModels;    /* 0x0070CDCC */
} BastBlessingState;

/* Native entry 0x004C42B0: replenishes occupied houses and bazaars. */
void BastMajorBlessing(BastBlessingState *state);
