#include "pharaoh/platform/windows_menu_state.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>

#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/platform/windows_city_keys.h"
#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/scenario/scenario_metadata.h"
#include "pharaoh/ui/menu_option_reset.h"
#include "pharaoh/ui/window_state_actions.h"
#include "pharaoh/platform/windows_editor.h"

/* Win32 PostMessageA endpoint for the native escape request (0x100, 0x1B). */
static int32_t post_host_message(void *platform_context, uintptr_t window,
    uint32_t message, uintptr_t wparam, intptr_t lparam)
{
    (void)platform_context;
    /* Diagnostic: one line per posted menu message (escape from File). */
    pharaoh_windows_diagnostic_log("LostTomb: menu action posts a window message\n");
    return PostMessageA((HWND)window, message, wparam, lparam) != 0;
}

/* Copies the live host values an action reads into the state. */
static void sync_in(PharaohWindowsMenuState *state)
{
    PharaohWindowsStartupHost *const host = state->host;
    state->settings.current_window = *state->current_window;
    state->settings.redraw_requested = host->graphics.redraw_requested;
    state->settings.button_parameter = (uint32_t)host->button_parameter;
    state->settings.window_handle =
        (uintptr_t)host->window_startup.window.window;
    state->menu.menu_refresh_requested = *state->keep_open;
    state->menu.sound_ready = (uint32_t)(host->sound.ready != 0);
    /* 0x00E38EF0, the Popup Messages flags the message policy 0x004E0F90
       reads, is the settings word that Pharaoh.inf keeps. */
    state->settings.saved_option_flags = host->settings.message_filter;
    if (state->label_animations != NULL) {
        state->settings.display_redraw = (uint32_t)state->label_animations[2];
        state->settings.sound_redraw = (uint32_t)state->label_animations[3];
        state->settings.speed_redraw = (uint32_t)state->label_animations[4];
        state->settings.game_redraw = (uint32_t)state->label_animations[15];
    }
}

/* Writes back the values an action changed. */
static void sync_out(PharaohWindowsMenuState *state)
{
    PharaohWindowsStartupHost *const host = state->host;
    *state->current_window = state->settings.current_window;
    host->graphics.redraw_requested = state->settings.redraw_requested;
    *state->keep_open = state->menu.menu_refresh_requested;
    host->settings.message_filter = state->settings.saved_option_flags;
    if (state->label_animations != NULL) {
        state->label_animations[2] = (int32_t)state->settings.display_redraw;
        state->label_animations[3] = (int32_t)state->settings.sound_redraw;
        state->label_animations[4] = (int32_t)state->settings.speed_redraw;
        state->label_animations[15] = (int32_t)state->settings.game_redraw;
    }
}

/* One diagnostic line per invoked row: what the owner did to the live window,
   the redraw request and the keep-open latch.  This is the in-process probe
   the row audit reads instead of screenshots. */
static void report_row(PharaohWindowsMenuState *state, const char *owner,
    uint8_t before)
{
    char line[160];
    (void)snprintf(line, sizeof(line),
        "LostTomb: menu row %s window %u -> %u redraw %u keep %u\n", owner,
        (unsigned)before, (unsigned)*state->current_window,
        (unsigned)state->host->graphics.redraw_requested,
        (unsigned)*state->keep_open);
    pharaoh_windows_diagnostic_log(line);
}

/* Native 0x004C5BF0 is already hosted by the mission message channel.  Keep
   this adapter on the menu state so Help/About use the same live dialog
   buffers as city messages instead of inventing a second owner. */
static void show_help(void *user_data, int32_t id, int32_t arg2, int32_t arg3)
{
    PharaohWindowsMenuState *const state = user_data;
    (void)arg2; (void)arg3;
    if (state->messages == NULL) return;
    /* 0x004C5BF0 saves the window it is called from as the dialog's return
       window.  The dropdown has already restored the city window in the cell
       the city frame runs on (0x00D3B17C), so the host copy is refreshed from
       it first; otherwise the dialog would return to the menu window 3. */
    state->host->current_window_id = *state->current_window;
    pharaoh_city_message_dialog_show(state->messages, id, 0);
    /* 0x004C5BF0 leaves window 5 in the live byte. Refresh the settings copy,
       the way the main-menu hook does, so sync_out does not put the menu's
       own window back. */
    state->settings.current_window = state->host->current_window_id;
    state->host->graphics.redraw_requested = 1;
}

