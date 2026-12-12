#include "pharaoh/scenario/scenario_new_game_setup.h"
#include "pharaoh/ui/menu_mode_ids.h"
#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/core/static_objects.h"
#include "pharaoh/core/memory_fill.h"
#include "pharaoh/editor/event_list.h"
#include "pharaoh/scenario/player_record.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* Complete typed translation of Pharaoh.exe 0x004E9EE0. */
void pharaoh_scenario_player_gods_init(uint8_t *player)
{
    PharaohScenarioPlayerRuntime *const record = (PharaohScenarioPlayerRuntime *)(void *)player;
    uint32_t god;

    for (god = 0; god < 5; ++god) {
        record->god_moods[god] = 50;
        record->god_displayed_moods[god] = 50;
        record->god_wrath_bolts[god] = 0;
        record->god_happy_ankhs[god] = 0;
        record->god_state_43c2[god] = 0;
        record->god_state_43cc[god] = 0;
        record->god_state_43d6[god] = 0;
        record->god_months_since_festival[god] = 0;
    }

    record->ra_trade_bonus_months = -1;
    record->ra_trade_penalty_months = -1;
    record->ra_trade_minor_penalty_months = -1;
    record->effect_timer_45cc = -1;
    record->effect_timer_47b4 = -1;
    record->god_low_mood_delay = 0;
}

/* Complete typed translation of Pharaoh.exe 0x004E7D10. */
void pharaoh_scenario_player_custom_init(
    PharaohScenarioPlayerInitContext *context)
{
    PharaohScenarioPlayerRuntime *const player =
        (PharaohScenarioPlayerRuntime *)(void *)context->player_records + 1;

    pharaoh_memory_fill_bytes((uint32_t *)(void *)context->player_records,
        0x93b0, 0);
    pharaoh_native_flag_from_byte_004e7e20(context->flag_00ea1820,
        player->native_value_0003);
    *context->word_00ea186c = 0;

    player->rating_0014 = 50;
    player->health_rating = 50;
    player->happiness = 60;
    player->wage_rate_kingdom = 30;
    player->wage_rate = 30;
    player->native_value_0020 = 3;
    player->tax_rate = 9;
    player->caravan_import_resource = 1;
    player->caravan_backup_import_resource = 1;
    player->population_history.write_index = 0;
    player->population_history.recorded_count = 0;
    player->months_since_festival = 1;
    player->festival_size_choice = 1;
    player->gift_cost[0] = 0;
    player->gift_cost[1] = 0;
    player->gift_cost[2] = 0;
    pharaoh_scenario_player_gods_init((uint8_t *)(void *)player);
}

/* Complete typed translation of Pharaoh.exe 0x004B8C90. */
void pharaoh_scenario_invasion_amounts_clear(
    PharaohScenarioInvasionResetContext *context)
{
    PharaohScenarioEvent *event = NULL;
    uint32_t index;

    do {
        event = pharaoh_scenario_invasion_next(context->events,
            *context->event_count, event, true,
            context->invasion_search_flag, context->current_event_index);
        if (event != NULL)
            pharaoh_editor_event_reset_invasion_data(event);
    } while (event != NULL);

    for (index = 0; index < 5; ++index)
        if (context->invasion_amounts[index] != NULL)
            *context->invasion_amounts[index] = 0;
}

/* Complete typed translation of Pharaoh.exe 0x004B58D0. */
void pharaoh_scenario_walker_name_init(
    PharaohScenarioWalkerNameInitContext *context)
{
    uint32_t index;

    for (index = 0; index < 41; ++index) {
        const uint32_t value =
            pharaoh_crt_random_next(context->random) & UINT32_C(0x0f);
        if (context->name_ids[40 - index] != NULL)
            *context->name_ids[40 - index] = value;
    }
}

static uint32_t terminated_size(const char *text)
{
    uint32_t size = 0;
    do {
        ++size;
    } while (text[size - 1] != '\0');
    return size;
}

static void store(uint32_t *cell, uint32_t value)
{
    if (cell != NULL) *cell = value;
}

/* Complete typed C translation of Pharaoh.exe 0x00451BE0.
 * Global dword widths and array bounds are taken from the native stores. */
