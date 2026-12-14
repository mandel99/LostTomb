#include "map/TerrainFlags.h"
#include "simulation/FloodBuild.h"
#include "map/TileAdjacency.h"
#include "core/MemoryFill.h"

#include <string.h>

static int32_t Add(int32_t a, int32_t b)
{
    return (int32_t)((uint32_t)a + (uint32_t)b);
}

void FloodsBuild(FloodBuildContext *c,
    int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    static const int32_t offsets[8] = {-228,-227,1,229,228,227,-1,-229};
    uint32_t visitedWords[51984 / 4];
    uint8_t *const visited = (uint8_t *)visitedWords;
    const FloodBuildOperations *const ops = c->operations;
    int32_t left, right, top, bottom, pass = 30;
    uint8_t changed;

    ops->reset(ops->userData);
    MemoryFillBytes(visitedWords, sizeof(visitedWords), 0);
    left = Add(x0 <= x1 ? x0 : x1, -1);
    right = Add(x0 <= x1 ? x1 : x0, 1);
    top = Add(y0 <= y1 ? y0 : y1, -1);
    bottom = Add(y0 <= y1 ? y1 : y0, 1);
    if (left < 0) left = 0;
    if (right >= c->map->width) right = Add(c->map->width, -1);
    if (top < 0) top = 0;
    if (bottom >= c->map->height) bottom = Add(c->map->height, -1);

    do {
        /* Native snapshots the origin once per pass. Child calls may mutate
         * it; do not turn this into a fresh grid lookup for each tile. */
        int32_t tile = (int32_t)((uint32_t)c->map->origin +
            (uint32_t)top * 228u + (uint32_t)left);
        changed = 0;
        for (int32_t y = top; y <= bottom; y = Add(y, 1)) {
            for (int32_t x = left; x <= right; x = Add(x, 1), tile = Add(tile, 1)) {
                if (visited[tile] != 0) continue;
                const uint8_t water = (uint8_t)((c->map->terrain[tile] >> 16) & 1u);
                const int32_t neighbors = MapTerrainCountNeighboursWith(
                    c->map->terrain, TerrainFlagFloodplain, tile);
                if (water == 0 && neighbors == 0) continue;
                const int32_t adjacent = MapTerrainCountNeighboursMatching(
                    c->map->terrain, TerrainFlagWater, TerrainFlagFloodplain|TerrainFlagOutsideMap, tile);
                if (adjacent + neighbors == 8 &&
                    (c->map->terrain[tile] & (TerrainFlagWater|TerrainFlagFloodplain)) == TerrainFlagWater) continue;
                int32_t group = 30;
                if (adjacent == 0) {
                    group = 0;
                    for (int32_t k = 0; k < 8; ++k) {
                        const int32_t neighbor = Add(tile, offsets[k]);
                        if ((c->map->terrain[neighbor] & TerrainFlagFloodplain) == 0)
                            continue;
                        const int32_t label = visited[neighbor];
                        if (label > group && (label == 1 || label != pass)) {
                            group = label - 1;
                            if (group < 1) group = 1;
                        }
                    }
                    if (group == 0) continue;
                }
                c->map->terrain[tile] =
                    (c->map->terrain[tile] & ~(uint32_t)(TerrainFlagMeadow|TerrainFlagMarshland|TerrainFlagDune)) | TerrainFlagGroundwater;
                MapRefreshSurroundingEmpty(c->surface, x, y, 1);
                visited[tile] = (uint8_t)group;
                c->tiles[tile] = ops->insert(ops->userData, &c->lists[group - 1],
                    tile, x, y, group, water);
                changed = 1;
                *c->hasFloodplain = 1;
            }
            tile = Add(tile, (int32_t)(228u - ((uint32_t)right - (uint32_t)left + 1u)));
        }
        pass = Add(pass, -1);
    } while (changed != 0);
    *c->progress = 0;
    for (int32_t i = 29; i >= 0; --i) {
        if (c->lists[i].count == 0) break;
        *c->progress = Add(*c->progress, 1);
    }
    MapRefreshAllTiles(c->surface);
}
