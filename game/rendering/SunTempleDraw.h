#pragma once

#include <stdint.h>

#include "building/TypeQueries.h"

typedef struct SunTempleDrawContext {
    const BuildingTypeRecord *buildings;
    int32_t blockImageFirst; /* 0x00F56D74 */
    void *userData;
    void (*drawImage)(void *userData, int32_t image, int32_t x,
        int32_t y); /* 0x0053E590 */
} SunTempleDrawContext;

void SunTempleDrawStageBlocks(
    const SunTempleDrawContext *context,
    int32_t buildingId, int32_t x, int32_t y); /* 0x00542E10 */