void pharaoh_scenario_runtime_state_reset(
    const PharaohScenarioRuntimeStateResetContext *state)
{
    uint32_t index;

    store(state->words_78d7a0[16], 0); /* 0x0078d7e0 */
    store(state->words_78d7a0[11], 0); /* 0x0078d7cc: gameTimeTick */
    store(state->words_78d7a0[10], 0); /* 0x0078d7c8 */
    store(state->words_78d7a0[9], 0);  /* 0x0078d7c4: gameTimeDay */
    store(state->words_78d7a0[8], 0);  /* 0x0078d7c0: currentMonth */
    store(state->words_78d7a0[7], UINT32_C(0x832)); /* currentYear */
    store(state->words_78d7a0[4], 0);  /* 0x0078d7b0: mapSweepCountdown */
    store(state->words_78d7a0[2], 0);  /* 0x0078d7a8 */
    store(state->words_78d7a0[1], 0);  /* 0x0078d7a4 */
    store(state->words_78d7a0[0], 0);  /* 0x0078d7a0 */
    store(state->words_78d5c0[1], 0);  /* 0x0078d5c4 */
    store(state->words_78d5c0[0], 0);  /* 0x0078d5c0 */
    store(state->word_78d78c, 0);
    /* 0x0046A080 clears the ten DWORDs from 0x0078D5C8; each is its own cell
       here, so the loop stands in for the native block clear. */
    for (index = 2; index < 12; ++index)
        store(state->words_78d5c0[index], 0);

    for (index = 0; index < 0x33; ++index)
        store(state->words_78d3ec[index], 0);
    for (index = 0; index < 0x33; ++index)
        store(state->words_78d4b8[index], 0);
}

/* Complete typed translation of Pharaoh.exe 0x00540A10. */
void pharaoh_scenario_new_game_setup(
    PharaohScenarioNewGameSetupContext *context)
{
    uint32_t index;
    uint32_t name_size;
    uint32_t name_offset;
    int32_t treasury;

    *context->victory_state = 0;
    *context->victory_forced = 0;
    *context->victory_cheated = 0;
    *context->editor_construction_tool = 0;
    pharaoh_scenario_player_custom_init(context->player_init);
    pharaoh_native_flag_zero_004e7e10(context->player_init->flag_00ea1820);

    *context->current_player = 1;
    *context->player_flag_3 = 1;
    *context->player_flag_2 = 1;
    for (index = 0; index < 12; ++index)
        context->reset_steps_before_invasion[index](context->user_data);
    pharaoh_scenario_invasion_amounts_clear(context->invasion_reset);
    pharaoh_scenario_walker_name_init(context->walker_name_init);
    for (index = 0; index < 2; ++index)
        context->reset_steps_after_walker_names[index](context->user_data);
    pharaoh_scenario_runtime_state_reset(context->runtime_reset);

    if (*context->editor_mode == EditorModeMapEditor) {
        *context->current_climate = 0;
        for (index = 0; index < 2; ++index)
            context->editor_steps_before_city_init[index](context->user_data);
        pharaoh_empire_objects_init_cities(context->empire_city_init);
        context->editor_step_after_city_init(context->user_data);
        pharaoh_walker_reserved_initialize(context->walker_reserved_init);
    }

    context->initialize_custom_scenario(context->user_data);
    *context->current_player = 1;
    name_size = terminated_size(context->current_player_name);
    *context->player_flag_3 = 1;
    name_offset = 0;
    while (name_size - name_offset >= 4) {
        const uint8_t *source = (const uint8_t *)(const void *)(
            context->current_player_name + name_offset);
        context->player_name[name_offset + 0] = (char)source[0];
        context->player_name[name_offset + 1] = (char)source[1];
        context->player_name[name_offset + 2] = (char)source[2];
        context->player_name[name_offset + 3] = (char)source[3];
        name_offset += 4;
    }
    treasury = *context->player_treasury;
    *context->player_flag_2 = 1;
    while (name_offset < name_size) {
        context->player_name[name_offset] =
            context->current_player_name[name_offset];
        ++name_offset;
    }
    *context->player_name_initialized = 1;
    *context->player_treasury = pharaoh_adjust_by_percentage(treasury,
        context->difficulty_percentages[*context->difficulty_index]);
}
