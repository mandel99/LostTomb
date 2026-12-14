#pragma once

#include <stdint.h>

typedef struct WaterLiftImageState {
    uint8_t usesVariant; /* 0x00BCA32C */
    uint8_t variantHigh; /* 0x00BCA32D */
    int32_t primaryImages[4]; /* 0x00F56CCC, 0x00F56C7C, 0x00F56C74, 0x00F56C6C */
    int32_t alternateImages[4]; /* 0x00F57284, 0x00F5728C, 0x00F57294, 0x00F5729C */
} WaterLiftImageState;

int32_t MapWaterLiftImage(
    const WaterLiftImageState *state,
    int32_t direction, int32_t alternateSet);
