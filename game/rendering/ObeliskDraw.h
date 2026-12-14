#pragma once

#include "rendering/MonumentSpotDraw.h"
#include "building/TypeQueries.h"

typedef struct ObeliskDrawContext {
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const MonumentSpotDrawContext *spotDraw;
    const MonumentWorkSpotBinding *smallSpots; /* 0x00586B08 */
    const MonumentWorkSpotBinding *largeSpots; /* 0x0058FE48 */
    const MonumentSpotDrawOperations *operations;
    int32_t groundImageFirst; /* value of 0x00F56D74 */
} ObeliskDrawContext;

void ObeliskDrawOverlay(const ObeliskDrawContext *context,
    int32_t buildingId, int32_t x, int32_t y); /* 0x004E5E90 */
