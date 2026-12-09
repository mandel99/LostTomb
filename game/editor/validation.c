#include "pharaoh/editor/validation.h"

enum {
    MAP_ROW_STRIDE = 228,
    TERRAIN_ROAD = 4,
    WINDOW_EDITOR_VALID = 16
};

static uint32_t terrain_at(const PharaohEditorValidationMap *map,
    int32_t x, int32_t y)
{
    return map->terrain[(uint32_t)(*map->grid_base + x + y * MAP_ROW_STRIDE)];
}

bool pharaoh_editor_terrain_allowed(uint32_t terrain)
{
    if ((terrain & 0x3038d022u) != 0u) return false;
    const uint32_t masked = terrain & 0x26351277u;
    if (masked == 0u) return true;
    if ((masked & TERRAIN_ROAD) != 0u) return false;
    return ((~(masked >> 18)) & 1u) != 0u;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004EC410. */
uint32_t pharaoh_editor_terrain_kind_result(
    const PharaohEditorTerrainKindContext *context,
    uint32_t terrain, int8_t mode)
{
    const uint32_t scene = *context->scene;
    const uint32_t index = mode != 0 ? scene :
        (uint32_t)((int32_t)*context->alternate_index + (int32_t)(scene * 2u));
    const uint32_t allowed = mode != 0 ?
        context->mode_allowed[index * 12u] :
        context->default_allowed[index * 12u];
    uint32_t masked;
    if ((terrain & 0x3038d022u) != 0u) return terrain & 0xffffff00u;
    masked = terrain & 0x26351277u;
    if (allowed != 0u || masked != 0u) {
        if (*context->rule_mode == 1u)
            return (masked & 0xffffff00u) | ((masked & allowed) != 0u);
        if ((masked & 4u) != 0u && (allowed & 4u) == 0u)
            return masked & 0xffffff00u;
        if ((masked & 0x40000u) != 0u && (allowed & 0x40000u) == 0u)
            return masked & 0xffffff00u;
    }
    return (masked & 0xffffff00u) | 1u;
}

bool pharaoh_editor_validate_terrain_kinds(
    const PharaohEditorValidationMap *map)
{
    for (int32_t i = 0; i < 4; ++i) {
        const int16_t x = map->kind_points[i];
        const int16_t y = map->kind_points[i + 4];
        if (x >= 0 && y >= 0 && (uint8_t)pharaoh_editor_terrain_kind_result(
                map->kinds, terrain_at(map, x, y), 0) == 0u) return false;
    }
    for (int32_t i = 0; i < 4; ++i) {
        const int32_t x = map->kind_points32[i];
        const int32_t y = map->kind_points32[i + 4];
        if (x >= 0 && y >= 0 && (uint8_t)pharaoh_editor_terrain_kind_result(
                map->kinds, terrain_at(map, x, y), 1) == 0u) return false;
    }
    return true;
}

/* Lists keep count x values, then count y values (stride words apart). */
static bool roads_present(const PharaohEditorValidationMap *map,
    const int16_t *x_values, int32_t count, int32_t stride)
{
    for (int32_t i = 0; i < count; ++i) {
        const int16_t x = x_values[i];
        const int16_t y = x_values[i + stride];
        if (x >= 0 && y >= 0 &&
            (terrain_at(map, x, y) & TERRAIN_ROAD) == 0u) return false;
    }
    return true;
}

bool pharaoh_editor_validate_road_points(
    const PharaohEditorValidationMap *map)
{
    return roads_present(map, map->road_points, 8, 8);
}

bool pharaoh_editor_validate_allowed_pair(
    const PharaohEditorValidationMap *map)
{
    for (int32_t i = 0; i < 2; ++i) {
        const int16_t x = map->allowed_pair[i * 2];
        const int16_t y = map->allowed_pair[i * 2 + 1];
        if ((x > 0 || y > 0) &&
            !pharaoh_editor_terrain_allowed(terrain_at(map, x, y)))
            return false;
    }
    return true;
}

bool pharaoh_editor_validate_road_pair(
    const PharaohEditorValidationMap *map)
{
    for (int32_t i = 0; i < 2; ++i) {
        const int16_t x = map->road_pair[i * 2];
        const int16_t y = map->road_pair[i * 2 + 1];
        if ((x > 0 || y > 0) &&
            (terrain_at(map, x, y) & TERRAIN_ROAD) == 0u) return false;
    }
    return true;
}

bool pharaoh_editor_validate_allowed_points(
    const PharaohEditorValidationMap *map)
{
    for (int32_t i = 0; i < 8; ++i) {
        const int16_t x = map->points[i];
        const int16_t y = map->points[i + 16];
        if (x >= 0 && y >= 0 &&
            !pharaoh_editor_terrain_allowed(terrain_at(map, x, y)))
            return false;
    }
    return true;
}

bool pharaoh_editor_validate_second_road_points(
    const PharaohEditorValidationMap *map)
{
    return roads_present(map, map->points + 8, 8, 16);
}

static void reject(const PharaohEditorValidationMap *map,
    int32_t title, int32_t body)
{
    const PharaohEditorValidationOperations *o = map->operations;
    o->select_text(o->user_data, 5, title);
    o->select_text_secondary(o->user_data, 5, body);
    (void)o->message_box(o->user_data, *map->current_text,
        *map->secondary_text, 0);
}

/* Shows the first failed rule's message, or accepts the map and opens the
   file selector for saving it as a map. */
void pharaoh_editor_validate_and_commit(const PharaohEditorValidationMap *map)
{
    const PharaohEditorValidationOperations *o = map->operations;
    if (!pharaoh_editor_validate_terrain_kinds(map)) {
        reject(map, 0x6c, 0x6d); return;
    }
    if (!pharaoh_editor_validate_road_points(map)) {
        reject(map, 0x7f, 0x80); return;
    }
    if (!pharaoh_editor_validate_allowed_pair(map)) {
        reject(map, 0x81, 0x82); return;
    }
    if (!pharaoh_editor_validate_road_pair(map)) {
        reject(map, 0x83, 0x84); return;
    }
    if (!pharaoh_editor_validate_allowed_points(map)) {
        reject(map, 0x85, 0x86); return;
    }
    if (!pharaoh_editor_validate_second_road_points(map)) {
        reject(map, 0x87, 0x88); return;
    }
    if (!o->food_kinds_valid(o->user_data)) {
        reject(map, 0x79, 0x7a); return;
    }
    o->initialize_file_selector(o->user_data, 1);
    *map->input_pending = 0;
    *map->current_window = WINDOW_EDITOR_VALID;
    *map->dialog_mode = 0;
    *map->final_state = 0;
    *map->redraw = 1;
}