/* 0x004023A0 clears its cells before it opens a window; the owners hold
   them, so the cleared values are written to each bound cell first. */
static void store_cell(int32_t *cell, uint32_t value)
{
    if (cell != NULL) *cell = (int32_t)value;
}

static void flush_restart_cells(PharaohWindowsMenuState *state)
{
    const PharaohWindowsMenuRestartCells *const cells = &state->restart_cells;
    const PharaohMenuRestartSlots *const slots = &state->menu.restart;
    store_cell(cells->sweep_countdown, slots->sweep_countdown);
    store_cell(cells->frog_plague_countdown, slots->frog_plague_countdown);
    store_cell(cells->pyramid_countdown, slots->pyramid_countdown);
    store_cell(cells->hail_countdown, slots->hail_countdown);
    store_cell(cells->construction_tool, slots->construction_tool);
    store_cell(cells->building_tool_pending, slots->building_tool_pending);
    store_cell(cells->city_overlay, slots->city_overlay);
    store_cell(cells->previous_city_overlay, slots->previous_city_overlay);
}

/* Restart opens the main menu through the dispatch hook. The hook changes the live
   window, so the settings window is refreshed to keep sync_out from undoing it. */
static void show_main_menu_hook(void *user_data)
{
    PharaohWindowsMenuState *const state = user_data;
    PharaohWindowsStartupHost *const host = state->host;
    flush_restart_cells(state);
    if (host->open_main_menu == NULL) return;
    host->open_main_menu(host->open_main_menu_user);
    state->settings.current_window = host->current_window_id;
    /* 0x004CB6A0 raises the window redraw 0x00E38DCA; sync_out keeps it. */
    state->settings.redraw_requested = 1;
}

/* Entry mode 1 (a campaign game): 0x00516BB0, then 0x00516990. */
static void open_player_selection_hook(void *user_data)
{
    PharaohWindowsMenuState *const state = user_data;
    const PharaohWindowsMenuRestartCells *const cells = &state->restart_cells;
    flush_restart_cells(state);
    if (cells->open_player_selection == NULL) return;
    cells->open_player_selection(cells->front_end_user);
    state->settings.current_window = state->host->current_window_id;
    state->settings.redraw_requested = 1;
}

static void open_selected_player_menu_hook(void *user_data)
{
    PharaohWindowsMenuState *const state = user_data;
    const PharaohWindowsMenuRestartCells *const cells = &state->restart_cells;
    if (cells->open_selected_player_menu == NULL) return;
    cells->open_selected_player_menu(cells->front_end_user);
    state->settings.current_window = state->host->current_window_id;
    state->settings.redraw_requested = 1;
}

/* 0x004D3C40 over the loaded scene's records. */
static void reset_mission_records_hook(void *user_data)
{
    PharaohWindowsMenuState *const state = user_data;
    if (state->restart_cells.mission_records != NULL)
        pharaoh_mission_records_reset(state->restart_cells.mission_records);
}

