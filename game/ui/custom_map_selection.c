#include "pharaoh/ui/custom_map_selection.h"
#include "pharaoh/ui/window_ids.h"
#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/core/percentage_scale.h"
#include "pharaoh/core/memory_fill.h"
#include "pharaoh/core/memory_strings.h"
#include "pharaoh/runtime/file_extension_operations.h"

#include <stddef.h>
#include <string.h>

_Static_assert(sizeof(PharaohNativeImageButton) == 0x24 &&
    sizeof(PharaohNativeGenericButton) == 0x1c &&
    offsetof(PharaohMapSelectionNativeButtonLayout,
        campaign_image_buttons) == 0x90 &&
    offsetof(PharaohMapSelectionNativeButtonLayout, kind_toggle) == 0x120 &&
    offsetof(PharaohMapSelectionNativeButtonLayout,
        difficulty_buttons) == 0x140 &&
    offsetof(PharaohMapSelectionNativeButtonLayout,
        custom_list_buttons) == 0x188 &&
    offsetof(PharaohMapSelectionNativeButtonLayout,
        campaign_list_buttons) == 0x330,
    "native map-selection button table layout");
_Static_assert(sizeof(((PharaohCustomMapSelectionState *)0)->mission_ids) ==
    PHARAOH_CAMPAIGN_INDEX_CAPACITY * sizeof(int32_t),
    "one mission ID per campaign index record");

static const char custom_map_pattern[] = "maps\\*.map";

static void copy_string(char *destination, const char *source)
{
    while ((*destination++ = *source++) != '\0') { }
}

static void remove_extension(char *text)
{
    while (*text != '\0') {
        if (*text == '.') {
            *text = '\0';
            return;
        }
        ++text;
    }
}

int32_t pharaoh_custom_map_selection_load(
    PharaohCustomMapSelectionState *state)
{
    (void)pharaoh_file_list_load(state->files, custom_map_pattern, 0);
    /* 0041F810 calls 004CE3A0 for each filename before sorting. */
    for (int32_t index = 0; index < state->files->count; ++index) {
        char *name = state->files->strings + state->files->offsets[index];
        char *extension = strchr(name, '.');
        if (extension != NULL) *extension = '\0';
    }
    pharaoh_file_list_sort(state->files);
    state->first_visible_file = 0;
    state->visible_rows = 15;
    state->file_count = state->files->count;
    state->campaign_mode = 0;
    state->selected_name[0] = '\0';
    state->preview.valid = 0;
    state->preview_invasion_count = 0;
    state->preview_current_event = 0;
    state->preview_invasion_search = 0;
    return state->files->count;
}

int32_t pharaoh_campaign_mission_selection_load(
    PharaohCustomMapSelectionState *state, const PharaohCampaign *campaign)
{
    if (campaign->mission_name_count < 0 ||
        campaign->mission_name_count > PHARAOH_CAMPAIGN_INDEX_CAPACITY ||
        pharaoh_mission_file_list_copy_names(state->files,
            &campaign->mission_names[0][0], campaign->mission_name_count,
            sizeof(campaign->mission_names[0])) == 0) {
        return 0;
    }
    state->first_visible_file = 0;
    state->visible_rows = 13;
    state->file_count = state->files->count;
    state->campaign_mode = 1;
    state->selected_name[0] = '\0';
    state->preview.valid = 0;
    state->preview_invasion_count = 0;
    state->preview_current_event = 0;
    state->preview_invasion_search = 0;
    for (int32_t index = 0; index < state->files->count; ++index) {
        state->mission_ids[index] = index;
    }
    return state->files->count;
}

/* A separate call, as native 0x0041F870 calls 0x0041F810. */
__declspec(noinline) void pharaoh_map_selection_load(
    PharaohCustomMapSelectionState *state, const char *pattern)
{
    (void)pharaoh_file_list_load_or_index(state->file_index, state->files,
        pattern, 0);
    state->file_count = state->files->count;
    if (state->campaign_mode != 0) {
        return;
    }
    for (int32_t index = 0; index < state->file_count; ++index) {
        pharaoh_file_remove_extension(
            (char *)pharaoh_map_selection_entry_name(state, index));
    }
    pharaoh_file_list_sort_with_compare(state->files,
        pharaoh_file_list_compare_case_insensitive);
}

