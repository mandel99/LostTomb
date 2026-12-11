#include "pharaoh/platform/windows_city_keys.h"

#define WIN32_LEAN_AND_MEAN
#include <string.h>
#include <windows.h>

#include "pharaoh/platform/windows_advisors.h"
#include "pharaoh/platform/windows_city_ui.h"
#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/platform/windows_simulation.h"
#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/military/legion_focus_cycle.h"
#include "pharaoh/runtime/city_rotation.h"
#include "pharaoh/scenario/mission_scene.h"
#include "pharaoh/scenario/saved_game_initialize.h"
#include "pharaoh/scenario/saved_scene_native.h"
#include "pharaoh/ui/city_ingame_dispatch.h"
#include "pharaoh/ui/window_procedure_keys.h"
#include "pharaoh/ui/window_state_actions.h"

enum { LegionRecordCount = 50 };

/* Host cells of the keyboard owner. The cells with a mission owner are
   replaced on each bind; the rest keep the native's state here (a key that
   only reaches them changes nothing the host draws). */
static struct {
    PharaohWindowsStartupHost *host;
    PharaohWindowsCityKeyCity city;
    int32_t bound;
    PharaohWindowKeyOperations operations;
    PharaohWindowKeyContext context;
    uint8_t key_pressed, placement_toggle, alternate_overlay, show_all;
    uint8_t raw_button_bits, quit_requested, campaign_loaded;
    /* The -debug keys G/H/J/K/A/numpad 2 belong to windows_cheats.c. */
    uint8_t cheats_disabled;
    int32_t control_held, shift_held, extra_camera_bounds;
    int32_t overlay, previous_overlay;
    int32_t selected_formation, selected_formation_id;
    int32_t transport_enabled, ship_enabled, selected_transport, selected_ship;
    int32_t panel_warship_id, panel_transport_id;
    int32_t building_info_kind, selected_building, selection_mode, advisor;
    int32_t debug_god, debug_level, debug_effect, allow_all_buildings;
    int32_t debug_grid_overlay, fullscreen, display_transition;
    int32_t client_width, client_height, screen_width, screen_height;
    int32_t desktop_width, desktop_height;
    int32_t focused_legion; /* 0x00578C6C */
    uint32_t message_return_window; /* 0x00D3A6C4 */
    void *main_window;
    const char *current_text, *secondary_text;
    PharaohNativeLegionRecord legion;
    PharaohBuildingTypeRecord building;
} keys = { .cheats_disabled = 1 };

/* The tomb refresh 0x00547A60 has no host owner yet (as in the overlay menu);
   a zero building count makes it a no-op. */
static const int32_t no_buildings = 0;
static const PharaohCityOverlayRefreshContext no_tomb_refresh = {
    &no_buildings, NULL, {NULL, NULL, NULL, NULL}};

static PharaohCityHotkeyContext hotkey_context(void)
{
    PharaohWindowsStartupHost *const h = keys.host;
    return (PharaohCityHotkeyContext){
        .current_window = keys.city.current_window,
        .redraw = &h->graphics.redraw_requested,
        .message_return_window = &keys.message_return_window,
        .overlay = pharaoh_mission_scene_current_overlay(keys.city.scene),
        .previous_overlay = pharaoh_mission_scene_previous_overlay(keys.city.scene),
        .overlay_refresh = &no_tomb_refresh,
        .button_parameter = (uint32_t *)(void *)&h->button_parameter};
}

static void clear_warnings(void *data) /* 0x004E2AB0 */
{
    pharaoh_windows_city_ui_clear_warnings(data);
}

static void change_game_speed(void *data, uint32_t down) /* 0x00416BA0 */
{
    PharaohWindowsStartupHost *const h = data;
    pharaoh_hotkey_change_game_speed(down, *keys.city.current_window,
        (uint32_t *)(void *)&h->button_parameter, h->editor_flag_605a3c,
        &h->settings.game_speed, &h->graphics.redraw_requested);
}

static void toggle_overlay(void *data, int32_t overlay) /* 0x004168E0 */
{
    (void)data;
    const PharaohCityHotkeyContext c = hotkey_context();
    if (c.overlay == NULL || c.previous_overlay == NULL) return;
    pharaoh_city_hotkey_toggle_overlay(&c, overlay);
}

static void show_advisor(void *data, uint32_t advisor) /* 0x00416990 */
{
    (void)data;
    PharaohCityHotkeyContext c = hotkey_context();
    c.advisors = pharaoh_windows_advisors_hotkey_context(keys.city.advisors);
    if (c.advisors == NULL) {
        pharaoh_windows_diagnostic_log(
            "LostTomb: advisor key skipped (advisor initialize owners unbound)\n");
        return;
    }
    (void)pharaoh_city_hotkey_show_advisor(&c, advisor);
}