#define SETTINGS_ACTION(name, owner) \
    static void name(void *user_data) \
    { \
        PharaohWindowsMenuState *const state = user_data; \
        const uint8_t before = *state->current_window; \
        sync_in(state); \
        owner(&state->settings); \
        sync_out(state); \
        report_row(state, #owner, before); \
    }

#define MENU_ACTION(name, owner) \
    static void name(void *user_data) \
    { \
        PharaohWindowsMenuState *const state = user_data; \
        const uint8_t before = *state->current_window; \
        sync_in(state); \
        owner(&state->menu); \
        sync_out(state); \
        report_row(state, #owner, before); \
    }

/* File row 0, 0x004023A0: the editor flag 0x00605A3C and the entry mode
   0x007027B4 are read from their live cells, and the cleared cells are
   written back to their owners. */
static void invoke_restart(void *user_data)
{
    PharaohWindowsMenuState *const state = user_data;
    const PharaohWindowsMenuRestartCells *const cells = &state->restart_cells;
    const uint8_t before = *state->current_window;
    sync_in(state);
    state->menu.editor_mode = cells->editor_mode != NULL ?
        (uint32_t)*cells->editor_mode : 0u;
    state->menu.entry_mode = cells->entry_mode != NULL ? *cells->entry_mode : 0u;
    pharaoh_menu_restart(&state->menu);
    flush_restart_cells(state);
    sync_out(state);
    report_row(state, "pharaoh_menu_restart", before);
}
MENU_ACTION(invoke_request_escape, pharaoh_menu_request_escape)
MENU_ACTION(invoke_cycle_tooltips, pharaoh_menu_cycle_tooltips)
MENU_ACTION(invoke_toggle_warnings, pharaoh_menu_toggle_warnings)
MENU_ACTION(invoke_toggle_autosave, pharaoh_menu_toggle_autosave)
MENU_ACTION(invoke_toggle_pyramid_speedup, pharaoh_menu_toggle_pyramid_speedup)
MENU_ACTION(invoke_toggle_classical_names, pharaoh_menu_toggle_classical_names)
MENU_ACTION(invoke_help, pharaoh_menu_help)
MENU_ACTION(invoke_about, pharaoh_menu_about)
SETTINGS_ACTION(invoke_display_open, pharaoh_settings_display_open)
SETTINGS_ACTION(invoke_sound_open, pharaoh_settings_sound_open)
SETTINGS_ACTION(invoke_speed_open, pharaoh_settings_speed_open)
SETTINGS_ACTION(invoke_options_open, pharaoh_settings_options_open)
SETTINGS_ACTION(invoke_difficulty_open, pharaoh_settings_difficulty_open)

/* Row owners per header, in native row order. Every row now has an owner. */
typedef void (*MenuRowInvoke)(void *user_data);

/* 402450/402540/402630 enter the saved-game dialog in load, save or delete
   mode. The owner that holds the native file list runs them; see
   pharaoh_windows_startup_dispatch_open_file_dialog. */
enum { FILE_DIALOG_MODE_SAVE = 0, FILE_DIALOG_MODE_LOAD = 1,
       FILE_DIALOG_MODE_DELETE = 2,
       /* The editor's map dialog: Load map 0x00409580, Save map 0x00409830
          (PharaohFileDialogOpenMode of the startup dispatch). */
       FILE_DIALOG_MODE_MAP_LOAD = 3, FILE_DIALOG_MODE_MAP_SAVE = 4 };
static void open_file_dialog(void *user_data, int32_t mode)
{
    PharaohWindowsMenuState *const state = user_data;
    const uint8_t before = *state->current_window;
    if (state->open_file_dialog == NULL) return;
    state->open_file_dialog(state->open_file_dialog_user, mode);
    report_row(state, mode == FILE_DIALOG_MODE_LOAD ? "402450 load" :
        mode == FILE_DIALOG_MODE_DELETE ? "402630 delete" :
        mode == FILE_DIALOG_MODE_MAP_LOAD ? "409580 load map" :
        mode == FILE_DIALOG_MODE_MAP_SAVE ? "409830 save map" : "402540 save",
        before);
}
static void invoke_map_load(void *user_data)
{ open_file_dialog(user_data, FILE_DIALOG_MODE_MAP_LOAD); }
static void invoke_map_save(void *user_data)
{ open_file_dialog(user_data, FILE_DIALOG_MODE_MAP_SAVE); }
static void invoke_enter_load(void *user_data)
{ open_file_dialog(user_data, FILE_DIALOG_MODE_LOAD); }
static void invoke_enter_save(void *user_data)
{ open_file_dialog(user_data, FILE_DIALOG_MODE_SAVE); }
static void invoke_enter_delete(void *user_data)
{ open_file_dialog(user_data, FILE_DIALOG_MODE_DELETE); }

/* File row 2: 0x00418510 runs on the campaign and scene state the startup
   dispatch owns; see pharaoh_windows_startup_dispatch_mission_replay. */
static void invoke_mission_replay(void *user_data)
{
    PharaohWindowsMenuState *const state = user_data;
    const uint8_t before = *state->current_window;
    if (state->mission_replay == NULL) return;
    state->mission_replay(state->mission_replay_user);
    report_row(state, "418510 replay", before);
}

static const MenuRowInvoke file_invokes[6] = {
    invoke_restart,          /* 4023A0 restart */
    invoke_mission_replay,   /* 418510 campaign continue */
    invoke_enter_load,       /* 402450 */
    invoke_enter_save,       /* 402540 */
    invoke_enter_delete,     /* 402630 */
    invoke_request_escape,   /* 402B90 */
};
static const MenuRowInvoke options_invokes[8] = {
    invoke_display_open,     /* 402BC0 */
    invoke_sound_open,       /* 402EE0 */
    invoke_speed_open,       /* 4032C0 */
    invoke_options_open,     /* 402BE0 */
    invoke_toggle_classical_names, /* 40C7D0 */
    invoke_difficulty_open,  /* 402E30 */
    invoke_toggle_autosave,  /* 403500 */
    invoke_toggle_pyramid_speedup, /* 403540 */
};
static const MenuRowInvoke help_invokes[4] = {
    invoke_help,             /* 4033F0 help */
    invoke_cycle_tooltips,   /* 403410 */
    invoke_toggle_warnings,  /* 403490 */
    invoke_about,            /* 403400 about */
};
/* 40A0E0 for every Overseers row; the row parameter is in D3B198. */
static void invoke_advisor(void *user_data)
{
    PharaohWindowsMenuState *const state = user_data;
    const uint8_t before = *state->current_window;
    if (state->open_advisor != NULL) state->open_advisor(state->open_advisor_user);
    report_row(state, "40A0E0 advisor", before);
}
static const MenuRowInvoke overseers_invokes[13] = {
    invoke_advisor, invoke_advisor, invoke_advisor, invoke_advisor, invoke_advisor,
    invoke_advisor, invoke_advisor, invoke_advisor, invoke_advisor, invoke_advisor,
    invoke_advisor, invoke_advisor, invoke_advisor,
};

int32_t pharaoh_windows_menu_state_invoke_option(PharaohWindowsMenuState *state,
    uint32_t token, uint32_t parameter, uint32_t editor_mode)
{
    const uint8_t before = *state->current_window;
    sync_in(state);
    /* 0x00425C40 and 0x004261D0 publish the record's parameter in 0x00D3B198
       before the callback; the owners read it from the synced state. */
    state->host->button_parameter = (int32_t)parameter;
    state->settings.button_parameter = parameter;
    switch (token) {
    case 0x00402c10u: pharaoh_settings_post_fullscreen(&state->settings); break;
    case 0x00402c40u:
        pharaoh_settings_post_display_mode(&state->settings); break;
    case 0x00402cc0u: pharaoh_settings_option_toggle(&state->settings); break;
    case 0x004ea760u: pharaoh_settings_return_to_city(&state->settings); break;
    case 0x00403060u: pharaoh_settings_sound_toggle(&state->settings); break;
    case 0x00402f70u: pharaoh_settings_sound_cancel(&state->settings); break;
    case 0x004032f0u: pharaoh_settings_speed_cancel(&state->settings); break;
    case 0x00403130u:
        pharaoh_settings_music_volume_adjust(&state->settings); break;
    case 0x004031a0u:
        pharaoh_settings_speech_volume_adjust(&state->settings); break;
    case 0x00403210u:
        pharaoh_settings_effects_volume_adjust(&state->settings); break;
    case 0x00403270u:
        pharaoh_settings_city_volume_adjust(&state->settings); break;
    case 0x00403390u:
        pharaoh_settings_scroll_speed_adjust(&state->settings); break;
    case 0x00403320u:
        /* 0x00403320 takes the live cells, not the settings action state. */
        pharaoh_settings_change_game_speed(parameter, editor_mode,
            &state->settings.settings->game_speed,
            &state->settings.redraw_requested);
        break;
    default: {
        char line[120];
        (void)snprintf(line, sizeof(line),
            "LostTomb: option control 0x%08lx has no bound owner\n",
            (unsigned long)token);
        pharaoh_windows_diagnostic_log(line);
        sync_out(state);
        return 0;
    }
    }
    sync_out(state);
    {
        char owner[24];
        (void)snprintf(owner, sizeof(owner), "0x%08lx", (unsigned long)token);
        report_row(state, owner, before);
    }
    return 1;
}

void pharaoh_windows_menu_state_initialize(PharaohWindowsMenuState *state,
    PharaohWindowsStartupHost *host, const PharaohWindowsMenuLabels *labels)
{
    memset(state, 0, sizeof(*state));
    state->host = host;
    state->settings.settings = &host->settings;
    state->settings.defaults = &state->defaults;
    state->settings.sound = &host->sound.state;
    state->settings.sound_operations = &host->sound.stream_operations;
    state->settings.platform_context = host;
    state->settings.post_message = post_host_message;
    /* Native 0x0060579C..C3 is populated from the live settings before the
       first options dialog.  Keep cancel actions lossless on the first open. */
    state->defaults.scroll_speed = host->settings.scroll_speed;
    state->defaults.game_speed = host->settings.game_speed;
    state->defaults.city_volume = host->settings.sound_city_volume;
    state->defaults.city_enabled = host->settings.sound_city_enabled;
    state->defaults.effects_volume = host->settings.sound_effects_volume;
    state->defaults.effects_enabled = host->settings.sound_effects_enabled;
    state->defaults.speech_volume = host->settings.sound_speech_volume;
    state->defaults.speech_enabled = host->settings.sound_speech_enabled;
    state->defaults.music_volume = host->settings.sound_music_volume;
    state->defaults.music_enabled = host->settings.sound_music_enabled;
    state->menu.ui = &state->settings;
    state->menu.tooltips_label_primary = labels->tooltips_primary;
    state->menu.tooltips_label_secondary = &state->tooltips_secondary_storage;
    state->menu.warnings_label = labels->warnings;
    state->menu.autosave_label = labels->autosave;
    state->menu.pyramid_label = labels->pyramid_speedup;
    state->menu.classical_names_label = labels->classical_names;
    /* 0x004147F0 wrote the loaded settings into these row words (0x005C9022,
       0x005C9062, 0x005C9032, 0x005C8FF2, 0x005C9002, 0x005C8FD2) before the
       menu existed; the host kept them in menu_index_cells. A zero cell is a
       word the load left at its table default. */
    {
        uint16_t *const words[6] = {labels->tooltips_primary,
            &state->tooltips_secondary_storage, labels->warnings, labels->autosave,
            labels->pyramid_speedup, labels->classical_names};
        for (size_t i = 0; i < 6; ++i)
            if (words[i] != NULL && host->menu_index_cells[i] != 0)
                *words[i] = (uint16_t)host->menu_index_cells[i];
    }
    state->menu.open_operation = "open";
    state->menu.editor_guide_filename = "mission editor guide.txt";
    state->menu.user_data = state;
    state->menu.show_help = show_help;
    state->menu.show_main_menu_window = show_main_menu_hook;
    state->menu.open_player_selection = open_player_selection_hook;
    state->menu.open_selected_player_menu = open_selected_player_menu_hook;
    state->menu.reset_mission_records = reset_mission_records_hook;
    state->menu.sound_ready = (uint32_t)(host->sound.ready != 0);
}

void pharaoh_windows_menu_state_bind_frame(PharaohWindowsMenuState *state,
    uint8_t *current_window, uint32_t *keep_open)
{
    state->current_window = current_window;
    state->keep_open = keep_open;
}

void pharaoh_windows_menu_state_bind_map_points(PharaohWindowsMenuState *state,
    PharaohScenarioMetadata *metadata)
{
    state->map_points = metadata;
}

void pharaoh_windows_menu_state_bind_messages(PharaohWindowsMenuState *state,
    const PharaohCityMessageQueueContext *messages)
{
    state->messages = messages;
}

/* Editor File row 4, 0x00402BB0. */
static void invoke_editor_exit(void *user_data)
{
    PharaohWindowsMenuState *const state = user_data;
    const uint8_t before = *state->current_window;
    sync_in(state);
    pharaoh_editor_menu_exit(&state->settings.current_window,
        &state->settings.redraw_requested);
    sync_out(state);
    report_row(state, "pharaoh_editor_menu_exit", before);
}

/* 0x00403C00 for 0x00409540 over the editor's list cells; the size target
   is 0x00605A18. */
static void open_select_list(void *user_data, int32_t x, int32_t y,
    int32_t count, int32_t group, int32_t text_base, uint8_t *target8,
    int16_t *target16, int32_t *target32, int32_t use, int32_t target_kind,
    uint8_t keep_items, void *on_choose, uint8_t in_editor, int32_t rows,
    int32_t heading)
{
    PharaohWindowsMenuState *const state = user_data;
    const PharaohSelectionPopupRequest request = {x, y, count, group, text_base,
        target8, target16, target32, use, target_kind, keep_items,
        on_choose != NULL, in_editor, rows, heading};
    pharaoh_windows_editor_select_list_open(&state->settings.current_window, &request);
}
static void invoke_new_map(void *user_data) /* 0x00409540 */
{
    PharaohWindowsMenuState *const state = user_data;
    const uint8_t before = *state->current_window;
    sync_in(state);
    state->menu.new_map_size = &pharaoh_windows_editor_select_list()->new_map_size;
    state->menu.open_select_list = open_select_list;
    pharaoh_menu_new_map_open(&state->menu);
    sync_out(state);
    report_row(state, "pharaoh_menu_new_map_open", before);
}

static int32_t guide_show_window(void *user_data, uintptr_t window,
    int32_t command)
{
    (void)user_data;
    return ShowWindow((HWND)window, command);
}
static uintptr_t guide_shell_execute(void *user_data, uintptr_t window,
    const char *operation, const char *filename, const char *parameters,
    const char *directory, int32_t show)
{
    (void)user_data;
    return (uintptr_t)ShellExecuteA((HWND)window, operation, filename,
        parameters, directory, show);
}
static void invoke_editor_guide(void *user_data) /* 0x004034D0 */
{
    PharaohWindowsMenuState *const state = user_data;
    const uint8_t before = *state->current_window;
    sync_in(state);
    state->menu.show_window = guide_show_window;
    state->menu.shell_execute = guide_shell_execute;
    pharaoh_menu_open_editor_guide(&state->menu);
    sync_out(state);
    report_row(state, "pharaoh_menu_open_editor_guide", before);
}

/* The Resets menu, native rows 0x005C9190: each clears one kind of map point
   to -1, and the last refreshes the map. */
static void invoke_reset_predator_points(void *user_data) /* 0x004060E0 */
{
    PharaohScenarioMetadata *const m = ((PharaohWindowsMenuState *)user_data)->map_points;
    if (m != NULL) pharaoh_dropdown_reset_two_dword_pairs(
        (uint32_t *)(void *)m->short_entry_x, (uint32_t *)(void *)m->short_entry_y);
}
static void invoke_reset_fishing_points(void *user_data) /* 0x00406100 */
{
    PharaohScenarioMetadata *const m = ((PharaohWindowsMenuState *)user_data)->map_points;
    if (m != NULL) pharaoh_dropdown_reset_four_pairs(
        (uint32_t *)(void *)m->fishing_point_x, (uint32_t *)(void *)m->fishing_point_y);
}
static void invoke_reset_invasion_points(void *user_data) /* 0x00406170 */
{
    PharaohScenarioMetadata *const m = ((PharaohWindowsMenuState *)user_data)->map_points;
    if (m != NULL) pharaoh_dropdown_reset_sixteen_word_pairs(
        (uint16_t *)(void *)m->invasion_point_x, (uint16_t *)(void *)m->invasion_point_y);
}
static void invoke_reset_landing_points(void *user_data) /* 0x00406140 */
{
    PharaohScenarioMetadata *const m = ((PharaohWindowsMenuState *)user_data)->map_points;
    if (m != NULL) pharaoh_dropdown_reset_three_pairs(
        (uint32_t *)(void *)m->sea_landing_x, (uint32_t *)(void *)m->sea_landing_y);
}
static void invoke_reset_prey_points(void *user_data) /* 0x00406070 */
{
    PharaohScenarioMetadata *const m = ((PharaohWindowsMenuState *)user_data)->map_points;
    if (m != NULL) pharaoh_dropdown_reset_four_dword_pairs(
        (uint32_t *)(void *)m->wide_entry_x, (uint32_t *)(void *)m->wide_entry_y);
}
static void invoke_refresh_map(void *user_data) /* 0x00406090 */
{
    pharaoh_windows_city_keys_refresh_editor(((PharaohWindowsMenuState *)user_data)->host);
}

static const MenuRowInvoke editor_file_invokes[4] = {
    invoke_new_map,          /* 409540 */
    invoke_map_load,         /* 409580 map file dialog */
    invoke_map_save,         /* 409830 validate and save */
    invoke_editor_exit,      /* 402BB0 */
};
static const MenuRowInvoke editor_options_invokes[4] = {
    invoke_display_open, invoke_sound_open, invoke_speed_open, invoke_options_open,
};
static const MenuRowInvoke editor_help_invokes[3] = {
    invoke_help, invoke_cycle_tooltips,
    invoke_editor_guide,     /* 4034D0 */
};
static const MenuRowInvoke editor_resets_invokes[6] = {
    invoke_reset_predator_points, invoke_reset_fishing_points,
    invoke_reset_invasion_points, invoke_reset_landing_points,
    invoke_reset_prey_points, invoke_refresh_map,
};

int32_t pharaoh_windows_menu_state_fill_editor_row_actions(
    PharaohWindowsMenuState *state, int32_t header,
    PharaohMenuDropdownAction *actions, int32_t count)
{
    const MenuRowInvoke *invokes = NULL;
    int32_t expected = 0;
    switch (header) {
    case 0: invokes = editor_file_invokes; expected = 4; break;
    case 1: invokes = editor_options_invokes; expected = 4; break;
    case 2: invokes = editor_help_invokes; expected = 3; break;
    case 3: invokes = editor_resets_invokes; expected = 6; break;
    default: return 0;
    }
    if (count != expected) return 0;
    for (int32_t i = 0; i < count; ++i) {
        actions[i].invoke = invokes[i];
        actions[i].user_data = state;
    }
    return 1;
}

int32_t pharaoh_windows_menu_state_fill_row_actions(
    PharaohWindowsMenuState *state, int32_t header,
    PharaohMenuDropdownAction *actions, int32_t count)
{
    const MenuRowInvoke *invokes = NULL;
    int32_t expected = 0;
    switch (header) {
    case 0: invokes = file_invokes; expected = 6; break;
    case 1: invokes = options_invokes; expected = 8; break;
    case 2: invokes = help_invokes; expected = 4; break;
    case 3: invokes = overseers_invokes; expected = 13; break;
    default: return 0;
    }
    if (count != expected) return 0;
    /* Rows without an owner are logged once per header (the dropdown skips them). */
    char unbound[160] = "";
    int32_t missing = 0;
    for (int32_t i = 0; i < count; ++i) {
        actions[i].invoke = invokes[i];
        actions[i].user_data = state;
        if (invokes[i] == NULL) {
            char item[24];
            (void)snprintf(item, sizeof(item), " %d", (int)(i + 1));
            const size_t used = strlen(unbound);
            if (used + strlen(item) < sizeof(unbound))
                (void)snprintf(unbound + used, sizeof(unbound) - used, "%s", item);
            ++missing;
        }
    }
    static int32_t reported[4] = {0, 0, 0, 0};
    if (missing != 0 && header >= 0 && header < 4 && reported[header] == 0) {
        char line[220];
        reported[header] = 1;
        (void)snprintf(line, sizeof(line),
            "LostTomb: menu header %d rows without an owner:%s (see NEXT.md)\n",
            (int)header, unbound);
        pharaoh_windows_diagnostic_log(line);
    }
    return 1;
}