void pharaoh_map_selection_show(
    PharaohCustomMapSelectionState *state, const PharaohCampaign *campaign,
    const PharaohMapSelectionOperations *operations,
    uint8_t *current_window_id, uint8_t *redraw_requested,
    int32_t *button_parameter)
{
    (void)campaign;
    *current_window_id = WindowMapSelection;
    pharaoh_map_selection_load(state, custom_map_pattern);
    state->show_flag_a = 0;
    state->first_visible_file = 0;
    state->show_flag_b = 1;
    *button_parameter = state->selected_file;
    pharaoh_map_selection_activate(state, *button_parameter,
        operations, redraw_requested);
    *redraw_requested = 1;
}

int32_t pharaoh_map_selection_entry_mission(
    const PharaohCustomMapSelectionState *state, int32_t index)
{
    if (index < 0 || index >= state->files->count) return -1;
    return state->mission_ids[index];
}

int32_t pharaoh_map_selection_entry_kind(
    const PharaohCustomMapSelectionState *state, int32_t index)
{
    if (index < 0 || index >= state->files->count) return 3;
    return state->campaign_mode != 0;
}

const char *pharaoh_map_selection_entry_name(
    const PharaohCustomMapSelectionState *state, int32_t index)
{
    if (index < 0 || index >= state->files->count) return NULL;
    if (state->campaign_mode == 0) {
        return state->files->strings + state->files->offsets[index];
    }
    return state->campaign->mission_names[state->mission_ids[index]];
}

int32_t pharaoh_map_selection_difficulty_buttons_visible(
    int32_t returns_to_front_menu, int32_t campaign_mode,
    int32_t map_mode)
{
    return returns_to_front_menu != 1 &&
        (campaign_mode != 1 || map_mode != 2);
}

int32_t pharaoh_map_selection_image_button_count(
    const PharaohCustomMapSelectionState *state)
{
    return 3 + (pharaoh_map_selection_entry_kind(
        state, state->selected_file) != 2);
}

int32_t pharaoh_map_selection_generic_button_count(int32_t campaign_mode)
{
    return campaign_mode == 1 ? 17 : 15;
}

/* Complete C translation of Pharaoh.exe 0x0041E100. */
const PharaohNativeImageButton *pharaoh_map_selection_row_buttons(
    const PharaohMapSelectionNativeButtonLayout *layout,
    int32_t campaign_mode)
{
    return campaign_mode == 1 ? layout->campaign_image_buttons :
        layout->custom_image_buttons;
}

/* Complete C translation of Pharaoh.exe 0x0041E120. */
const PharaohNativeGenericButton *pharaoh_map_selection_toggle_buttons(
    const PharaohMapSelectionNativeButtonLayout *layout)
{
    return &layout->kind_toggle;
}

/* Complete C translation of Pharaoh.exe 0x0041E130. */
const PharaohNativeImageButton *pharaoh_map_selection_image_buttons(
    const PharaohMapSelectionNativeButtonLayout *layout)
{
    return layout->difficulty_buttons;
}

/* Complete C translation of Pharaoh.exe 0x0041E190. */
const PharaohNativeGenericButton *pharaoh_map_selection_buttons(
    const PharaohMapSelectionNativeButtonLayout *layout,
    int32_t campaign_mode)
{
    return campaign_mode == 1 ? layout->campaign_list_buttons :
        layout->custom_list_buttons;
}