static void focus_next_legion(void *data) /* 0x00416A20 */
{
    PharaohWindowsStartupHost *const h = data;
    const PharaohSavedSceneStorage *const saved =
        pharaoh_mission_scene_storage(keys.city.scene);
    const PharaohSavedGameGeometry *const geometry =
        pharaoh_mission_scene_geometry(keys.city.scene);
    const PharaohCityViewContext *const live = pharaoh_mission_scene_view(keys.city.scene);
    if (saved == NULL || geometry == NULL || live == NULL) return;
    PharaohCityViewContext view = *live;
    int32_t focus_x = 0, focus_y = 0;
    PharaohLegionFocusCycleContext c = {
        .current_window = keys.city.current_window,
        .focused_legion = &keys.focused_legion,
        .legions = pharaoh_saved_scene_native_symbol(saved, PHARAOH_SCENE_NATIVE_FORMATIONS,
            (uint32_t)(LegionRecordCount * sizeof(PharaohNativeLegionRecord))),
        .grid_start = &geometry->grid_start, .view = &view,
        .focus_x = &focus_x, .focus_y = &focus_y,
        .redraw_requested = &h->graphics.redraw_requested};
    if (c.legions == NULL) return;
    pharaoh_legion_focus_next(&c);
}

static int32_t *city_bookmarks(void)
{
    const PharaohSavedSceneStorage *const saved = pharaoh_mission_scene_storage(keys.city.scene);
    return saved != NULL ? pharaoh_saved_scene_native_symbol(saved,
        PHARAOH_SCENE_NATIVE_CITY_BOOKMARKS, 10u * sizeof(int32_t)) : NULL;
}

/* Ctrl+F1..F4: store the projected tile at the middle of the view. */
static void set_bookmark(void *data, int32_t bookmark) /* 0x00416B10 */
{
    (void)data;
    int32_t *const bookmarks = city_bookmarks();
    const PharaohCityViewContext *const view = pharaoh_mission_scene_view(keys.city.scene);
    if (bookmarks == NULL || view == NULL || view->state == NULL ||
            view->state->viewport == NULL || view->projection == NULL) return;
    PharaohMapSampleState sample = {.current_window = *keys.city.current_window,
        .view_x = view->state->viewport->height_tiles, /* 0x0070E460 */
        .view_y = view->state->viewport->width_tiles,  /* 0x0070E464 */
        .map_base_x = *view->state->camera_x,          /* 0x00BCA2BC */
        .map_base_y = *view->state->camera_y,          /* 0x00BCA2C0 */
        .map_values = view->projection->cells};        /* 0x0070E494 */
    memcpy(sample.sampled_values, bookmarks, sizeof sample.sampled_values);
    pharaoh_window_sample_map_value(&sample, bookmark);
    *keys.city.current_window = sample.current_window;
    memcpy(bookmarks, sample.sampled_values, sizeof sample.sampled_values);
}

/* F1..F4: centre the view on a stored bookmark. */
static void go_to_bookmark(void *data, int32_t bookmark) /* 0x00416AC0 */
{
    (void)data;
    const PharaohCityViewContext *const live = pharaoh_mission_scene_view(keys.city.scene);
    PharaohCityHotkeyContext c = hotkey_context();
    PharaohCityViewContext view;
    int32_t focus_x = 0, focus_y = 0; /* 0x00D3B4E4, 0x00D3B4E0 */
    c.bookmarks = city_bookmarks();
    c.view = &view;
    c.focus_x = &focus_x;
    c.focus_y = &focus_y;
    if (c.bookmarks == NULL || live == NULL) return;
    view = *live;
    pharaoh_city_hotkey_go_to_bookmark(&c, bookmark);
}

static void rotate_city(void *data) /* 0x00409EB0 */
{
    (void)data;
    PharaohCityRotationContext *const rotation =
        pharaoh_windows_simulation_city_rotation(keys.city.simulation);
    if (rotation != NULL) pharaoh_city_rotate_command(rotation);
}

