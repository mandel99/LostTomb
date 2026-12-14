/* Desirability grid rebuild and ring terrain scores (Pharaoh.exe 0x0046A0C0,
   0x0046A140, 0x00481540, 0x00481690, 0x00481830). */
#include "map/DesirabilityRebuild.h"
#include "map/TerrainFlags.h"

#include <string.h>

#include "building/ModelTypes.h"
#include "building/TypeQueries.h"
#include "runtime/MapRing.h"
#include "building/BuildingStateIds.h"
#include "building/BuildingTypeIds.h"

enum { DesirabilityBytes = 0xcb10, GridWidth = 228 };

void MapDesirabilityAddBuilding(const DesirabilityRingContext *c,
    int32_t x, int32_t y, int32_t size, int32_t value, int32_t step, int32_t stepSize,
    int32_t range)
{
    int32_t inStep = 0, distance = 1;
    if (size <= 0)
        return;
    if (range > 6)
        range = 6;
    for (; range > 0; --range) {
        MapDesirabilityAddAtDistance(c, x, y, size, distance, (int8_t)value);
        ++distance;
        if (++inStep >= step) {
            value += stepSize;
            inStep = 0;
        }
    }
}

static void AddModel(const DesirabilityRebuildContext *c, int32_t x, int32_t y,
    int32_t size, int32_t type)
{
    const BuildingModelRecord *m = (const BuildingModelRecord *)(const void *)c->models + type;
    MapDesirabilityAddBuilding(c->rings, x, y, size, m->desirabilityValue,
        m->desirabilityStep, m->desirabilityStepSize, m->desirabilityRange);
}

void MapDesirabilityRebuildBuildings(const DesirabilityRebuildContext *c)
{
    int32_t id;
    memset(c->rings->desirability, 0, DesirabilityBytes);
    for (id = 1; id <= *c->highestBuilding; ++id) {
        const BuildingTypeRecord *b = (const BuildingTypeRecord *)(const void *)c->buildings + id;
        if (b->state == BuildingStateInUse)
            AddModel(c, b->x, b->y, b->size, b->buildingType);
    }
}

void MapDesirabilityAddTerrain(const DesirabilityRebuildContext *c)
{
    int32_t offset = *c->rings->gridStart, y;
    for (y = 0; y < *c->rings->mapHeight; ++y) {
        int32_t x;
        for (x = 0; x < *c->rings->mapWidth; ++x, ++offset) {
            const uint32_t terrain = c->terrain[offset];
            if (c->footprint[offset] & 0x80) {
                if (terrain & TerrainFlagRoad)
                    AddModel(c, x, y, 1, Plaza);
                else if (terrain & TerrainFlagRock)
                    AddModel(c, x, y, 1, HouseCrudeHut);
                else
                    c->footprint[offset] &= 0x7f;
            } else if (terrain & 0x20) {
                AddModel(c, x, y, 1, Gardens);
            } else if (terrain & TerrainFlagRubble) {
                MapDesirabilityAddBuilding(c->rings, x, y, 1, -2, 1, 1, 2);
            }
        }
        offset += *c->gridRowSkip;
    }
}

/* __ftol 0x0056133C: NaN and out-of-range values give 0x80000000. */
/* __ftol 0x0056133C: FISTP QWORD under truncation, the low DWORD in EAX.
   NaN (rings == 0) and values beyond int64 store 0x8000000000000000: EAX 0. */
static int32_t TruncateFtol(double v)
{
    if (!(v > -9223372036854775808.0 && v < 9223372036854775808.0))
        return 0;
    return (int32_t)(uint32_t)(uint64_t)(int64_t)v;
}

int32_t MapRingTerrainScore(const DesirabilityRingContext *c,
    const uint32_t *terrain, int32_t x, int32_t y, int32_t rings, uint32_t mask)
{
    double total = 0.0, score = 0.0;
    const int32_t base = x + y * GridWidth;
    if (rings != 0) {
        int32_t ring = rings;
        do {
            /* Native tables 0x005C9B00 (8 * ring points) and 0x005C9B54. */
            const int32_t count = 8 * ring;
            const int16_t *offsets = c->distanceGridOffsets + 4 * ring * (ring - 1);
            const double weight = 1.0 / ring * 100.0;
            int32_t point;
            *c->markCursor = base + *c->gridStart;
            for (point = 0; point < count; ++point) {
                if (MapRingPointIsOutside(c->rings, *c->mapWidth, *c->mapHeight,
                        x, y, 1, ring, point))
                    continue;
                total = weight + total;
                if (mask & terrain[*c->markCursor + offsets[point]])
                    score = weight + score;
                else
                    score = score - weight;
            }
        } while (--ring != 0);
        if (score < 0.0)
            score = 0.0;
    }
    return TruncateFtol(score / total * 100.0);
}

int32_t MapRingTerrainScore800(const DesirabilityRingContext *c,
    const uint32_t *terrain, int32_t x, int32_t y, int32_t rings)
{
    return MapRingTerrainScore(c, terrain, x, y, rings, 0x800);
}
