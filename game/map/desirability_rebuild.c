/* Desirability grid rebuild and ring terrain scores (Pharaoh.exe 0x0046A0C0,
   0x0046A140, 0x00481540, 0x00481690, 0x00481830). */
#include "pharaoh/map/desirability_rebuild.h"
#include "pharaoh/map/terrain_flags.h"

#include <string.h>

#include "pharaoh/building/model_types.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/runtime/map_ring.h"
#include "pharaoh/building/building_state_ids.h"

enum { DESIRABILITY_BYTES = 0xcb10, GRID_WIDTH = 228 };

void pharaoh_map_desirability_add_building(const PharaohDesirabilityRingContext *c,
    int32_t x, int32_t y, int32_t size, int32_t value, int32_t step, int32_t step_size,
    int32_t range)
{
    int32_t in_step = 0, distance = 1;
    if (size <= 0)
        return;
    if (range > 6)
        range = 6;
    for (; range > 0; --range) {
        pharaoh_map_desirability_add_at_distance(c, x, y, size, distance, (int8_t)value);
        ++distance;
        if (++in_step >= step) {
            value += step_size;
            in_step = 0;
        }
    }
}

static void add_model(const PharaohDesirabilityRebuildContext *c, int32_t x, int32_t y,
    int32_t size, int32_t type)
{
    const PharaohBuildingModelRecord *m = (const PharaohBuildingModelRecord *)(const void *)c->models + type;
    pharaoh_map_desirability_add_building(c->rings, x, y, size, m->desirability_value,
        m->desirability_step, m->desirability_step_size, m->desirability_range);
}

void pharaoh_map_desirability_rebuild_buildings(const PharaohDesirabilityRebuildContext *c)
{
    int32_t id;
    memset(c->rings->desirability, 0, DESIRABILITY_BYTES);
    for (id = 1; id <= *c->highest_building; ++id) {
        const PharaohBuildingTypeRecord *b = (const PharaohBuildingTypeRecord *)(const void *)c->buildings + id;
        if (b->state == BuildingStateInUse)
            add_model(c, b->x, b->y, b->size, b->building_type);
    }
}

void pharaoh_map_desirability_add_terrain(const PharaohDesirabilityRebuildContext *c)
{
    int32_t offset = *c->rings->grid_start, y;
    for (y = 0; y < *c->rings->map_height; ++y) {
        int32_t x;
        for (x = 0; x < *c->rings->map_width; ++x, ++offset) {
            const uint32_t terrain = c->terrain[offset];
            if (c->footprint[offset] & 0x80) {
                if (terrain & TerrainFlagRoad)
                    add_model(c, x, y, 1, 0x26);
                else if (terrain & TerrainFlagRock)
                    add_model(c, x, y, 1, 10);
                else
                    c->footprint[offset] &= 0x7f;
            } else if (terrain & 0x20) {
                add_model(c, x, y, 1, 0x27);
            } else if (terrain & TerrainFlagRubble) {
                pharaoh_map_desirability_add_building(c->rings, x, y, 1, -2, 1, 1, 2);
            }
        }
        offset += *c->grid_row_skip;
    }
}

/* __ftol 0x0056133C: NaN and out-of-range values give 0x80000000. */
/* __ftol 0x0056133C: FISTP QWORD under truncation, the low DWORD in EAX.
   NaN (rings == 0) and values beyond int64 store 0x8000000000000000: EAX 0. */
static int32_t truncate_ftol(double v)
{
    if (!(v > -9223372036854775808.0 && v < 9223372036854775808.0))
        return 0;
    return (int32_t)(uint32_t)(uint64_t)(int64_t)v;
}

int32_t pharaoh_map_ring_terrain_score(const PharaohDesirabilityRingContext *c,
    const uint32_t *terrain, int32_t x, int32_t y, int32_t rings, uint32_t mask)
{
    double total = 0.0, score = 0.0;
    const int32_t base = x + y * GRID_WIDTH;
    if (rings != 0) {
        int32_t ring = rings;
        do {
            /* Native tables 0x005C9B00 (8 * ring points) and 0x005C9B54. */
            const int32_t count = 8 * ring;
            const int16_t *offsets = c->distance_grid_offsets + 4 * ring * (ring - 1);
            const double weight = 1.0 / ring * 100.0;
            int32_t point;
            *c->mark_cursor = base + *c->grid_start;
            for (point = 0; point < count; ++point) {
                if (pharaoh_map_ring_point_is_outside(c->rings, *c->map_width, *c->map_height,
                        x, y, 1, ring, point))
                    continue;
                total = weight + total;
                if (mask & terrain[*c->mark_cursor + offsets[point]])
                    score = weight + score;
                else
                    score = score - weight;
            }
        } while (--ring != 0);
        if (score < 0.0)
            score = 0.0;
    }
    return truncate_ftol(score / total * 100.0);
}

int32_t pharaoh_map_ring_terrain_score_800(const PharaohDesirabilityRingContext *c,
    const uint32_t *terrain, int32_t x, int32_t y, int32_t rings)
{
    return pharaoh_map_ring_terrain_score(c, terrain, x, y, rings, 0x800);
}