void pharaoh_windows_city_keys_bind(PharaohWindowsStartupHost *host,
    const PharaohWindowsCityKeyCity *city)
{
    keys.host = host;
    keys.bound = host != NULL && city != NULL && city->scene != NULL &&
        city->current_window != NULL && city->game_paused != NULL;
    if (!keys.bound) return;
    keys.city = *city;
    keys.operations = (PharaohWindowKeyOperations){.user_data = host,
        .change_game_speed = change_game_speed, .toggle_overlay = toggle_overlay,
        .show_advisor = show_advisor, .focus_next_legion = focus_next_legion,
        .rotate_city = rotate_city, .set_bookmark = set_bookmark, .clear_warnings = clear_warnings,
        .go_to_bookmark = go_to_bookmark};
    int32_t *const overlay = pharaoh_mission_scene_current_overlay(city->scene);
    int32_t *const previous = pharaoh_mission_scene_previous_overlay(city->scene);
    const PharaohSavedSceneStorage *const saved = pharaoh_mission_scene_storage(city->scene);
    PharaohNativeLegionRecord *const legions = saved != NULL ?
        pharaoh_saved_scene_native_symbol(saved, PHARAOH_SCENE_NATIVE_FORMATIONS,
            (uint32_t)(LegionRecordCount * sizeof(PharaohNativeLegionRecord))) : NULL;
    keys.context = (PharaohWindowKeyContext){
        .operations = &keys.operations, .current_window = city->current_window,
        .redraw = &host->graphics.redraw_requested, .key_pressed = &keys.key_pressed,
        .button_parameter = (uint32_t *)(void *)&host->button_parameter,
        .button_secondary_parameter = (uint32_t *)(void *)&host->button_secondary_parameter,
        .control_held = &keys.control_held, .shift_held = &keys.shift_held,
        .editor_active = (const int32_t *)(const void *)&host->editor_flag_605a3c,
        .cheats_disabled = &keys.cheats_disabled, .campaign_loaded = &keys.campaign_loaded,
        .game_paused = city->game_paused, .placement_toggle = &keys.placement_toggle,
        .extra_camera_bounds = &keys.extra_camera_bounds,
        .alternate_overlay = &keys.alternate_overlay, .show_all = &keys.show_all,
        .overlay = overlay != NULL ? overlay : &keys.overlay,
        .previous_overlay = previous != NULL ? previous : &keys.previous_overlay,
        .key_scroll_east = (int32_t *)(void *)&host->key_scroll_east,
        .key_scroll_west = (int32_t *)(void *)&host->key_scroll_west,
        .key_scroll_south = (int32_t *)(void *)&host->key_scroll_south,
        .key_scroll_north = (int32_t *)(void *)&host->key_scroll_north,
        /* The host opens no command window, so the selected formation stays 0. */
        .selected_formation = &keys.selected_formation,
        .legions = legions != NULL ? legions : &keys.legion,
        .selected_formation_id = &keys.selected_formation_id,
        .transport_enabled = &keys.transport_enabled, .ship_enabled = &keys.ship_enabled,
        .selected_transport = &keys.selected_transport, .selected_ship = &keys.selected_ship,
        .panel_warship_id = &keys.panel_warship_id,
        .panel_transport_id = &keys.panel_transport_id,
        .building_info_kind = &keys.building_info_kind,
        .selected_building = &keys.selected_building, .selection_mode = &keys.selection_mode,
        .buildings = &keys.building, .advisor = &keys.advisor,
        .debug_god = &keys.debug_god, .debug_level = &keys.debug_level,
        .debug_effect = &keys.debug_effect, .allow_all_buildings = &keys.allow_all_buildings,
        .debug_grid_overlay = &keys.debug_grid_overlay, .fullscreen = &keys.fullscreen,
        .display_transition = &keys.display_transition, .main_window = &keys.main_window,
        .client_width = &keys.client_width, .client_height = &keys.client_height,
        .screen_width = &keys.screen_width, .screen_height = &keys.screen_height,
        .desktop_width = &keys.desktop_width, .desktop_height = &keys.desktop_height,
        .current_text = &keys.current_text, .secondary_text = &keys.secondary_text,
        .raw_button_bits = &keys.raw_button_bits, .quit_requested = &keys.quit_requested};
}

int32_t pharaoh_windows_city_keys_message(PharaohWindowsStartupHost *host,
    void *window, uint32_t message, uintptr_t wparam, intptr_t lparam,
    intptr_t *result)
{
    if (!keys.bound || host != keys.host || result == NULL) return 0;
    if (message != WM_KEYDOWN && message != WM_KEYUP && message != WM_CHAR &&
            message != WM_SYSKEYDOWN)
        return 0;
    if (message == WM_KEYDOWN && (wparam == VK_ESCAPE ||
            (wparam >= VK_F5 && wparam <= VK_F9)))
        return 0;
    *result = pharaoh_window_procedure_keyboard(&keys.context, window, message,
        wparam, lparam);
    host->current_window_id = *keys.city.current_window;
    return 1;
}
