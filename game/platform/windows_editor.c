#include "pharaoh/platform/windows_editor.h"

/* Native globals: one set for the process, as 0x00413ED0 initializes them. */
static PharaohWindowsEditorCells editor_cells = {.brush_size = 2,
    .empire_route = 1, .empire_route_dirty = 1, .empire_route_point = -1};

PharaohWindowsEditorCells *pharaoh_windows_editor_cells(void)
{
    return &editor_cells;
}

/* ---- The editor paint 0x00478440 ------------------------------------- */
#include <stddef.h>
#include <stdio.h>
#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/platform/windows_simulation.h"
#include "pharaoh/platform/windows_cheats.h"
#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/scenario/mission_scene.h"
#include "pharaoh/scenario/scenario_metadata.h"
#include "pharaoh/editor/paint_apply_live.h"
#include "pharaoh/editor/terrain_kinds.h"
#include "pharaoh/editor/terrain_refresh.h"
#include "pharaoh/map/terrain_queries.h"
#include "pharaoh/map/moisture.h"
#include "pharaoh/map/fertility_region.h"
#include "pharaoh/map/grid_geometry.h"

enum { MeadowImageTag = 534 }; /* F56C64, the meadow image group */

/* 0x005CC778: the brush cells in rings, 1, 5, 13, 25 and 41 entries. */
static const PharaohPaintOffset brush_offsets[41] = {
    {0, 0}, {0, -1}, {1, 0}, {0, 1}, {-1, 0}, {1, -1}, {1, 1}, {-1, 1}, {-1, -1},
    {0, -2}, {2, 0}, {0, 2}, {-2, 0}, {0, -3}, {1, -2}, {2, -1}, {3, 0}, {2, 1},
    {1, 2}, {0, 3}, {-1, 2}, {-2, 1}, {-3, 0}, {-2, -1}, {-1, -2}, {0, -4},
    {1, -3}, {2, -2}, {3, -1}, {4, 0}, {3, 1}, {2, 2}, {1, 3}, {0, 4}, {-1, 3},
    {-2, 2}, {-3, 1}, {-4, 0}, {-3, -1}, {-2, -2}, {-1, -3}};
/* The fertility refresh's x87 factors 0x0056F528, 0x0056F670, 0x0056F668
   and 0x0056F660. */
static const double meadow_flood_scale = 0.03333333333333333;
static const double meadow_score_scale = 0.11;
static const double meadow_image_scale = 0.08333333333333333;
static const double meadow_final_scale = 99.0;

typedef struct EditorPaint {
    const PharaohWindowsEditorPaintInputs *in;
    PharaohMapSurfaceContext *surface;
    const PharaohSavedSceneStorage *saved;
    const PharaohSavedGameGeometry *geometry;
    PharaohEditorTerrainKindState kinds;
    PharaohFertilityRegionContext fertility;
} EditorPaint;

/* One report per missing owner, by its native address. */
static void paint_unbound(const char *owner)
{
    static const char *logged[8];
    char line[96];
    uint32_t i = 0;
    for (; i < 8 && logged[i] != NULL; ++i) if (logged[i] == owner) return;
    if (i < 8) logged[i] = owner;
    (void)snprintf(line, sizeof(line), "LostTomb: editor paint owner %s unbound\n", owner);
    pharaoh_windows_diagnostic_log(line);
}
static uint32_t *terrain(const EditorPaint *p) { return p->surface->map->terrain; }
static int32_t grid_start(const EditorPaint *p) { return p->geometry->grid_start; }

