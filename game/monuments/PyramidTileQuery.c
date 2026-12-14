#include "monuments/PyramidTileQuery.h"
#include "building/BuildingTypeIds.h"

/* Unchanged canonical native004F3D70 and004ECEA0 query owners. */
int32_t PyramidEffectiveTileStage(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    const int16_t *buildingIdGrid, uint32_t cell,
    uint32_t pyramidStyle,
    const PyramidSpecialStageTable *regularTables,
    const PyramidSpecialStageTable *styleFiveTables)
{
    const int32_t buildingId = buildingIdGrid[cell];
    const BuildingTypeRecord *building;
    uint32_t delta;
    uint8_t mask;
    uint32_t stage;
    if (buildingId == 0 || buildings[buildingId].buildingType != Pyramid)
        return -1;
    building = &buildings[buildingId];
    delta = cell - (uint32_t)building->gridOffset;
    switch (delta) {
        case 0: mask = 1u; break;
        case 1: mask = 2u; break;
        case 228: mask = 4u; break;
        case 229: mask = 8u; break;
        default: return 2;
    }
    stage = building->pyramidWorkPhase;
    if (stage == 3u) {
        const PyramidSpecialStageTable *tables =
            pyramidStyle == 5u ? styleFiveTables : regularTables;
        const PyramidSpecialStageTable *table =
            &tables[building->pyramidSizeVariant];
        int32_t index;
        for (index = 0; index < table->count; ++index) {
            const PyramidSpecialStageEntry *entry =
                &table->entries[index];
            if (entry->part == building->subtype) {
                return cell == (uint32_t)(building->gridOffset +
                    entry->tileOffset) ? 3 : 2;
            }
        }
        return 2;
    }
    if ((((const uint8_t *)&building->monumentStage)[3] & mask) != 0u)
        return (int32_t)stage;
    --stage;
    return stage == 3u ? 2 : (int32_t)stage;
}

bool PyramidHasComplexTemple(int32_t pyramidStyle,
    const int32_t *complexTempleByBuildingType, int32_t buildingType)
{
    return pyramidStyle != 5 &&
        complexTempleByBuildingType[buildingType] != 0;
}
