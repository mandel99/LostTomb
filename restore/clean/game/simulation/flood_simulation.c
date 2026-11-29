#include "pharaoh/simulation/flood_simulation.h"

#include "pharaoh/building/type_queries.h"

#include <stddef.h>

_Static_assert(sizeof(PharaohFloodplainSettings) == 0x24 &&
    offsetof(PharaohFloodplainSettings, season) == 0x0c &&
    offsetof(PharaohFloodplainSettings, next_quality) == 0x1c,
    "native floodplain settings layout");
_Static_assert(sizeof(PharaohFloodTile) == 0x1c &&
    offsetof(PharaohFloodTile, grid_offset) == 8 &&
    offsetof(PharaohFloodTile, is_floodplain) == 0x18,
    "native flood tile layout");
_Static_assert(sizeof(PharaohFloodList) == 0x1c &&
    offsetof(PharaohFloodList, count) == 0 &&
    offsetof(PharaohFloodList, head) == 0x10 &&
    offsetof(PharaohFloodList, tail) == 0x14 &&
    offsetof(PharaohFloodList, cursor) == 0x18,
    "native flood list layout");

/* Complete zero-callee C translation of Pharaoh.exe 0x004BD650. */
void pharaoh_flood_list_construct(PharaohFloodList *list)
{
    list->head_link = 0;
    list->tail_link = 0;
    list->count = 0;
    list->cursor_tile = 0;
}

void pharaoh_flood_simulation_initialize_scale(double *simulation_scale)
{
    *simulation_scale = 9792.0 / 25.0;
}

/* Complete zero-callee native behavior of Pharaoh.exe 0x004BD380. The native
 * body inlines the same generator advance exposed by random_generator.c. */
void pharaoh_floodplain_settings_roll_quality(
    PharaohFloodplainSettings *settings,
    const PharaohRandomGeneratorContext *random)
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

    pharaoh_random_generator_advance(random);
    const uint32_t roll = random->values->random_1_15_bit % 99u + 1u;
    for (int32_t index = 0; index < 11; ++index) {
        cumulative += weights[index];
        if (roll < cumulative) {
            change = changes[index];
            break;
        }
    }

    value = (uint32_t)settings->next_quality + (uint32_t)change;
    if ((int32_t)value >= 100) value = 100;
    settings->next_quality = (int32_t)value;
    if ((int32_t)value <= 0) value = 0;
    settings->next_quality = (int32_t)value;
}

/* Complete C translation of Pharaoh.exe 0x004BD590. Native global player
   reads are explicit inputs here; the flood settings object is native ECX. */
int32_t pharaoh_floodplain_current_quality(
    const PharaohFloodplainSettings *settings,
    const PharaohBuildingTypeRecord *buildings,
    int32_t osiris_complex_building_id, int16_t osiris_complex_count)
{
    int32_t quality = settings->quality;
    if (osiris_complex_count != 0 &&
        pharaoh_building_group_index(
            buildings, osiris_complex_building_id) == 0) {
        quality = (int32_t)((uint32_t)quality + 10u);
    }
    return quality > 100 ? 100 : quality;
}

/* Complete C translation of Pharaoh.exe 0x004BECF0. */
int32_t pharaoh_flood_previous_month(int32_t current_month)
{
    const int32_t previous = (int32_t)((uint32_t)current_month - 1u);
    return previous < 0 ?
        (int32_t)((uint32_t)current_month + 11u) : previous;
}

/* Complete C translation of Pharaoh.exe 0x004BD610. */
PharaohFloodTile *pharaoh_flood_tile_initialize(
    PharaohFloodTile *tile, int32_t grid_offset, int32_t x, int32_t y,
    int32_t depth, PharaohFloodList *list, uint8_t is_floodplain)
{
    tile->grid_offset = grid_offset;
    tile->x = x;
    tile->y = y;
    tile->depth = depth;
    tile->sorted_link = 0;
    tile->list = list;
    tile->is_floodplain = is_floodplain;
    return tile;
}