static uint8_t paint_size_check(void *d, int32_t x, int32_t y, int32_t size) /* 0x0046F9A0 */
{
    const EditorPaint *const p = d;
    return pharaoh_map_grid_size_reaches_outside(p->surface->geometry, x, y, size) ? 1u : 0u;
}
static uint32_t paint_water_edge(void *d, int32_t x, int32_t y) /* 0x00477D40 */
{
    const EditorPaint *const p = d;
    return pharaoh_editor_tile_deep_water_edge(terrain(p), grid_start(p), x, y);
}
static int32_t paint_water_corner(void *d, int32_t offset) /* 0x0047ED60 */
{
    const EditorPaint *const p = d;
    return pharaoh_map_water_corner_at(terrain(p), offset);
}
static uint32_t paint_terrain_allowed(void *d, uint32_t value, int8_t wide) /* 0x004EC410 */
{
    const EditorPaint *const p = d;
    uint32_t allowed = 0;
    if (!pharaoh_windows_simulation_editor_animal_terrain(p->in->simulation, value, wide, &allowed))
        paint_unbound("0x004EC410 animal terrain");
    return allowed;
}
static void paint_river_entry(void *d, int32_t x, int32_t y, int32_t generate) /* 0x004BBD40 */
{
    const EditorPaint *const p = d;
    if (!pharaoh_windows_simulation_set_river_entry(p->in->simulation, x, y, generate))
        paint_unbound("0x004BBD40 river entry");
}
static void paint_clear_building(void *d, int32_t building, int32_t x, int32_t y) /* 0x0047C480 */
{
    const EditorPaint *const p = d;
    if (!pharaoh_windows_simulation_editor_clear_building(p->in->simulation, building, x, y))
        paint_unbound("0x0047C480 building tiles");
}
static void paint_delete_building(void *d, int32_t building) /* 0x0046AC10 */
{
    const EditorPaint *const p = d;
    if (!pharaoh_windows_simulation_editor_delete_building(p->in->simulation, building))
        paint_unbound("0x0046AC10 building delete");
}
static void paint_clear_tile(void *d, int32_t x, int32_t y) /* 0x00477960 */
{
    EditorPaint *const p = d;
    PharaohWindowsEditorCells *const e = pharaoh_windows_editor_cells();
    const PharaohSavedSceneViews *const v = &p->saved->view;
    pharaoh_editor_tile_clear(terrain(p), p->surface->canal_water, p->surface->property_flags,
        p->surface->building_ids, (int16_t *)(void *)v->heat_grid, v->building_damage_grid,
        p->surface->edge_flags, grid_start(p), x, y,
        (int32_t *)(void *)p->surface->current_tile, (int32_t *)(void *)&e->paint_changed,
        (int32_t *)(void *)&e->paint_blocked);
}
static void paint_trees(void *d, int32_t x, int32_t y) /* 0x004779F0 */
{ pharaoh_editor_terrain_set_004779f0(&((EditorPaint *)d)->kinds, x, y); }
static void paint_water(void *d, int32_t x, int32_t y) /* 0x00477C20 */
{
    EditorPaint *const p = d;
    pharaoh_editor_terrain_set_00477c20(&p->kinds, p->saved->view.elevation_grid, x, y);
}
static void paint_rock(void *d, int32_t x, int32_t y, uint32_t kind) /* 0x00477A40 */
{ pharaoh_editor_terrain_set_rock_kind(&((EditorPaint *)d)->kinds, x, y, kind); }
static void paint_dune(void *d, int32_t x, int32_t y) /* 0x00477AB0 */
{ pharaoh_editor_terrain_set_00477ab0(&((EditorPaint *)d)->kinds, x, y); }
static void paint_meadow(void *d, int32_t x, int32_t y) /* 0x00477B10 */
{ pharaoh_editor_terrain_set_00477b10(&((EditorPaint *)d)->kinds, x, y); }
static void paint_marsh(void *d, int32_t x, int32_t y) /* 0x00477B70 */
{ pharaoh_editor_terrain_set_00477b70(&((EditorPaint *)d)->kinds, x, y); }
static void paint_floodplain(void *d, int32_t x, int32_t y) /* 0x00477BD0 */
{
    EditorPaint *const p = d;
    pharaoh_editor_tile_set_floodplain(terrain(p), p->saved->view.elevation_grid, grid_start(p),
        x, y, (int32_t *)(void *)p->surface->current_tile,
        (int32_t *)(void *)&pharaoh_windows_editor_cells()->paint_changed);
}
static void paint_canal(void *d, int32_t x, int32_t y) /* 0x00477CE0 */
{ pharaoh_editor_terrain_set_00477ce0(&((EditorPaint *)d)->kinds, x, y); }
static void paint_road(void *d, int32_t x, int32_t y) /* 0x00477C80 */
{ pharaoh_editor_terrain_set_00477c80(&((EditorPaint *)d)->kinds, x, y); }
static uint8_t paint_extend(void *d, int32_t x, int32_t y) /* 0x00477F70 */
{ return pharaoh_map_extend_floodplain(((EditorPaint *)d)->surface, x, y); }
static uint8_t paint_remove_blocked(void *d, int32_t x, int32_t y) /* 0x00478090 */
{ return pharaoh_map_remove_blocked_floodplain(((EditorPaint *)d)->surface, x, y); }
static uint8_t paint_trim(void *d, int32_t x, int32_t y) /* 0x00478270 */
{ return pharaoh_map_trim_floodplain_spurs(((EditorPaint *)d)->surface, x, y); }
static void paint_rebuild_fertility(void *d, int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{ pharaoh_map_rebuild_fertility(((EditorPaint *)d)->surface, x0, y0, x1, y1); } /* 0x00487450 */
static void paint_refresh_region(void *d, int32_t x, int32_t y, int32_t radius) /* 0x00477DD0 */
{ pharaoh_map_refresh_painted_region(((EditorPaint *)d)->surface, x, y, radius); }
static void paint_refresh_fertility(void *d, int32_t x0, int32_t y0, int32_t x1, int32_t y1,
    int32_t flag) /* 0x00488E90 */
{
    EditorPaint *const p = d;
    if (p->fertility.rings == NULL) {
        paint_unbound("0x00488E90 fertility rings");
        return;
    }
    pharaoh_map_fertility_refresh_region(&p->fertility, x0, y0, x1, y1, (uint8_t)flag);
}

static const PharaohPaintOperations paint_operations = {
    .grid_size_check = paint_size_check, .water_edge = paint_water_edge,
    .water_corner = paint_water_corner, .terrain_allowed = paint_terrain_allowed,
    .set_river_entry = paint_river_entry, .clear_building_tiles = paint_clear_building,
    .delete_building = paint_delete_building, .clear_tile = paint_clear_tile,
    .set_trees = paint_trees, .set_water = paint_water, .set_rock = paint_rock,
    .set_dune = paint_dune, .set_meadow = paint_meadow, .set_marsh = paint_marsh,
    .set_floodplain = paint_floodplain, .set_canal = paint_canal, .set_road = paint_road,
    .extend_floodplain = paint_extend, .remove_blocked = paint_remove_blocked,
    .trim_spurs = paint_trim, .rebuild_fertility = paint_rebuild_fertility,
    .refresh_region = paint_refresh_region, .refresh_fertility = paint_refresh_fertility};

/* The context of 0x00488E90 over the scene's surface. */
static void fertility_region(PharaohFertilityRegionContext *f, PharaohWindowsStartupHost *host,
    PharaohMapSurfaceContext *surface, const PharaohSavedGameGeometry *geometry,
    PharaohWindowsSimulation *simulation)
{
    *f = (PharaohFertilityRegionContext){.width = &geometry->width,
        .height = &geometry->height, .origin = &geometry->grid_start,
        .row_skip = &geometry->grid_border, .cursor = surface->current_tile,
        .flood_tiles = surface->flood_tiles, .terrain = surface->map->terrain,
        .images = surface->image_ids,
        .fertility = (uint8_t *)(uintptr_t)surface->meadow_value, /* 0x00A5D4CC */
        .image_base = &host->sprite_tags[MeadowImageTag].image_index,
        .flood_scale = &meadow_flood_scale, .score_scale = &meadow_score_scale,
        .image_scale = &meadow_image_scale, .final_scale = &meadow_final_scale,
        .rings = pharaoh_windows_simulation_desirability_rings(simulation),
        .surface = surface};
}

int32_t pharaoh_windows_editor_bind_fertility(PharaohWindowsEditorFertility *f,
    PharaohWindowsStartupHost *host, PharaohMissionScene *scene,
    PharaohWindowsSimulation *simulation)
{
    PharaohMapSurfaceContext *const surface =
        scene != NULL ? pharaoh_mission_scene_surface(scene) : NULL;
    const PharaohSavedGameGeometry *const geometry =
        scene != NULL ? pharaoh_mission_scene_geometry(scene) : NULL;
    if (f == NULL || host == NULL || surface == NULL || geometry == NULL ||
            surface->map == NULL) return 0;
    fertility_region(&f->region, host, surface, geometry, simulation);
    if (f->region.rings == NULL) return 0;
    f->all = (PharaohFertilityRefreshContext){.width = &geometry->width,
        .height = &geometry->height, .user_data = &f->region,
        .refresh_region = pharaoh_map_fertility_refresh_region_callback};
    return 1;
}

int32_t pharaoh_windows_editor_paint(const PharaohWindowsEditorPaintInputs *in,
    int32_t x, int32_t y)
{
    if (in == NULL || in->host == NULL || in->scene == NULL || in->terrain_refresh == NULL ||
            in->tool == NULL || in->anchor_tile == NULL) {
        paint_unbound("0x00478440 inputs");
        return 0;
    }
    PharaohWindowsEditorCells *const e = pharaoh_windows_editor_cells();
    EditorPaint p = {.in = in, .surface = pharaoh_mission_scene_surface(in->scene),
        .saved = pharaoh_mission_scene_storage(in->scene),
        .geometry = pharaoh_mission_scene_geometry(in->scene)};
    if (p.surface == NULL || p.saved == NULL || p.geometry == NULL ||
            p.surface->map == NULL || p.surface->geometry == NULL) {
        paint_unbound("0x00478440 map surface");
        return 0;
    }
    /* The refreshes read the scene's image context tables (0x005CA958 and
       0x005CBDC8 besides the surface's own). */
    if (in->terrain_refresh->water_auxiliary == NULL ||
            in->terrain_refresh->elevation_auxiliary == NULL) {
        PharaohSurfaceImageTables *const tables = pharaoh_mission_scene_image_tables(in->scene);
        if (tables == NULL) {
            paint_unbound("0x00478440 image tables");
            return 0;
        }
        pharaoh_editor_terrain_bind_image_tables(in->terrain_refresh, tables);
    }
    /* Chunk 75's bytes are the 0x007848D8 metadata. */
    PharaohScenarioMetadata *const m = (PharaohScenarioMetadata *)(void *)p.saved->view.metadata;
    p.kinds = (PharaohEditorTerrainKindState){.terrain = terrain(&p),
        .grid_origin = (const uint32_t *)(const void *)&p.geometry->grid_start,
        .current_grid_offset = p.surface->current_tile, .same_kind = &e->paint_blocked,
        .changed_kind = &e->paint_changed};
    fertility_region(&p.fertility, in->host, p.surface, p.geometry, in->simulation);
    PharaohPaintOperations ops = paint_operations;
    ops.user_data = &p;
    /* The point tools index their tables from 1: the native bases are one
       element before the saved arrays (0x00784BBE, 0x00784B72, 0x00784B62,
       0x00784CBC, 0x00784DC0 and their y columns). */
    const PharaohPaintApplyLive live = {.tool = in->tool, .brush_size = &e->brush_size,
        .tool_kind = &e->tool, .herd_index = &e->river_point, .landing_index = &e->other_point,
        .fishing_index = &e->special_point, .invasion_index = &e->invasion_point,
        .width = &p.geometry->width, .height = &p.geometry->height,
        .grid_origin = &p.geometry->grid_start,
        .origin_x = &p.surface->geometry->bounds.minimum_x, /* 0x00BCA2E8 */
        .origin_y = &p.surface->geometry->bounds.minimum_y,
        .herd_tile = (const int32_t *)(const void *)in->anchor_tile,
        .selected_tile = (int32_t *)(void *)p.surface->current_tile,
        .terrain = terrain(&p), .building_ids = p.surface->building_ids,
        .entry_xy = &m->land_entry_x, .exit_xy = &m->land_exit_x,
        .second_exit_xy = &m->quake_x,
        .invasion_x = (int16_t *)(void *)m->invasion_point_x - 1,
        .invasion_y = (int16_t *)(void *)m->invasion_point_y - 1,
        .fishing_x = m->fishing_point_x - 1, .fishing_y = m->fishing_point_y - 1,
        .herd_x = m->short_entry_x - 1, .herd_y = m->short_entry_y - 1,
        .wide_herd_x = m->wide_entry_x - 1, .wide_herd_y = m->wide_entry_y - 1,
        .landing_x = m->sea_landing_x - 1, .landing_y = m->sea_landing_y - 1,
        .river_entry_xy = &m->river_entry_x, .river_exit_xy = &m->river_exit_x,
        .offsets = brush_offsets, .immediate_revalidation = pharaoh_windows_cheats_ctrl_held(),
        .difficulty = &m->difficulty_level,
        .pending_revalidation = p.surface->water_revalidation_pending,
        .refresh = in->terrain_refresh, .ops = &ops};
    pharaoh_editor_paint_apply_live(&live, x, y);
    return 1;
}

/* ---- The select list 0x00403C00 -------------------------------------- */
static PharaohWindowsEditorSelectList select_list;

PharaohWindowsEditorSelectList *pharaoh_windows_editor_select_list(void)
{
    return &select_list;
}

void pharaoh_windows_editor_select_list_open(uint8_t *current_window,
    const PharaohSelectionPopupRequest *r)
{
    if (r != NULL && r->completion != 0) {
        pharaoh_windows_diagnostic_log(
            "LostTomb: select list completion action unbound\n");
        return;
    }
    pharaoh_windows_editor_select_list_open_action(current_window, r, NULL);
}

void pharaoh_windows_editor_select_list_open_action(uint8_t *current_window,
    const PharaohSelectionPopupRequest *r, PharaohEditorSelectAction *on_choose)
{
    PharaohWindowsEditorSelectList *const l = &select_list;
    if (current_window == NULL || r == NULL) return;
    const PharaohEditorSelectListState state = {.x = &l->x, .y = &l->y, .count = &l->count,
        .rows = &l->rows, .columns = &l->columns, .language_group = &l->language_group,
        .text_base = &l->text_base, .target8 = &l->target8, .target16 = &l->target16,
        .target32 = &l->target32, .use = &l->use, .target_kind = &l->target_kind,
        .heading = &l->heading, .on_choose = &l->on_choose, .items = l->items,
        .buttons = l->buttons.select, .previous_window = &l->previous_window,
        .current_window = current_window, .window_refresh_interval = &l->window_refresh_interval};
    pharaoh_editor_select_list_open(&state, r->x, r->y, r->count, r->language_group,
        r->first_text, r->byte_destination, r->word_destination, r->dword_destination,
        r->post_action, r->storage_width, (uint8_t)r->preserve_mapping, on_choose,
        (uint8_t)r->alternate_mode, r->rows, r->disable_edges);
}

static void *new_map_owner;
static PharaohWindowsEditorNewMap new_map_run;

void pharaoh_windows_editor_bind_new_map(void *owner, PharaohWindowsEditorNewMap run)
{
    new_map_owner = owner;
    new_map_run = run;
}

int32_t pharaoh_windows_editor_new_map(int32_t size, int32_t editor_records)
{
    return new_map_run != NULL ? new_map_run(new_map_owner, size, editor_records) : 0;
}

int32_t pharaoh_windows_editor_new_map_bound(void)
{
    return new_map_run != NULL;
}
