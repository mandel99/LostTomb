#include "pharaoh/map/ferry_crossing_live.h"
void pharaoh_ferry_scan_crossing(const PharaohFerryCrossingContext *c, int32_t x, int32_t y)
{
    *c->endpoint = 0;
    *c->length = 0;
    *c->step = 0;
    *c->direction = 0;
    uint32_t cell = *c->origin + (uint32_t)y * 228u + (uint32_t)x;
    *c->start = cell;
    uint32_t direction = pharaoh_map_shore_pattern(c->map, x, y) * 2u;
    int32_t step;
    /* Even entries of the native jump table at 0x0047F50C. */
    switch (direction) {
    case 0: step = -228; break;
    case 2: step = 1; break;
    case 4: step = 228; break;
    case 6: step = -1; break;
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
        if ((flags & 1u) || c->obstruction[probe]) break;
        if (!(flags & 4u)) {
            *c->length = distance;
            *c->endpoint = cell;
            *c->length = 40;
            return;
        }
        if (*c->restrict_water && (flags & 0x48u)) break;
    }
    *c->length = distance;
}
