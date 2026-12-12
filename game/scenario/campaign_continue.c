#include "pharaoh/scenario/campaign_continue.h"
#include "pharaoh/ui/menu_mode_ids.h"
#include "pharaoh/ui/window_ids.h"
#include "pharaoh/runtime/platform_measure_speed.h"

#include <stddef.h>
#include "pharaoh/building/building_type_ids.h"

enum {
    CAMPAIGN_CONTINUE_CITY_WINDOW = 0x01,
    CAMPAIGN_CONTINUE_CHOICE_WINDOW = 0x34,
    CAMPAIGN_CONTINUE_BRIEFING_WINDOW = 0x35,
    CAMPAIGN_CONTINUE_NAME_WINDOW = 0x36
};

static void request_redraw(PharaohCampaignContinueState *state)
{
    *state->redraw_requested = 1;
}

/* Native 0x00418350; reused from MenuCallbacks.c BackToMission. */
void pharaoh_campaign_briefing_back(PharaohCampaignContinueState *state)
{
    if (*state->current_window_id == CAMPAIGN_CONTINUE_BRIEFING_WINDOW &&
        (int8_t)state->settings->previous_campaign_link >= 0) {
        *state->current_window_id = CAMPAIGN_CONTINUE_CHOICE_WINDOW;
        state->settings->campaign_link =
            (int8_t)state->settings->previous_campaign_link;
        state->settings->previous_campaign_link = UINT8_C(0xff);
        pharaoh_actor_walking_no_operation();
    }
    request_redraw(state);
}

void pharaoh_campaign_continue(PharaohCampaignContinueState *state,
    const PharaohCampaignContinueOperations *operations)
{
    for (int32_t index = 0; index < 4; ++index) {
        *state->focus_ids[index] = 0;
    }
    *state->previous_city_overlay = 0;

    if (*state->current_window_id == CAMPAIGN_CONTINUE_NAME_WINDOW) {
        operations->create_player(operations->user_data);
        request_redraw(state);
        return;
    }

    if (*state->current_window_id == CAMPAIGN_CONTINUE_CHOICE_WINDOW) {
        if ((uint8_t)*state->selected_choice != 0) {
            operations->store_mission_records(operations->user_data);
            const int32_t previous = state->settings->campaign_link;
            state->settings->previous_campaign_link = (uint8_t)previous;
            const int32_t next = pharaoh_campaign_find_mission(state->index,
                (uint32_t)(int32_t)(int8_t)state->settings->campaign,
                previous, (int32_t)((*state->selected_choice & 0xffu) - 1u));
            state->settings->campaign_link = (int8_t)(uint8_t)next;
            const int32_t selected = state->settings->campaign_link;
            if (selected < 0 || selected >= state->index->count) {
                operations->selection_failure(operations->user_data,
                    UINT32_C(0x00418220));
                return;
            }
            state->settings->mission_id = (int8_t)
                state->index->records[selected].link.mission_id;
            operations->begin_briefing(operations->user_data);
            request_redraw(state);
            return;
        }
    } else {
        if (*state->current_window_id == CAMPAIGN_CONTINUE_BRIEFING_WINDOW) {
            *state->city_state_word = 0;
        }
        *state->current_window_id = CAMPAIGN_CONTINUE_CITY_WINDOW;
        *state->transition_mode = 2;
        operations->fade_music(operations->user_data, 1);
        *state->special_music_playing = 0;
        if (*state->difficulty > state->maximum_difficulty) {
            *state->difficulty = state->maximum_difficulty;
        }
    }
    request_redraw(state);
}

static char *append_string(char *destination, const char *source)
{
    while (*destination != '\0') ++destination;
    while ((*destination++ = *source++) != '\0') { }
    return destination - 1;
}

uint8_t pharaoh_mission_replay_available(
    const PharaohMissionReplayAvailabilityState *state,
    const PharaohMissionReplayAvailabilityOperations *operations)
{
    char path[100];

    if (state->scenario_mode != 0) {
        path[0] = '\0';
        append_string(path, state->maps_prefix);
        append_string(path, state->scenario_filename);
        return operations->custom_map_replay_available(
            operations->user_data, path) != 0;
    }
    if (state->game_is_replay == 1) {
        path[0] = '\0';
        append_string(path,
            operations->player_directory(operations->user_data));
        append_string(path, state->path_separator);
        append_string(path, state->replay_save_name);
        void *const file = operations->open_file(operations->user_data, path,
            state->read_mode);
        if (file == NULL) return 0;
        (void)operations->close_file(operations->user_data, file);
    }
    return 1;
}

