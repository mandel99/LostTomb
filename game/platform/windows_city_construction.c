/* Host owner of the city-map construction path. */
#include "pharaoh/platform/windows_city_construction.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/building/building_type_ids.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "pharaoh/building/construction_commit.h"
#include "pharaoh/building/construction_basic_warnings.h"
#include "pharaoh/building/construction_undo.h"
#include "pharaoh/building/allocation.h"
#include "pharaoh/building/housing_construction.h"
#include "pharaoh/building/housing_warnings.h"
#include "pharaoh/building/lifecycle_data.h"
#include "pharaoh/building/construction_load.h"
#include "pharaoh/building/demolition.h"
#include "pharaoh/map/water_building_images.h"
#include "pharaoh/map/rotated_buildings.h"
#include "pharaoh/map/terrain_updates_live.h"
#include "pharaoh/monuments/pyramid_placement_tables.h"
#include "pharaoh/monuments/pyramid_images.h"
#include "pharaoh/map/ferry_crossing_live.h"
#include "pharaoh/map/construction_connections.h"
#include "pharaoh/rendering/ferry_ghost.h"
#include "pharaoh/scenario/scene_routing.h"
#include "pharaoh/ui/city_undo_live.h"
#include "pharaoh/rendering/city_building_ghost.h"
#include "pharaoh/rendering/construction_ghost_parts.h"
#include "pharaoh/monuments/placement_preview_live.h"
#include "pharaoh/monuments/mausoleum_preview_live.h"
#include "pharaoh/rendering/triple_building_ghost.h"
#include "pharaoh/rendering/paired_building_ghost.h"
#include "pharaoh/rendering/venue_ghost.h"
#include "pharaoh/rendering/rotating_building_ghost.h"
#include "pharaoh/rendering/temple_complex_preview_live.h"
#include "pharaoh/rendering/editor_tool_ghost.h"
#include "pharaoh/rendering/water_lift_ghost.h"
#include "pharaoh/rendering/water_building_ghost3.h"
#include "pharaoh/rendering/water_lift_image.h"
#include "pharaoh/building/occupancy_query.h"
#include "pharaoh/building/venue_geometry.h"
#include "pharaoh/building/venue_images.h"
#include "pharaoh/monuments/sun_temple_parts.h"
#include "pharaoh/monuments/complex_monument_tables.h"
#include "pharaoh/scenario/scene_monument_images.h"
#include "pharaoh/map/farm_tiles.h"
#include "pharaoh/monuments/definitions.h"
#include "pharaoh/scenario/scene_counts.h"
#include "pharaoh/ui/city_pending_actions.h"
#include "pharaoh/editor/terrain_refresh.h"
#include "pharaoh/map/house_water.h"
#include "pharaoh/ui/building_info_industry_live.h"
#include "pharaoh/military/construction_alert.h"
#include "pharaoh/military/army_update.h"
#include "pharaoh/platform/windows_city_messages.h"
#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/scenario/scenario_metadata.h"
#include "pharaoh/platform/windows_editor.h"
#include "pharaoh/scenario/saved_scene_native.h"
#include "pharaoh/scenario/scene_routing.h"
#include "pharaoh/walker/walker_state_ids.h"
#include "pharaoh/building/building_state_ids.h"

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
    uint32_t credit;
    uint32_t size;
    uint32_t commit_state;
    uint32_t preview_cost;
    uint32_t spent[3];
    uint32_t editor_mode;
    uint32_t terrain_rule_token;
    PharaohConstructionTerrainRule terrain_rule;
    PharaohConstructionRequirements requirements;
    uint32_t selection_tick;
    uint32_t walk_tile; /* EAE000 */
    PharaohMapAreaCursor terrain_cursor;
    int32_t obelisk_size,pyramid_choice;
    uint32_t distance_x,distance_y;
    int32_t start_status,end_status;
    uint32_t delta_x,delta_y;
    uint32_t search_tile;
    int32_t selected_legion;
    int32_t selected_warship,warship_active;
    int32_t selected_transport,transport_active;

    PharaohWindowsSimulationConstruction shared;
    PharaohConstructionRouteQueries route_queries;
    PharaohConstructionRouteContext route_distances;
    PharaohLandRouteFillContext route_fill;
    PharaohRouteWalkContext route_walk;
    PharaohConstructionRouteActionsContext routes;
    PharaohWallTilePlacementContext wall_tiles;
    PharaohWallConstructionContext walls;
    PharaohSurfacePaintContext paint;
    PharaohConstructionFootprintContext footprint;
    PharaohBuildingFootprintMap water_footprint;
    PharaohWaterLiftImageState water_lift_images;
    PharaohWaterOrientationMap water_orientation; /* 0x0047D060 */
    PharaohBridgePlacementState bridge_state;
    int32_t bridge_span_start;                  /* 0x00BC9704 */
    uint32_t ferry_crossing[5];                 /* 0x00BC96E0..0x00BC96F0 */
    int32_t ferry_pending_route;                /* 0x0070E13C */
    PharaohFerryGhostContext ghost_ferry;       /* 0x0043D300 */
    PharaohFerryGhostOperations ghost_ferry_operations;
    PharaohFerryCrossingContext ferry_crossing_scan;
    PharaohFerryRouteQueryContext ferry_route;
    PharaohFerryLandingQueries ferry_landings;
    PharaohBridgePlacementContext bridge;
    PharaohBridgeRemovalContext bridge_removal;
    PharaohPyramidDemolitionContext pyramid_demolition;
    /* Sidebar undo 0x00485230: the backups 0x00484F60 records here. */
    PharaohCityUndoState undo_state;
    PharaohCityUndoMaps undo_maps;
    PharaohCityUndoMaintenanceContext undo_maintenance;
    PharaohCityUndoLiveContext undo_backups;
    PharaohDemolitionState demolition_state;
    PharaohPopupWindowState popup;
    PharaohSoundEffectRequestState sound;
    PharaohDigitalSoundDeviceContext sound_device;
    PharaohDemolitionContext demolition;
    PharaohVenueTileContext venue;
    PharaohEntertainmentConstructionContext entertainment;
    uint32_t venue_occupancy[25]; /* 775614 */
    PharaohConstructionAccessWarnings access_warnings;
    PharaohConstructionResourceWarnings resource_warnings;
    PharaohEventCalendarView calendar;
    PharaohConstructionMilitaryWarnings military_warnings;
    int32_t reported_popup;
    uint32_t reported_warnings;
    PharaohCityBuildingGhostOperations ghost_operations;
    PharaohMapImageContext ghost_match;
    PharaohUpperSpriteDrawContext ghost_upper;
    PharaohGhostPartsContext ghost_parts;
    PharaohPlacementPreviewLive ghost_preview;
    PharaohMausoleumPreviewLive ghost_mausoleum;
    PharaohTripleGhostContext ghost_triple;     /* sphinx 0x00441490 */
    PharaohTripleGhostOperations ghost_triple_operations;
    PharaohPairedGhostContext ghost_paired;     /* forts 0x0043D720 */
    PharaohPairedGhostOperations ghost_paired_operations;
    PharaohVenueGhostContext ghost_venue;       /* venues 0x0043F5B0 */
    PharaohVenueGhostOperations ghost_venue_operations;
    PharaohEditorToolGhostContext ghost_tool;   /* 0x0043E090 and the water previews */
    PharaohWaterLiftGhostState ghost_lift;      /* 0x0043DD70 */
    PharaohWaterLiftGhostOperations ghost_lift_operations;
    PharaohWaterGhost3State ghost_water3;       /* docks 0x0043DF10 */
    PharaohRotatingGhostContext ghost_rotating; /* statues 0x00441F80 */
    PharaohRotatingGhostOperations ghost_rotating_operations;
    PharaohTempleComplexPreviewLive ghost_temple; /* temple complexes 0x004C0F30 */
    PharaohPyramidPreviewContext pyramid_preview;  /* 0x004ECEC0 tables */
    PharaohPyramidDrawPreviewLive ghost_pyramid;   /* 0x004EDBB0 */
    PharaohTempleUpgradePreviewLive ghost_temple_upgrade; /* altar and oracle 0x004C2F50 */
    PharaohImageDrawContext *ghost_images;
    PharaohStorageWithdrawContext storage; /* 0x0045B4D0 for the monument goods */
    PharaohMonumentObjectOperations ghost_monument;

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
    PharaohTempleComplexSiteContext temple_site; /* 0x004C3730 */
    PharaohConstructionConnectionContext connection;
    PharaohConstructionPreviewContext preview;
    PharaohEditorTerrainContext editor;

    /* Diagnostic report state. */
    int32_t reported_tool;
    uint32_t reported_drag,reported_undo_ticks,reported_highest;

    PharaohCitySelectionContext selection;
    PharaohConstructionInputContext cancel; /* 0x00405BA0 after a pyramid, caesareum or grand tomb */
    PharaohConstructionInputContext input;
    PharaohCityConstructionDragContext drag;
    PharaohConstructionFinishContext finish;
};

/* 0x005F815C and 0x005F811C: route walk priorities and coordinate steps. */
static const int32_t route_preferred_directions[8][4]={{0,2,6,4},{0,2,6,4},{2,4,0,6},
    {2,4,0,6},{4,6,2,0},{4,6,2,0},{6,0,4,2},{6,0,4,2}};
static const PharaohRouteCoordinateDelta route_coordinate_deltas[8]={{0,-1},{1,-1},{1,0},
    {1,1},{0,1},{-1,1},{-1,0},{-1,-1}};

static const int32_t ghost_footprint_counts[7]={0,1,4,9,16,25,36}; /* 0x005CFCD4 */
/* 0x005CFCF0 screen offsets and 0x005CFE10 grid offsets by orientation. */
static const PharaohGhostScreenOffset ghost_screen_offsets[36]={
    {0,0},{-30,15},{30,15},{0,30},{-60,30},{60,30},{-30,45},{30,45},{0,60},
    {-90,45},{90,45},{-60,60},{60,60},{-30,75},{30,75},{0,90},{-120,60},{120,60},
    {-90,75},{90,75},{-60,90},{60,90},{-30,105},{30,105},{0,120},{-150,75},{150,75},
    {-120,90},{120,90},{-90,105},{90,105},{-60,120},{60,120},{-30,135},{30,135},{0,150}};
static const int32_t ghost_footprint_offsets[4][36]={
    {0,228,1,229,456,2,457,230,458,684,3,685,
     231,686,459,687,912,4,913,232,914,460,915,688,
     916,1140,5,1141,233,1142,461,1143,689,1144,917,1145},
    {0,-1,228,227,-2,456,226,455,454,-3,684,225,
     683,453,682,681,-4,912,224,911,452,910,680,909,
     908,-5,1140,223,1139,451,1138,679,1137,907,1136,1135},
    {0,-228,-1,-229,-456,-2,-457,-230,-458,-684,-3,-685,
     -231,-686,-459,-687,-912,-4,-913,-232,-914,-460,-915,-688,
     -916,-1140,-5,-1141,-233,-1142,-461,-1143,-689,-1144,-917,-1145},
    {0,1,-228,-227,2,-456,-226,-455,-454,3,-684,-225,
     -683,-453,-682,-681,4,-912,-224,-911,-452,-910,-680,-909,
     -908,5,-1140,-223,-1139,-451,-1138,-679,-1137,-907,-1136,-1135}};

int32_t pharaoh_windows_city_construction_tool_bound(int32_t tool)
{
    /* Fort parts, the unused god complexes and the pyramid parts are no
       player tools. */
    switch(tool) {
    case 54:case 57:
    case 156:case 157:case 158:case 159:case 160:
    case 215:case 218:case 219:case 220:
        return 0;
    default:return tool>=0&&tool<237;
    }
}

/* 0x0046A280, the full shipyard repair queue: OutputDebugStringA, IAT 0x0056F0F8. */
static void allocation_debug_output(void *data,const char *message)
{
    (void)data;OutputDebugStringA(message);
}
/* Native 488E60: redraw one farm from its record. */
static void farm_update_image(void *data,int32_t building,uint32_t extra)
{
    const PharaohWindowsCityConstruction *const m=data;
    const PharaohFarmTileDrawContext *const draw=*m->shared.farm_draw;
    if(draw==NULL||draw->surface==NULL) return;
    const PharaohBuildingTypeRecord *const b=&draw->surface->buildings[building];
    pharaoh_map_draw_farm(draw,building,b->x,b->y,(uint8_t)extra);
}

/* Construction load 0x00470990 uses the same 0x0047CC70 footprint probe as
 * placement.  Its result is intentionally discarded after updating the live
 * orientation latches. */
static void construction_water_determine_orientation_size2(void *data,int32_t x,int32_t y,
    int32_t rotate_with_view,int32_t water_lift)
{
    PharaohWindowsCityConstruction *const m=data;
    (void)pharaoh_map_water_determine_orientation_size2(&m->footprint,x,y,
        (uint32_t)rotate_with_view,(uint8_t)water_lift);
}

/* Construction load 0x00470990 creates a temple complex through 0x004C3420. */
static void construction_temple_complex_create(void *data,int32_t building,int32_t x,int32_t y,
    uint32_t owner,int32_t kind,uint32_t creating)
{
    PharaohWindowsCityConstruction *const m=data;
    const PharaohCityUndoLiveContext *const undo=pharaoh_windows_simulation_undo_live(m->simulation);
    if(undo!=NULL) pharaoh_city_undo_temple_complex_create(undo,building,x,y,owner,kind,creating);
}

/* Loader members 0x005417B0, 0x0040DA90, 0x00417180 and 0x004015A0 of the
   scene's monument objects. */
