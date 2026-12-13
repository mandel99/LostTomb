#include "pharaoh/platform/windows_city_keys.h"

#define WIN32_LEAN_AND_MEAN
#include <stdio.h>
#include <string.h>
#include <windows.h>

#include "pharaoh/platform/windows_advisors.h"
#include "pharaoh/platform/windows_city_construction.h"
#include "pharaoh/platform/windows_city_ui.h"
#include "pharaoh/platform/windows_display_mode.h"
#include "pharaoh/platform/windows_editor.h"
#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/platform/windows_simulation.h"
#include "pharaoh/platform/windows_startup_dispatch.h"
#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/military/legion_focus_cycle.h"
#include "pharaoh/military/native_orders.h"
#include "pharaoh/runtime/city_rotation.h"
#include "pharaoh/runtime/game_frame_live.h"
#include "pharaoh/runtime/text_input_state.h"
#include "pharaoh/scenario/mission_scene.h"
#include "pharaoh/scenario/saved_game_initialize.h"
#include "pharaoh/scenario/saved_scene_native.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/map/construction_footprint.h"
#include "pharaoh/map/fertility_refresh_all.h"
#include "pharaoh/map/moisture.h"
#include "pharaoh/map/surface_tiles.h"
#include "pharaoh/runtime/text_loading.h"
#include "pharaoh/simulation/flood_editor_refresh.h"
#include "pharaoh/ui/build_menu.h"
#include "pharaoh/ui/player_selection.h"
#include "pharaoh/commerce/storage_queries.h"
#include "pharaoh/ui/building_info_live.h"
#include "pharaoh/ui/city_ingame_dispatch.h"
#include "pharaoh/ui/unit_command_ui.h"
#include "pharaoh/ui/window_ids.h"
#include "pharaoh/ui/window_procedure_keys.h"
#include "pharaoh/ui/window_state_actions.h"

enum { LegionRecordCount = 50 };

/* Host cells of the keyboard owner. The cells with a mission owner are
   replaced on each bind; the rest keep the native's state here (a key that
   only reaches them changes nothing the host draws). */
static struct {
    PharaohWindowsStartupHost *host;
    PharaohWindowsCityKeyCity city;
    PharaohWindowsStartupDispatch *lists;
    int32_t bound;
    PharaohWindowKeyOperations operations;
    PharaohWindowKeyContext context;
    uint8_t key_pressed, placement_toggle, alternate_overlay, show_all;
    uint8_t raw_button_bits, quit_requested, campaign_loaded;
    /* The -debug keys G/H/J/K/A/numpad 2 belong to windows_cheats.c. */
    uint8_t cheats_disabled;
    int32_t control_held, shift_held;
    int32_t overlay, previous_overlay;
    int32_t selected_formation, selected_formation_id;
    int32_t transport_enabled, ship_enabled, selected_transport, selected_ship;
    int32_t panel_warship_id, panel_transport_id;
    int32_t building_info_kind, selected_building, selection_mode, advisor;
    int32_t debug_god, debug_level, debug_effect, allow_all_buildings;
    int32_t debug_grid_overlay;
    int32_t focused_legion; /* 0x00578C6C */
    uint32_t message_return_window; /* 0x00D3A6C4 */
    const char *current_text, *secondary_text;
    PharaohNativeLegionRecord legion;
    PharaohBuildingTypeRecord building;
    uint8_t units_unbound_logged;
} keys = { .cheats_disabled = 1 };

/* Without bound tomb images a zero building count makes the tomb refresh
   0x00547A60 a no-op. */
static const int32_t no_buildings = 0;
static const PharaohCityOverlayRefreshContext no_tomb_refresh = {
    &no_buildings, NULL, {NULL, NULL, NULL, NULL}};

const PharaohCityOverlayRefreshContext *pharaoh_windows_city_keys_tomb_overlay(void)
{
    return keys.bound ? pharaoh_windows_simulation_tomb_overlay(keys.city.simulation) : NULL;
}

static const PharaohCityOverlayRefreshContext *tomb_refresh(void)
{
    const PharaohCityOverlayRefreshContext *c = pharaoh_windows_city_keys_tomb_overlay();
    return c != NULL ? c : &no_tomb_refresh;
}