void pharaoh_mission_replay(PharaohMissionReplayState *state,
    const PharaohMissionReplayOperations *operations)
{
    char path[100] = { 0 };
    *state->pending_load = 0;

    if (state->scenario_mode == 0) {
        if (*state->game_is_replay != 1) {
            *state->briefing_flag = 0;
            operations->begin_briefing(operations->user_data);
            return;
        }

        append_string(path, operations->player_directory(
            operations->user_data));
        append_string(path, "\\");
        append_string(path, "autosave_replay.sav");
        void *const file = operations->open_file(
            operations->user_data, path, "rb");
        if (file == 0) {
            operations->show_main_menu(operations->user_data);
            return;
        }
        operations->close_file(operations->user_data, file);
        *state->selection_flag = 0;
        *state->selection_byte = 0;
        operations->load_saved_game(operations->user_data, path);
    } else {
        *state->game_is_replay = 0;
        operations->load_custom_map(operations->user_data,
            state->scenario_filename, 0);
    }

    *state->current_window_id = WindowCity;
    *state->redraw_requested = 1;
}

void pharaoh_mission_advance(PharaohMissionAdvanceState *state,
    const PharaohMissionAdvanceOperations *operations)
{
    int32_t next = -1;
    uint8_t choice_pending = 0;

    *state->last_city_value_a = state->current_city_value_a;
    *state->last_city_value_b = state->current_city_value_b;
    ++*state->mission_run_count;

    if (state->scenario_mode == 0) {
        const int32_t selected = state->settings->campaign_link;
        if (selected >= 0 && selected < state->index->count) {
            state->index->records[selected].link.played = 1;
            (void)operations->save_profile(state->campaign,
                operations->record_path(operations->user_data));
        }

        next = pharaoh_campaign_find_mission(state->index,
            (uint32_t)(int32_t)(int8_t)state->settings->campaign,
            state->settings->campaign_link, 0);
        if ((*state->game_is_replay == 2 || *state->game_is_replay == 1) &&
            next >= 0) {
            operations->store_mission_records(operations->user_data);
            const int32_t current = state->settings->campaign_link;
            if (current >= 0 && current < state->index->count) {
                if (state->index->records[current].link.choice_count < 2) {
                    state->settings->previous_campaign_link =
                        (uint8_t)state->settings->campaign_link;
                    state->settings->campaign_link = (int8_t)next;
                    state->settings->mission_id = (int8_t)
                        state->index->records[next].link.mission_id;
                } else {
                    choice_pending = 1;
                }
            }
        } else if (state->settings->mission_id == 0x28) {
            /* Record the large royal tomb position; the native loop has no
               active check. */
            for (int32_t index = 1; index < state->building_count; ++index) {
                const PharaohMissionBuildingRecord *const building =
                    &state->buildings[index];
                if (building->type == BuildingLargeRoyalTomb) {
                    state->special_positions->type_eb_x =
                        (uint16_t)(building->x + 1u);
                    state->special_positions->type_eb_y =
                        (uint16_t)(building->y + 17u);
                }
            }
            (void)operations->save_profile(state->campaign,
                operations->record_path(operations->user_data));
        }
    }

    for (int32_t value = 0; value < 3; ++value) {
        state->city_end_values[value] = 0;
    }

    if (state->scenario_mode != 0) {
        *state->selection_flag = 0;
        *state->selection_byte = 0;
        *state->map_campaign_mode = MapSelectionListCustomMaps;
        *state->map_mode = MapSelectionInfoObjectives;
        operations->show_map_selection(operations->user_data);
        goto done;
    }
    if (next >= 0 && *state->game_is_replay != 3) {
        if (choice_pending != 0) {
            *state->selected_choice = 0;
            *state->current_window_id = WindowMissionChoice;
        } else {
            operations->begin_briefing(operations->user_data);
        }
        goto done;
    }

    if (*state->game_is_replay == 1) {
        const int32_t chapter = (int32_t)(int8_t)state->settings->campaign + 1;
        *state->latest_period = (uint32_t)chapter;
        if (chapter == 5) {
            const char *const movie = state->settings->cpu < 233 ?
                state->win_movie_small : state->win_movie_big;
            operations->play_video(state->video_player, movie,
                (state->screen_width - 480) / 2,
                (state->screen_height - 286) / 2);
        } else if (chapter < 9) {
            *state->selected_period = (uint32_t)chapter;
            *state->campaign_menu_mode = CampaignMenuFamily;
            *state->current_window_id = WindowCampaignMenu;
            goto done;
        }
    }
    operations->show_main_menu(operations->user_data);

done:
    *state->simulation_flag_a = 0;
    *state->simulation_flag_b = 0;
    *state->redraw_requested = 1;
}

void pharaoh_defeat_replay_mission(PharaohMissionReplayState *state,
    const PharaohMissionReplayOperations *operations)
{
    pharaoh_mission_replay(state, operations);
}
