/* Host owner of the city-map construction path. */
#include "pharaoh/platform/windows_city_construction.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "pharaoh/building/construction_commit.h"
#include "pharaoh/building/construction_basic_warnings.h"
#include "pharaoh/building/construction_undo.h"
#include "pharaoh/building/allocation.h"
#include "pharaoh/building/housing_construction.h"
#include "pharaoh/building/housing_warnings.h"
#include "pharaoh/building/lifecycle_data.h"
#include "pharaoh/building/construction_load.h"
#include "pharaoh/editor/terrain_refresh.h"
#include "pharaoh/map/house_water.h"
#include "pharaoh/ui/building_info_industry_live.h"
#include "pharaoh/military/construction_alert.h"
#include "pharaoh/military/army_update.h"
#include "pharaoh/platform/windows_city_messages.h"
#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/scenario/saved_scene_native.h"
#include "pharaoh/scenario/scene_routing.h"

enum { GRID_CELLS = 228 * 228 };

struct PharaohWindowsCityConstruction {
    PharaohWindowsStartupHost *host;
    PharaohMissionScene *scene;
    PharaohWindowsSimulation *simulation;
    PharaohWindowsCityConstructionCells cells;

    /* Runtime-only construction state, zero-initialized with the owner. */
    uint8_t game_paused;
    uint8_t drag_refresh;
    uint8_t ferry_link_accepted;
    uint8_t ferry_landing_ok;
    uint32_t first_tile;
    uint32_t initial_cell_byte;
    uint32_t fallback_cell;
    uint32_t saved_tool;
    uint32_t costs[36];
    uint32_t undo_cursor;
    uint32_t undo_ticks;
    uint32_t undo_ready;
    uint32_t cost;
    uint32_t credit;
    uint32_t placed_count;
    uint32_t size;
    uint32_t commit_state;
    uint32_t preview_cost;
    uint32_t spent[3];
    uint32_t editor_mode;
    uint32_t editor_active;
    uint32_t terrain_rule_token;
    PharaohConstructionTerrainRule terrain_rule;
    PharaohConstructionRequirements requirements;
    uint32_t selection_tick,variation;
    int32_t editor_entry_point,editor_category,editor_brush_size;
    int32_t editor_invasion_point,editor_special_point,editor_river_point,editor_other_point;
    int16_t editor_animal;
    int32_t obelisk_size,pyramid_choice;
    int32_t construction_limit_count;
    uint32_t construction_sequence;
    uint32_t distance_x,distance_y;
    int32_t start_status,end_status;
    uint32_t delta_x,delta_y;
    uint32_t search_tile;
    int32_t selected_legion;
    int32_t selected_warship,warship_active;
    int32_t selected_transport,transport_active;

    /* Construction backup buffers. */
    uint32_t *saved_images,*saved_terrain;
    uint8_t *saved_bytes[4];

    PharaohMapTerrainView map_view;
    PharaohTransportCursorGrid legion_grid;
    PharaohHouseHealthContext health;
    PharaohBuildingAllocationContext allocation;
    PharaohConstructionUndoContext undo;
    PharaohConstructionEntryPoints entry_points;
    PharaohFoodSupplyQueryContext food_supply;
    PharaohInfoIndustryLiveContext industry;
    PharaohMapHouseWaterContext house_water;
    PharaohConstructionBasicWarnings basic;
    PharaohHousingWarningContext housing_warnings;
    PharaohHousingConstructionContext housing;
    PharaohConstructionAlertContext alert;
    PharaohConstructionCommitContext commit;
    PharaohConstructionConnectionContext connection;
    PharaohConstructionPreviewContext preview;
    PharaohEditorTerrainContext editor;

    /* Diagnostic report state. */
    int32_t reported_tool;
    uint32_t reported_drag,reported_undo_ticks,reported_highest;

    PharaohCitySelectionContext selection;
    PharaohConstructionInputContext input;
    PharaohCityConstructionDragContext drag;
    PharaohConstructionFinishContext finish;
};

int32_t pharaoh_windows_city_construction_tool_bound(int32_t tool)
{
    /* Housing (10) is the first tool whose commit owners are all bound. */
    return tool == 0 || tool == 10;
}