static PharaohCityHotkeyContext hotkey_context(void)
{
    PharaohWindowsStartupHost *const h = keys.host;
    return (PharaohCityHotkeyContext){
        .current_window = keys.city.current_window,
        .redraw = &h->graphics.redraw_requested,
        .message_return_window = &keys.message_return_window,
        .overlay = pharaoh_mission_scene_current_overlay(keys.city.scene),
        .previous_overlay = pharaoh_mission_scene_previous_overlay(keys.city.scene),
        .overlay_refresh = tomb_refresh(),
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

/* The unit command owners the command windows and the legion/ship info
   panels call: the simulation's legion pools, the map click's selection
   cells and the building-info cells. Returns 0 (and logs once) when one of
   them has no owner, which leaves the key inert. */
typedef struct UnitCommands {
    PharaohNativeLegionOrderContext orders;
    PharaohFerryMapContext shore;
    PharaohTransportCursorGrid tile_walkers;
    PharaohUnitCommandUiContext units;
} UnitCommands;

static int32_t unit_commands(UnitCommands *u)
{
    PharaohWindowsStartupHost *const h = keys.host;
    PharaohMissionScene *const scene = keys.city.scene;
    const PharaohSavedSceneStorage *const saved = pharaoh_mission_scene_storage(scene);
    const PharaohSavedGameGeometry *const geometry = pharaoh_mission_scene_geometry(scene);
    PharaohMapSurfaceContext *const surface = pharaoh_mission_scene_surface(scene);
    const PharaohRoadAccessContext *const road = pharaoh_mission_scene_road_access(scene);
    PharaohBuildingInfoLiveState *const info = pharaoh_windows_city_ui_info_state(h);
    const PharaohShipwrightOrderRecord *const ship_orders =
        pharaoh_windows_simulation_shipwright_orders(keys.city.simulation);
    const PharaohWindowsUnitSelectionCells selection =
        pharaoh_windows_city_construction_unit_selection(keys.city.construction);
    *u = (UnitCommands){0};
    if (saved == NULL || geometry == NULL || surface == NULL || road == NULL ||
            info == NULL || ship_orders == NULL || selection.selected_legion == NULL ||
            !pharaoh_windows_simulation_bind_legion_orders(keys.city.simulation, &u->orders)) {
        if (keys.units_unbound_logged == 0) {
            keys.units_unbound_logged = 1;
            pharaoh_windows_diagnostic_log("LostTomb: unit command keys unbound\n");
        }
        return 0;
    }
    u->orders.command_locked = keys.city.game_paused;
    u->orders.button_parameter = (const volatile uint32_t *)(const void *)&h->button_parameter;
    u->orders.selected_formation_id =
        (const volatile uint32_t *)(const void *)&info->formation_id;   /* 0x00EADCCC */
    u->orders.redraw_units = keys.city.current_window;
    u->orders.redraw_city = &h->graphics.redraw_requested;
    /* 0x004806C0 reads the origin, terrain, ring tables and the tile,
       adjacent and result cells; its callers restore the result cells. */
    u->shore = (PharaohFerryMapContext){
        .origin = (const uint32_t *)(const void *)&geometry->grid_start,
        .orientation = (const uint32_t *)(const void *)saved->view.city_orientation,
        .shore_patterns = pharaoh_construction_footprint_tables.water_size2,
        .corner_offsets = (const int32_t *)(const void *)
            pharaoh_construction_footprint_tables.offsets_size2,
        .terrain = saved->view.terrain, .ring_offsets = road->ring_offsets,
        .ring_xy = (const int32_t (*)[2])(const void *)road->ring_xy,
        .current_tile = surface->current_tile, .adjacent_flags = surface->adjacent,
        .result_x = surface->area_x, .result_y = surface->area_y};
    u->units = (PharaohUnitCommandUiContext){.orders = &u->orders,
        .buildings = saved->view.buildings, .building_grid = saved->view.building_ids,
        .shipwright_orders = ship_orders,
        .shore = &u->shore,
        .panel_warship_id = (const volatile uint32_t *)(const void *)&info->warship_id,
        .selected_warship_id = (volatile uint32_t *)(void *)selection.selected_warship,
        .selected_transport_id = (volatile uint32_t *)(void *)selection.selected_transport,
        .warship_active = (volatile uint32_t *)(void *)selection.warship_active,
        .transport_active = (volatile uint32_t *)(void *)selection.transport_active,
        .active_formation_id = (volatile uint32_t *)(void *)selection.selected_legion,
        .button_parameter = (volatile uint32_t *)(void *)&h->button_parameter,
        .orders_open = (volatile uint32_t *)(void *)&info->orders_shown,
        .panel_mode = (const volatile uint32_t *)(const void *)&info->mode};
    return 1;
}

int32_t pharaoh_windows_city_keys_unit_commands(PharaohWindowsStartupHost *host,
    PharaohNativeLegionOrderContext *orders, PharaohFerryMapContext *shore,
    PharaohUnitCommandUiContext *units)
{
    UnitCommands u;
    if (!keys.bound || host != keys.host || !unit_commands(&u)) return 0;
    *orders = u.orders; *shore = u.shore; *units = u.units;
    units->orders = orders; units->shore = shore;
    return 1;
}

/* The percentage child 0x004CDE60 of the warship buttons divides by the
   maximum hit points; the native faults there (#DE) on a zero maximum. */
static void unit_status(PharaohPercentageScaleStatus status, const char *name)
{
    if (status == PHARAOH_PERCENTAGE_SCALE_VALUE) return;
    char line[128];
    (void)snprintf(line, sizeof(line),
        "LostTomb: %s divide fault (status %d); the native raises #DE here\n",
        name, (int)status);
    pharaoh_windows_diagnostic_log(line);
}

static void legion_order_button(void *data) /* 0x00406720 */
{
    UnitCommands u;
    (void)data;
    if (unit_commands(&u)) pharaoh_unit_legion_order_button(&u.units);
}

static void legion_return(void *data) /* 0x00406FB0 */
{
    UnitCommands u;
    (void)data;
    if (unit_commands(&u)) pharaoh_legion_return_button_native(&u.orders);
}

/* The text keys 0x004CC250..0x004CC3E0 over the active field of the shared
   text input; with no active field they change nothing. */
#define TEXT_KEY(name, owner) static void name(void *data) { owner(&((PharaohWindowsStartupHost *)data)->text_input); }
TEXT_KEY(text_home, pharaoh_keyboard_home)            /* 0x004CC3C0 */
TEXT_KEY(text_end, pharaoh_keyboard_end)              /* 0x004CC3E0 */
TEXT_KEY(text_right, pharaoh_keyboard_right)          /* 0x004CC390 */
TEXT_KEY(text_left, pharaoh_keyboard_left)            /* 0x004CC370 */
TEXT_KEY(text_insert, pharaoh_keyboard_insert)        /* 0x004CC360 */
TEXT_KEY(text_delete, pharaoh_keyboard_delete_thunk)  /* 0x004CC350 */
TEXT_KEY(text_backspace, pharaoh_keyboard_backspace)  /* 0x004CC330 */
TEXT_KEY(text_return, pharaoh_keyboard_return)        /* 0x004CC320 */
#undef TEXT_KEY

static void text_character(void *data, uint32_t key) /* 0x004CC250 */
{
    pharaoh_keyboard_character(&((PharaohWindowsStartupHost *)data)->text_input, (uint8_t)key);
}

static void refresh_tomb_overlay(void *data) /* 0x00547A60 */
{
    (void)data;
    pharaoh_city_refresh_tomb_overlay(tomb_refresh());
}

static void trade_advisor_scroll(void *data) /* 0x0040C760 */
{
    pharaoh_windows_city_ui_trade_advisor_scroll(data);
}

/* The list arms read their direction from the button parameter 0x00D3B198,
   which the key owner has just set (0 up or prior, 1 down or next). */
static void file_list_scroll(void *data) /* 0x00402980 */
{
    const PharaohWindowsStartupHost *const host = data;
    if (keys.lists != NULL)
        pharaoh_windows_startup_dispatch_scroll_file_list(keys.lists,
            host->button_parameter);
}

static void map_list_scroll(void *data) /* 0x0041F460 */
{
    const PharaohWindowsStartupHost *const host = data;
    if (keys.lists != NULL)
        pharaoh_windows_startup_dispatch_scroll_map_list(keys.lists,
            host->button_parameter);
}

static void player_list_scroll(void *data) /* 0x00516890 */
{
    const PharaohWindowsStartupHost *const host = data;
    if (keys.lists != NULL)
        pharaoh_windows_startup_dispatch_scroll_player_list(keys.lists,
            host->button_parameter);
}

void pharaoh_windows_city_keys_bind_lists(PharaohWindowsStartupDispatch *dispatch)
{
    keys.lists = dispatch;
}

static void storage_orders_scroll(void *data) /* 0x0040C6B0 */
{
    pharaoh_windows_city_ui_run_info_action(data, 0x0040C6B0u);
}

static void toggle_orders_view(void *data) /* 0x0040C630 */
{
    PharaohWindowsStartupHost *const h = data;
    const PharaohBuildingInfoLiveState *const info = pharaoh_windows_city_ui_info_state(h);
    const PharaohSavedSceneStorage *const saved = pharaoh_mission_scene_storage(keys.city.scene);
    if (info == NULL || saved == NULL || saved->view.buildings == NULL) return;
    pharaoh_building_toggle_orders_view(saved->view.buildings, info->building_id,
        &h->graphics.redraw_requested);
}

static int32_t storage_orders_visible_rows(void *data) /* 0x00502780 */
{
    PharaohWindowsStartupHost *const h = data;
    return pharaoh_storage_orders_visible_rows(h->settings.display_mode);
}

static void transport_button(void *data) /* 0x00406B40 */
{
    pharaoh_windows_city_ui_run_info_action(data, 0x00406B40u);
}

static void transport_return(void *data) /* 0x00406E80 */
{
    pharaoh_windows_city_ui_run_info_action(data, 0x00406E80u);
}

static void legion_order_toggle(void *data) /* 0x00407110 */
{
    pharaoh_windows_city_ui_run_info_action(data, 0x00407110u);
}

static void warship_button(void *data) /* 0x00406C90 */
{
    UnitCommands u;
    (void)data;
    if (unit_commands(&u))
        unit_status(pharaoh_unit_warship_button(&u.units), "warship button 0x00406C90");
}

static void warship_return(void *data) /* 0x00406DE0 */
{
    UnitCommands u;
    (void)data;
    if (unit_commands(&u))
        unit_status(pharaoh_unit_warship_return_button(&u.units),
            "warship return 0x00406DE0");
}

int32_t pharaoh_windows_city_keys_frame_cursor(PharaohGameFrameLive *frame,
    const int32_t *map_x, const int32_t *map_y)
{
    static PharaohTransportCursorGrid grid;
    static uint32_t column, row, origin;
    UnitCommands u;
    if (!keys.bound || frame == NULL || map_x == NULL || map_y == NULL ||
            !unit_commands(&u)) return 0;
    const PharaohSavedSceneStorage *const saved = pharaoh_mission_scene_storage(keys.city.scene);
    const PharaohSavedGameGeometry *const geometry = pharaoh_mission_scene_geometry(keys.city.scene);
    PharaohMapSurfaceContext *const surface = pharaoh_mission_scene_surface(keys.city.scene);
    const PharaohWindowsUnitSelectionCells selection =
        pharaoh_windows_city_construction_unit_selection(keys.city.construction);
    if (selection.selected_transport == NULL || selection.selected_warship == NULL ||
            selection.transport_active == NULL || selection.warship_active == NULL)
        return 0;
    column = (uint32_t)*map_x; row = (uint32_t)*map_y; origin = (uint32_t)geometry->grid_start;
    grid = (PharaohTransportCursorGrid){.first_walker_id_by_tile = saved->view.walker_ids,
        .walkers_by_id = (const PharaohTransportCursorWalkerRecord *)(const void *)saved->view.walkers,
        .flags_by_tile = saved->view.terrain, .current_column = column,
        .current_row = row, .tile_origin = origin};
    /* The frame indexes 0x00BCB9C0 + index * 0x90: its strength class and
       movement mode fields are those of the legion record 0x00BCB9C8. */
    frame->formations = (const PharaohFrameFormationLive *)(const void *)
        ((const uint8_t *)&u.orders.formations[0].strength_class -
         offsetof(PharaohFrameFormationLive, native_0c));
    frame->selected_formation = selection.selected_legion;
    frame->selected_tile = surface->current_tile;
    frame->selected_transport = selection.selected_transport;
    frame->selected_ship = selection.selected_warship;
    frame->transport_enabled = (const uint32_t *)(const void *)selection.transport_active;
    frame->ship_enabled = (const uint32_t *)(const void *)selection.warship_active;
    frame->walkers = grid.walkers_by_id;
    frame->transport_grid = &grid;
    frame->transport_column = &column; frame->transport_row = &row;
    frame->transport_origin = &origin;
    return 1;
}

/* 0x004D8310 cases 0x1E/0x49/0x1F/0x20: a left press on the map runs the
   open command window's target owner over the hovered tile 0x00BCA2C4, the
   map cells 0x00BCA2C8/0x00BCA2CC and the cursor handles of the window
   (0x00E390DC current, 0x00E390C8 embark, 0x00E390C4 land). */
void pharaoh_windows_city_keys_unit_target(PharaohWindowsStartupHost *host, uint8_t window,
    const int32_t *map_x, const int32_t *map_y)
{
    UnitCommands u;
    if (!keys.bound || host != keys.host || map_x == NULL || map_y == NULL ||
            !unit_commands(&u)) return;
    const PharaohSavedSceneStorage *const saved = pharaoh_mission_scene_storage(keys.city.scene);
    const PharaohSavedGameGeometry *const geometry = pharaoh_mission_scene_geometry(keys.city.scene);
    PharaohMapSurfaceContext *const surface = pharaoh_mission_scene_surface(keys.city.scene);
    PharaohApplicationWindowState *const cursors = &host->window_startup.window;
    u.tile_walkers = (PharaohTransportCursorGrid){.first_walker_id_by_tile = saved->view.walker_ids,
        .walkers_by_id = (const PharaohTransportCursorWalkerRecord *)(const void *)saved->view.walkers,
        .flags_by_tile = saved->view.terrain, .current_column = (uint32_t)*map_x,
        .current_row = (uint32_t)*map_y, .tile_origin = (uint32_t)geometry->grid_start};
    u.units.tile_walkers = &u.tile_walkers;
    u.units.cursor_x = (const volatile int32_t *)map_x;
    u.units.cursor_y = (const volatile int32_t *)map_y;
    u.units.grid_start = (const volatile int32_t *)(const void *)&geometry->grid_start;
    u.units.cursor_enabled = (const volatile uint32_t *)surface->current_tile;
    u.units.cursor_image = (const volatile uint32_t *)(const void *)&cursors->current_cursor;
    u.units.embark_image = (const volatile uint32_t *)(const void *)&cursors->cursors[13];
    u.units.land_image = (const volatile uint32_t *)(const void *)&cursors->cursors[12];
    if (window == WindowLegionCommand) pharaoh_unit_legion_target_input(&u.units); /* 0x0040C440 */
    else if (window == WindowFortLegionCommand) pharaoh_unit_legion_fort_input(&u.units); /* 0x0040C570 */
    else if (window == WindowTransportCommand) /* 0x0040BA40 */
        unit_status(pharaoh_unit_transport_target_input(&u.units), "transport target 0x0040BA40");
    else if (window == WindowWarshipCommand) pharaoh_unit_warship_target_input(&u.units); /* 0x0040B830 */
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

/* The keypad keys of window 0x0E over the city UI's numeric dialog. */
static void numeric_digit(void *data) /* 0x004035A0 */
{ pharaoh_windows_city_ui_editor_keypad_key(data, WindowsKeypadDigit); }
static void numeric_cancel(void *data) /* 0x00403770 */
{ pharaoh_windows_city_ui_editor_keypad_key(data, WindowsKeypadCancel); }
static void numeric_confirm(void *data) /* 0x004035F0 */
{ pharaoh_windows_city_ui_editor_keypad_key(data, WindowsKeypadConfirm); }
static void nudge_empire_object(void *data, int32_t direction, int32_t step) /* 0x00407C10 */
{
    (void)data;
    pharaoh_windows_advisors_empire_nudge(keys.city.advisors, direction, step);
}
static void select_text(void *data, int32_t group, int32_t entry) /* 0x004CC110 */
{ pharaoh_text_select(&((PharaohWindowsStartupHost *)data)->text_selection, group, entry); }
static void select_secondary_text(void *data, int32_t group, int32_t entry) /* 0x004CC160 */
{
    pharaoh_text_select_secondary(&((PharaohWindowsStartupHost *)data)->text_selection,
        group, entry);
}
/* The -debug arms (G/H/J/K, A, numpad 2) behind the lock 0x00578C68, which
   stays set here: windows_cheats.c runs them before this procedure. These
   are the same owners. */
static void god_debug_effect(void *data, int32_t god, int32_t level, int32_t effect) /* 0x004C47A0 */
{
    (void)data;
    (void)level;
    if (keys.city.simulation != NULL)
        (void)pharaoh_windows_simulation_god_effect(keys.city.simulation, god, effect);
}
static void update_build_menu(void *data) /* 0x00404350 */
{
    (void)data;
    PharaohBuildMenuContext *const menu = pharaoh_mission_scene_build_menu_live(keys.city.scene);
    if (menu != NULL) pharaoh_build_menu_update(menu);
}
static void update_build_buttons(void *data) /* 0x004051A0 */
{
    (void)data;
    PharaohBuildMenuContext *const menu = pharaoh_mission_scene_build_menu_live(keys.city.scene);
    if (menu != NULL) pharaoh_sidebar_update_build_buttons(menu);
}
static void unlock_campaign(void *data) /* 0x0041BAE0 */
{ pharaoh_windows_startup_host_unlock_campaign(data); }
static const char *player_record_path(void *data) /* 0x00516A20 */
{
    static char path[MAX_PATH];
    return pharaoh_player_record_path(path,
        ((PharaohWindowsStartupHost *)data)->settings.player_name);
}
static void save_campaign_profile(void *data, const char *path) /* 0x0041B8A0 */
{
    /* The host's profile write recomputes the same path 0x00516A20. */
    (void)path;
    pharaoh_windows_startup_host_save_profile(data);
}
/* Alt+Z 0x00406090 in the editor's city view. */
static void flood_normalize(void *data) /* 0x00478420 */
{ pharaoh_map_normalize_floodplain_all(pharaoh_mission_scene_surface(data)); }
static void flood_revalidate_water(void *data) /* 0x00486E70 */
{ pharaoh_map_revalidate_water_images(pharaoh_mission_scene_surface(data)); }
static void flood_refresh_tiles(void *data) /* 0x004DEA50 */
{ pharaoh_map_refresh_all_tiles(pharaoh_mission_scene_surface(data)); }
static void flood_build(void *data, int32_t x0, int32_t y0, int32_t x1, int32_t y1) /* 0x004BE160 */
{ pharaoh_mission_scene_build_floods(data, x0, y0, x1, y1); }
static void flood_fertility(void *data) /* 0x00489030 */
{
    PharaohWindowsEditorFertility fertility;
    if (pharaoh_windows_editor_bind_fertility(&fertility, keys.host, data, keys.city.simulation))
        pharaoh_map_fertility_refresh_all(&fertility.all);
    else pharaoh_windows_diagnostic_log("LostTomb: Alt+Z fertility 0x00489030 unbound\n");
}
static void refresh_flood_editor(void *data) /* 0x00406090 */
{
    PharaohWindowsStartupHost *const host = data;
    PharaohMissionScene *const scene = keys.city.scene;
    const PharaohSavedGameGeometry *const geometry = pharaoh_mission_scene_geometry(scene);
    PharaohMapSurfaceContext *const surface = pharaoh_mission_scene_surface(scene);
    if (geometry == NULL || surface == NULL || surface->map == NULL) return;
    const PharaohFloodEditorRefreshState state = {.current_window = keys.city.current_window,
        .editor_active = &host->editor_flag_605a3c, .map_width = &geometry->width,
        .map_height = &geometry->height};
    const PharaohFloodEditorRefreshOperations operations = {.user_data = scene,
        .normalize_floodplain = flood_normalize, .revalidate_water = flood_revalidate_water,
        .refresh_tiles = flood_refresh_tiles, .build_floods = flood_build,
        .refresh_fertility = flood_fertility};
    pharaoh_flood_editor_refresh(&state, &operations);
    host->graphics.redraw_requested = 1;
}

void pharaoh_windows_city_keys_refresh_editor(PharaohWindowsStartupHost *host)
{
    if (keys.bound && host == keys.host) refresh_flood_editor(host);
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
        .go_to_bookmark = go_to_bookmark, .legion_order_button = legion_order_button,
        .transport_button = transport_button, .transport_return = transport_return,
        .legion_order_toggle = legion_order_toggle,
        .text_character = text_character, .text_home = text_home, .text_end = text_end,
        .text_right = text_right, .text_left = text_left, .text_insert = text_insert,
        .text_delete = text_delete, .text_backspace = text_backspace,
        .text_return = text_return,
        .refresh_tomb_overlay = refresh_tomb_overlay, .trade_advisor_scroll = trade_advisor_scroll,
        .storage_orders_scroll = storage_orders_scroll, .toggle_orders_view = toggle_orders_view,
        .storage_orders_visible_rows = storage_orders_visible_rows,
        .file_list_scroll = file_list_scroll, .map_list_scroll = map_list_scroll,
        .player_list_scroll = player_list_scroll,
        .legion_return = legion_return, .warship_button = warship_button,
        .warship_return = warship_return,
        .numeric_digit = numeric_digit, .numeric_cancel = numeric_cancel,
        .numeric_confirm = numeric_confirm, .nudge_empire_object = nudge_empire_object,
        .select_text = select_text, .select_secondary_text = select_secondary_text,
        .god_debug_effect = god_debug_effect, .update_build_menu = update_build_menu,
        .update_build_buttons = update_build_buttons, .unlock_campaign = unlock_campaign,
        .player_record_path = player_record_path,
        .save_campaign_profile = save_campaign_profile,
        .refresh_flood_editor = refresh_flood_editor};
    /* .city_hotkey stays NULL: 0x0041D110 runs first in
       pharaoh_windows_cheats_window_message (0x00414DC9), once per message. */
    int32_t *const overlay = pharaoh_mission_scene_current_overlay(city->scene);
    int32_t *const previous = pharaoh_mission_scene_previous_overlay(city->scene);
    const PharaohSavedSceneStorage *const saved = pharaoh_mission_scene_storage(city->scene);
    PharaohNativeLegionRecord *const legions = saved != NULL ?
        pharaoh_saved_scene_native_symbol(saved, PHARAOH_SCENE_NATIVE_FORMATIONS,
            (uint32_t)(LegionRecordCount * sizeof(PharaohNativeLegionRecord))) : NULL;
    /* The map click's selected units and the building-info window cells;
       the key owner falls back to its own cells before they exist. */
    const PharaohWindowsUnitSelectionCells units =
        pharaoh_windows_city_construction_unit_selection(city->construction);
    PharaohBuildingInfoLiveState *const info = pharaoh_windows_city_ui_info_state(host);
    uint8_t *const show_all = pharaoh_windows_city_ui_show_all_cell(host);
    keys.context = (PharaohWindowKeyContext){
        .operations = &keys.operations, .current_window = city->current_window,
        .redraw = &host->graphics.redraw_requested, .key_pressed = &keys.key_pressed,
        .button_parameter = (uint32_t *)(void *)&host->button_parameter,
        .button_secondary_parameter = (uint32_t *)(void *)&host->button_secondary_parameter,
        .control_held = &keys.control_held, .shift_held = &keys.shift_held,
        .editor_active = (const int32_t *)(const void *)&host->editor_flag_605a3c,
        .cheats_disabled = &keys.cheats_disabled, .campaign_loaded = &keys.campaign_loaded,
        .game_paused = city->game_paused,
        .placement_toggle = city->selection_locked != NULL ?
            city->selection_locked : &keys.placement_toggle,
        /* Alt+D (0x00415071) toggles the scene cell 0x006FDC50 that the
           camera bounds and the editor minimap read. */
        .extra_camera_bounds = pharaoh_mission_scene_extra_camera_bounds(city->scene),
        .alternate_overlay = city->alternate_overlay != NULL ?
            city->alternate_overlay : &keys.alternate_overlay,
        .show_all = show_all != NULL ? show_all : &keys.show_all,
        .overlay = overlay != NULL ? overlay : &keys.overlay,
        .previous_overlay = previous != NULL ? previous : &keys.previous_overlay,
        .key_scroll_east = (int32_t *)(void *)&host->key_scroll_east,
        .key_scroll_west = (int32_t *)(void *)&host->key_scroll_west,
        .key_scroll_south = (int32_t *)(void *)&host->key_scroll_south,
        .key_scroll_north = (int32_t *)(void *)&host->key_scroll_north,
        .selected_formation = units.selected_legion != NULL ?
            units.selected_legion : &keys.selected_formation,
        .legions = legions != NULL ? legions : &keys.legion,
        .selected_formation_id = info != NULL ? &info->formation_id : &keys.selected_formation_id,
        .transport_enabled = units.transport_active != NULL ?
            units.transport_active : &keys.transport_enabled,
        .ship_enabled = units.warship_active != NULL ? units.warship_active : &keys.ship_enabled,
        .selected_transport = units.selected_transport != NULL ?
            units.selected_transport : &keys.selected_transport,
        .selected_ship = units.selected_warship != NULL ?
            units.selected_warship : &keys.selected_ship,
        .panel_warship_id = info != NULL ? &info->warship_id : &keys.panel_warship_id,
        .panel_transport_id = info != NULL ? &info->transport_id : &keys.panel_transport_id,
        .building_info_kind = info != NULL ? &info->mode : &keys.building_info_kind,
        .selected_building = info != NULL ? &info->building_id : &keys.selected_building,
        .selection_mode = info != NULL ? &info->orders_shown : &keys.selection_mode,
        .buildings = saved != NULL && saved->view.buildings != NULL ?
            saved->view.buildings : &keys.building,
        .advisor = &keys.advisor,
        .debug_god = &keys.debug_god, .debug_level = &keys.debug_level,
        .debug_effect = &keys.debug_effect, .allow_all_buildings = &keys.allow_all_buildings,
        .debug_grid_overlay = &keys.debug_grid_overlay,
        .current_text = &keys.current_text, .secondary_text = &keys.secondary_text,
        .raw_button_bits = &keys.raw_button_bits, .quit_requested = &keys.quit_requested};
    /* F5 and F7..F9: the display operations and the graphics cells. */
    pharaoh_windows_display_mode_bind_keys(host, &keys.operations, &keys.context);
}

int32_t pharaoh_windows_city_keys_message(PharaohWindowsStartupHost *host,
    void *window, uint32_t message, uintptr_t wparam, intptr_t lparam,
    intptr_t *result)
{
    if (!keys.bound || host != keys.host || result == NULL) return 0;
    if (message != WM_KEYDOWN && message != WM_KEYUP && message != WM_CHAR &&
            message != WM_SYSKEYDOWN)
        return 0;
    /* F6 0x0041614C flips 0x00E38E5C and re-creates the session; with the
       flag set 0x00426B40 takes the exclusive cooperative level 0x13 and
       SetDisplayMode, then maximizes the window. The native path has no
       windowed form, and the host keeps its windowed session, so F6 and
       the Options full-screen row (which posts F6) change nothing here. */
    if (message == WM_KEYDOWN && (wparam == VK_ESCAPE || wparam == VK_F6))
        return 0;
    *result = pharaoh_window_procedure_keyboard(&keys.context, window, message,
        wparam, lparam);
    host->current_window_id = *keys.city.current_window;
    return 1;
}