void pharaoh_map_selection_activate(
    PharaohCustomMapSelectionState *state, int32_t visible_row,
    const PharaohMapSelectionOperations *operations,
    uint8_t *redraw_requested)
{
    static const char map_extension[3] = { 'm', 'a', 'p' };
    char path[100];
    const char *name;
    int32_t kind;
    int32_t selected;

    if (visible_row >= state->file_count) return;
    selected = visible_row + state->first_visible_file;
    state->selected_file = selected;
    name = pharaoh_map_selection_entry_name(state, selected);
    if (name == NULL) return;

    /* The native destination is 64 bytes and relies on the file-list name
       capacity. Preserve that caller precondition instead of truncating. */
    pharaoh_memory_fill_bytes((uint32_t *)(void *)state->selected_name,
        sizeof(state->selected_name), 0);
    copy_string(state->selected_name, name);
    pharaoh_file_remove_extension(state->selected_name);
    kind = pharaoh_map_selection_entry_kind(state, selected);
    if (kind == 0) {
        pharaoh_memory_copy_forward((const unsigned char *)map_extension,
            (unsigned char *)state->file_paths->extension, 3);
        pharaoh_file_append_extension(state->file_paths, state->selected_name);
        copy_string(path, "maps\\");
        copy_string(path + strlen(path), state->selected_name);
        (void)operations->load_custom_map(operations->user_data, path, 1);
        pharaoh_file_remove_extension(state->selected_name);
        *redraw_requested = 1;
        return;
    }
    if (kind < 0 || kind > 2) return;
    /* The native keeps the mission in the byte 0x00E38EA8 around the load. */
    state->warning_text_id =
        (int8_t)pharaoh_map_selection_entry_mission(state, selected);
    (void)operations->load_campaign_mission(operations->user_data, 0, 1);
    copy_string(state->selected_name, name);
    pharaoh_file_remove_extension(state->selected_name);
    *redraw_requested = 1;
}

void pharaoh_map_selection_start(
    const PharaohCustomMapSelectionState *selection,
    const PharaohMapSelectionOperations *operations,
    const PharaohMapSelectionStartState *state)
{
    const int32_t kind = pharaoh_map_selection_entry_kind(selection,
        selection->selected_file);

    operations->play_restore_sound(operations->user_data);
    if (kind > 1) return;
    *state->game_is_replay = kind != 0 ? 3 : 0;
    operations->prepare_start(operations->user_data, 1);
    operations->load_selected_scenario(operations->user_data,
        selection->selected_name, kind);
    if (*state->game_is_replay == 3) {
        operations->enter_campaign(operations->user_data);
    } else {
        *state->current_window_id = WindowCity;
        *state->transition_mode = 2;
    }
    *state->redraw_requested = 1;
}

void pharaoh_map_selection_back(
    int32_t returns_to_front_menu, uint8_t *current_window_id,
    uint8_t *redraw_requested,
    const PharaohMapSelectionBackOperations *operations)
{
    if (returns_to_front_menu != 0) {
        *current_window_id = WindowFrontMenu;
        *redraw_requested = 1;
        return;
    }
    operations->show_main_menu(operations->user_data);
}

void pharaoh_map_selection_toggle_mode(uint32_t *map_mode,
    uint8_t *redraw_requested)
{
    *redraw_requested = 1;
    *map_mode = (*map_mode != 3u) + 2u;
}

void pharaoh_map_selection_adjust_difficulty(
    int32_t decrement, int32_t *difficulty, uint8_t current_window_id,
    int32_t scenario_value, const int32_t difficulty_values[5],
    int32_t *player_value, uint8_t *redraw_requested,
    const PharaohMapSelectionOperations *operations)
{
    int32_t next = decrement != 0 ? *difficulty - 1 : *difficulty + 1;
    if (next < 0) next = 0;
    else if (next >= 5) next = 4;
    *difficulty = next;

    operations->refresh_difficulty_a(operations->user_data);
    operations->refresh_difficulty_b(operations->user_data);
    operations->refresh_difficulty_c(operations->user_data);
    operations->reload_map_assets(operations->user_data);
    if (current_window_id == WindowMissionBriefing) {
        *player_value = operations->adjust_value(operations->user_data,
            scenario_value, difficulty_values[next]);
    }
    *redraw_requested = 1;
}

int32_t pharaoh_custom_map_selection_select_visible(
    PharaohCustomMapSelectionState *state, int32_t visible_row)
{
    const int32_t selected = state->first_visible_file + visible_row;

    if (visible_row < 0 || visible_row >= state->visible_rows ||
        selected < 0 || selected >= state->files->count) {
        return 0;
    }
    state->selected_file = selected;
    return 1;
}

int32_t pharaoh_custom_map_selection_scroll(
    PharaohCustomMapSelectionState *state, int32_t direction)
{
    const int32_t count = state->files->count;
    const int32_t previous = state->first_visible_file;

    if (count > state->visible_rows) {
        if (direction == 0 && previous > 0) {
            state->first_visible_file = previous - 1;
        } else if (direction == 1 &&
                previous + state->visible_rows < count) {
            state->first_visible_file = previous + 1;
        }
    }
    return state->first_visible_file != previous;
}