static PharaohWindowsCityMessages *city_messages(PharaohWindowsSimulation *simulation)
{
    return pharaoh_windows_simulation_city_messages(simulation);
}

PharaohWindowsCityConstruction *pharaoh_windows_city_construction_create(
    PharaohWindowsStartupHost *h,PharaohMissionScene *scene,
    PharaohWindowsSimulation *simulation,
    const PharaohWindowsCityConstructionCells *cells)
{
    PharaohWindowsCityMessages *const messages=city_messages(simulation);
    if(h==NULL||scene==NULL||cells==NULL||messages==NULL) return NULL;
    PharaohWindowsCityConstruction *const m=calloc(1,sizeof *m);
    if(m==NULL) return NULL;
    m->saved_images=calloc(GRID_CELLS,sizeof(uint32_t));
    m->saved_terrain=calloc(GRID_CELLS,sizeof(uint32_t));
    for(int32_t i=0;i<4;++i) m->saved_bytes[i]=calloc(GRID_CELLS,1);
    if(m->saved_images==NULL||m->saved_terrain==NULL||m->saved_bytes[0]==NULL||
       m->saved_bytes[1]==NULL||m->saved_bytes[2]==NULL||m->saved_bytes[3]==NULL) {
        pharaoh_windows_city_construction_destroy(m);
        return NULL;
    }
    m->host=h;m->scene=scene;m->simulation=simulation;m->cells=*cells;

    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(scene);
    const PharaohSavedSceneViews *const v=&saved->view;
    const PharaohSavedGameGeometry *const geometry=pharaoh_mission_scene_geometry(scene);
    PharaohMapSurfaceContext *const surface=pharaoh_mission_scene_surface(scene);
    PharaohMapBuildingUndo *const scene_undo=(PharaohMapBuildingUndo *)(uintptr_t)
        pharaoh_mission_scene_undo(scene);
    PharaohSceneRouting *const routing=pharaoh_mission_scene_routing(scene);
    PharaohConstructionLoadContext *const load=pharaoh_mission_scene_construction(scene);
    const uint32_t *const current_player=(const uint32_t *)(const void *)v->current_player;
    void *const formations=pharaoh_saved_scene_native_symbol(saved,
        PHARAOH_SCENE_NATIVE_FORMATIONS,
        PHARAOH_ARMY_FORMATION_COUNT*sizeof(PharaohConstructionAlertFormation));
    /* Scenario construction restrictions loaded with the mission. */
    const uint8_t *const scenario=saved->destinations[75];

    m->map_view=(PharaohMapTerrainView){v->terrain,(int32_t)geometry->grid_start,
        (int32_t)geometry->width,(int32_t)geometry->height};
    m->legion_grid=(PharaohTransportCursorGrid){.first_walker_id_by_tile=v->walker_ids,
        .walkers_by_id=(const PharaohTransportCursorWalkerRecord *)(const void *)v->walkers,
        .flags_by_tile=v->terrain,.tile_origin=(uint32_t)geometry->grid_start};
    m->health=(PharaohHouseHealthContext){.buildings=v->buildings,.house_models=h->house_models,
        .players=v->players,.current_player=current_player,
        .difficulty=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_SAVED_DIFFICULTY,1),
        .random=h->game_random_generator,
        .search={v->terrain,v->walker_ids,v->walkers,&m->search_tile,
            geometry->grid_start,geometry->width,geometry->height}};
    m->allocation=(PharaohBuildingAllocationContext){.surface=surface,.players=v->players,
        .house_models=h->house_models,.definitions=pharaoh_building_allocation_definitions,
        .water_patterns=pharaoh_mission_scene_access_map(scene)->perimeter_offsets,
        .current_player=current_player,.rotation=(const uint32_t *)(const void *)&m->variation,
        .next_serial=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_NEXT_BUILDING_SERIAL,4),
        .highest_id=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_HIGHEST_BUILDING,4),
        .ferry_state=(uint32_t *)(void *)cells->ferry_state,
        .first_ferry=(uint32_t *)(void *)cells->ferry_first_building,
        .undo={(const int32_t *)(const void *)&m->undo_ready,
            (const int32_t *)(const void *)scene_undo->available,
            (const int32_t *)(const void *)scene_undo->count,scene_undo->ids},
        .repair_queue=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_REPAIR_QUEUE,4),
        .health=&m->health,.warnings=&messages->warnings,
        .occupancy=pharaoh_mission_scene_occupancy(scene)};
    m->undo=(PharaohConstructionUndoContext){.buildings=scene_undo,
        .current_tool=cells->tool,.saved_tool=(int32_t *)(void *)&m->saved_tool,
        .costs=m->costs,
        .value_bc95f0=&m->undo_cursor,.value_bc9688=&m->undo_ticks,
        .value_bc968c=&m->undo_ready,.live_images=v->images,.live_terrain=v->terrain,
        .saved_images=m->saved_images,.saved_terrain=m->saved_terrain,
        .live_bytes={v->canal_water,v->properties,v->edges,saved->destinations[14]},
        .saved_bytes={m->saved_bytes[0],m->saved_bytes[1],m->saved_bytes[2],m->saved_bytes[3]}};
    m->entry_points=(PharaohConstructionEntryPoints){
        (const int16_t *)(const void *)(scenario+(0x00784B64u-0x007848D8u)),
        (const int16_t *)(const void *)(scenario+(0x00784B6Cu-0x007848D8u)),
        (const int32_t *)(const void *)(scenario+(0x00784CC0u-0x007848D8u)),
        (const int32_t *)(const void *)(scenario+(0x00784CD0u-0x007848D8u))};
    pharaoh_mission_scene_bind_info_industry_world(scene,&m->industry,&m->food_supply,&m->house_water);
    m->basic=(PharaohConstructionBasicWarnings){.editor_active=&m->editor_active,
        .warnings=&messages->warnings,.models=h->building_models,.players=v->players,
        .current_player=v->current_player,.map=&m->map_view,
        .native_mode_784bbc=pharaoh_saved_scene_native_symbol(saved,
            PHARAOH_SCENE_NATIVE_FOOD_EDITOR,sizeof(uint32_t)),
        .food_supply=&m->food_supply};
    m->housing_warnings=(PharaohHousingWarningContext){.editor_active=&m->editor_active,
        .scenario_mode=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_SCENARIO_MODE,4),
        .current_player=current_player,.mission_id=&h->settings.mission_id,
        .cities=(const PharaohHousingWarningCity *)(const void *)v->players,
        .warnings=&messages->warnings};
    m->housing=(PharaohHousingConstructionContext){.allocation=&m->allocation,
        .food_warnings=&m->basic,.housing_warnings=&m->housing_warnings,.routing=routing,
        .house_image=&h->sprite_tags[305].image_index,
        .placed_count=&m->placed_count,.map_changed=&h->graphics.redraw_requested};
    m->alert=(PharaohConstructionAlertContext){
        (PharaohConstructionAlertFormation *)formations,&m->distance_x,&m->distance_y};
    m->commit=(PharaohConstructionCommitContext){.allocation=&m->allocation,.creation=load,
        .cities=(PharaohConstructionCommitCity *)(void *)v->players,
        .models=h->building_models,.backup=&m->undo,.entry_points=&m->entry_points,
        .requirements=&m->requirements,.terrain_rule=&m->terrain_rule,
        .cost=&m->cost,.credit=&m->credit,.count=&m->placed_count,.size=&m->size,
        .native_bc9720=&m->commit_state,.editor_mode=&m->editor_mode,
        .selected_cell=(const uint32_t *)(const void *)cells->anchor_tile,
        .spent_23=&m->spent[0],.spent_26=&m->spent[1],.spent_30=&m->spent[2],
        .native_705c1c=&m->construction_limit_count,
        .native_bcb9b0=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_DOCK_COUNT,4),
        .native_bcb9b4=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_LEGION_COUNT,4),
        .native_705c6c=&m->construction_sequence,.native_bca314=&m->ferry_landing_ok,
        .native_bca315=&m->ferry_link_accepted,.placement_byte=cells->selection_locked,
        .undo_cursor=&m->undo_cursor,.undo_ticks=(int32_t *)(void *)&m->undo_ticks,
        .undo_ready=(int32_t *)(void *)&m->undo_ready,.redraw=&h->graphics.redraw_requested,
        .basic=&m->basic,.housing=&m->housing,.gatehouse_parts=NULL,
        .slots=pharaoh_mission_scene_monument_slots(scene),
        .alert=&m->alert,.routing=routing,.walkers=v->walkers};
    m->connection=(PharaohConstructionConnectionContext){.backup=&m->undo,
        .models=h->building_models,.footprints=surface->footprints,
        .cleared=v->canal_water,.drag_started=cells->drag_started,
        .start_status=&m->start_status,.end_status=&m->end_status,
        .delta_x=&m->delta_x,.delta_y=&m->delta_y,.preview_cost=&m->preview_cost};
    m->preview=(PharaohConstructionPreviewContext){.commit=&m->commit,
        .connection=&m->connection,
        .cities=(const PharaohConstructionPreviewCity *)(const void *)v->players,
        .ferry_link_accepted=&m->ferry_link_accepted};
    m->editor=(PharaohEditorTerrainContext){.surface=surface,
        .view=pharaoh_mission_scene_view(scene),.elevation=v->elevation_grid,
        .selected_elevation=&m->initial_cell_byte};

    m->selection=(PharaohCitySelectionContext){.current_window=cells->current_window,
        .redraw=&h->graphics.redraw_requested,.construction_tool=cells->tool,
        .selected_grid=(const int32_t *)(const void *)surface->current_tile,
        .cursor_x=cells->map_x,.cursor_y=cells->map_y,
        .grid_start=(const int32_t *)(const void *)&geometry->grid_start,
        .direction_deltas=pharaoh_lifecycle_neighbour_offsets,
        .walker_heads=v->walker_ids,.walkers=v->walkers,.legion_grid=&m->legion_grid,
        .formations=(const PharaohFormationCountRecord *)formations,
        .selected_legion=&m->selected_legion,.selected_warship=&m->selected_warship,
        .warship_active=&m->warship_active,.selected_transport=&m->selected_transport,
        .transport_active=&m->transport_active};
    m->input=(PharaohConstructionInputContext){
        .anchor_tile=(const uint32_t *)(const void *)cells->anchor_tile,
        .anchor_x=cells->anchor_x,.anchor_y=cells->anchor_y,
        .map_origin=(const int32_t *)(const void *)&geometry->grid_start,
        .input_locked=&m->game_paused,.bytes_ab623c=v->elevation_grid,
        .start_y=cells->start_y,.end_y=cells->end_y,.start_x=cells->start_x,.end_x=cells->end_x,
        .byte_605798=&m->drag_refresh,.current_window=cells->current_window,
        .redraw=&h->graphics.redraw_requested,.first_tile=&m->first_tile,
        .initial_cell_byte=&m->initial_cell_byte,.drag_started=cells->drag_started,
        .tool=cells->tool,.ferry_state=cells->ferry_state,
        .ferry_first_building=cells->ferry_first_building,.buildings=v->buildings,
        .undo=&m->undo,.routes=NULL};
    m->drag=(PharaohCityConstructionDragContext){.input=&m->input,
        .selected_cell=(const uint32_t *)(const void *)cells->anchor_tile,
        .map_x=cells->anchor_x,.map_y=cells->anchor_y,
        .placement_locked=cells->selection_locked,
        .editor_active=(const int32_t *)(const void *)&m->editor_active,
        .fallback_cell=&m->fallback_cell,.preview=&m->preview};
    m->finish=(PharaohConstructionFinishContext){.input=&m->input,.commit=&m->commit,
        .editor=&m->editor,.selection_tile=surface->current_tile,
        .fallback_tile=&m->fallback_cell,.orientation=routing->map_orientation};
    return m;
}

