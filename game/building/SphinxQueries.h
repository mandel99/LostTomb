#pragma once

#include <stdint.h>
#include "walker/WalkerTypeIds.h"

enum { SphinxWorkSpotCount = 22 };
typedef struct SphinxWorkSpot {
    int32_t stage;
    int32_t walkerType;
    uint8_t reserved08[8];
} SphinxWorkSpot;

void SphinxGetWorkPercentages(
    const SphinxWorkSpot spots[SphinxWorkSpotCount],
    int16_t currentStage,
    int32_t *carpenterPercent, int32_t *masonPercent,
    int32_t *carpenters, int32_t *carpentersDone,
    int32_t *masons, int32_t *masonsDone);
