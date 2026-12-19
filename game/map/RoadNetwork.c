#include "map/RoadNetwork.h"
#include "map/TerrainFlags.h"
#include <string.h>
#include "walker/WalkerMotionIds.h"

/* Complete Unit00940 C reuse, native004689E0. This is an iterative ring,
 * not recursion. Cardinal order is the original table005CD678. */
void MapColorRoadRegion(RoadNetworkContext *c,
    uint32_t tile, uint8_t region)
{
    static const int32_t delta[4] = {-228, 1, 228, -1};
    uint32_t tail = 0, steps = 1;
    memset(c->queue, 0, RoadQueueSize * sizeof(*c->queue));
    c->queueHead = 0;
    for (;;) {
        uint32_t first = UINT32_MAX;
        c->shades[tile] = (uint8_t)c->shade;
        c->regions[tile] = region;
        for (uint32_t direction = WalkerDirectionTop; direction < 4; ++direction) {
            const uint32_t neighbor = tile + (uint32_t)delta[direction];
            const int32_t classification = c->citizenRouting[neighbor];
            if (classification < 0 || classification > 2 ||
                (classification == 2 &&
                    (c->terrain[neighbor] & TerrainFlagAccessRamp) == 0) ||
                c->regions[neighbor] != 0) continue;
            c->shades[neighbor] = (uint8_t)c->shade;
            c->regions[neighbor] = region;
            ++c->regionSize;
            if (first == UINT32_MAX) {
                ++c->shadeSteps;
                first = neighbor;
            } else {
                c->queue[tail] = neighbor;
                if (++tail >= RoadQueueSize) tail = 0;
            }
        }
        if (first == UINT32_MAX) {
            if (c->queueHead == tail) break;
            first = c->queue[c->queueHead];
            if (++c->queueHead >= RoadQueueSize)
                c->queueHead = 0;
        }
        if ((int32_t)c->shadeSteps > 30) {
            ++c->shade;
            c->shadeSteps = 0;
        }
        tile = first;
        if ((int32_t)first < 0) break;
        if (steps++ >= RoadGridTiles) break;
    }
    c->queueTail = tail;
}

/* Complete Unit00939 C reuse, native00468860. Equal sizes retain scan order. */
void CityRebuildRoadNetworks(RoadNetworkContext *c)
{
    RoadNetworkRank *ranks =
        c->players[*c->currentPlayer].largestRoadNetworks;
    uint32_t region = 1, row = 0;
    int32_t width;
    for (uint32_t i = 0; i < RoadNetworkRanks; ++i) {
        ranks[i].id = 0;
        ranks[i].size = 0;
    }
    memset(c->regions, 0, RoadGridTiles);
    memset(c->shades, 0, RoadGridTiles);
    c->shade = 1;
    c->shadeSteps = 0;
    *c->scanTile = (uint32_t)c->geometry->gridStart;
    if (c->geometry->height <= 0) return;
    width = c->geometry->width;
    do {
        for (int32_t column = 0; column < width; ++column) {
            if ((c->terrain[*c->scanTile] & TerrainMaskWaterRoad) == TerrainFlagRoad &&
                c->regions[*c->scanTile] == 0) {
                uint32_t i;
                c->regionSize = 1;
                /* Possible native bug: region256 becomes the unvisited
                 * BYTE label0, while ranks retain the full DWORD id.
                 * Preserve the native widths; intent is unproven. */
                MapColorRoadRegion(c, *c->scanTile, (uint8_t)region);
                ranks = c->players[*c->currentPlayer].largestRoadNetworks;
                for (i = 0; i < RoadNetworkRanks; ++i)
                    if ((int32_t)c->regionSize > (int32_t)ranks[i].size) break;
                if (i < RoadNetworkRanks) {
                    for (uint32_t j = 9; j > i; --j) ranks[j] = ranks[j - 1];
                    ranks[i].id = region;
                    ranks[i].size = c->regionSize;
                }
                ++region;
                width = c->geometry->width;
            }
            ++*c->scanTile;
        }
        ++row;
        *c->scanTile += (uint32_t)c->geometry->gridBorder;
    } while ((int32_t)row < c->geometry->height);
}
