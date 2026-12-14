#pragma once

#include "building/TypeQueries.h"

typedef struct GranaryDrawContext {
    const BuildingTypeRecord *buildings;   /* 0x007999D8 */
    const uint8_t *edgeFlags;                    /* 0x00B67D1C */
    const int32_t *foodCount;                    /* 0x00F53DD8 */
    const int32_t *foodList;                     /* 0x00F53DDC */
    const int32_t *foodPileImage;               /* 0x00F5648C */
    void *userData;
    void (*determineAvailableFoods)(void *userData); /* 0x005596D0 */
    void (*drawImage)(void *userData, int32_t image, int32_t x, int32_t y); /* 0x0053E590 */
} GranaryDrawContext;

void GranaryDrawStores(const GranaryDrawContext *context,
    int32_t buildingId, uint32_t tile, int32_t x, int32_t y); /* 0x00442280 */