void pharaoh_windows_city_construction_destroy(PharaohWindowsCityConstruction *m)
{
    if(m==NULL) return;
    free(m->saved_images);free(m->saved_terrain);
    for(int32_t i=0;i<4;++i) free(m->saved_bytes[i]);
    free(m);
}

void pharaoh_windows_city_construction_bind_selection(
    PharaohWindowsCityConstruction *m,PharaohCityBuildSelectionContext *s)
{
    if(m==NULL||s==NULL) return;
    PharaohConstructionLoadContext *const load=pharaoh_mission_scene_construction(m->scene);
    PharaohMapSurfaceContext *const surface=pharaoh_mission_scene_surface(m->scene);
    s->construction=&m->input;
    s->requirements=&m->requirements;
    s->terrain_rule=&m->terrain_rule;
    s->current_tick=(const int32_t *)(const void *)&m->host->game_input->mouse.current_time;
    s->orientation=pharaoh_mission_scene_routing(m->scene)->map_orientation;
    s->selection_tick=&m->selection_tick;
    s->variation=&m->variation;
    s->selected_cell=(uint32_t *)(void *)m->cells.anchor_tile;
    s->anchor_cell=surface->current_tile;
    s->selection_locked=m->cells.selection_locked;
    s->editor_entry_point=&m->editor_entry_point;
    s->editor_category=&m->editor_category;
    s->editor_brush_size=&m->editor_brush_size;
    s->editor_invasion_point=&m->editor_invasion_point;
    s->editor_special_point=&m->editor_special_point;
    s->editor_river_point=&m->editor_river_point;
    s->editor_other_point=&m->editor_other_point;
    s->editor_animal=&m->editor_animal;
    s->obelisk_size=&m->obelisk_size;
    s->pyramid_choice=&m->pyramid_choice;
    s->cities=(PharaohConstructionCommitCity *)(void *)
        pharaoh_mission_scene_storage(m->scene)->view.players;
    s->sprite_libraries=load->libraries;
    s->sphinx_stage_library_names=load->sphinx_stage_names;
    s->sphinx_fixed_library_name=load->sphinx_fixed_library;
}

