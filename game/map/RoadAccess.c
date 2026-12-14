#include "map/RoadAccess.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"
#include "scenario/PlayerRecord.h"
#include "map/OrientationIds.h"

/* Reused complete prior game/Map/RoadAccess.c algorithms. */
enum {
    RankUnlisted = 11, RankNone = 12, RingTiles = 24
};
static const int32_t nearby[8][3] = {
    {-228, 0, -1}, {1, 1, 0}, {228, -1, 0}, {-1, 0, 1},
    {-456, 0, -2}, {2, 2, 0}, {456, -2, 0}, {-2, 0, 2}
};

static int32_t Usable(const RoadAccessContext *c,
    uint32_t tile, int32_t rejectWater)
{
    const uint32_t terrain = c->terrain[tile];
    if (terrain & TerrainFlagBuilding) {
        const int32_t kind = c->buildings[c->buildingIds[tile]].buildingType;
        if (kind == Roadblock || kind == FerryLanding) return 0;
    }
    return (terrain & TerrainFlagRoad) != 0 && !(rejectWater && (terrain & TerrainFlagWater));
}

static int32_t Rank(const RoadAccessContext *c, uint32_t tile)
{
    const RoadNetworkRank *const ranks =
        ((const ScenarioPlayerRuntime *)(const void *)c->players + *c->currentPlayer)->largestRoadNetworks;
    for (int32_t i = 0; i < RoadNetworkRanks; ++i)
        if (ranks[i].id == c->regions[tile]) return i;
    return RankUnlisted;
}

static uint32_t Offset(const RoadAccessContext *c, int32_t x, int32_t y)
{
    return (uint32_t)c->gridStart + (uint32_t)y * 228u + (uint32_t)x;
}

/* Native00480180: first strictly better rank wins; outputs stay on failure. */
int32_t MapHasRoadAccess(RoadAccessContext *c,
    int32_t x, int32_t y, int32_t size)
{
    const uint32_t origin = Offset(c, x, y);
    const int32_t start = size * RingTiles;
    int32_t best = RankNone, bestIndex = -1;
    for (int32_t i = 0; i < RingTiles; ++i) {
        const int32_t delta = c->ringOffsets[start + i];
        uint32_t tile;
        int32_t candidate;
        if (delta == 0) break;
        tile = origin + (uint32_t)delta;
        if (!Usable(c, tile, 1)) continue;
        candidate = Rank(c, tile);
        if (candidate < best) { best = candidate; bestIndex = i; }
    }
    if (best > RankUnlisted) return 0;
    c->resultX = x + c->ringXy[2 * (start + bestIndex)];
    c->resultY = y + c->ringXy[2 * (start + bestIndex) + 1];
    return 1;
}

/* Native004802C0 deliberately permits water+road, unlike00480180.
 * Possible native bug: stack delta entries2/3 and6/7 disagree with their
 * coordinate pairs (0048031D/25/35,004802DB). Keep both literal tables.
 * Prior RoadAccess.c reordered the deltas to match XY; that was not faithful. */
int32_t MapHasRoadAccessNearby(RoadAccessContext *c,
    int32_t x, int32_t y)
{
    const uint32_t origin = Offset(c, x, y);
    int32_t best = RankNone, bestIndex = -1;
    for (int32_t i = 0; i < 8; ++i) {
        const uint32_t tile = origin + (uint32_t)nearby[i][0];
        int32_t candidate;
        if (!Usable(c, tile, 0)) continue;
        candidate = Rank(c, tile);
        if (candidate < best) { best = candidate; bestIndex = i; }
    }
    if (best > RankUnlisted) return 0;
    c->resultX = x + nearby[bestIndex][1];
    c->resultY = y + nearby[bestIndex][2];
    return 1;
}

/* Native00480460: columns first; interior columns visit only both end rows. */
int32_t MapHasRoadAccessTempleComplex(RoadAccessContext *c,
    int32_t x, int32_t y, int32_t orientation)
{
    int32_t rows, columns, startX, startY;
    int32_t best = RankNone, bestOffset = -1;
    if (orientation == OrientationTop || orientation == OrientationBottom) {
        rows = 9; columns = 15; startX = x - 1; startY = y - 3;
    } else {
        rows = 15; columns = 9; startX = x - 3; startY = y - 1;
    }
    for (int32_t column = 0; column < columns; ++column) {
        const int32_t step = (column == 0 || column == columns - 1) ? 1 : rows - 1;
        for (int32_t row = 0; row < rows; row += step) {
            const uint32_t tile = Offset(c, startX + column, startY + row);
            int32_t candidate;
            if (!Usable(c, tile, 1)) continue;
            candidate = Rank(c, tile);
            if (candidate < best) { best = candidate; bestOffset = (int32_t)tile; }
        }
    }
    if (best > RankUnlisted) return 0;
    bestOffset = (int32_t)((uint32_t)bestOffset - (uint32_t)c->gridStart);
    c->resultX = bestOffset % 228;
    c->resultY = bestOffset / 228;
    return 1;
}