static void construction_sun_temple_create(void *data,int32_t x,int32_t y,uint32_t building)
{
    const PharaohWindowsCityConstruction *const m=data;
    pharaoh_scene_sun_temple_create(pharaoh_mission_scene_monument_images(m->scene),x,y,(int32_t)building);
}
static void construction_library_place(void *data,int32_t x,int32_t y,int32_t building,bool skip)
{
    const PharaohWindowsCityConstruction *const m=data;
    pharaoh_scene_library_place(pharaoh_mission_scene_monument_images(m->scene),x,y,building,(uint8_t)skip);
}
static void construction_caesareum_place(void *data,int32_t x,int32_t y,int32_t building,bool skip)
{
    const PharaohWindowsCityConstruction *const m=data;
    pharaoh_scene_caesareum_place(pharaoh_mission_scene_monument_images(m->scene),x,y,building,(uint8_t)skip);
}
static void construction_lighthouse_place(void *data,int32_t x,int32_t y,int32_t building,bool skip)
{
    const PharaohWindowsCityConstruction *const m=data;
    pharaoh_scene_lighthouse_place(pharaoh_mission_scene_monument_images(m->scene),x,y,building,(uint8_t)skip);
}
static void construction_tomb_place(void *data,int32_t kind,int32_t x,int32_t y,int32_t building,bool skip)
{
    const PharaohWindowsCityConstruction *const m=data;
    pharaoh_scene_royal_tomb_place(pharaoh_mission_scene_monument_images(m->scene),kind,x,y,building,(uint8_t)skip);
}
static void construction_small_tomb_place(void *d,int32_t x,int32_t y,int32_t b,bool s)
{construction_tomb_place(d,0,x,y,b,s);}
static void construction_medium_tomb_place(void *d,int32_t x,int32_t y,int32_t b,bool s)
{construction_tomb_place(d,1,x,y,b,s);}
static void construction_large_tomb_place(void *d,int32_t x,int32_t y,int32_t b,bool s)
{construction_tomb_place(d,2,x,y,b,s);}
static void construction_grand_tomb_place(void *d,int32_t x,int32_t y,int32_t b,bool s)
{construction_tomb_place(d,3,x,y,b,s);}
static void construction_mausoleum_place(void *data,int32_t x,int32_t y,int32_t building,uint8_t mode)
{
    const PharaohWindowsCityConstruction *const m=data;
    pharaoh_scene_mausoleum_place(pharaoh_mission_scene_monument_images(m->scene),x,y,building,mode);
}
static void construction_abu_simbel_place(void *data,int32_t x,int32_t y,int32_t building,bool skip)
{
    const PharaohWindowsCityConstruction *const m=data;
    pharaoh_scene_abu_simbel_place(pharaoh_mission_scene_monument_images(m->scene),x,y,building,(uint8_t)skip);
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
    if(h==NULL||scene==NULL||cells==NULL||cells->editor_active==NULL||messages==NULL) return NULL;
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
    PharaohSceneMonumentImages *const monuments=pharaoh_mission_scene_monument_images(scene);
    const uint32_t *const current_player=(const uint32_t *)(const void *)v->current_player;
    void *const formations=pharaoh_saved_scene_native_symbol(saved,
        PHARAOH_SCENE_NATIVE_FORMATIONS,
        PHARAOH_ARMY_FORMATION_COUNT*sizeof(PharaohConstructionAlertFormation));
    /* Scenario construction restrictions loaded with the mission. */
    const PharaohScenarioMetadata *const scenario=
        (const PharaohScenarioMetadata *)(const void *)v->metadata;

    PharaohWindowsSimulationConstruction *const shared=&m->shared;
    pharaoh_windows_simulation_bind_construction(simulation,shared);
    const PharaohCityBuildingCounts *const counts=pharaoh_mission_scene_counts(scene);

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
        .current_player=current_player,.rotation=shared->rotation,
        .next_serial=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_NEXT_BUILDING_SERIAL,4),
        .highest_id=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_HIGHEST_BUILDING,4),
        .ferry_state=(uint32_t *)(void *)cells->ferry_state,
        .first_ferry=(uint32_t *)(void *)cells->ferry_first_building,
        .undo={shared->undo_ready,
            (const int32_t *)(const void *)scene_undo->available,
            (const int32_t *)(const void *)scene_undo->count,scene_undo->ids},
        .repair_queue=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_REPAIR_QUEUE,4),
        .health=&m->health,.warnings=&messages->warnings,
        .occupancy=pharaoh_mission_scene_occupancy(scene),
        .output_debug=allocation_debug_output};
    m->undo=(PharaohConstructionUndoContext){.building_undo=scene_undo,
        .current_tool=cells->tool,.saved_tool=shared->undo_tool,
        .costs=m->costs,
        .undo_cursor=shared->undo_cursor,.undo_ticks=(uint32_t *)(void *)shared->undo_ticks,
        .undo_ready=(uint32_t *)(void *)shared->undo_ready,.live_images=v->images,.live_terrain=v->terrain,
        .saved_images=m->saved_images,.saved_terrain=m->saved_terrain,
        .live_bytes={v->canal_water,v->properties,v->edges,saved->destinations[14]},
        .saved_bytes={m->saved_bytes[0],m->saved_bytes[1],m->saved_bytes[2],m->saved_bytes[3]}};
    m->entry_points=(PharaohConstructionEntryPoints){
        scenario->short_entry_x,scenario->short_entry_y,
        scenario->wide_entry_x,scenario->wide_entry_y};
    pharaoh_mission_scene_bind_info_industry_world(scene,&m->industry,&m->food_supply,&m->house_water);
    m->basic=(PharaohConstructionBasicWarnings){.editor_active=(const uint32_t *)(const void *)cells->editor_active,
        .warnings=&messages->warnings,.models=h->building_models,.players=v->players,
        .current_player=v->current_player,.map=&m->map_view,
        /* These are the live 705AF0 per-type counters consumed by the
         * pre-commit warning sequence (4E3100..4E3200).  The warnings run
         * before construction_load(), so they cannot be recovered from the
         * newly allocated building. */
        .granary_count=(const int32_t *)(const void *)&counts->total[71],
        .booth_count=(const int32_t *)(const void *)&counts->total[31],
        .bandstand_count=(const int32_t *)(const void *)&counts->total[30],
        .pavilion_count=(const int32_t *)(const void *)&counts->total[33],
        .fort_count=(const int32_t *)(const void *)&counts->total[40],
        .native_mode_784bbc=pharaoh_saved_scene_native_symbol(saved,
            PHARAOH_SCENE_NATIVE_FOOD_EDITOR,sizeof(uint32_t)),
        .food_supply=&m->food_supply};
    m->housing_warnings=(PharaohHousingWarningContext){.editor_active=(const uint32_t *)(const void *)cells->editor_active,
        .scenario_mode=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_SCENARIO_MODE,4),
        .current_player=current_player,.mission_id=&h->settings.mission_id,
        .cities=(const PharaohHousingWarningCity *)(const void *)v->players,
        .warnings=&messages->warnings};
    m->housing=(PharaohHousingConstructionContext){.allocation=&m->allocation,
        .food_warnings=&m->basic,.housing_warnings=&m->housing_warnings,.routing=routing,
        .house_image=&h->sprite_tags[305].image_index,
        .placed_count=shared->placed_count,.map_changed=&h->graphics.redraw_requested};
    m->alert=(PharaohConstructionAlertContext){
        (PharaohConstructionAlertFormation *)formations,&m->distance_x,&m->distance_y};
    /* Road and canal routes: EED760/F203A0 with the citizen grid EE0C50. */
    {
        const PharaohSpriteGroupRecord *const groups=
            (const PharaohSpriteGroupRecord *)(const void *)h->sprite_tags;
        PharaohRoutingSearchState *const search=pharaoh_mission_scene_route_search(scene);
        m->route_queries=(PharaohConstructionRouteQueries){.terrain=v->terrain,
            .image_ids=(const int32_t *)(const void *)surface->image_ids,
            .orientation=surface->orientation,.building_ids=v->building_ids,.buildings=v->buildings,
            .flood_tiles=surface->flood_tiles,.height_values=surface->height_values,
            .property_flags=v->properties,.distances=(const uint32_t *)(const void *)search->distance,
            .road_flags=surface->adjacent,
            .group_f56b84=(const int32_t *)(const void *)&groups[506].first_image,
            .group_f56c34=(const int32_t *)(const void *)&groups[528].first_image,
            .group_f56cd4=(const int32_t *)(const void *)&groups[548].first_image,
            .group_f5695c=(const int32_t *)(const void *)&groups[437].first_image,
            .group_f56c44=(const int32_t *)(const void *)&groups[530].first_image,
            .group_f56c94=(const int32_t *)(const void *)&groups[540].first_image};
        m->route_distances=(PharaohConstructionRouteContext){.queries=&m->route_queries,
            .map_origin=(const int32_t *)(const void *)&geometry->grid_start,.routing=routing->citizen,
            .distances=(uint32_t *)(void *)search->distance,.queue=(uint32_t *)(void *)search->queue_items,
            .marks=shared->route_marks,.start=shared->route_start,.head=shared->route_head,
            .tail=shared->route_tail,.calls=shared->route_calls};
    }
    m->route_fill=(PharaohLandRouteFillContext){&m->route_distances,surface->geometry,
        &surface->geometry->diamond_x_min,&surface->geometry->diamond_y_min};
    m->route_walk=(PharaohRouteWalkContext){.tiles=shared->roads,.queries=&m->route_queries,
        .map_origin=(const int32_t *)(const void *)&geometry->grid_start,
        .distances=m->route_distances.distances,.current_tile=&m->walk_tile,
        .preferred_directions=route_preferred_directions,
        .tile_deltas=pharaoh_lifecycle_neighbour_offsets,.coordinate_deltas=route_coordinate_deltas};
    m->routes=(PharaohConstructionRouteActionsContext){.fill=&m->route_fill,.walk=&m->route_walk,
        .backup=&m->undo,.cleared=v->canal_water,.routing=routing,
        .map_changed=&h->graphics.redraw_requested};
    /* Wall prices 705F94 and 7078E4 are the model rows 6 and 168. */
    m->terrain_cursor=(PharaohMapAreaCursor){surface->area_x,surface->area_y,surface->area_offset};
    m->wall_tiles=(PharaohWallTilePlacementContext){.surface=surface,
        .placed_count=shared->placed_count,.upgrade_credit=&m->credit,
        .base_price=&h->building_models[6].cost,.first_upgrade_price=&h->building_models[168].cost};
    m->walls=(PharaohWallConstructionContext){.tiles=&m->wall_tiles,.backup=&m->undo,
        .cleared=v->canal_water,.entry_points=&m->entry_points,.routing=routing,
        .map_changed=&h->graphics.redraw_requested};
    m->paint=(PharaohSurfacePaintContext){.surface=surface,.backup=&m->undo,
        .cleared=v->canal_water,.entry_points=&m->entry_points,.placed_count=shared->placed_count};
    m->footprint=(PharaohConstructionFootprintContext){.surface=surface,
        .rows=shared->tile_rows,.columns=shared->tile_columns,.placement_ok=cells->place_ok,
        .blocking_objects=(const uint16_t *)(const void *)v->walker_ids,
        .raw_orientation=shared->raw_orientation,.adjusted_orientation=shared->adjusted_orientation,
        .tables=&pharaoh_construction_footprint_tables,.temple_tables=&pharaoh_temple_image_tables};
    m->bridge=(PharaohBridgePlacementContext){&m->bridge_state,routing,v->building_damage_grid};
    m->bridge_removal=(PharaohBridgeRemovalContext){v->terrain,v->building_damage_grid,
        v->properties,v->walker_ids};
    m->pyramid_demolition=(PharaohPyramidDemolitionContext){surface,shared->placed_count};
    pharaoh_windows_game_input_bind_sound(h->game_input,h,&m->sound,&m->sound_device);
    m->demolition=(PharaohDemolitionContext){.surface=surface,.backup=&m->undo,
        .cleared=v->canal_water,.placed_count=shared->placed_count,.state=&m->demolition_state,
        .bridge=&m->bridge_removal,.pyramid=&m->pyramid_demolition,.displaced=shared->displaced,
        .current_player=current_player,.warnings=&messages->warnings,.sound_state=&m->sound,
        .sound_device=&m->sound_device,.routing=routing,.popup=&m->popup,
        .native_records_7900c0=(uint8_t (*)[196])(void *)v->storages,
        .native_records_9783a4=pharaoh_saved_scene_native_symbol(saved,
            PHARAOH_SCENE_NATIVE_DOCK_QUEUES,28),
        .ferry_queues=shared->ferry_queues};
    m->venue.citizen_routing=routing->citizen;
    m->entertainment=(PharaohEntertainmentConstructionContext){.allocation=&m->allocation,
        .venue_tiles=&m->venue,.backup=&m->undo,
        .players=(PharaohEntertainmentPlayer *)(void *)v->players,
        .selection_x=(const uint32_t *)(const void *)cells->anchor_x,
        .selection_y=(const uint32_t *)(const void *)cells->anchor_y,
        .occupancy=m->venue_occupancy,
        .bandstand_ranks=pharaoh_entertainment_bandstand_ranks,
        .pavilion_ranks=pharaoh_entertainment_pavilion_ranks,
        .patterns_by_size={pharaoh_entertainment_pattern_2,pharaoh_entertainment_pattern_3,
            pharaoh_entertainment_pattern_4,pharaoh_entertainment_pattern_5},
        .placed_count=shared->placed_count};
    m->access_warnings=(PharaohConstructionAccessWarnings){.editor_active=(const uint32_t *)(const void *)cells->editor_active,
        .warning_shown=&messages->warning_redraw, /* E94E20 */
        .problem_messages=pharaoh_mission_scene_messages(scene)->count_problem,
        .warnings=&messages->warnings,.roads=pharaoh_mission_scene_road_access(scene),
        .map=&m->map_view,.patterns=pharaoh_mission_scene_access_map(scene)->perimeter_offsets};
    /* 78D64C/78D6DC are the scene's service counts; 705AF0 the type totals. */
    m->resource_warnings=(PharaohConstructionResourceWarnings){.editor_active=(const uint32_t *)(const void *)cells->editor_active,
        .industry_active=(const int32_t *)(const void *)counts->services_active,
        .industry_total=(const int32_t *)(const void *)counts->services_total,
        .building_totals=(const int32_t *)(const void *)counts->total,
        .supply=pharaoh_mission_scene_build_menu(scene)->supply,
        .objects=(const PharaohEmpireObjectRecord *)(const void *)v->empire_objects,
        .warnings=&messages->warnings,.definitions=pharaoh_monument_definitions,
        .goal_definition_ids=pharaoh_saved_scene_native_symbol(saved,
            PHARAOH_SCENE_NATIVE_GOAL_DEFINITIONS,6)};
    m->calendar=(PharaohEventCalendarView){shared->scenario_start_year,shared->year,shared->month};
    m->military_warnings=(PharaohConstructionMilitaryWarnings){.editor_active=(const uint32_t *)(const void *)cells->editor_active,
        .invasion_warning_shown=pharaoh_saved_scene_native_symbol(saved,
            PHARAOH_SCENE_NATIVE_LEGION_COUNT,4), /* BCB9B4 */
        .events=(PharaohScenarioEvent *)(void *)(shared->events+4),
        .event_count=(const int32_t *)(const void *)shared->events,
        .current_player=v->current_player,.invasion_search_flag=shared->invasion_search_flag,
        .current_event_index=shared->current_event_index,.calendar=&m->calendar,
        .players=v->players,.warnings=&messages->warnings};
    /* Building image publication shares these owners with the scene's loader. */
    {
        PharaohConstructionLoadOperations *const operations=
            pharaoh_mission_scene_construction_operations(scene);
        operations->user_data=m;
        operations->farm_update_image=farm_update_image;
        operations->temple_complex_create=construction_temple_complex_create;
        operations->sun_temple_create=construction_sun_temple_create;
        operations->library_place=construction_library_place;
        operations->caesareum_place=construction_caesareum_place;
        operations->abu_simbel_place=construction_abu_simbel_place;
        operations->lighthouse_place=construction_lighthouse_place;
        operations->mausoleum_place=construction_mausoleum_place;
        operations->small_tomb_place=construction_small_tomb_place;
        operations->medium_tomb_place=construction_medium_tomb_place;
        operations->large_tomb_place=construction_large_tomb_place;
        operations->grand_tomb_place=construction_grand_tomb_place;
        pharaoh_scene_bind_monument_construction(pharaoh_mission_scene_monument_images(scene),
            &m->allocation,operations->support_user_data);
        operations->water_determine_orientation_size2=
            construction_water_determine_orientation_size2;
        load->allocation=&m->allocation;
        /* 0x006059D4..0x006059E8: end and start cells, drag flag and tool. */
        if(cells->end_y==cells->start_y+1&&cells->start_x==cells->start_y+2&&
            cells->end_x==cells->start_y+3&&(void *)cells->drag_started==(void *)(cells->start_y+4)&&
            cells->tool==cells->start_y+5)
            load->monument_selections=(uint32_t *)(void *)cells->start_y;
        m->cancel=(PharaohConstructionInputContext){.current_window=cells->current_window,
            .redraw=&h->graphics.redraw_requested,.tool=cells->tool,
            .drag_started=cells->drag_started,.start_x=cells->start_x,.end_x=cells->end_x,
            .start_y=cells->start_y,.end_y=cells->end_y,.ferry_state=cells->ferry_state,
            .ferry_first_building=cells->ferry_first_building,.buildings=surface->buildings};
        load->cancel=&m->cancel;
        load->house_images=&pharaoh_house_image_initial_data;
        load->venue_tiles=&m->venue;
        load->terrain_cursor=&m->terrain_cursor;
        load->water_orientation=(const uint32_t *)(const void *)shared->raw_orientation;
        load->water_image_offset=(const uint32_t *)(const void *)shared->adjusted_orientation;
        load->water_footprint=&m->water_footprint;
        load->water_lift_images=&m->water_lift_images;
        m->water_orientation=(PharaohWaterOrientationMap){.terrain=v->terrain,
            .flood_tiles=(const struct PharaohFloodTile *const *)(const void *)surface->flood_tiles,
            .origin=&geometry->grid_start,.width=&geometry->width,.height=&geometry->height,
            .view_orientation=surface->orientation,
            .footprint_offsets=pharaoh_water_size3_footprint_offsets,
            .orientation_masks=pharaoh_water_size3_orientation_masks,
            .access_offsets=pharaoh_water_size3_access_offsets,
            .raw_orientation=shared->raw_orientation,.adjusted_orientation=shared->adjusted_orientation};
        load->water_orientation_map=&m->water_orientation;
        load->dock_count=(uint32_t *)(void *)shared->dock_count;
        load->ferry_state=cells->ferry_state;load->first_ferry=cells->ferry_first_building;
    }
    /* Temple complex site 0x004C3730 for the commit of tools 65-69: view 0x00BCA2E0
       and the placement rotation 0x00BC9714. */
    m->temple_site=(PharaohTempleComplexSiteContext){.map=&m->map_view,
        .walker_ids=v->walker_ids,.entry_points=&m->entry_points,
        .orientation=surface->orientation,
        .construction_orientation=(const int32_t *)(const void *)shared->rotation};
    m->commit=(PharaohConstructionCommitContext){.allocation=&m->allocation,.creation=load,
        .water_orientation=&m->water_orientation,
        .cities=(PharaohConstructionCommitCity *)(void *)v->players,
        .models=h->building_models,.backup=&m->undo,.entry_points=&m->entry_points,
        .requirements=&m->requirements,.terrain_rule=&m->terrain_rule,
        .cost=shared->placement_cost,.credit=&m->credit,.count=shared->placed_count,.size=&m->size,
        .native_bc9720=&m->commit_state,.editor_mode=&m->editor_mode,
        .selected_cell=(const uint32_t *)(const void *)cells->anchor_tile,
        .spent_23=&m->spent[0],.spent_26=&m->spent[1],.spent_30=&m->spent[2],
        .native_705c1c=(const int32_t *)(const void *)&counts->total[75],
        .native_bcb9b0=shared->dock_count,
        .native_bcb9b4=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_LEGION_COUNT,4),
        .native_705c6c=(uint32_t *)(uintptr_t)&counts->total[95],.native_bca314=&m->ferry_landing_ok,
        .native_bca315=&m->ferry_link_accepted,.placement_byte=cells->selection_locked,
        .undo_cursor=shared->undo_cursor,.undo_ticks=shared->undo_ticks,
        .undo_ready=shared->undo_ready,.redraw=&h->graphics.redraw_requested,
        .basic=&m->basic,.housing=&m->housing,.resources=&m->resource_warnings,
        .access=&m->access_warnings,.military=&m->military_warnings,.demolition=&m->demolition,
        .routes=&m->routes,.walls=&m->walls,.paint=&m->paint,.bridge=&m->bridge,
        .entertainment=&m->entertainment,.footprint=&m->footprint,.dock=shared->dock_access,
        .temple_site=&m->temple_site,
        /* Pyramid 183: 0x004ECEC0 over the preview tables bound with the ghost and the
           size selector 0x005E6970 (bytes at 0x00473E8F). */
        .pyramid_preview=&m->pyramid_preview,
        .pyramid_tool=pharaoh_mission_scene_pyramid_size_selector(scene),
        .gatehouse_parts=pharaoh_temple_image_tables.gate_parts,
        .monument_site=&monuments->site,.mausoleum=&monuments->mausoleum_projection,.sun_parts=pharaoh_sun_temple_parts, /* 0x00601DD8 */
        .sun_progress=pharaoh_mission_scene_complex_progress(scene),
        .abu_simbel={&monuments->placement[PHARAOH_SCENE_MONUMENT_ABU_SIMBEL],
            &monuments->abu_simbel_object,pharaoh_scene_monument_no_progress},
        .library={&monuments->placement[PHARAOH_SCENE_MONUMENT_LIBRARY],
            &monuments->library_object,pharaoh_scene_monument_no_progress},
        .caesareum={&monuments->placement[PHARAOH_SCENE_MONUMENT_CAESAREUM],
            &monuments->caesareum_object,pharaoh_scene_monument_no_progress},
        .lighthouse={&monuments->placement[PHARAOH_SCENE_MONUMENT_LIGHTHOUSE],
            &monuments->lighthouse,pharaoh_scene_monument_no_progress},
        /* Royal tombs: vtable +0x10 0x00547DE0 and +0x0C 0x004E52D0. */
        .small_tomb={&monuments->tomb_placement[0],monuments->tomb_object[0],pharaoh_scene_monument_no_progress},
        .medium_tomb={&monuments->tomb_placement[1],monuments->tomb_object[1],pharaoh_scene_monument_no_progress},
        .large_tomb={&monuments->tomb_placement[2],monuments->tomb_object[2],pharaoh_scene_monument_no_progress},
        .grand_tomb={&monuments->tomb_placement[3],monuments->tomb_object[3],pharaoh_scene_monument_no_progress},
        .slots=pharaoh_mission_scene_monument_slots(scene),
        .alert=&m->alert,.routing=routing,.walkers=v->walkers,.storage=&m->storage};
    {
        /* Player 0's withdrawn/stored DWORDs 0x00EA60D0/0x00EA6160 and cursor
           0x00EA3FC2; withdraw_city substitutes them per player. */
        const uint32_t *const groups=(const uint32_t *)(const void *)&h->sprite_tags[0].image_index;
        m->storage=(PharaohStorageWithdrawContext){.buildings=v->buildings,
            .tile_images=surface->image_ids,
            .pile_image_first=groups+(0x00f566bcu-0x00f55bb4u)/4u,
            .extended_pile_image_first=groups+(0x00f57204u-0x00f55bb4u)/4u,
            .empty_image=groups+(0x00f566b4u-0x00f55bb4u)/4u};
    }
    m->connection=(PharaohConstructionConnectionContext){.backup=&m->undo,.footprint=&m->footprint,
        .routes=&m->route_distances,.walk=&m->route_walk,
        .models=h->building_models,.footprints=surface->footprints,
        .cleared=v->canal_water,.drag_started=cells->drag_started,
        .start_status=&m->start_status,.end_status=&m->end_status,
        .delta_x=&m->delta_x,.delta_y=&m->delta_y,.preview_cost=&m->preview_cost};
    m->preview=(PharaohConstructionPreviewContext){.commit=&m->commit,
        .connection=&m->connection,
        .cities=(const PharaohConstructionPreviewCity *)(const void *)v->players,
        /* Ferry 136 in 0x0046FEF0: landing 0x00486CF0 and route 0x00486A30,
           the queries the ferry ghost refreshes each frame. */
        .ferry_route=&m->ferry_route,.ferry_landings=&m->ferry_landings,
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
        .input_locked=cells->game_paused!=NULL?cells->game_paused:&m->game_paused,
        .bytes_ab623c=v->elevation_grid,
        .start_y=cells->start_y,.end_y=cells->end_y,.start_x=cells->start_x,.end_x=cells->end_x,
        .byte_605798=&m->drag_refresh,.current_window=cells->current_window,
        .redraw=&h->graphics.redraw_requested,.first_tile=&m->first_tile,
        .initial_cell_byte=&m->initial_cell_byte,.drag_started=cells->drag_started,
        .tool=cells->tool,.ferry_state=cells->ferry_state,
        .ferry_first_building=cells->ferry_first_building,.buildings=v->buildings,
        .undo=&m->undo,.routes=&m->route_distances};
    m->drag=(PharaohCityConstructionDragContext){.input=&m->input,
        .selected_cell=(const uint32_t *)(const void *)cells->anchor_tile,
        .map_x=cells->anchor_x,.map_y=cells->anchor_y,
        .placement_locked=cells->selection_locked,
        .editor_active=cells->editor_active,
        .fallback_cell=&m->fallback_cell,.preview=&m->preview};
    m->finish=(PharaohConstructionFinishContext){.input=&m->input,.commit=&m->commit,
        .editor=&m->editor,.selection_tile=surface->current_tile,
        .fallback_tile=&m->fallback_cell,.orientation=routing->map_orientation};
    {
        const PharaohMonumentSlotContext *const goals=pharaoh_mission_scene_monument_slots(scene);
        if(goals->goal_definition_ids!=NULL) {
            char line[96];
            (void)snprintf(line,sizeof line,"LostTomb: monument goals %d %d %d\n",
                goals->goal_definition_ids[0],goals->goal_definition_ids[1],goals->goal_definition_ids[2]);
            pharaoh_windows_diagnostic_log(line);
        }
    }
    /* Undo 0x00485230 restores the cells 0x00484F60 saved: the same
       state, grids and records as m->undo, in its own member order. */
    m->undo_state=(PharaohCityUndoState){
        .ready=(const uint32_t *)(const void *)shared->undo_ready,
        .available=scene_undo->available,.cost=shared->undo_cursor,
        .count=scene_undo->count,.saved_tool=shared->undo_tool,
        .resources=m->costs,.building_ids=scene_undo->ids,
        .building_backup=scene_undo->backup};
    m->undo_maps=(PharaohCityUndoMaps){.terrain=v->terrain,.images=v->images,
        .canals=v->canal_water,.bitfields=v->properties,
        .sprites=saved->destinations[14],.edges=v->edges,
        .saved_terrain=m->saved_terrain,.saved_images=m->saved_images,
        .saved_canals=m->saved_bytes[0],.saved_bitfields=m->saved_bytes[1],
        .saved_sprites=m->saved_bytes[3],.saved_edges=m->saved_bytes[2]};
    /* 0x0046B320, 0x0046F030 and 0x0046A320 after the restore. */
    m->undo_maintenance=(PharaohCityUndoMaintenanceContext){
        .support=pharaoh_mission_scene_construction_support(scene),
        .allocation=&m->allocation,
        .highest_building_id=(const int32_t *)(const void *)m->allocation.highest_id};
    m->undo_backups=(PharaohCityUndoLiveContext){.state=&m->undo_state,
        .maps=&m->undo_maps,.maintenance=&m->undo_maintenance,
        .pyramid=&m->pyramid_demolition,.capture=scene_undo};
    pharaoh_windows_simulation_bind_undo_backups(simulation,&m->undo_backups);
    return m;
}

