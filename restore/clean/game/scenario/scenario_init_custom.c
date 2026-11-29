#include "pharaoh/scenario/scenario_init_custom.h"
#include "pharaoh/core/percentage_adjust.h"

_Static_assert(sizeof(void *) != 4 ||
    sizeof(PharaohScenarioPlayerRuntime) == 0x49d8,
    "native city-player stride changed");
_Static_assert(offsetof(PharaohScenarioPlayerRuntime, exit_x) == 0x2778 &&
    offsetof(PharaohScenarioPlayerRuntime, quake_x) == 0x2780 &&
    offsetof(PharaohScenarioPlayerRuntime, treasury_copy) == 0x2cbc,
    "native city-player field offsets changed");

static int32_t add_wrapped(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left + (uint32_t)right);
}

/* Complete typed translation of Pharaoh.exe 0x004DE820. */
void pharaoh_scenario_init_custom(PharaohScenarioInitCustomContext *context)
{
    PharaohScenarioPlayerRuntime *player;
    uint16_t exit_x;
    uint16_t exit_y;
    int32_t funds;
    int32_t year;
    uint32_t index;

    *context->current_player = 1;
    context->load_map(context->user_data);
    context->normalize_scenario_data(context->user_data,
        context->scenario_data, context->scenario_data, 0x638);

    if (*context->editor_mode == 0) {
        int32_t enabled = context->river_entry_exit[0] != -1 &&
            context->river_entry_exit[1] != -1 &&
            context->river_entry_exit[2] != -1 &&
            context->river_entry_exit[3] != -1;
        context->set_river_entry(context->user_data,
            context->river_entry_exit[0], context->river_entry_exit[1],
            enabled);
    }
    for (index = 0; index < 4; ++index)
        context->post_load_steps[index](context->user_data);

    exit_x = context->exit_coordinates[0];
    exit_y = context->exit_coordinates[1];
    if (exit_x == UINT16_C(0xffff) || exit_y == UINT16_C(0xffff)) {
        exit_x = (uint16_t)(*context->map_width - 1u);
        exit_y = (uint16_t)((int32_t)*context->map_height / 2);
        context->exit_coordinates[0] = exit_x;
        context->exit_coordinates[1] = exit_y;
    }

    player = &context->players[*context->current_player];
    player->exit_x = (uint8_t)exit_x;
    player->exit_y = (uint8_t)exit_y;
    player->exit_grid_offset = (int32_t)(*context->map_grid_start +
        (uint32_t)(int32_t)(int16_t)player->exit_x +
        (uint32_t)((int32_t)(int16_t)player->exit_y * 228));

    if (context->quake_coordinates[0] == UINT16_C(0xffff) ||
        context->quake_coordinates[1] == UINT16_C(0xffff)) {
        context->quake_coordinates[0] = exit_x;
        context->quake_coordinates[1] = exit_y;
    }
    player->quake_x = (uint8_t)context->quake_coordinates[0];
    player->quake_y = (uint8_t)context->quake_coordinates[1];
    player->quake_grid_offset = (int32_t)(*context->map_grid_start +
        (uint32_t)(int32_t)(int16_t)player->quake_x +
        (uint32_t)((int32_t)(int16_t)player->quake_y * 228));

    funds = pharaoh_adjust_by_percentage(*context->initial_funds,
        context->difficulty_percentages[*context->difficulty_index]);
    player = &context->players[*context->current_player];
    player->treasury = funds;
    player->treasury_copy = funds;

    year = *context->scenario_start_year;
    *context->current_year = year;
    if (*context->housing_goal_enabled != 0)
        year = add_wrapped(year, *context->housing_goal_years);
    else if (*context->monument_goal_enabled != 0)
        year = add_wrapped(year, *context->monument_goal_years);
    else
        year = add_wrapped(year, 1000000);
    *context->maximum_year = year;
    *context->current_climate = *context->scenario_climate;

    pharaoh_empire_objects_init_cities(context->empire_city_init);
    context->reset_scenario_records(context->user_data);
    {
        const uint8_t *entry = (const uint8_t *)context->scroll_by_climate +
            (uint32_t)*context->current_climate *
                context->scroll_climate_stride;
        *context->scroll_x = *(const int16_t *)(const void *)entry;
        *context->scroll_y = *(const int16_t *)(const void *)(entry + 2);
    }
    for (index = 0; index < 3; ++index)
        context->final_steps[index](context->user_data);
}
