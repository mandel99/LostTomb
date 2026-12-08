/* Host of the release build's debug panels: city 0x00534610, evolution
   0x00534DF0, building 0x00535080 and walker 0x00536120, drawn by the
   foreground 0x004D75D0 in the city window in that order. The shipped game
   only clears their flags (0x00540B65); under -debug the host toggles them
   with F2 (city), F3 (evolution), F4 (building) and F1 (walker), the keys the
   panel titles name. The flags are host cells, so saved games stay as the
   shipped game writes them. */
#include "pharaoh/platform/windows_debug_panels.h"
#include "pharaoh/platform/windows_city_ui.h"
#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/scenario/saved_scene_native.h"
#include "pharaoh/scenario/saved_scene_storage.h"
#include "pharaoh/ui/debug_info.h"

#include <windows.h>

enum { MapTiles = 228 * 228, RouteSlots = 1000 };

static struct {
    int32_t city, evolution, building, walker; /* 0x00EA181C, 0x0078D7DC, 0x0078D7D8, 0x0078D7D4 */
    int32_t watched;                           /* 0x00F535CC */
} panels;

/* Cells the host does not keep read as zero: alignas for the WORD and
   DWORD grids indexed by a tile. */
static __declspec(align(16)) uint8_t absent[MapTiles * 2];

/* Native 0x005F80FC, read from the pinned EXE. */
static const int32_t direction_deltas[8] = {-228, -227, 1, 229, 228, 227, -1, -229};

static void *cell(const PharaohSavedSceneStorage *saved, uint32_t address, uint32_t bytes)
{
    void *const p = pharaoh_saved_scene_native_address(saved, address, bytes);
    return p != NULL ? p : absent;
}

int32_t pharaoh_windows_debug_panels_key(uintptr_t key)
{
    int32_t *flag = NULL;
    switch (key) {
    case VK_F1: flag = &panels.walker; break;
    case VK_F2: flag = &panels.city; break;
    case VK_F3: flag = &panels.evolution; break;
    case VK_F4: flag = &panels.building; break;
    default: return 0;
    }
    *flag = *flag != 1;
    return 1;
}

void pharaoh_windows_debug_panels_draw(PharaohWindowsStartupHost *host,
    const PharaohSavedSceneStorage *saved, const PharaohCityViewContext *view,
    int32_t *selected_grid)
{
    if (host == NULL || saved == NULL || view == NULL || selected_grid == NULL ||
            host->game_input == NULL ||
            (panels.city | panels.evolution | panels.building | panels.walker) == 0) {
        return;
    }
    PharaohDebugInfoText text;
    PharaohBitmapTextCenteredNativeContext centered;
    PharaohPanelBlocksContext panel;
    if (pharaoh_windows_city_ui_bind_debug_text(host, &text, &centered, &panel) == 0) return;
    PharaohMouseUpdateState *const mouse = &host->game_input->mouse;
    PharaohCityPixelHit hit = { 0 };
    const int32_t *const cells = (const int32_t *)(const void *)absent;
    const PharaohDebugCityContext city = {
        .text = &text, .enabled = &panels.city, .current_player = saved->view.current_player,
        .highest_building = cell(saved, 0x0078d790u, 4),
        .players = (PharaohDebugCityPlayer *)(void *)saved->view.players,
        .buildings = saved->view.buildings,
        .dock_count = cell(saved, 0x00705c1cu, 4), .orientation = saved->view.city_orientation,
        .map_style = cell(saved, 0x00e94e0cu, 4),
        .was_in_int = cells, .was_in_set = cells, .alert_count = cells, .last_alert = cells,
        .removed_tiles = cell(saved, 0x00f535bcu, 4),
        .test1 = cells, .test2 = cells, .test3 = cells, .test4 = cells,
        .mouse_x = &mouse->logical_x, .mouse_y = &mouse->logical_y,
        .mouse_movement = (const int32_t *)(const void *)&mouse->pointer_changed,
        .sidebar_x = cells, .building_in_progress = cells };
    const PharaohDebugEvolutionContext evolution = {
        .text = &text, .enabled = &panels.evolution,
        .tick = cell(saved, 0x0078d7ccu, 4), .day = cell(saved, 0x0078d7c4u, 4),
        .month = cell(saved, 0x0078d7c0u, 4), .year = cell(saved, 0x0078d7bcu, 4),
        .building_bound = cell(saved, 0x0078d790u, 4),
        .buildings_ever = cell(saved, 0x0078d78cu, 4),
        .connection_count = cell(saved, 0x0078d7e8u, 4),
        .total_connections = cell(saved, 0x0078d794u, 4), .error = cell(saved, 0x0078d7e0u, 4),
        .routings = cell(saved, 0x00eadfd4u, 4), .barbarians = cell(saved, 0x00eadfd8u, 4) };
    const PharaohDebugBuildingContext building = {
        .text = &text, .enabled = &panels.building,
        .mouse_x = &mouse->logical_x, .mouse_y = &mouse->logical_y,
        .grid_overlay = &host->settings.debug_grid_overlay, .city = view, .hit = &hit,
        .selected_grid = selected_grid,
        .building_ids = saved->view.building_ids,
        .undo_ids = cell(saved, 0x00ba746cu, MapTiles * 2),
        .buildings = (const PharaohDebugBuilding *)(const void *)saved->view.buildings,
        .undo_buildings = cell(saved, 0x00ba7888u, sizeof(PharaohDebugBuilding)),
        .models = host->house_models,
        .undo_ready = cell(saved, 0x00bc968cu, 4), .undo_available = cell(saved, 0x00bc9694u, 4),
        .undo_count = cell(saved, 0x00bc95f0u, 4), .direction_deltas = direction_deltas,
        .water_routing = cell(saved, 0x00ed4140u, MapTiles),
        .redraw = pharaoh_windows_city_ui_redraw_cell(host) };
    const PharaohDebugWalkerContext walker = {
        .text = &text, .enabled = &panels.walker,
        .count = cell(saved, 0x00d056f4u, 4), .ever = cell(saved, 0x00bcd5f0u, 4),
        .selected_grid = selected_grid, .watched = &panels.watched,
        .walker_heads = saved->view.walker_ids,
        .route_slots = cell(saved, 0x00d04e5au, RouteSlots * 2),
        .walkers = saved->view.walkers, .city = view, .hit = &hit,
        .mouse_x = &mouse->logical_x, .mouse_y = &mouse->logical_y };
    pharaoh_debug_city_draw(&city);
    pharaoh_debug_evolution_draw(&evolution);
    pharaoh_debug_building_draw(&building);
    pharaoh_debug_walker_draw(&walker);
}
