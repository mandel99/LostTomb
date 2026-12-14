#pragma once

#include "building/TypeQueries.h"

typedef struct PyramidSpecialStageEntry {
    int32_t part;
    int32_t tileOffset;
} PyramidSpecialStageEntry;

typedef struct PyramidSpecialStageTable {
    const PyramidSpecialStageEntry *entries;
    int32_t count;
} PyramidSpecialStageTable;

int32_t PyramidEffectiveTileStage(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    const int16_t *buildingIdGrid, uint32_t cell,
    uint32_t pyramidStyle,
    const PyramidSpecialStageTable *regularTables,
    const PyramidSpecialStageTable *styleFiveTables);

bool PyramidHasComplexTemple(int32_t pyramidStyle,
    const int32_t *complexTempleByBuildingType, int32_t buildingType);
