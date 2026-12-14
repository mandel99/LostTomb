#include "rendering/WaterLiftImage.h"

/* Complete C translation of Pharaoh.exe 0x00487D30. */
int32_t MapWaterLiftImage(
    const WaterLiftImageState *state,
    int32_t direction, int32_t alternateSet)
{
    int32_t imageIndex;
    uint32_t variant = 0;
    if (state->usesVariant != 0) {
        variant = state->variantHigh != 0 ? 8u : 4u;
    }
    if (direction == 0) imageIndex = 0;
    else if (direction == 1) imageIndex = 1;
    else if (direction == 2) imageIndex = 2;
    else imageIndex = 3;
    const int32_t base = (uint8_t)alternateSet != 0 ?
        state->alternateImages[imageIndex] :
        state->primaryImages[imageIndex];
    return (int32_t)((uint32_t)base + variant);
}