enum {
    MAP_SELECTION_CAMPAIGN_ROWS = 13,
    MAP_SELECTION_CUSTOM_ROWS = 15
};

void pharaoh_map_selection_scroll_button(
    const PharaohMapSelectionScrollCells *cells)
{
    const int32_t count = *cells->file_count;
    const int32_t rows = *cells->campaign_mode == 1 ?
        MAP_SELECTION_CAMPAIGN_ROWS : MAP_SELECTION_CUSTOM_ROWS;
    const uint32_t direction = *cells->button_parameter;
    if (count <= rows) return;
    if (direction == 0) {
        const int32_t first = *cells->first_visible_file;
        if (first <= 0) return;
        *cells->redraw_requested = 1;
        *cells->first_visible_file = first - 1;
        return;
    }
    if (direction == 1) {
        const int32_t last = (int32_t)((uint32_t)*cells->first_visible_file +
            (uint32_t)rows);
        if (last >= count) return;
        *cells->first_visible_file =
            (int32_t)((uint32_t)*cells->first_visible_file + 1u);
    }
    *cells->redraw_requested = 1;
}

int32_t pharaoh_map_selection_scroll_thumb_offset(
    const PharaohCustomMapSelectionState *state, int32_t *offset)
{
    const int32_t remaining = state->files->count - state->visible_rows;
    int32_t percent;
    if (remaining <= 0) return 0;
    if (state->first_visible_file < 1) percent = 0;
    else if (state->first_visible_file + state->visible_rows <
             state->files->count) {
        percent = state->first_visible_file * 100 / remaining;
    } else percent = 100;
    *offset = (state->visible_rows * 16 - 0x4c) * percent / 100;
    return 1;
}

void pharaoh_map_selection_draw_scroll_thumb(
    const PharaohMapSelectionThumbContext *context)
{
    enum { THUMB_IMAGE = 0x27, THUMB_X = 0x121, THUMB_INSET = 0x19 };
    const int32_t rows = *context->campaign_mode == 1 ? 13 : 15;
    const int32_t remaining = *context->file_count - rows;
    const int32_t first = *context->first_visible_file;
    int32_t percent;
    if (remaining <= 0) return;
    if (first < 1) percent = 0;
    else if (first + rows >= *context->file_count) percent = 100;
    else percent = pharaoh_scale_value_to_percent(first, remaining).value;
    const int32_t track_top = *context->campaign_mode == 1 ? 0xFC : 0xDC;
    const int32_t position = pharaoh_adjust_by_percentage(
        rows * 16 - 0x4c, percent);
    context->draw_image(context->user_data,
        *context->panel_button_images + THUMB_IMAGE,
        *context->origin_x + THUMB_X,
        *context->origin_y + position + track_top + THUMB_INSET);
}

int32_t pharaoh_custom_map_selection_drag_scrollbar(
    PharaohCustomMapSelectionState *state, int32_t mouse_x, int32_t mouse_y,
    int32_t origin_x, int32_t origin_y)
{
    enum {
        TRACK_LEFT = 0x118,
        TRACK_RIGHT = 0x138,
        TRACK_TOP = 0xDC,
        TRACK_INSET = 0x19
    };
    const int32_t count = state->files->count;
    const int32_t previous = state->first_visible_file;
    int32_t track_position;
    int32_t percentage;

    if (count <= state->visible_rows ||
        mouse_x < origin_x + TRACK_LEFT ||
        mouse_x > origin_x + TRACK_RIGHT) {
        return 0;
    }
    const int32_t vertical_shift = state->visible_rows == 13 ? 32 : 0;
    const int32_t range = state->visible_rows * 16 - 0x4c;
    if (mouse_y < origin_y + TRACK_TOP + vertical_shift + TRACK_INSET ||
        mouse_y > origin_y + TRACK_TOP + vertical_shift + 0x32 + range)
        return 0;
    track_position = mouse_y - origin_y - TRACK_TOP - vertical_shift - TRACK_INSET;
    if (track_position > range) track_position = range;
    percentage = track_position * 100 / range;
    state->first_visible_file = (count - state->visible_rows) *
        percentage / 100;
    return state->first_visible_file != previous;
}