void pharaoh_windows_city_construction_distance_cells(
    PharaohWindowsCityConstruction *m, uint32_t **x, uint32_t **y)
{
    *x = m != NULL ? &m->distance_x : NULL;
    *y = m != NULL ? &m->distance_y : NULL;
}

uint32_t *pharaoh_windows_city_construction_preview_cost(PharaohWindowsCityConstruction *m)
{
    return m != NULL ? &m->preview_cost : NULL;
}

PharaohWindowsUnitSelectionCells pharaoh_windows_city_construction_unit_selection(
    PharaohWindowsCityConstruction *m)
{
    if (m == NULL) return (PharaohWindowsUnitSelectionCells){0};
    return (PharaohWindowsUnitSelectionCells){&m->selected_legion, &m->selected_warship,
        &m->warship_active, &m->selected_transport, &m->transport_active};
}

void pharaoh_windows_city_construction_destroy(PharaohWindowsCityConstruction *m)
{
    if(m==NULL) return;
    if(m->simulation!=NULL) pharaoh_windows_simulation_bind_undo_backups(m->simulation,NULL);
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
    s->variation=m->shared.rotation;
    s->selected_cell=(uint32_t *)(void *)m->cells.anchor_tile;
    s->anchor_cell=surface->current_tile;
    s->selection_locked=m->cells.selection_locked;
    /* The editor's process cells 0x00605A1C..0x00605A34 and the scenario's
       animal choice 0x00784B94 (chunk 75). */
    PharaohWindowsEditorCells *const editor=pharaoh_windows_editor_cells();
    PharaohScenarioMetadata *const scenario=(PharaohScenarioMetadata *)(void *)
        pharaoh_mission_scene_storage(m->scene)->view.metadata;
    s->editor_entry_point=&editor->entry_point;
    s->editor_category=&editor->tool;
    s->editor_brush_size=&editor->brush_size;
    s->editor_invasion_point=&editor->invasion_point;
    s->editor_special_point=&editor->special_point;
    s->editor_river_point=&editor->river_point;
    s->editor_other_point=&editor->other_point;
    s->editor_animal=&scenario->predator_variant;
    s->obelisk_size=&m->obelisk_size;
    s->pyramid_choice=&m->pyramid_choice;
    s->cities=(PharaohConstructionCommitCity *)(void *)
        pharaoh_mission_scene_storage(m->scene)->view.players;
    s->sprite_libraries=load->libraries;
    s->sphinx_stage_library_names=load->sphinx_stage_names;
    s->sphinx_fixed_library_name=load->sphinx_fixed_library;
}

