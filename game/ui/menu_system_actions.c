#include "pharaoh/ui/menu_system_actions.h"
#include "pharaoh/ui/window_ids.h"

#include <stddef.h>

_Static_assert(offsetof(PharaohSettingsFile, tooltips) == 0x54 &&
    offsetof(PharaohSettingsFile, warnings) == 0x69 &&
    offsetof(PharaohSettingsFile, pyramid_speedup) == 0x6b &&
    offsetof(PharaohSettingsFile, autosave) == 0x94 &&
    offsetof(PharaohSettingsFile, classical_names) == 0x230,
    "native menu option BYTE/DWORD offsets");

/* Complete hot-C owner of native 0x00402B90. */
void pharaoh_menu_request_escape(PharaohMenuSystemState *state)
{
    PharaohSettingsActionState *const ui = state->ui;
    (void)ui->post_message(ui->platform_context, ui->window_handle,
        0x100, 0x1b, 0);
}

/* Complete hot-C owners of native 0x004033F0 and 0x00403400. */
void pharaoh_menu_help(PharaohMenuSystemState *state)
{
    state->show_help(state->user_data, 10, 0, 0);
}

void pharaoh_menu_about(PharaohMenuSystemState *state)
{
    state->show_help(state->user_data, 0, 0, 0);
}

/* Complete hot-C owner of native 0x004034D0. HWND must be reloaded after
 * ShowWindow; the platform endpoint may update the live window binding. */
void pharaoh_menu_open_editor_guide(PharaohMenuSystemState *state)
{
    PharaohSettingsActionState *const ui = state->ui;
    (void)state->show_window(state->user_data, ui->window_handle, 6);
    (void)state->shell_execute(state->user_data, ui->window_handle,
        state->open_operation, state->editor_guide_filename, 0, 0, 5);
}

/* Complete hot-C owner of native 0x004023A0. */
void pharaoh_menu_restart(PharaohMenuSystemState *state)
{
    PharaohSettingsActionState *const ui = state->ui;
    /* Callbacks without a bound owner are skipped (the host logs them). */
    if (state->reset_mission_records != NULL)
        state->reset_mission_records(state->user_data);
    const uint32_t editor = state->editor_mode;
    state->restart.sweep_countdown = 0;
    state->restart.frog_plague_countdown = 0;
    state->restart.pyramid_countdown = 0;
    state->restart.hail_countdown = 0;
    state->restart.construction_tool = 0;
    state->restart.building_tool_pending = 0;
    state->restart.city_overlay = 0;
    state->restart.previous_city_overlay = 0;
    if (editor == 1) {
        ui->current_window = WindowFrontMenu;
        ui->redraw_requested = 1;
    } else {
        switch (state->entry_mode) {
        case 1:
            if (state->open_player_selection != NULL)
                state->open_player_selection(state->user_data);
            if (state->open_selected_player_menu != NULL)
                state->open_selected_player_menu(state->user_data);
            break;
        case 0: case 2: case 3:
            if (state->show_main_menu_window != NULL)
                state->show_main_menu_window(state->user_data);
            break;
        default:
            break;
        }
    }
    if (ui->settings->sound_music_enabled && state->sound_ready)
        (void)pharaoh_digital_sound_stream_play(ui->sound,
            "audio\\music\\setup.mp3", 0, 0, ui->sound_operations);
}

/* Complete hot-C owner of native 0x00409580. Native 004CDFF0 does not read
 * its first DWORD parameter; its maps BYTE is retained by the endpoint. */
/* Complete C translation of native 0x00403580: writes the edited map back
   into its region of the map atlas. */
void pharaoh_menu_save_region_bitmap(PharaohMenuSystemState *state)
{
    state->save_region_bitmap(state->user_data, *state->map_region);
    state->no_operation(state->user_data);
    state->ui->redraw_requested = 1;
}

/* Complete C translation of native 0x00409540: the seven map sizes of text
   group 33; choosing one resets the map (0x00403C00 use 2). */
void pharaoh_menu_new_map_open(PharaohMenuSystemState *state)
{
    state->open_select_list(state->user_data, 50, 50, 7, 33, 0, NULL, NULL,
        state->new_map_size, 2, 4, 0, NULL, 0, -1, 0);
    state->ui->redraw_requested = 1;
}

void pharaoh_menu_custom_maps_open(PharaohMenuSystemState *state)
{
    state->initialize_file_selector(state->user_data, 1);
    state->file_selection_state = 0;
    state->ui->current_window = WindowMapFileDialog;
    state->map_selection_active = 1;
    state->file_dialog_latch = 0;
    state->ui->redraw_requested = 1;
}

/* Complete hot-C owner of native 0x00403410. */
void pharaoh_menu_cycle_tooltips(PharaohMenuSystemState *state)
{
    PharaohSettingsFile *const settings = state->ui->settings;
    uint16_t entry;
    if (settings->tooltips == 2) {
        settings->tooltips = 0;
        entry = 2;
    } else if (settings->tooltips == 0) {
        settings->tooltips = 1;
        entry = 3;
    } else {
        settings->tooltips = 2;
        entry = 4;
    }
    *state->tooltips_label_primary = entry;
    *state->tooltips_label_secondary = entry;
    state->menu_refresh_requested = 1;
}

/* Complete hot-C owner of native 0x00403490. */
void pharaoh_menu_toggle_warnings(PharaohMenuSystemState *state)
{
    PharaohSettingsFile *const settings = state->ui->settings;
    if (settings->warnings) {
        settings->warnings = 0;
        *state->warnings_label = 5;
    } else {
        *state->warnings_label = 6;
        settings->warnings = 1;
    }
    state->menu_refresh_requested = 1;
}

/* Complete hot-C owner of native 0x00403500. */
void pharaoh_menu_toggle_autosave(PharaohMenuSystemState *state)
{
    PharaohSettingsFile *const settings = state->ui->settings;
    if (settings->autosave) {
        settings->autosave = 0;
        *state->autosave_label = 9;
    } else {
        *state->autosave_label = 10;
        settings->autosave = 1;
    }
    state->menu_refresh_requested = 1;
}

/* Complete hot-C owner of native 0x00403540. */
void pharaoh_menu_toggle_pyramid_speedup(PharaohMenuSystemState *state)
{
    PharaohSettingsFile *const settings = state->ui->settings;
    if (settings->pyramid_speedup) {
        settings->pyramid_speedup = 0;
        *state->pyramid_label = 4;
    } else {
        *state->pyramid_label = 5;
        settings->pyramid_speedup = 1;
    }
    state->menu_refresh_requested = 1;
}

/* Complete hot-C owner of native 0x0040C7D0. */
void pharaoh_menu_toggle_classical_names(PharaohMenuSystemState *state)
{
    PharaohSettingsFile *const settings = state->ui->settings;
    if (settings->classical_names) {
        settings->classical_names = 0;
        *state->classical_names_label = 7;
    } else {
        *state->classical_names_label = 8;
        settings->classical_names = 1;
    }
    state->menu_refresh_requested = 1;
}
