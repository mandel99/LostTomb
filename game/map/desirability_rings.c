/* Desirability added on one ring around a building footprint. */
#include "pharaoh/map/desirability_rings.h"

#include "pharaoh/runtime/map_ring.h"

enum { GRID = 228, LOW = -100, HIGH = 100 };

/* Native static WORD table 0x005C9AFE..0x005C9BB0: ring tile counts per size
   (first index 0, 12, 18, 24, 30, 36 for sizes 1..6, plus distance) followed by
   the ring start indices (first index 42, 54, 60, 66, 72, 78). */
static const int16_t ring_words[90] = {
    0, 8, 16, 24, 32, 40, 48, 56, 64, 72, 80, 88, 96, 12, 20, 28, 36, 44, 52, 16, 24,
    32, 40, 48, 56, 20, 28, 36, 44, 52, 60, 24, 32, 40, 48, 56, 64, 28, 36, 44, 52, 60,
    68, 0, 8, 24, 48, 80, 120, 168, 224, 288, 360, 440, 528, 0, 12, 32, 60, 96, 140, 0,
    16, 40, 72, 112, 160, 0, 20, 48, 84, 128, 180, 0, 24, 56, 96, 144, 200, 0, 28, 64,
    108, 160, 220, -256, -255, -254, 2, 258
};
static const uint8_t count_base[6] = { 0, 12, 18, 24, 30, 36 };
static const uint8_t start_base[6] = { 42, 54, 60, 66, 72, 78 };

static void clamp_cell(int8_t *cell)
{
    if (*cell < LOW) {
        *cell = LOW;
    }
    if (*cell > HIGH) {
        *cell = HIGH;
    }
}

static void add_wrapped(int8_t *cell, int8_t value)
{
    *cell = (int8_t)(uint8_t)((uint8_t)*cell + (uint8_t)value);
}

void pharaoh_map_desirability_add_at_distance(const PharaohDesirabilityRingContext *c,
    int32_t x, int32_t y, int32_t size, int32_t distance, int8_t value)
{
    const int outside = x - distance < -1 || y - distance < -1 ||
        x + size - 1 + distance > *c->map_width || y + size - 1 + distance > *c->map_height;
    const int16_t *offsets;
    int32_t count, base;

    if (size < 1 || size > 6) {
        return;
    }
    switch (size) {
    case 1: offsets = c->distance_grid_offsets; break;
    case 2: offsets = c->rings->size_2_offsets; break;
    case 3: offsets = c->rings->size_3_offsets; break;
    case 4: offsets = c->rings->size_4_offsets; break;
    case 5: offsets = c->rings->size_5_offsets; break;
    default: offsets = c->rings->size_6_offsets; break;
    }
    count = ring_words[count_base[size - 1] + distance];
    offsets += ring_words[start_base[size - 1] + distance];
    base = *c->grid_start + y * GRID + x;
    *c->mark_cursor = base;
    if (!outside) {
        for (int32_t i = 0; i < count; ++i) {
            add_wrapped(&c->desirability[base + offsets[i]], value);
            clamp_cell(&c->desirability[base + offsets[i]]);
        }
        return;
    }
    for (int32_t point = 0; point < count; ++point) {
        if (pharaoh_map_ring_point_is_outside(c->rings, *c->map_width, *c->map_height, x, y,
                size, distance, point) == 0) {
            /* Native 0x00481A41..0x00481A63 adds at the ring tile but clamps
               the cell at the cursor (the footprint origin) instead. */
            add_wrapped(&c->desirability[*c->mark_cursor + offsets[point]], value);
            clamp_cell(&c->desirability[*c->mark_cursor]);
        }
    }
}
