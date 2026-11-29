#ifndef PHARAOH_RELIGION_BAST_BLESSING_H
#define PHARAOH_RELIGION_BAST_BLESSING_H

#include <stdint.h>

enum {
    PHARAOH_BAST_BUILDING_COUNT = 4000,
    PHARAOH_BAST_BUILDING_BYTES = 0x108,
    PHARAOH_BAST_HOUSE_MODEL_BYTES = 0x58
};

typedef struct PharaohBastBuilding {
    uint8_t state;
    uint8_t reserved_01[2];
    uint8_t size;
    uint8_t reserved_04[0x0c];
    int16_t type;
    int16_t subtype;
    uint8_t reserved_14[8];
    int16_t house_population;
    uint8_t reserved_1e[0x36];
    int16_t house_inventory[12];
    uint8_t reserved_6c[0x9c];
} PharaohBastBuilding;

typedef struct PharaohBastHouseModel {
    int32_t reserved_00[11];
    int32_t pottery;
    int32_t linen;
    int32_t jewelry;
    int32_t beer;
    int32_t reserved_3c[7];
} PharaohBastHouseModel;

typedef struct PharaohBastBlessingState {
    PharaohBastBuilding *buildings;
    int32_t building_count;
    const int32_t *available_resources;
    int32_t available_resource_count;
    const PharaohBastHouseModel *house_models;
} PharaohBastBlessingState;

/* Native entry 0x004C42B0: replenishes occupied houses and bazaars. */
void pharaoh_bast_major_blessing(PharaohBastBlessingState *state);

#endif
