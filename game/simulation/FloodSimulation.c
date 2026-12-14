#include "religion/GodIds.h"
#include "simulation/FloodSimulation.h"

#include "building/TypeQueries.h"

#include <stddef.h>

_Static_assert(sizeof(FloodplainSettings) == 0x24 &&
    offsetof(FloodplainSettings, season) == 0x0c &&
    offsetof(FloodplainSettings, nextQuality) == 0x1c,
    "native floodplain settings layout");
_Static_assert(sizeof(FloodTile) == 0x1c &&
    offsetof(FloodTile, gridOffset) == 8 &&
    offsetof(FloodTile, isFloodplain) == 0x18,
    "native flood tile layout");
_Static_assert(sizeof(FloodList) == 0x1c &&
    offsetof(FloodList, count) == 0 &&
    offsetof(FloodList, head) == 0x10 &&
    offsetof(FloodList, tail) == 0x14 &&
    offsetof(FloodList, cursor) == 0x18,
    "native flood list layout");

/* Complete zero-callee C translation of Pharaoh.exe 0x004BD650. */
void FloodListConstruct(FloodList *list)
{
    list->headLink = 0;
    list->tailLink = 0;
    list->count = 0;
    list->cursorTile = 0;
}

void FloodSimulationInitializeScale(double *simulationScale)
{
    *simulationScale = 9792.0 / 25.0;
}

/* Complete zero-callee native behavior of Pharaoh.exe 0x004BD380. The native
 * body inlines the same generator advance exposed by RandomGenerator.c. */
void FloodManagerComputeNextFloodQuality(
    FloodplainSettings *settings,
    const RandomGeneratorContext *random)
{
    static const uint32_t weights[11] = {
        2, 3, 5, 10, 15, 30, 15, 10, 5, 3, 2
    };
    static const int32_t changes[11] = {
        100, 80, 60, 40, 20, 0, -20, -40, -60, -80, -100
    };
    uint32_t cumulative = 0;
    int32_t change = 9999;
    uint32_t value;

    RandomGeneratorAdvance(random);
    const uint32_t roll = random->values->random1_15Bit % 99u + 1u;
    for (int32_t index = 0; index < 11; ++index) {
        cumulative += weights[index];
        if (roll < cumulative) {
            change = changes[index];
            break;
        }
    }

    value = (uint32_t)settings->nextQuality + (uint32_t)change;
    if ((int32_t)value >= 100) value = 100;
    settings->nextQuality = (int32_t)value;
    if ((int32_t)value <= 0) value = 0;
    settings->nextQuality = (int32_t)value;
}

/* Complete C translation of Pharaoh.exe 0x004BD590. Native global player
   reads are explicit inputs here; the flood settings object is native ECX. */
int32_t FloodManagerGetFloodQuality(
    const FloodplainSettings *settings,
    const BuildingRecord *buildings,
    int32_t osirisComplexBuildingId, int16_t osirisComplexCount)
{
    int32_t quality = settings->quality;
    if (osirisComplexCount != 0 &&
        BuildingGroupIndex(
            buildings, osirisComplexBuildingId) == Osiris) {
        quality = (int32_t)((uint32_t)quality + 10u);
    }
    return quality > 100 ? 100 : quality;
}

/* Complete C translation of Pharaoh.exe 0x004BECF0. */
int32_t FloodPreviousMonth(int32_t currentMonth)
{
    const int32_t previous = (int32_t)((uint32_t)currentMonth - 1u);
    return previous < 0 ?
        (int32_t)((uint32_t)currentMonth + 11u) : previous;
}

/* Complete C translation of Pharaoh.exe 0x004BD610. */
FloodTile *FloodTileInitialize(
    FloodTile *tile, int32_t gridOffset, int32_t x, int32_t y,
    int32_t depth, FloodList *list, uint8_t isFloodplain)
{
    tile->gridOffset = gridOffset;
    tile->x = x;
    tile->y = y;
    tile->depth = depth;
    tile->sortedLink = 0;
    tile->list = list;
    tile->isFloodplain = isFloodplain;
    return tile;
}
