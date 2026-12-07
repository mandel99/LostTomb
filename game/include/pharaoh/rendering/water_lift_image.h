#ifndef PHARAOH_RENDERING_WATER_LIFT_IMAGE_H
#define PHARAOH_RENDERING_WATER_LIFT_IMAGE_H

#include <stdint.h>

typedef struct PharaohWaterLiftImageState {
    uint8_t uses_variant; /* 0x00BCA32C */
    uint8_t variant_high; /* 0x00BCA32D */
    int32_t primary_images[4]; /* 0x00F56CCC, 0x00F56C7C, 0x00F56C74, 0x00F56C6C */
    int32_t alternate_images[4]; /* 0x00F57284, 0x00F5728C, 0x00F57294, 0x00F5729C */
} PharaohWaterLiftImageState;

int32_t pharaoh_map_water_lift_image(
    const PharaohWaterLiftImageState *state,
    int32_t direction, int32_t alternate_set);

#endif
