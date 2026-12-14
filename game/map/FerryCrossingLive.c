#include "map/TerrainFlags.h"
#include "map/FerryCrossingLive.h"
#include "walker/WalkerMotionIds.h"
void FerryScanCrossing(const FerryCrossingContext *c, int32_t x, int32_t y)
{
    *c->endpoint = 0;
    *c->length = 0;
    *c->step = 0;
    *c->direction = WalkerDirectionTop;
    uint32_t cell = *c->origin + (uint32_t)y * 228u + (uint32_t)x;
    *c->start = cell;
    uint32_t direction = MapShorePattern(c->map, x, y) * 2u;
    int32_t step;
    /* Even entries of the native jump table at 0x0047F50C. */
    switch (direction) {
    case WalkerDirectionTop: step = -228; break;
    case WalkerDirectionRight: step = 1; break;
    case WalkerDirectionBottom: step = 228; break;
    case WalkerDirectionLeft: step = -1; break;
    default: return;
    }
    *c->direction = direction;
    *c->step = step;
    uint32_t distance = 1;
    for (uint32_t i = 0; i < 40; ++i) {
        cell += (uint32_t)step;
        ++distance;
        /* Native probes one tile beyond the retained endpoint. */
        uint32_t probe = cell + (uint32_t)step;
        uint32_t flags = c->terrain[probe];
        if ((flags & TerrainFlagTree) || c->obstruction[probe]) break;
        if (!(flags & TerrainFlagWater)) {
            *c->length = distance;
            *c->endpoint = cell;
            *c->length = 40;
            return;
        }
        if (*c->restrictWater && (flags & (TerrainFlagBuilding|TerrainFlagRoad))) break;
    }
    *c->length = distance;
}
