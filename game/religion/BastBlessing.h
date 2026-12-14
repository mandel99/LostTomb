#pragma once

#include <stdint.h>

enum {
    BastBuildingCount = 4000,
    BastBuildingBytes = 0x108,
    BastHouseModelBytes = 0x58
};

typedef struct BastBuilding {
    uint8_t state;
    uint8_t reserved01[2];
    uint8_t size;
    uint8_t reserved04[0x0c];
    int16_t type;
    int16_t subtype;
    uint8_t reserved14[8];
    int16_t housePopulation;
    uint8_t reserved1e[0x36];
    int16_t houseInventory[12];
    uint8_t reserved6c[0x9c];
} BastBuilding;

typedef struct BastHouseModel {
    int32_t reserved00[11];
    int32_t pottery;
    int32_t linen;
    int32_t jewelry;
    int32_t beer;
    int32_t reserved3c[7];
} BastHouseModel;

/* The native walks all BastBuildingCount records (0x007999D8 up
   to 0x0089B6D8) and rereads the resource count on every pass. */
typedef struct BastBlessingState {
    BastBuilding *buildings;               /* 0x007999D8 */
    const int32_t *availableResources;           /* 0x00F53E70 */
    const int32_t *availableResourceCount;      /* 0x00F53E6C */
    const BastHouseModel *houseModels;    /* 0x0070CDCC */
} BastBlessingState;

/* Native entry 0x004C42B0: replenishes occupied houses and bazaars. */
void BastMajorBlessing(BastBlessingState *state);