PharaohEditorTerrainContext *pharaoh_windows_city_construction_editor_terrain(
    PharaohWindowsCityConstruction *m)
{
    return m!=NULL&&m->editor.surface!=NULL?&m->editor:NULL;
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

/* 0x005E44D0: part tile order of the monument previews by footprint cell. */
static const int32_t ghost_part_tile_order[36]={0,1,4,9,16,25,2,3,6,11,18,27,
    5,7,8,13,20,29,10,12,14,15,22,31,17,19,21,23,24,33,26,28,30,32,34,35};

/* 0x0060323C..0x006032E4: the special-part tile order 0x00603258 of the royal
   tomb previews with the seven words before it, which its orientation
   cases can index. */
static const int32_t ghost_special_tile_order[43]={-29,187,-29,82,-96,170,-100,
    0,1,4,9,16,25,2,3,6,11,18,27,5,7,8,13,20,29,10,12,14,15,22,31,
    17,19,21,23,24,33,26,28,30,32,34,35};

static void ghost_sun_temple(void *data) /* 0x00541C00 */
{
    const PharaohWindowsCityConstruction *const m=data;
    pharaoh_ghost_draw_sun_temple(&m->ghost_parts);
}
/* vtable +0x10 of the previewed object, reached through its placement view. */
static uint8_t ghost_accept(void *object,uint32_t terrain,int32_t part)
{
    const PharaohMonumentPlacementObject *const p=object;
    return p->predicate(p,terrain,part);
}
/* 0x004E5490 for the library, caesareum and Abu Simbel members. */
static void ghost_preview_parts(void *data,PharaohMonumentObjectHeader *object,
    PharaohProjectionRecord *parts,int32_t count)
{
    const PharaohWindowsCityConstruction *const m=data;
    PharaohSceneMonumentImages *const o=pharaoh_mission_scene_monument_images(m->scene);
    const int32_t k=object==&o->library_object.header?PHARAOH_SCENE_MONUMENT_LIBRARY:
        object==&o->caesareum_object.header?PHARAOH_SCENE_MONUMENT_CAESAREUM:
        PHARAOH_SCENE_MONUMENT_ABU_SIMBEL;
    pharaoh_monument_preview_parts_live(&m->ghost_preview,&o->placement[k],parts,count);
}
static void ghost_library(void *data) /* 0x0040D870 */
{
    const PharaohWindowsCityConstruction *const m=data;
    pharaoh_library_update_part_views(&m->ghost_monument,
        &pharaoh_mission_scene_monument_images(m->scene)->library_object);
}
static void ghost_caesareum(void *data) /* 0x00416F90 */
{
    const PharaohWindowsCityConstruction *const m=data;
    pharaoh_caesareum_update_part_views(&m->ghost_monument,
        &pharaoh_mission_scene_monument_images(m->scene)->caesareum_object);
}
static void ghost_abu_simbel(void *data) /* 0x00401420 */
{
    const PharaohWindowsCityConstruction *const m=data;
    pharaoh_abu_simbel_update_part_views(&m->ghost_monument,
        &pharaoh_mission_scene_monument_images(m->scene)->abu_simbel_object);
}

/* 0x004E6610: the lighthouse forwards its two parts (+0x4C) to 0x004E5490. */
static void ghost_lighthouse(void *data)
{
    const PharaohWindowsCityConstruction *const m=data;
    PharaohSceneMonumentImages *const o=pharaoh_mission_scene_monument_images(m->scene);
    pharaoh_monument_preview_parts_live(&m->ghost_preview,&o->placement[PHARAOH_SCENE_MONUMENT_LIGHTHOUSE],
        (const PharaohProjectionRecord *)(const void *)pharaoh_lighthouse_parts,2);
}

/* The sphinx ghost tables: second/third part offsets 0x005CDFA8/0x005CDFB8,
   the image steps 0x005D28B4..0x005D2913, and the zero BSS rows
   0x007756AC/0x007756CC that nothing in the executable writes. */
static const int32_t ghost_triple_second[4]={6,6,6,6},ghost_triple_third[4]={12,12,12,12};
static const int32_t ghost_triple_step_a[4][2]={{3,3},{3,-3},{-3,-3},{-3,3}};
static const int32_t ghost_triple_step_b[4][2]={{6,6},{6,-6},{-6,-6},{-6,6}};
static const int32_t ghost_triple_extra_a[4]={6,6,-6,-5},ghost_triple_extra_b[4]={12,12,-12,-10};
static const int32_t ghost_triple_zero[4][2]={{0,0},{0,0},{0,0},{0,0}};
static void triple_tile_to_pixel(void *data,int32_t x,int32_t y,int32_t *px,int32_t *py)
{
    const PharaohWindowsCityConstruction *const m=data;
    const PharaohCityViewContext *const view=pharaoh_mission_scene_view(m->scene);
    pharaoh_city_view_tile_to_pixel(view->state,view->projection,view->map_bounds,x,y,px,py);
}
static uint8_t triple_outside_map(void *data,int32_t x,int32_t y,int32_t size)
{
    const PharaohWindowsCityConstruction *const m=data;
    return (uint8_t)pharaoh_map_grid_size_reaches_outside(
        pharaoh_mission_scene_surface(m->scene)->geometry,x,y,size);
}
static void triple_draw_image(void *data,int32_t image,int32_t x,int32_t y)
{(void)pharaoh_image_draw(((PharaohWindowsCityConstruction *)data)->ghost_images,image,x,y);}
static void triple_draw_top(void *data,int32_t image,int32_t x,int32_t y)
{(void)pharaoh_image_draw_isometric_top(&((PharaohWindowsCityConstruction *)data)->ghost_upper,image,x,y);}
/* Fort ghost tables 0x005D0B50/0x005D0B14 (part sizes), 0x005CDF78 (second
   part grid offset), 0x005D27E4/0x005D2804 (steps) and 0x005D2824 (x extra),
   read from the pinned EXE. */
static const int32_t ghost_paired_first_size=3,ghost_paired_second_size=4;
static const int32_t ghost_paired_second[4]={-225,-224,4,3};
static const int32_t ghost_paired_step_b[4][2]={{2,1},{1,-3},{-2,-2},{-2,1}};
static const int32_t ghost_paired_step_a[4][2]={{0,0},{1,1},{0,0},{1,1}};
static const int32_t ghost_paired_extra[4]={4,3,-4,-3};

static void triple_draw_masked(void *data,int32_t image,int32_t x,int32_t y,uint32_t mask)
{(void)pharaoh_image_draw_masked(((PharaohWindowsCityConstruction *)data)->ghost_images,image,x,y,mask);}
/* Venue ghost tile orders by view orientation, read from the pinned EXE. */
static const int32_t ghost_venue_1f[4][4]={ /* 0x005D2078 */
    {0,1,2,3},
    {2,0,3,1},
    {3,2,1,0},
    {1,3,0,2},
};
static const int32_t ghost_venue_1e[4][9]={ /* 0x005D20B8 */
    {0,1,2,3,4,5,6,7,8},
    {6,3,0,7,4,1,8,5,2},
    {8,7,6,5,4,3,2,1,0},
    {2,5,8,1,4,7,0,3,6},
};
static const int32_t ghost_venue_21[4][16]={ /* 0x005D2148 */
    {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},
    {12,8,4,0,13,9,5,1,14,10,6,2,15,11,7,3},
    {15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0},
    {3,7,11,15,2,6,10,14,1,5,9,13,0,4,8,12},
};
static const int32_t ghost_venue_d1[4][25]={ /* 0x005D2248 */
    {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24},
    {20,15,10,5,0,21,16,11,6,1,22,17,12,7,2,23,18,13,8,3,24,19,14,9,4},
    {24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0},
    {4,9,14,19,24,3,8,13,18,23,2,7,12,17,22,1,6,11,16,21,0,5,10,15,20},
};

static uint32_t venue_site_valid(void *data,int32_t kind) /* 0x0043F410 */
{
    const PharaohWindowsCityConstruction *const m=data;
    return pharaoh_entertainment_site_valid(&m->entertainment,(PharaohEntertainmentKind)kind);
}

static void venue_fill_road_grid(void *data,int32_t x,int32_t y,int32_t kind) /* 0x004413B0 */
{
    PharaohWindowsCityConstruction *const m=data;
    const PharaohMapTerrainView *const map=m->entertainment.allocation->surface->map;
    pharaoh_construction_venue_fill_road_grid(m->venue_occupancy,map->terrain,(int32_t)map->origin,
        x,y,kind);
}

static int32_t venue_select_slot(void *data,int32_t x,int32_t y,int32_t *out_x,int32_t *out_y,
    int32_t kind,int32_t part) /* 0x00441130 */
{
    const PharaohWindowsCityConstruction *const m=data;
    return (int32_t)pharaoh_entertainment_select_slot(&m->entertainment,x,y,out_x,out_y,
        (PharaohEntertainmentKind)kind,(PharaohEntertainmentKind)part);
}

static void venue_images(void *data,int32_t direction,int32_t *first,int32_t *second) /* 0x004405C0 */
{
    const PharaohWindowsCityConstruction *const m=data;
    const PharaohSpriteGroupRecord *const groups=
        (const PharaohSpriteGroupRecord *)(const void *)m->host->sprite_tags;
    pharaoh_venue_orientation_images(*pharaoh_mission_scene_surface(m->scene)->orientation,
        &groups[361].first_image,direction,first,second);
}

static void ghost_venue(void *data,int32_t kind) /* 0x0043F5B0 */
{
    const PharaohWindowsCityConstruction *const m=data;
    pharaoh_venue_ghost_draw(&m->ghost_venue,&m->ghost_venue_operations,kind);
}

static int32_t lift_orientation(void *data,int32_t x,int32_t y,int32_t rotate,int32_t lift) /* 0x0047CC70 */
{
    PharaohWindowsCityConstruction *const m=data;
    return pharaoh_map_water_determine_orientation_size2(&m->footprint,x,y,(uint32_t)rotate,
        (uint8_t)lift);
}

static uint8_t lift_region_blocked(void *data,int32_t x,int32_t y,int32_t w,int32_t h,
    uint32_t mask) /* 0x004893C0 */
{
    const PharaohWindowsCityConstruction *const m=data;
    return (uint8_t)pharaoh_region_has_blocking_tile(pharaoh_mission_scene_occupancy(m->scene),
        x,y,w,h,mask);
}

static int32_t lift_image(void *data,int32_t variant,int32_t mode) /* 0x00487D30 */
{
    const PharaohWindowsCityConstruction *const m=data;
    return pharaoh_map_water_lift_image(&m->water_lift_images,variant,mode);
}

static int32_t lift_orientation_ferry(void *data,int32_t x,int32_t y,uint32_t rotate,uint8_t allow)
{
    return lift_orientation(data,x,y,(int32_t)rotate,(int32_t)allow);
}

static int32_t water3_orientation(void *data,int32_t x,int32_t y,int32_t mode) /* 0x0047D060 */
{
    PharaohWindowsCityConstruction *const m=data;
    return pharaoh_map_water_determine_orientation_size3(&m->water_orientation,x,y,(uint8_t)mode);
}

static void ghost_water_lift(void *data,int32_t unused,int32_t mode) /* 0x0043DD70 */
{
    const PharaohWindowsCityConstruction *const m=data;
    if(m->ghost_tool.tools==NULL) return;
    pharaoh_water_lift_ghost_draw(&m->ghost_lift,&m->ghost_lift_operations,unused,mode);
}

static void ghost_water3(void *data,int32_t image_group) /* 0x0043DF10 */
{
    const PharaohWindowsCityConstruction *const m=data;
    pharaoh_water_building_ghost3_draw(&m->ghost_water3,image_group);
}

static void ghost_editor_tool(void *data) /* 0x0043E090 */
{
    const PharaohWindowsCityConstruction *const m=data;
    if(m->ghost_tool.tools==NULL) return;
    pharaoh_editor_tool_ghost_draw(&m->ghost_tool);
}

static int16_t ghost_async_key(int32_t key) /* IAT 0x0056F1E4 */
{return (int16_t)GetAsyncKeyState(key);}

static void ghost_rotating(void *data) /* 0x00441F80 */
{
    const PharaohWindowsCityConstruction *const m=data;
    if(m->ghost_rotating.building_properties==NULL) return;
    pharaoh_rotating_building_ghost_draw(&m->ghost_rotating,&m->ghost_rotating_operations);
}

/* 0x005E00CC: temple complex anchors, 16 rows by view and rotation; 0x005DF850/
   0x005DF870 middle and end offsets, 0x005DF890/0x005DF8A0 adjusts (pinned EXE). */
static const PharaohTemplePreviewOffset ghost_temple_anchors[16]={{0,-2},{4,2},{2,4},{-2,0},
    {-2,0},{0,-2},{4,2},{2,4},{2,4},{-2,0},{0,-2},{4,2},{4,2},{2,4},{-2,0},{0,-2}};
static const PharaohTemplePreviewOffset ghost_temple_middle[4]={{1,1},{1,-2},{-2,-2},{-2,1}};
static const PharaohTemplePreviewOffset ghost_temple_end[4]={{3,3},{3,-3},{-3,-3},{-3,3}};
static const int32_t ghost_temple_middle_adjust[4]={3,2,-3,-2};
static const int32_t ghost_temple_end_adjust[4]={6,5,-6,-5};

static void ghost_temple_complex(void *data,int32_t type) /* 0x004C0F30 */
{
    const PharaohWindowsCityConstruction *const m=data;
    if(m->ghost_temple.library==NULL) return;
    pharaoh_temple_complex_preview_live(&m->ghost_temple,type);
}

static void ghost_temple_upgrade(void *data,int32_t tool) /* 0x004C2F50 */
{
    const PharaohWindowsCityConstruction *const m=data;
    pharaoh_temple_upgrade_draw_preview_live(&m->ghost_temple_upgrade,tool);
}

/* 0x0047F200: the ghost probes the water span each frame; it writes the
   bridge state 0x00BC96F4..0x00BC9700 that the commit 0x0047F580 reads. */
static const int32_t bridge_neighbor_offsets[8]={-228,-227,1,229,228,227,-1,-229}; /* 0x005F80FC */
static void ghost_bridge_probe(void *data,int32_t x,int32_t y,int32_t mode)
{
    PharaohWindowsCityConstruction *const m=data;
    const PharaohSceneRouting *const routing=pharaoh_mission_scene_routing(m->scene);
    const PharaohSavedGameGeometry *const geometry=pharaoh_mission_scene_geometry(m->scene);
    PharaohBridgeSpanLive span={.origin=&geometry->grid_start,
        .terrain=pharaoh_mission_scene_surface(m->scene)->map->terrain,
        .marks=routing->citizen,.neighbor_offsets=bridge_neighbor_offsets,
        .direction=(int32_t *)(void *)&m->bridge_state.direction,
        .length=(int32_t *)(void *)&m->bridge_state.length,
        .end=(int32_t *)(void *)&m->bridge_state.available,
        .step=(int32_t *)(void *)&m->bridge_state.tile_step,.start=&m->bridge_span_start};
    (void)mode;
    pharaoh_map_find_short_water_span(&span,x,y);
}

static int32_t ferry_is_landing(void *data,int32_t tile) /* 0x00486CF0 */
{
    const PharaohWindowsCityConstruction *const m=data;
    return pharaoh_map_is_ferry_landing_at_offset(&m->ferry_landings,tile);
}

static uint32_t ferry_shore_pattern(void *data,int32_t x,int32_t y,int32_t flags) /* 0x0047CBD0 */
{
    const PharaohWindowsCityConstruction *const m=data;
    (void)flags;
    return pharaoh_map_shore_pattern(m->ferry_route.map,x,y);
}

static uint32_t ferry_route_valid(void *data,int32_t x1,int32_t y1,int32_t x2,int32_t y2,
    uint32_t layout,int32_t orientation,int32_t wanted,uint32_t *path,int32_t *count) /* 0x00486A30 */
{
    const PharaohWindowsCityConstruction *const m=data;
    return pharaoh_construction_ferry_route_is_valid(&m->ferry_route,x1,y1,x2,y2,layout,
        orientation,wanted,path,count);
}

static void ferry_first_landing(void *data,int32_t x,int32_t y,int32_t flags) /* 0x0047F3E0 */
{
    const PharaohWindowsCityConstruction *const m=data;
    (void)flags;
    pharaoh_ferry_scan_crossing(&m->ferry_crossing_scan,x,y);
}

static void ferry_mark_route(void *data,int32_t a,int32_t b) /* 0x0043DD70 */
{
    ghost_water_lift(data,a,b);
}

static void ghost_ferry(void *data) /* 0x0043D300 */
{
    const PharaohWindowsCityConstruction *const m=data;
    if(m->ferry_route.map==NULL||m->ghost_ferry.ghost_group==NULL) return;
    pharaoh_ferry_ghost_draw(&m->ghost_ferry,&m->ghost_ferry_operations);
}

static int32_t surface_draw_masked(void *data,int32_t image,int32_t x,int32_t y,
    uint32_t mask) /* 0x0053F4F0 on the sprite groups 0x00F55BB0 */
{return pharaoh_image_draw_masked(((PharaohWindowsCityConstruction *)data)->ghost_images,image,x,y,mask);}
static void ghost_pyramid(void *data) /* 0x004EDBB0 */
{
    const PharaohWindowsCityConstruction *const m=data;
    if(m->ghost_pyramid.tool==NULL||m->ghost_pyramid.style==NULL) return;
    /* A complex temple's samples go through 0x004ED360 mode 1, which projects
       (0x004F0BA0) and draws (0x0053F4F0) through the surface's render owners. */
    PharaohMapSurfaceContext *const surface=m->pyramid_preview.surface;
    const PharaohMapSurfaceRenderOperations render={data,triple_tile_to_pixel,surface_draw_masked};
    const PharaohMapSurfaceRenderOperations *const previous=surface!=NULL?surface->render:NULL;
    if(surface!=NULL) surface->render=&render;
    pharaoh_pyramid_draw_preview_live(&m->ghost_pyramid);
    if(surface!=NULL) surface->render=previous;
}

static void ghost_gatehouse(void *data) /* 0x004BFCD0 */
{
    const PharaohWindowsCityConstruction *const m=data;
    pharaoh_ghost_draw_gatehouse(&m->ghost_parts);
}

static void ghost_fort(void *data) /* 0x0043D720 */
{
    const PharaohWindowsCityConstruction *const m=data;
    pharaoh_paired_building_ghost_draw(&m->ghost_paired,&m->ghost_paired_operations);
}

static void ghost_sphinx(void *data) /* 0x00441490 */
{
    const PharaohWindowsCityConstruction *const m=data;
    pharaoh_triple_building_ghost_draw(&m->ghost_triple,&m->ghost_triple_operations);
}

/* 0x005456E0/0x00558B80/0x00555E20/0x0054F410: each tomb forwards its parts
   and its shaft part index to 0x00545FC0. */
static void ghost_tomb(const PharaohWindowsCityConstruction *m,int32_t k)
{
    PharaohSceneMonumentImages *const o=pharaoh_mission_scene_monument_images(m->scene);
    pharaoh_monument_preview_special_parts_live(&m->ghost_preview,&o->tomb_placement[k],
        &((const PharaohRoyalTombObjectHead *)(const void *)o->tomb_object[k])->shaft_part,o->tomb_parts[k],
        pharaoh_scene_royal_tomb_part_counts[k]);
}
static void ghost_small_tomb(void *data) {ghost_tomb(data,0);}
static void ghost_medium_tomb(void *data) {ghost_tomb(data,1);}
static void ghost_large_tomb(void *data) {ghost_tomb(data,2);}
static void ghost_grand_tomb(void *data) {ghost_tomb(data,3);}

static void ghost_mausoleum(void *data) /* 0x004DEBE0 */
{
    const PharaohWindowsCityConstruction *const m=data;
    pharaoh_mausoleum_preview_draw_live(&m->ghost_mausoleum);
}

static int16_t ghost_key_state(void *data,int32_t key)
{(void)data;return (int16_t)GetAsyncKeyState(key);}
static int32_t ghost_road_canal(void *data,int32_t tile)
{
    const PharaohWindowsCityConstruction *const m=data;
    const PharaohMapSurfaceContext *const s=pharaoh_mission_scene_surface(m->scene);
    return pharaoh_map_canal_with_road_image(s->image_ids,m->route_queries.group_f56b84,
        s->map->terrain,s->height_values,tile);
}

int32_t pharaoh_windows_city_construction_bind_ghost(PharaohWindowsCityConstruction *m,
    PharaohCityBuildingGhostContext *g,PharaohImageDrawContext *images)
{
    if(m==NULL||!pharaoh_windows_city_construction_tool_bound(*m->cells.tool)) return 0;
    PharaohWindowsStartupHost *const h=m->host;
    PharaohMapSurfaceContext *const s=pharaoh_mission_scene_surface(m->scene);
    const PharaohSavedSceneViews *const v=&pharaoh_mission_scene_storage(m->scene)->view;
    const PharaohSavedGameGeometry *const geometry=pharaoh_mission_scene_geometry(m->scene);
    const PharaohCityViewContext *const view=pharaoh_mission_scene_view(m->scene);
    const PharaohSpriteGroupRecord *const groups=
        (const PharaohSpriteGroupRecord *)(const void *)h->sprite_tags;
    /* 605A48 holds the rule's native entry; the rule itself is the C body. */
    m->terrain_rule_token=m->terrain_rule==pharaoh_construction_terrain_rule_00405b40?0x00405b40u:
        m->terrain_rule==pharaoh_construction_terrain_rule_00405b60?0x00405b60u:
        m->terrain_rule==pharaoh_construction_terrain_rule_00405b80?0x00405b80u:0u;
    m->ghost_operations=(PharaohCityBuildingGhostOperations){
        .road_canal_image_51c460={m,ghost_road_canal},.key_state=ghost_key_state,
        .preview_541c00={m,ghost_sun_temple},.member_40d870={m,ghost_library},
        .member_401420={m,ghost_abu_simbel},.member_416f90={m,ghost_caesareum},
        .member_4e6610={m,ghost_lighthouse},.preview_4debe0={m,ghost_mausoleum},
        .preview_441490={m,ghost_sphinx},.preview_43d720={m,ghost_fort},.preview_43f5b0={m,ghost_venue},
        .preview_43dd70={m,ghost_water_lift},.preview_43df10={m,ghost_water3},
        .preview_43e090={m,ghost_editor_tool},.preview_4bfcd0={m,ghost_gatehouse},.preview_441f80={m,ghost_rotating},.preview_4c0f30={m,ghost_temple_complex},.preview_4c2f50={m,ghost_temple_upgrade},.bridge_probe_47f200={m,ghost_bridge_probe},.preview_43d300={m,ghost_ferry},.preview_4edbb0={m,ghost_pyramid},.member_5456e0={m,ghost_small_tomb},
        .member_558b80={m,ghost_medium_tomb},.member_555e20={m,ghost_large_tomb},
        .member_54f410={m,ghost_grand_tomb}};
    {
        PharaohSceneMonumentImages *const o=pharaoh_mission_scene_monument_images(m->scene);
        const PharaohCityViewportGeometry *const vp=view->state->viewport;
        m->ghost_parts=(PharaohGhostPartsContext){.view=view,.images=images,
            .ghost_image=(const int32_t *)(const void *)&groups[518].first_image, /* 0x00F56BE4 */
            .surface=s,.placement=&o->site,.sun_parts=pharaoh_sun_temple_parts,
            .cursor_cell=(const uint32_t *)(const void *)m->cells.anchor_tile,
            .cursor_x=m->cells.anchor_x,.cursor_y=m->cells.anchor_y,.view_orientation=s->orientation,
            .tile_width=&vp->tile_half_width,.tile_height=&vp->tile_half_height,
            .offset_counts=ghost_footprint_counts,
            .tile_offsets=(const int32_t (*)[2])(const void *)ghost_screen_offsets};
        /* Gatehouse parts 0x004BFE4D..0x004BFEA0: image groups 0x00F55BB4,
           the tint word 0x0070E120 and the upper sprite draw 0x0053F250. */
        m->ghost_parts.image_groups=(const PharaohGhostImageGroup *)(const void *)&groups[0].first_image;
        m->ghost_parts.tint=(uint16_t *)(uintptr_t)images->tint;
        m->ghost_parts.upper=&m->ghost_upper;
        m->ghost_preview=(PharaohPlacementPreviewLive){.view=view->state,.projection=view->projection,
            .geometry=s->geometry,.draw=images,.orientation=s->orientation,
            .tile_height=&vp->tile_half_height,.tile_width=&vp->tile_half_width,
            .anchor=m->cells.anchor_tile,.origin=(const int32_t *)(const void *)&s->map->origin,
            .anchor_x=m->cells.anchor_x,.anchor_y=m->cells.anchor_y,
            .map_x=&s->geometry->diamond_x_min,.map_y=&s->geometry->diamond_y_min,
            .scratch_cell=(int32_t *)(void *)s->current_tile,.terrain=s->map->terrain,
            .cell_offsets=(const int32_t (*)[2])(const void *)s->footprints,
            .pixel_offsets=(const int32_t (*)[2])(const void *)ghost_screen_offsets,
            .base_indices=ghost_part_tile_order,.special_indices=ghost_special_tile_order+7,
            .mask_image=m->ghost_parts.ghost_image,
            .accept=ghost_accept};
        m->ghost_mausoleum=(PharaohMausoleumPreviewLive){.placement=&o->site,
            .projection=&o->mausoleum_projection,.view=view->state,.lookup=view->projection,
            .bounds=view->map_bounds,.drawing=images,.cell=m->cells.anchor_tile,
            .x=m->cells.anchor_x,.y=m->cells.anchor_y,.orientation=s->orientation,
            .tile_width=&vp->tile_half_width,.tile_height=&vp->tile_half_height,
            .image=m->ghost_parts.ghost_image,.counts=ghost_footprint_counts,
            .positions=(const int32_t (*)[2])(const void *)ghost_screen_offsets};
        m->ghost_images=images;
        m->ghost_triple_operations=(PharaohTripleGhostOperations){m,triple_tile_to_pixel,
            triple_outside_map,triple_draw_image,triple_draw_top,triple_draw_masked};
        m->ghost_triple=(PharaohTripleGhostContext){.tile=m->cells.anchor_tile,
            .tile_x=m->cells.anchor_x,.tile_y=m->cells.anchor_y,.orientation=s->orientation,
            .players=(const uint8_t *)(const void *)v->players,
            .current_player=(const uint32_t *)(const void *)v->current_player,
            .terrain=s->map->terrain,.part_size=&ghost_footprint_counts[6], /* 0x005CFCEC */
            .tile_offsets=ghost_footprint_offsets,
            .pixel_offsets=(const int32_t (*)[2])(const void *)ghost_screen_offsets,
            .second_offset=ghost_triple_second,.third_offset=ghost_triple_third,
            .step_a=ghost_triple_step_a,.step_b=ghost_triple_step_b,
            .extra_a=ghost_triple_extra_a,.extra_b=ghost_triple_extra_b,
            .tiles_a=ghost_triple_zero,.tiles_b=ghost_triple_zero,
            .tile_width2=&vp->tile_width,.tile_height2=&vp->tile_height,
            .tile_width3=&vp->tile_half_width,.tile_height3=&vp->tile_half_height,
            .image_a=(const int32_t *)(const void *)&groups[564].first_image, /* 0x00F56D54 */
            .image_b=(const int32_t *)(const void *)&groups[565].first_image,
            .image_c=(const int32_t *)(const void *)&groups[566].first_image,
            .arrow_image=m->ghost_parts.ghost_image,.draw_mask=(uint16_t *)(uintptr_t)images->tint};
        m->ghost_paired_operations=(PharaohPairedGhostOperations){m,triple_tile_to_pixel,
            triple_draw_image,triple_draw_top,triple_draw_masked};
        m->ghost_paired=(PharaohPairedGhostContext){.tile=m->cells.anchor_tile,
            .tile_x=m->cells.anchor_x,.tile_y=m->cells.anchor_y,.orientation=s->orientation,
            .existing_count=(const int32_t *)pharaoh_saved_scene_native_symbol(
                pharaoh_mission_scene_storage(m->scene),PHARAOH_SCENE_NATIVE_LEGION_COUNT,4),
            .players=(const uint8_t *)(const void *)v->players,
            .current_player=(const uint32_t *)(const void *)v->current_player,
            .terrain=s->map->terrain,
            .flood_tiles=(const uint8_t *const *)(const void *)s->flood_tiles,
            .walker_ids=(const int16_t *)(const void *)v->walker_ids,
            .part_sizes=ghost_footprint_counts,
            .first_size=&ghost_paired_first_size,.second_size=&ghost_paired_second_size,
            .tile_offsets=ghost_footprint_offsets,
            .pixel_offsets=(const int32_t (*)[2])(const void *)ghost_screen_offsets,
            .second_tile_offset=ghost_paired_second,.second_step_b=ghost_paired_step_b,
            .second_step_a=ghost_paired_step_a,.second_x_extra=ghost_paired_extra,
            .tile_width2=&vp->tile_width,.tile_height2=&vp->tile_height,
            .tile_width3=&vp->tile_half_width,.tile_height3=&vp->tile_half_height,
            .base_image=(const int32_t *)(const void *)&groups[0x14f].first_image, /* 0x00F5662C */
            .arrow_image=m->ghost_parts.ghost_image,.tool=(const int32_t *)(const void *)m->cells.tool,
            .draw_mask=(uint16_t *)(uintptr_t)images->tint};
        {
            /* 0x005D06E4 is +8 into the 20-byte building properties 0x005D06DC;
               0x00BC96D4 (the editor tool variant) has no host owner and stays 0. */
            static const int32_t no_tool_variant=0;
            const struct PharaohConstructionLoadContext *const load=
                pharaoh_mission_scene_construction(m->scene);
            const int32_t *const treasury=&v->players[*v->current_player].treasury;
            m->ghost_tool=(PharaohEditorToolGhostContext){.view=view,.images=images,
                .upper=&m->ghost_upper,
                .image_groups=(const PharaohGhostImageGroup *)(const void *)&groups[0].first_image,
                .tools=load!=NULL&&load->properties!=NULL?(const PharaohEditorToolImage *)
                    (const void *)((const uint8_t *)(const void *)load->properties+8):NULL,
                .tool=(const int32_t *)(const void *)m->cells.tool,.variant=&no_tool_variant,
                .cursor_x=m->cells.anchor_x,.cursor_y=m->cells.anchor_y,
                .tile_height=&vp->tile_half_height,.blocked_image=m->ghost_parts.ghost_image,
                .tile_offsets=(const int32_t (*)[2])(const void *)ghost_screen_offsets,
                .tint=(uint16_t *)(uintptr_t)images->tint};
            m->ghost_lift_operations=(PharaohWaterLiftGhostOperations){m,lift_orientation,
                lift_region_blocked,lift_image};
            m->ghost_lift=(PharaohWaterLiftGhostState){.tool=&m->ghost_tool,.treasury=treasury,
                .lift_image_base=(const int32_t *)(const void *)&groups[547].first_image, /* 0x00F56CCC */
                .lift_variant=m->footprint.adjusted_orientation,
                .region_blocked=&m->water_lift_images.uses_variant};
            m->ghost_water3=(PharaohWaterGhost3State){.tool=&m->ghost_tool,.treasury=treasury,
                .variant=m->footprint.adjusted_orientation,.user_data=m,
                .orientation=water3_orientation};
        }
        m->ghost_venue_operations=(PharaohVenueGhostOperations){m,venue_site_valid,
            venue_fill_road_grid,venue_select_slot,triple_tile_to_pixel,venue_images,
            triple_draw_image,triple_draw_top,triple_draw_masked};
        m->ghost_venue=(PharaohVenueGhostContext){.tile_x=m->cells.anchor_x,
            .tile_y=m->cells.anchor_y,.orientation=s->orientation,
            .draw_mask=(uint16_t *)(uintptr_t)images->tint,
            .placement_ok=(uint32_t *)(void *)m->cells.place_ok,
            .arrow_image=m->ghost_parts.ghost_image,
            .stage_image=(const int32_t *)(const void *)&groups[383].first_image,   /* 0x00F567AC */
            .pavilion_image=(const int32_t *)(const void *)&groups[317].first_image, /* 0x00F5659C */
            .plaza_image=(const int32_t *)(const void *)&groups[376].first_image,    /* 0x00F56774 */
            .base_1f=(const int32_t *)(const void *)&groups[381].first_image,        /* 0x00F5679C */
            .base_1e=(const int32_t *)(const void *)&groups[327].first_image,        /* 0x00F565EC */
            .base_21=(const int32_t *)(const void *)&groups[319].first_image,        /* 0x00F565AC */
            .base_d1=(const int32_t *)(const void *)&groups[318].first_image,        /* 0x00F565A4 */
            .layout_1f={ghost_venue_1f[0],ghost_venue_1f[1],ghost_venue_1f[2],ghost_venue_1f[3]},
            .layout_1e={ghost_venue_1e[0],ghost_venue_1e[1],ghost_venue_1e[2],ghost_venue_1e[3]},
            .layout_21={ghost_venue_21[0],ghost_venue_21[1],ghost_venue_21[2],ghost_venue_21[3]},
            .layout_d1={ghost_venue_d1[0],ghost_venue_d1[1],ghost_venue_d1[2],ghost_venue_d1[3]}};
        /* Gatehouse preview 0x004BFCD0: tables 0x005DF768/0x005DF778/0x005DF78C/0x005DF810. */
        m->ghost_parts.squares=pharaoh_temple_image_tables.gate_parts;
        m->ghost_parts.part_image_groups=(const int32_t *)(const void *)pharaoh_temple_image_tables.gate_style;
        m->ghost_parts.terrain_image_groups=(const int32_t *)(const void *)pharaoh_temple_image_tables.gate_gods;
        m->ghost_parts.part_orders=(const int32_t (*)[4])(const void *)pharaoh_temple_image_tables.gate_order;
        m->ghost_parts.god_statuses=(const int16_t *)(const void *)
            ((const PharaohScenarioMetadata *)(const void *)v->metadata)->god_status;
        m->ghost_parts.cursor_orientation=(int32_t *)(void *)m->shared.rotation; /* 0x00BC9714 */
        m->ghost_parts.placement_blocked=m->cells.place_ok;
        m->ghost_parts.async_key_state=ghost_async_key;
        m->ghost_rotating_operations=(PharaohRotatingGhostOperations){m,triple_tile_to_pixel,
            ghost_key_state,triple_draw_image,triple_draw_top,triple_draw_masked};
        {
            const struct PharaohConstructionLoadContext *const load=
                pharaoh_mission_scene_construction(m->scene);
            m->ghost_rotating=(PharaohRotatingGhostContext){.tile=(const int32_t *)(const void *)
                    m->cells.anchor_tile,.tile_x=m->cells.anchor_x,.tile_y=m->cells.anchor_y,
                .orientation=s->orientation,.tool=(const int32_t *)(const void *)m->cells.tool,
                .building_properties=load!=NULL?(const uint8_t *)(const void *)load->properties:NULL,
                .rotation=(int32_t *)(void *)m->shared.rotation, /* 0x00BC9714 */
                .image_groups=(const int32_t (*)[2])(const void *)groups, /* 0x00F55BB0 */
                .rotated_size1=(const int32_t *)(const void *)&groups[747].first_image, /* 0x00F5730C */
                .rotated_size2=(const int32_t *)(const void *)&groups[746].first_image, /* 0x00F57304 */
                .rotated_other=(const int32_t *)(const void *)&groups[745].first_image, /* 0x00F572FC */
                .editor_active=(const uint32_t *)(const void *)m->cells.editor_active,
                .map_width=&geometry->width,.map_height=&geometry->height,
                .terrain=s->map->terrain,
                .flood_tiles=(const uint8_t *const *)(const void *)s->flood_tiles,
                .walker_ids=(const int16_t *)(const void *)v->walker_ids,
                .part_sizes=ghost_footprint_counts,.tile_offsets=ghost_footprint_offsets,
                .pixel_offsets=(const int32_t (*)[2])(const void *)ghost_screen_offsets,
                .players=(const uint8_t *)(const void *)v->players,
                .current_player=(const uint32_t *)(const void *)v->current_player,
                .arrow_image=m->ghost_parts.ghost_image,
                .draw_mask=(uint16_t *)(uintptr_t)images->tint};
        }
        {
            const struct PharaohConstructionLoadContext *const load=
                pharaoh_mission_scene_construction(m->scene);
            m->ghost_temple=(PharaohTempleComplexPreviewLive){.cursor_x=m->cells.anchor_x,
                .cursor_y=m->cells.anchor_y,.view_orientation=s->orientation,
                .grid_origin=&geometry->grid_start,.rotation=(int32_t *)(void *)m->shared.rotation,
                .current_player=(const int32_t *)(const void *)v->current_player,
                .players=(const PharaohTemplePreviewPlayer *)(const void *)v->players,
                .terrain=s->map->terrain,.anchors=ghost_temple_anchors,
                .parts=(const PharaohTemplePreviewPart *)(const void *)
                    pharaoh_temple_image_tables.decoration, /* 0x005DF9B0 */
                .groups=(const PharaohTemplePreviewImageGroup *)(const void *)&groups[0].first_image,
                .middle_offsets=ghost_temple_middle,.end_offsets=ghost_temple_end,
                .middle_adjust=ghost_temple_middle_adjust,.end_adjust=ghost_temple_end_adjust,
                .double_width=&vp->tile_width,.double_height=&vp->tile_height,
                .tile_width=&vp->tile_half_width,.tile_height=&vp->tile_half_height,
                .ghost_image=m->ghost_parts.ghost_image,
                .first_image=(const int32_t *)(const void *)&groups[569].first_image,  /* 0x00F56D7C */
                .middle_image=(const int32_t *)(const void *)&groups[570].first_image, /* 0x00F56D84 */
                .last_image=(const int32_t *)(const void *)&groups[571].first_image,   /* 0x00F56D8C */
                .tint=(uint16_t *)(uintptr_t)images->tint,
                .library_names=pharaoh_temple_complex_library_names,.view=view,.images=images,
                .upper=&m->ghost_upper,.library=load!=NULL?load->libraries:NULL,
                .async_key_state=ghost_async_key};
        }
        {
            PharaohFerryMapContext *const ferry_map=pharaoh_windows_simulation_ferry_map(m->simulation);
            const struct PharaohConstructionLoadContext *const load=
                pharaoh_mission_scene_construction(m->scene);
            m->ferry_landings=(PharaohFerryLandingQueries){.building_ids=v->building_ids,
                .buildings=v->buildings,.origin=geometry->grid_start,.width=geometry->width,
                .height=geometry->height,.view_orientation=*s->orientation};
            m->ferry_route=(PharaohFerryRouteQueryContext){ferry_map,
                (const int32_t *)(const void *)m->cells.ferry_state,
                (const int32_t *)(const void *)&m->ferry_crossing[1]};
            m->ferry_crossing_scan=(PharaohFerryCrossingContext){.map=ferry_map,
                .origin=(const uint32_t *)(const void *)&geometry->grid_start,
                .terrain=s->map->terrain,.obstruction=v->building_damage_grid,
                .restrict_water=(const uint32_t *)(const void *)m->cells.ferry_state,
                .direction=&m->ferry_crossing[0],.length=&m->ferry_crossing[1],
                .endpoint=&m->ferry_crossing[2],.step=(int32_t *)(void *)&m->ferry_crossing[3],
                .start=&m->ferry_crossing[4]};
            m->ghost_ferry_operations=(PharaohFerryGhostOperations){m,triple_tile_to_pixel,
                lift_orientation_ferry,ferry_is_landing,ferry_shore_pattern,ferry_route_valid,
                triple_draw_image,triple_draw_top,triple_draw_masked,ferry_first_landing,
                ferry_mark_route};
            m->ghost_ferry=(PharaohFerryGhostContext){.building_ids=v->building_ids,
                .buildings=(const uint8_t *)(const void *)v->buildings,
                .map_grid_start=&geometry->grid_start,.view_orientation=s->orientation,
                .image_groups=(const int32_t (*)[2])(const void *)groups,
                .ghost_group=load!=NULL&&load->properties!=NULL?
                    &load->properties[136].image_group:NULL,           /* 0x005D1184 */
                .ghost_offset=load!=NULL&&load->properties!=NULL?(const int32_t *)(const void *)
                    load->properties[136].native_0c:NULL,             /* 0x005D1188 */
                .arrow_image=m->ghost_parts.ghost_image,
                .arrow_offsets=(const int32_t (*)[2])(const void *)ghost_screen_offsets,
                .draw_mask=(uint16_t *)(uintptr_t)images->tint,
                .tile=(const int32_t *)(const void *)m->cells.anchor_tile,
                .tile_x=m->cells.anchor_x,.tile_y=m->cells.anchor_y,
                .second_landing=m->cells.ferry_state,.route_ok=&m->ferry_landing_ok,
                .direction=(const int32_t *)(const void *)&m->ferry_crossing[0],
                .range=(const int32_t *)(const void *)&m->ferry_crossing[1],
                .first_building=m->cells.ferry_first_building,
                .pending_route=&m->ferry_pending_route,.tile_height=&vp->tile_half_height};
        }
        m->pyramid_preview=(PharaohPyramidPreviewContext){.surface=s,
            .tool=pharaoh_mission_scene_pyramid_size_selector(m->scene),       /* 0x005E6970 */
            .selected_tile=s->current_tile,.anchor_tile=(uint32_t *)(void *)m->cells.anchor_tile,
            .anchor_x=m->cells.anchor_x,.anchor_y=m->cells.anchor_y};
        pharaoh_pyramid_preview_bind_tables(&m->pyramid_preview);
        m->ghost_pyramid=(PharaohPyramidDrawPreviewLive){.placement=&m->ghost_preview,
            .preview=&m->pyramid_preview,.players=(const uint8_t *)(const void *)v->players,
            .current_player=(const int32_t *)(const void *)v->current_player,
            .style=pharaoh_mission_scene_pyramid_style(m->scene),               /* 0x005E4EF4 */
            .tool=m->pyramid_preview.tool,
            .double_width=&vp->tile_width,.double_height=&vp->tile_height,   /* 0x0070E458/448 */
            .sample_count=&ghost_footprint_counts[2],                         /* 0x005CFCDC */
            .parts=pharaoh_pyramid_preview_parts,                             /* 0x005E6974 */
            .mastaba_parts=&pharaoh_pyramid_preview_parts[PHARAOH_PYRAMID_PREVIEW_MASTABA_ROW],
            .complex_offsets=pharaoh_pyramid_complex_temple_offsets};         /* 0x005F5D08 */
        m->ghost_temple_upgrade=(PharaohTempleUpgradePreviewLive){.placement=&m->ghost_preview,
            .players=(const uint8_t *)(const void *)v->players,
            .current_player=(const int32_t *)(const void *)v->current_player,
            .buildings=v->buildings,.building_ids=(const int16_t *)(const void *)v->building_ids,
            .walker_ids=(const int16_t *)(const void *)v->walker_ids,
            .image_ids=(const int32_t *)(const void *)s->image_ids,
            .base_image_a=(const int32_t *)(const void *)&groups[571].first_image, /* 0x00F56D8C */
            .base_image_b=(const int32_t *)(const void *)&groups[570].first_image, /* 0x00F56D84 */
            .upgrade_image=(const int32_t *)(const void *)&groups[575].first_image, /* 0x00F56DAC */
            .sample_count=&ghost_footprint_counts[3],.sample_offsets=ghost_footprint_offsets[0],
            .tint=(uint16_t *)(uintptr_t)images->tint,.upper=&m->ghost_upper};
        m->ghost_monument=(PharaohMonumentObjectOperations){.user_data=m,
            .update_part_views=ghost_preview_parts};
    }
    m->ghost_match=(PharaohMapImageContext){s->adjacent,*s->orientation,s->selection};
    m->ghost_upper=(PharaohUpperSpriteDrawContext){images->images,images->image_pixels,
        *images->image_count,images->clip,images->surface_pixels,images->pitch_bytes,
        *images->tint,&images->state->source.pixels};
#define GHOST_GROUP(index) (const int32_t *)(const void *)&groups[index].first_image
    g->orientation=s->orientation;g->view_origin_x=&s->geometry->diamond_x_min;
    g->view_origin_y=&s->geometry->diamond_y_min;
    g->map_origin=(const int32_t *)(const void *)&geometry->grid_start;
    g->geometry=s->geometry;g->map=s->map;g->walker_ids=v->walker_ids;
    g->property_flags=v->properties;g->tile_direction=v->building_damage_grid;
    g->image_ids=(const int32_t *)(const void *)v->images;
    g->objects=(const PharaohGhostMapObject *const *)(const void *)s->flood_tiles;
    g->cities=m->commit.cities;g->preview_cities=m->preview.cities;
    g->current_player=m->allocation.current_player;g->requirements=&m->requirements;
    g->terrain_rule_token=&m->terrain_rule_token;g->terrain_predicate=m->terrain_rule;
    g->native_6059e4=(const int32_t *)(const void *)m->cells.drag_started;
    g->native_bc9724=(const int32_t *)(const void *)&m->preview_cost;
    g->native_605a28=&pharaoh_windows_editor_cells()->invasion_point;
    g->native_576144=&m->pyramid_choice;
    g->native_705c6c=(const int32_t *)(const void *)m->commit.native_705c6c;
    g->variant=(int32_t *)(void *)m->shared.rotation;g->bridge=&m->bridge_state;
    g->definitions=(const PharaohGhostDefinition *)(const void *)
        pharaoh_mission_scene_building_properties(m->scene);
    /* 0x00F55BB4 is the first_image word of record 0, not the record. */
    g->image_groups=(const PharaohGhostImageGroup *)(const void *)&groups[0].first_image;
    g->footprint_counts=ghost_footprint_counts;g->footprint_offsets=ghost_footprint_offsets;
    g->screen_offsets=ghost_screen_offsets;
    /* 70E448/44C/45C: tile height, half height and half width. */
    g->half_height=&view->state->viewport->tile_half_height;
    g->bridge_height=&view->state->viewport->tile_height;
    g->half_width=&view->state->viewport->tile_half_width;
    g->group_f56c94=GHOST_GROUP(540);g->group_f56c34=GHOST_GROUP(528);
    g->group_f56b84=GHOST_GROUP(506);g->group_f56c44=GHOST_GROUP(530);
    g->group_f56be4=GHOST_GROUP(518);g->group_f56d34=GHOST_GROUP(560);
    g->group_f564dc=GHOST_GROUP(293);g->group_f56764=GHOST_GROUP(374);
    g->group_f56544=GHOST_GROUP(306);g->group_f56b24=GHOST_GROUP(494);
    g->group_f56d54=GHOST_GROUP(564);g->group_f56d5c=GHOST_GROUP(565);
    g->group_f56d64=GHOST_GROUP(566);g->group_f566ac=GHOST_GROUP(351);
    g->group_f566b4=GHOST_GROUP(352);g->group_f5653c=GHOST_GROUP(305);
#undef GHOST_GROUP
    g->tint=(uint16_t *)(uintptr_t)images->tint;g->images=images;g->upper=&m->ghost_upper;g->view=view;
    g->routes=&m->route_queries;g->surface=s;g->image_match=&m->ghost_match;
    g->area=&m->terrain_cursor;g->food=&m->food_supply;
    g->occupancy=pharaoh_mission_scene_occupancy(m->scene);g->operations=&m->ghost_operations;
    return 1;
}

/* Diagnostics only: an unhandled fault logs its address and the stack words
   that fall inside this image, as offsets from the image base. */
static LONG WINAPI diagnostic_crash_filter(EXCEPTION_POINTERS *e)
{
    char line[160];
    const uintptr_t base=(uintptr_t)GetModuleHandleA(NULL);
    const IMAGE_NT_HEADERS *const nt=(const IMAGE_NT_HEADERS *)(base+(uintptr_t)((const IMAGE_DOS_HEADER *)base)->e_lfanew);
    const uintptr_t end=base+nt->OptionalHeader.SizeOfImage;
    const uintptr_t *stack=(const uintptr_t *)(uintptr_t)e->ContextRecord->Esp;
    (void)snprintf(line,sizeof line,"LostTomb: crash %08lx at +%06x access %u %08lx\n",
        (unsigned long)e->ExceptionRecord->ExceptionCode,
        (unsigned)((uintptr_t)e->ExceptionRecord->ExceptionAddress-base),
        (unsigned)e->ExceptionRecord->ExceptionInformation[0],
        (unsigned long)e->ExceptionRecord->ExceptionInformation[1]);
    pharaoh_windows_diagnostic_log(line);
    for(int32_t i=0;i<256;++i) if(stack[i]>base+0x1000u&&stack[i]<end) {
        (void)snprintf(line,sizeof line,"LostTomb: crash stack %d +%06x\n",i,(unsigned)(stack[i]-base));
        pharaoh_windows_diagnostic_log(line);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

void pharaoh_windows_city_construction_install_crash_log(void)
{
    static int crash_filter_set;
    if(!crash_filter_set) {crash_filter_set=1;(void)SetUnhandledExceptionFilter(diagnostic_crash_filter);}
}

void pharaoh_windows_city_construction_report(PharaohWindowsCityConstruction *m)
{
    char line[256];
    if(m==NULL) return;
    pharaoh_windows_city_construction_install_crash_log();
    const uint32_t *const highest=m->allocation.highest_id;
    const uint32_t highest_now=highest!=NULL?*highest:0u;
    if(*m->cells.tool!=m->reported_tool) {
        m->reported_tool=*m->cells.tool;
        (void)snprintf(line,sizeof line,"LostTomb: construction tool %d (bound %d)\n",
            m->reported_tool,pharaoh_windows_city_construction_tool_bound(m->reported_tool));
        pharaoh_windows_diagnostic_log(line);
    }
    {
        /* LOSTTOMB_DIAGNOSTIC_STORED=n (diagnostics only): the current city's
           stored totals of every good every frame (the daily count rewrites them), for the
           monument resource gates. */
        char text[16];
        const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_STORED",text,sizeof text);
        if(n>0&&n<sizeof text) {
            const uint32_t amount=(uint32_t)strtoul(text,NULL,10);
            PharaohConstructionCommitCity *const city=&m->commit.cities[*m->allocation.current_player];
            for(int32_t r=0;r<36;++r) city->stored[r]=amount;
        }
    }
    {
        /* LOSTTOMB_DIAGNOSTIC_GUILD_STOCK=n (diagnostics only): every frame the
           construction guilds (types 177-179) hold n material units in their
           stock WORD +0x54, which the monument worker spawner 0x004612C0 gates
           at 400, so builders can be observed without a supply chain. */
        char text[16];
        const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_GUILD_STOCK",text,sizeof text);
        if(n>0&&n<sizeof text) {
            const int16_t amount=(int16_t)strtol(text,NULL,10);
            const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(m->scene);
            for(int32_t i=1;i<PHARAOH_BUILDING_RECORD_COUNT;++i) {
                const int32_t t=(uint8_t)saved->view.buildings[i].building_type;
                if(saved->view.buildings[i].state!=BuildingStateUnused&&t>=177&&t<=179)
                    saved->view.buildings[i].guild_material_stock=amount;
            }
        }
    }
    {
        /* LOSTTOMB_DIAGNOSTIC_CENSUS=n (diagnostics only): every n reports, the
           building types in use with their counts and the guild builders
           (walkers 79 carpenter, 80 bricklayer, 81 stonemason, 85 laborer). */
        static uint32_t census_frame;
        char text[16];
        const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_CENSUS",text,sizeof text);
        const uint32_t every=n>0&&n<sizeof text?(uint32_t)strtoul(text,NULL,10):0u;
        if(every!=0&&++census_frame%every==0) {
            const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(m->scene);
            static char census[2048];
            int32_t counts[256]={0},builders[3]={0},walkers=0,used=0;
            int32_t people=0,homes=0;
            for(int32_t i=1;i<PHARAOH_BUILDING_RECORD_COUNT;++i)
                if(saved->view.buildings[i].state!=BuildingStateUnused) {
                    const uint8_t type=(uint8_t)saved->view.buildings[i].building_type;
                    ++counts[type];
                    /* House types 10..29 keep their occupants in house_population. */
                    if(type>=10&&type<=29) {
                        const int16_t occupants=saved->view.buildings[i].house_population;
                        people+=occupants;if(occupants>0)++homes;
                    }
                }
            for(int32_t i=1;i<PHARAOH_WALKER_RECORD_COUNT;++i) {
                const PharaohWalkerQueryRecord *const w=&saved->view.walkers[i];
                if(w->state==WalkerStateUnused)continue;
                ++walkers;
                if(w->type>=WalkerTypeCarpenter&&w->type<=WalkerTypeStoneMason)++builders[w->type-79];
            }
            used=snprintf(census,sizeof census,"LostTomb: census walkers %d builders %d %d %d housed %d in %d buildings",
                walkers,builders[0],builders[1],builders[2],people,homes);
            for(int32_t i=1;i<PHARAOH_WALKER_RECORD_COUNT&&used>0&&used<(int32_t)sizeof census-48;++i) {
                const PharaohWalkerQueryRecord *const w=&saved->view.walkers[i];
                if(w->state!=WalkerStateUnused&&((w->type>=WalkerTypeCarpenter&&w->type<=WalkerTypeStoneMason)||w->type==WalkerTypeLaborer))
                    used+=snprintf(census+used,sizeof census-(size_t)used," builder#%d type %d at %d,%d action %u to %d",
                        i,w->type,w->x,w->y,w->action_state,w->destination_x);
            }
            for(int32_t i=1;i<PHARAOH_BUILDING_RECORD_COUNT&&used>0&&used<(int32_t)sizeof census-48;++i)
                if(saved->view.buildings[i].state!=BuildingStateUnused&&(((uint8_t)saved->view.buildings[i].building_type==BuildingPyramid&&
                        saved->view.buildings[i].subtype==0)||(uint8_t)saved->view.buildings[i].building_type==BuildingSmallObelisk||
                        (uint8_t)saved->view.buildings[i].building_type==BuildingLargeObelisk))
                    used+=snprintf(census+used,sizeof census-(size_t)used," monument#%d type %d phase %d blocks %d",
                        i,(uint8_t)saved->view.buildings[i].building_type,saved->view.buildings[i].pyramid_work_phase,
                        saved->view.buildings[i].monument_remaining_blocks);
            for(int32_t t=0;t<256&&used>0&&used<(int32_t)sizeof census-16;++t)
                if(counts[t]!=0)used+=snprintf(census+used,sizeof census-(size_t)used," %d:%d",t,counts[t]);
            for(int32_t i=1;i<PHARAOH_BUILDING_RECORD_COUNT&&used>0&&used<(int32_t)sizeof census-32;++i) {
                const int32_t t=(uint8_t)saved->view.buildings[i].building_type;
                if(saved->view.buildings[i].state!=BuildingStateUnused&&(t==104||t==196||t==199||(t>=177&&t<=179))) {
                    const PharaohSceneMonumentImages *const o=pharaoh_mission_scene_monument_images(m->scene);
                    const PharaohMapSurfaceContext *const tiles=pharaoh_mission_scene_surface(m->scene);
                    const int32_t tile=o->site.origin!=NULL?*o->site.origin+
                        saved->view.buildings[i].x+saved->view.buildings[i].y*228:0;
                    used+=snprintf(census+used,sizeof census-(size_t)used," @%d=%d,%d image %u footprint %02x edge %02x terrain %08x",t,
                        saved->view.buildings[i].x,saved->view.buildings[i].y,tiles->image_ids[tile],
                        tiles->property_flags[tile],tiles->edge_flags[tile],tiles->map->terrain[tile]);
                    used+=snprintf(census+used,sizeof census-(size_t)used," <tile %d view %08x %u %02x same %d %d>",tile,
                        saved->view.terrain[tile],saved->view.images[tile],saved->view.edges[tile],
                        (const void *)saved->view.terrain==(const void *)tiles->map->terrain,(const void *)saved->view.images==(const void *)tiles->image_ids);
                    if(t==104||t==199) {
                        const PharaohSpriteImageRecord *const r=&m->host->sprite_images[tiles->image_ids[tile]];
                        used+=snprintf(census+used,sizeof census-(size_t)used," {lib %u off %u w %d h %d type %u bmp %u link %d}",
                            r->library_index,r->pixel_offset,r->width,r->height,r->draw_type,r->bitmap_id,r->linked_image_offset);
                        const PharaohSpriteLibrary *const lib=&m->host->loaded_libraries->items[r->library_index];
                        uint32_t sum=0,nz=0;
                        if(lib->pixels!=NULL&&r->pixel_offset+r->pixel_bytes<=lib->pixel_bytes)
                            for(uint32_t q=0;q<r->pixel_bytes;++q){sum+=lib->pixels[r->pixel_offset+q];nz+=lib->pixels[r->pixel_offset+q]!=0;}
                        used+=snprintf(census+used,sizeof census-(size_t)used," {bytes %u sum %u nonzero %u libbytes %u}",
                            r->pixel_bytes,sum,nz,lib->pixel_bytes);
                    }
                    if(t==104) for(int32_t k=0;k<9&&used<(int32_t)sizeof census-24;++k)
                        used+=snprintf(census+used,sizeof census-(size_t)used," [%u %02x %02x]",
                            tiles->image_ids[tile+k%3+k/3*228],tiles->edge_flags[tile+k%3+k/3*228],
                            tiles->property_flags[tile+k%3+k/3*228]);
                }
            }
            if(used>0&&used<(int32_t)sizeof census-2) {census[used]='\n';census[used+1]=0;}
            pharaoh_windows_diagnostic_log(census);
        }
    }
    {
        /* LOSTTOMB_DIAGNOSTIC_CAMERA=x,y (diagnostics only): once, the city
           camera cells, so a scripted mouse reaches a fixed map place
           independently of the time-based edge scroll. */
        static int camera_set;
        char text[32];
        const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_CAMERA",text,sizeof text);
        if(!camera_set&&n>0&&n<sizeof text) {
            const PharaohCityViewState *const view=pharaoh_mission_scene_view(m->scene)->state;
            char *next=NULL;
            camera_set=1;
            *view->camera_x=(int32_t)strtol(text,&next,10);
            /* The native camera clamp keeps the row even (& 0xFFFE); an odd
               row shifts every other ground row by a whole tile. */
            if(next!=NULL&&*next==',')*view->camera_y=(int32_t)(strtol(next+1,NULL,10)&~1L);
            *view->redraw_requested=1;
        }
    }
    {
        /* LOSTTOMB_DIAGNOSTIC_TOMB_SCAN=k (diagnostics only): once, the royal
           tomb sites of kind k (0 small .. 3 grand; 4 the lighthouse) nearest
           the anchor tile, as map offsets from it. */
        static int scanned;
        char text[8];
        const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_TOMB_SCAN",text,sizeof text);
        const int32_t anchor=*m->cells.anchor_tile;
        PharaohSceneMonumentImages *const o=pharaoh_mission_scene_monument_images(m->scene);
        static int32_t logged_anchor;
        if(n>0&&n<sizeof text&&anchor>0&&anchor!=logged_anchor&&o->site.origin!=NULL) {
            logged_anchor=anchor;
            const PharaohCityViewState *const view=pharaoh_mission_scene_view(m->scene)->state;
            const PharaohMapSurfaceContext *const tiles=pharaoh_mission_scene_surface(m->scene);
            (void)snprintf(line,sizeof line,"LostTomb: tomb anchor %d,%d camera %d,%d terrain %08x image %u footprint %02x edge %02x\n",
                (anchor-*o->site.origin)%228,(anchor-*o->site.origin)/228,
                *view->camera_x,*view->camera_y,tiles->map->terrain[anchor],tiles->image_ids[anchor],
                tiles->property_flags[anchor],tiles->edge_flags[anchor]);
            pharaoh_windows_diagnostic_log(line);
        }
        if(!scanned&&n>0&&n<sizeof text&&anchor>0&&o->site.origin!=NULL) {
            uint8_t (*const can_place[5])(const PharaohMonumentPlacementContext *,
                const PharaohMonumentPlacementObject *,uint32_t)={
                pharaoh_small_royal_tomb_can_place,pharaoh_medium_royal_tomb_can_place,
                pharaoh_large_royal_tomb_can_place,pharaoh_grand_royal_tomb_can_place,
                pharaoh_lighthouse_can_place};
            const uint32_t kind=(uint32_t)strtoul(text,NULL,10);
            const int32_t k=kind>4u?0:(int32_t)kind;
            const PharaohMonumentPlacementObject *const object=k==4?
                &o->placement[PHARAOH_SCENE_MONUMENT_LIGHTHOUSE]:&o->tomb_placement[k];
            const int32_t ax=(anchor-*o->site.origin)%228,ay=(anchor-*o->site.origin)/228;
            int32_t found=0;
            scanned=1;
            for(int32_t r=0;r<120&&found<6;++r)
                for(int32_t y=ay-r;y<=ay+r&&found<6;++y)
                    for(int32_t x=ax-r;x<=ax+r&&found<6;++x) {
                        if((x-ax!=r&&ax-x!=r&&y-ay!=r&&ay-y!=r)||x<12||y<12||x>215||y>215)continue;
                        if(!can_place[k](&o->site,object,
                            (uint32_t)(*o->site.origin+y*228+x)))continue;
                        ++found;
                        (void)snprintf(line,sizeof line,"LostTomb: tomb %d site %d,%d offset %d,%d\n",
                            k,x,y,x-ax,y-ay);
                        pharaoh_windows_diagnostic_log(line);
                    }
            (void)snprintf(line,sizeof line,"LostTomb: tomb %d scan from %d,%d found %d\n",k,ax,ay,found);
            pharaoh_windows_diagnostic_log(line);
        }
    }
    if(*m->cells.drag_started!=m->reported_drag) {
        m->reported_drag=*m->cells.drag_started;
        (void)snprintf(line,sizeof line,
            "LostTomb: construction drag %u anchor %d,%d start %d,%d end %d,%d\n",
            m->reported_drag,*m->cells.anchor_x,*m->cells.anchor_y,
            *m->cells.start_x,*m->cells.start_y,*m->cells.end_x,*m->cells.end_y);
        pharaoh_windows_diagnostic_log(line);
    }
    {
        /* Warnings the commit posts (0x004E2970), one line per new slot. */
        const PharaohCityWarningContext *const w=m->basic.warnings;
        uint32_t used=0;
        for(uint32_t slot=0;w!=NULL&&w->warnings!=NULL&&slot<5;++slot) {
            if(!w->warnings[slot].in_use) continue;
            used|=1u<<slot;
            if(m->reported_warnings&(1u<<slot)) continue;
            (void)snprintf(line,sizeof line,"LostTomb: construction warning %d\n",
                w->warnings[slot].warning_id);
            pharaoh_windows_diagnostic_log(line);
        }
        m->reported_warnings=used;
    }
    const uint32_t undo_ticks=(uint32_t)*m->shared.undo_ticks;
    if(m->popup.current_window!=m->reported_popup) {
        m->reported_popup=m->popup.current_window;
        pharaoh_windows_diagnostic_log(
            "LostTomb: demolition confirmation popup has no host window; nothing removed\n");
    }
    if(undo_ticks!=m->reported_undo_ticks||highest_now!=m->reported_highest) {
        if(undo_ticks==500u||highest_now!=m->reported_highest) {
            (void)snprintf(line,sizeof line,
                "LostTomb: construction commit cost %u placed %u highest building %u undo %u\n",
                *m->shared.undo_cursor,*m->shared.placed_count,highest_now,undo_ticks);
            pharaoh_windows_diagnostic_log(line);
        }
        m->reported_undo_ticks=undo_ticks;
        m->reported_highest=highest_now;
    }
}