int32_t pharaoh_windows_city_construction_bind_dispatch(
    PharaohWindowsCityConstruction *m,PharaohCityIngameDispatchContext *d)
{
    if(m==NULL||d==NULL||!pharaoh_windows_city_construction_tool_bound(*m->cells.tool))
        return 0;
    d->selection=&m->selection;
    d->construction=&m->input;
    d->drag=&m->drag;
    d->finish=&m->finish;
    return 1;
}

void pharaoh_windows_city_construction_report(PharaohWindowsCityConstruction *m)
{
    char line[256];
    if(m==NULL) return;
    const uint32_t *const highest=m->allocation.highest_id;
    const uint32_t highest_now=highest!=NULL?*highest:0u;
    if(*m->cells.tool!=m->reported_tool) {
        m->reported_tool=*m->cells.tool;
        (void)snprintf(line,sizeof line,"LostTomb: construction tool %d (bound %d)\n",
            m->reported_tool,pharaoh_windows_city_construction_tool_bound(m->reported_tool));
        pharaoh_windows_diagnostic_log(line);
    }
    if(*m->cells.drag_started!=m->reported_drag) {
        m->reported_drag=*m->cells.drag_started;
        (void)snprintf(line,sizeof line,
            "LostTomb: construction drag %u anchor %d,%d start %d,%d end %d,%d\n",
            m->reported_drag,*m->cells.anchor_x,*m->cells.anchor_y,
            *m->cells.start_x,*m->cells.start_y,*m->cells.end_x,*m->cells.end_y);
        pharaoh_windows_diagnostic_log(line);
    }
    if(m->undo_ticks!=m->reported_undo_ticks||highest_now!=m->reported_highest) {
        if(m->undo_ticks==500u||highest_now!=m->reported_highest) {
            (void)snprintf(line,sizeof line,
                "LostTomb: construction commit cost %u placed %u highest building %u undo %u\n",
                m->undo_cursor,m->placed_count,highest_now,m->undo_ticks);
            pharaoh_windows_diagnostic_log(line);
        }
        m->reported_undo_ticks=m->undo_ticks;
        m->reported_highest=highest_now;
    }
}
