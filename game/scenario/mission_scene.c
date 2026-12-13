#include "pharaoh/scenario/mission_scene.h"
#include "pharaoh/scenario/scenario_metadata.h"
#include "pharaoh/monuments/obelisk_queries.h"
#include "pharaoh/monuments/goal_score_live.h"
#include "pharaoh/monuments/scenario_slots.h"
#include "pharaoh/monuments/pyramid_images.h"
#include "pharaoh/monuments/pyramid_entrance_tables.h"
#include "pharaoh/ui/building_info_live.h"
#include "pharaoh/ui/city_debug_grid.h"
#include "pharaoh/ui/building_info_industry_live.h"
#include "pharaoh/ui/building_info_actions_live.h"
#include "pharaoh/ui/building_info_init_bindings.h"
#include "pharaoh/runtime/camera_scroll.h"
#include "pharaoh/building/construction_load.h"
#include "pharaoh/building/construction_support.h"
#include "pharaoh/core/crt_random.h"
#include "pharaoh/events/event_wrappers.h"
#include "pharaoh/events/event_manager_init.h"
#include "pharaoh/events/event_queries.h"
#include "pharaoh/map/routing_search.h"
#include "pharaoh/scenario/saved_scene_native.h"
#include "pharaoh/scenario/scene_monument_images.h"
#include "pharaoh/rendering/monument_scene_data.h"
#include "pharaoh/scenario/map_load_reset_live.h"
#include "pharaoh/monuments/base_progress.h"
#include "pharaoh/population/health_coverage.h"
#include "pharaoh/ui/city_pending_actions.h"

#include <stdlib.h>
#include <string.h>

enum { SCENE_TILES=51984, SCENE_ROWS=228, CODEC_SCRATCH=1200000 };
typedef union SceneDword { int32_t signed_value; uint32_t value;
    struct { int16_t low,high; } words; } SceneDword;

struct PharaohMissionScene {
    PharaohSavedSceneMemory memory;
    PharaohMissionSceneInputs inputs;
    int32_t status;
    PharaohSavedSceneStorage saved;
    PharaohSavedSceneReader reader;
    uint8_t codec_scratch[CODEC_SCRATCH];
    PharaohCrtRandom random;
    PharaohCampaignMissionLoadContext load;
    PharaohCampaignMissionLoadOperations load_operations;
    PharaohCampaignMissionEntry entry;
    PharaohScenarioStartMissionContext start;
    PharaohScenarioStartBindings start_bindings;
    PharaohSavedGameInitializeContext initialize;
    PharaohSavedGameInitializeOperations initialize_operations;
    PharaohSceneInitializeBindings bindings;
    PharaohSavedGameGeometry geometry;
    PharaohMapGridGeometry grid;
    PharaohMapTerrainView map;
    PharaohMapSurfaceContext surface;
    PharaohSurfaceImageTables image_tables;
    PharaohMapImageSelection image_selection;
    PharaohPyramidTilePlacement pyramid_placement;
    PharaohGodEffectContext pyramid_completion; /* the inputs of 0x004F53D0 */
    PharaohMapBuildingUndo undo;
    PharaohBuildingTypeRecord undo_buildings[4000];
    int16_t undo_ids[525];
    uint32_t undo_count,undo_available;
    uint32_t current_tile,adjacent[8],channels_pending,placement_failed,snapshot_calls;
    int32_t scan_x,scan_y,area_x,area_y,area_offset;
    int32_t row_x_start[SCENE_ROWS],row_x_end[SCENE_ROWS],row_start[SCENE_ROWS];
    void *custom_setup_user;
    int32_t (*custom_setup)(void *user);
    int32_t map_orientation,current_climate,scenario_mode,extra_camera_bounds;
    int16_t scenario_rank;
    SceneDword removal_undo;
    uint32_t editor_active,force_paved,event_popup;
    uint8_t health_pending,water_revalidation,ui_flag;
    int32_t overlay,previous_overlay,custom_value,warship_wharves;
    uint32_t pyramid_queue_count,pyramid_queue[4],pyramid_stage3;
    PharaohCityViewState view_state;
    int32_t view_visible_minimum_x,view_visible_minimum_y,view_visible_maximum_x,view_visible_maximum_y;
    int32_t view_rendered_camera_x,view_rendered_camera_y; /* 0x0070E478/0x0070E474 */
    uint8_t view_redraw_requested;
    PharaohCityProjectionLookup projection;
    PharaohCityViewContext view;
    PharaohSceneAssetBindings assets;
    PharaohSceneMonumentAssets monument_assets;
    PharaohSceneEnemyAssets enemy_assets;
    int32_t pyramid_style,mausoleum_size;
    PharaohBuildingInfoPhraseWeightBank phrase_bank;
    int32_t info_warning_state; /* actualE950D8, PE/reset initial0 */
    PharaohCitySoundInitializeContext sound;
    int32_t sound_records[70][32];
    uint32_t sound_tick;
    PharaohSceneRecords records;
    uint32_t derived_flag,state_pair[2];
    int32_t route_reset[12996],construction_size,anchor_x,anchor_y,transport_count,highest_storage;
    PharaohCityMessageProblemState message_problem;
    PharaohSceneRouting routing;
    uint8_t routing_cells[4][SCENE_TILES],regions[SCENE_TILES],shades[SCENE_TILES];
    uint32_t road_queue[PHARAOH_ROAD_QUEUE_SIZE];
    /* 0x00A835FC, written by the soldier-strength pass 0x004BA090 and cleared
       with the other map grids by 0x0046FA40. It is not a saved chunk. */
    uint8_t soldier_strength[SCENE_TILES];
    uint32_t buildings_without_id;
    PharaohRoutingSearchState route_search;
    int32_t route_distance[SCENE_TILES],route_queue[SCENE_TILES];
    PharaohRoadNetworkContext roads;
    PharaohRoadAccessContext road_access;
    PharaohRoadAccessMap access;
    PharaohSpecialEntryMap special_entry;
    PharaohAccessRepairMap repair;
    int32_t last_access_tile;
    PharaohOccupancyState occupancy;
    PharaohSceneCounts counts_context;
    PharaohCityBuildingCounts counts;
    PharaohSceneUi ui;
    PharaohCityServiceCoverage coverage;
    PharaohSceneStorage storage;
    PharaohGranarySupplyContext granary;
    PharaohGranarySupplyCandidates granary_candidates;
    uint32_t granary_candidate_count,granary_totals[36];
    PharaohMonumentSlotContext monument_slots;
    PharaohSceneEconomy economy;
    PharaohEmpireSupplyContext supply;
    PharaohResourceAvailabilityContext resources;
    int32_t resource_count,food_count,resource_ids[36],food_ids[36];
    PharaohEmpireImagesContext empire_images;
    PharaohEmpireCityImageCatalog empire_catalog;
    PharaohExportKeepContext export_keep;
    int32_t export_amounts[36];
    PharaohMonumentResourceDemand demand;
    PharaohComplexProgressContext complex;
    const int16_t *complex_reference_walker_ids[13];
    PharaohPyramidSummaryContext pyramid;
    int32_t frontier_count,frontier[144];
    PharaohBaseMonumentProgress base_progress[4];
    PharaohMonumentBuildRequirements requirements;
    PharaohBuildMenuContext menu;
    int32_t menu_enabled[38*30],selected_category,cheat_allow_all;
    PharaohSidebarBuildButton sidebar[2][12];
    PharaohBuildingAccessContext kingdom;
    PharaohBuildingAccessOperations kingdom_operations;
    PharaohRotatedBuildingContext rotated;
    PharaohVenueTileContext venue;
    PharaohFloodWorld flood_world;
    PharaohFloodMemory flood_memory;
    PharaohFloodListsContext flood_lists;
    PharaohFloodBuildContext flood_build;
    PharaohFloodBuildOperations flood_operations;
    PharaohConstructionLoadContext construction;
    PharaohConstructionLoadOperations construction_operations;
    PharaohConstructionSupportContext construction_support;
    PharaohTempleImageContext temple_images;
    PharaohRotatedBuildingOperations rotated_operations;
    PharaohSceneMonumentImages monument_images;
    void *owners_user;
    void (*bind_owners)(void *user);
    PharaohSavedGameStepBinding building_tiles_step;
    PharaohBuildingFootprintMap rotated_footprint;
    PharaohWaterLiftImageState rotated_water_lift;
    PharaohMonumentAnimationRegistry animations;
    PharaohTextSelection text;
    PharaohCityMessageScenarioReset messages;
    PharaohMenuMessageRecord message_swap;
    int32_t message_queue[20],message_shown,message_scroll,message_list_scroll;
    int32_t message_posted,message_fire,message_collapse,message_reserved[4],message_problem_count;
    PharaohMissionRecordApplyState record_apply;
    PharaohMissionRecordApplyOperations record_operations;
    PharaohMissionSpecialPositions special_positions;
    PharaohWalkerActionProfileState profile;
    PharaohWalkerActionProfileCells profile_cells;
    PharaohWalkerActionProfileEntry profiles[110];
    uint8_t tutorial_legions,tutorial_a[26],tutorial_b[15];
    uint32_t tutorial_first,tutorial_five,tutorial_ready[7],cheats_used;
    char player_name[32];
};

_Static_assert(sizeof(PharaohBuildingTypeRecord)==264 &&
    sizeof(PharaohScenarioPlayerRuntime)==0x49d8 &&
    offsetof(PharaohScenarioPlayerRuntime,initial_rank)==0x444c,
    "mission scene aliases retain native record strides");

static void *allocate(void *user,uint32_t bytes)
{ (void)user;return malloc(bytes); }
static void release(void *user,void *allocation)
{ (void)user;free(allocation); }
static void *chunk(PharaohMissionScene *r,uint32_t index,uint32_t offset)
{ return (uint8_t *)r->saved.destinations[index]+offset; }

static void construction(void *data,int32_t owner,int32_t kind,int32_t id,
    int32_t x,int32_t y,int32_t size,int32_t creating,int32_t mode)
{
    PharaohMissionScene *r=data;
    pharaoh_building_construction_add_to_map(&r->construction,
        (uint32_t)owner,kind,id,x,y,size,(uint32_t)creating,(uint32_t)mode);
}
/* Native 0x005CFCD4 squares; the pyramid preview reads entry 2 at
 * 0x005CFCDC, four samples per piece. */
static const int32_t PreviewSampleSquares[7]={0,1,4,9,16,25,36};
/* Native 0x005CFCF0 screen offsets of footprint tiles, 8-byte rows. */
static const int32_t PreviewPixelOffsets[36][2]={
    {0,0},{-30,15},{30,15},{0,30},{-60,30},{60,30},{-30,45},{30,45},{0,60},
    {-90,45},{90,45},{-60,60},{60,60},{-30,75},{30,75},{0,90},{-120,60},{120,60},
    {-90,75},{90,75},{-60,90},{60,90},{-30,105},{30,105},{0,120},{-150,75},{150,75},
    {-120,90},{120,90},{-90,105},{90,105},{-60,120},{60,120},{-30,135},{30,135},{0,150}};

static void select_record_text(void *data,int32_t group,int32_t entry)
{
    PharaohMissionScene *r=data;
    pharaoh_text_select(&r->text,group,entry);
}
static void finalize_records(void *data)
{ pharaoh_map_refresh_all_tiles(&((PharaohMissionScene *)data)->surface); }

/* Set only live pointers and metadata-qualified aliases. All allocations and
 * process-lifetime image table state survive this rebinding after the read. */
/* The first unfinished obelisk 0x004E59C0 the obelisk work spots animate. */
static int32_t first_unfinished_obelisk(void *data)
{
    const PharaohSavedSceneViews *const v=data;
    return pharaoh_obelisk_first_unfinished(v->buildings,v->players,v->current_player);
}

static void bind_live(PharaohMissionScene *r)
{
    PharaohSavedSceneViews *v=&r->saved.view;
    const PharaohMissionSceneProgram *p=r->inputs.program;
    uint8_t *metadata=v->metadata;
    PharaohScenarioMetadata *meta=(PharaohScenarioMetadata *)(void *)metadata;
    const int32_t player=*v->current_player;
    r->scenario_mode=*(const int32_t *)(const void *)metadata;
    r->map.terrain=v->terrain;
    r->surface.image_ids=v->images;r->surface.property_flags=v->properties;
    r->surface.edge_flags=v->edges;r->surface.canal_water=v->canal_water;
    r->surface.height_values=v->height_values;r->surface.fertility=v->fertility;
    r->surface.variation_tag=v->variation_tag;r->surface.meadow_value=v->meadow_value;
    r->surface.random=v->random;r->surface.buildings=v->buildings;
    r->surface.building_ids=v->building_ids;
    r->surface.blocked_grid=v->walker_ids;
    r->surface.entry_x=r->saved.destinations[122];
    r->surface.entry_y=r->saved.destinations[123];
    r->surface.exit_x=r->saved.destinations[124];
    r->surface.exit_y=r->saved.destinations[125];
    r->surface.entry_tile=r->saved.destinations[132];
    r->surface.exit_tile=r->saved.destinations[133];
    r->surface.building_orientation=(const uint32_t *)(const void *)v->city_orientation;
    r->surface.scenario_entry_x=&meta->land_exit_x;
    r->surface.scenario_entry_y=&meta->land_exit_y;
    r->surface.scenario_exit_x=&meta->quake_x;
    r->surface.scenario_exit_y=&meta->quake_y;
    r->surface.sweep_start=r->saved.destinations[107];
    r->surface.sweep_countdown=r->saved.destinations[131];
    r->records.terrain=v->terrain;r->records.property_flags=v->properties;
    r->records.overlay_values=v->canal_water;
    r->records.storages=(const PharaohBuildingStorageRecord *)(const void *)v->storages;
    r->records.ferry_paths=r->saved.destinations[138];
    r->records.highest_building=r->saved.destinations[93];
    r->records.highest_building_ever=r->saved.destinations[39];
    r->roads.terrain=v->terrain;r->roads.players=v->players;
    r->roads.current_player=v->current_player;
    r->road_access.building_ids=v->building_ids;
    r->access.terrain=v->terrain;r->access.origin=r->geometry.grid_start;
    r->access.width=r->geometry.width;r->access.height=r->geometry.height;
    /* 0x0047FEB0 reads the five ranks at 00EA5F1C + current player * 0x49D8. */
    r->access.preferred_regions=v->players[*v->current_player].largest_road_networks;
    r->special_entry.buildings=v->buildings;
    r->route_search.terrain=v->terrain;
    r->repair.terrain=v->terrain;r->repair.edges=v->edges;r->repair.footprints=v->properties;
    r->occupancy.terrain=v->terrain;
    r->occupancy.buildings=v->buildings;
    r->routing.tile_direction=r->saved.destinations[14];
    r->routing.footprints=v->properties;
    r->routing.flood_tiles=r->flood_world.tiles;
    r->routing.map_orientation=&r->map_orientation;
    r->routing.city_orientation=v->city_orientation;
    r->counts_context.highest_building=r->records.highest_building;
    r->counts_context.players=v->players;r->counts_context.current_player=v->current_player;
    r->ui.players=v->players;r->ui.current_player=v->current_player;
    r->ui.people_at_age=v->players[player].people_at_age;
    r->ui.health_buildings=(const PharaohHealthCoverageBuilding *)(const void *)v->buildings;
    r->ui.god_status=(const int16_t *)(const void *)meta->god_status;
    r->supply.cities=(const PharaohEmpireCityRecord *)(const void *)v->empire_cities;
    r->supply.route_limits=r->saved.destinations[114];
    r->supply.players=v->players;r->supply.current_player=v->current_player;
    r->supply.allowed_buildings=(const int16_t *)(const void *)meta->allowed_buildings;
    r->resources.events=(const PharaohScenarioEvent *)chunk(r,136,4);
    r->resources.event_count=r->saved.destinations[136];
    r->monument_assets.goal_definition_ids=meta->goal_definition_ids;
    r->monument_assets.animation_set=&meta->monument_era;
    /* Sun temple, mausoleum, royal tomb, caesareum, lighthouse, library and
     * Abu Simbel images for the loader 0x00470990 and the rotated refresh
     * 0x0046D840 of the city that was just read. */
    pharaoh_scene_bind_monument_images(&r->monument_images,&(PharaohSceneMonumentImageInputs){
        .surface=&r->surface,.assets=&r->monument_assets,.walkers=v->walkers,.walker_grid=v->walker_ids,
        .slot_walkers=pharaoh_saved_scene_native_symbol(&r->saved,PHARAOH_SCENE_NATIVE_SLOT_WALKERS,2),
        .current_walker=pharaoh_saved_scene_native_symbol(&r->saved,PHARAOH_SCENE_NATIVE_CURRENT_WALKER,4),
        .overlay=&r->overlay,
        .tombs_delivered=pharaoh_saved_scene_native_symbol(&r->saved,PHARAOH_SCENE_NATIVE_MONUMENT_DELIVERED,36u*4u),
        .tombs_required=pharaoh_saved_scene_native_symbol(&r->saved,PHARAOH_SCENE_NATIVE_MONUMENT_REQUIRED,36u*4u),
        .current_player=(const uint32_t *)(const void *)v->current_player,
        .viewport=r->view_state.viewport,
        .mausoleum_rotation=(const uint32_t *)(const void *)&r->special_positions.type_de_packed},
        &r->construction,&r->rotated_operations);
    /* Work spot rows the loader resets when a monument is placed (0x00470990). */
    r->animations=(PharaohMonumentAnimationRegistry){.sphinx=r->saved.monument_data.sphinx,
        .sun_temple=r->saved.monument_data.sun_temple,.library=r->saved.monument_data.library,
        .abu_simbel=r->saved.monument_data.abu_simbel,.caesareum=r->saved.monument_data.caesareum,
        .lighthouse=r->saved.monument_data.lighthouse,.royal_tomb=r->saved.monument_data.royal_groups,
        .small_obelisk=r->saved.monument_data.small_obelisk,
        .large_obelisk=r->saved.monument_data.large_obelisk,.buildings=v->buildings,
        .find_incomplete_obelisk=first_unfinished_obelisk,.find_user=v};
    r->construction.animations=&r->animations;
    r->construction.animation_scripts=pharaoh_monument_animation_scripts;
    r->construction.animation_script_count=PHARAOH_MONUMENT_ANIMATION_SCRIPT_COUNT;
    r->enemy_assets.enemy_type=&meta->enemy_kind;
    r->menu.allowed_buildings=r->supply.allowed_buildings;
    r->menu.complexes_allowed=(const int16_t *)(const void *)meta->temple_complexes;
    r->menu.god_status=r->ui.god_status;
    r->menu.goal_text_ids=r->monument_assets.goal_definition_ids;
    r->demand.players=v->players;r->demand.current_player=v->current_player;
    r->demand.planned_kinds=r->monument_assets.goal_definition_ids;
    r->complex.buildings=v->buildings;r->complex.walkers=v->walkers;
    for(int32_t i=0;i<13;++i)
        r->complex_reference_walker_ids[i]=&r->saved.monument_data.sun_temple[i].spot->walker_id;
    r->complex.reference_walker_ids=r->complex_reference_walker_ids;
    r->pyramid.buildings=v->buildings;r->pyramid.walkers=v->walkers;
    r->pyramid.tile_building_ids=v->building_ids;
    for(int32_t i=0;i<4;++i) {
        r->base_progress[i].buildings=v->buildings;r->base_progress[i].walkers=v->walkers;
    }
    /* DWORD +4 of the native receivers, set by their constructors: the
       library 0x006FD5D8 (0x0040D280) and the caesareum 0x006FD368
       (0x00416C20) store 2, the lighthouse 0x006DE548 (0x004E6400) 3. The
       royal-tomb progress never reads it. */
    r->base_progress[0].parts=2;r->base_progress[1].parts=2;r->base_progress[2].parts=3;
    r->granary.buildings=v->buildings;
    r->granary.storages=(const PharaohBuildingStorageRecord *)(const void *)v->storages;
    r->granary.highest_building=r->records.highest_building;
    r->empire_images.objects=(PharaohEmpireObjectRecord *)(void *)v->empire_objects;
    memcpy(&r->scenario_rank,&meta->initial_rank,sizeof r->scenario_rank);
    r->empire_images.scenario_rank=&r->scenario_rank;
    r->export_keep.highest_building=r->records.highest_building;
    r->export_keep.produced=(const uint32_t *)(const void *)meta->monument_required_amounts;
    r->export_keep.consumed=(const uint32_t *)(const void *)meta->monument_stored_amounts;
    r->storage.storages=(PharaohBuildingStorageRecord *)(void *)v->storages;
    r->kingdom.highest_id=r->records.highest_building;
    r->construction.surface=&r->surface;
    r->construction.cities=(PharaohConstructionCity *)(void *)v->players;
    r->construction.current_player=(const uint32_t *)(const void *)v->current_player;
    r->construction.properties=p->building_properties;
    r->construction.formations=r->saved.destinations[24];
    r->construction.ferry_queues=r->saved.destinations[137];
    r->construction.saved_legions=(PharaohConstructionSavedLegion *)(void *)r->saved.mission_records.started.legions;
    r->construction_support.surface=&r->surface;
    r->construction_support.storages=(PharaohBuildingStorageRecord *)(void *)v->storages;
    r->construction_support.ferry_queues=r->saved.destinations[137];
    r->construction_support.resources=&r->resources;
    r->construction_support.highest_storage=&r->highest_storage;
    r->construction_support.monuments=&r->monument_slots;
    /* The obelisk create 0x004E5940 resets the work spots and its image
       update 0x004E5840 loads the stage scripts through these. */
    r->construction_support.animations=&r->animations;
    r->construction_support.animation_scripts=pharaoh_monument_animation_scripts;
    r->construction_support.animation_script_count=PHARAOH_MONUMENT_ANIMATION_SCRIPT_COUNT;
    r->construction_support.random=&r->random;
    pharaoh_construction_bind_support_operations(&r->construction_operations,&r->construction_support);
    r->construction.operations=&r->construction_operations;
    r->construction.resources=&r->resources;
    r->construction.random=&r->random;
    /* Rebuilding the tiles of buildings already placed in a mission (0x004D41E0)
     * publishes their images before the city construction host exists. */
    r->construction.house_images=&pharaoh_house_image_initial_data;
    r->temple_images=(PharaohTempleImageContext){.surface=&r->surface,
        .players=v->players,.current_player=v->current_player,
        .god_status=r->ui.god_status, /* 0x007848E2 */
        .tables=&pharaoh_temple_image_tables};
    pharaoh_temple_bind_wall_images(&r->temple_images);
    r->construction.temple_images=&r->temple_images;
    r->start.players=v->players;r->start.current_player=v->current_player;
    r->start.scenario_initial_rank=&meta->initial_rank;
    r->start.scenario_animation_flag=&meta->monument_era;
    r->start.game_is_replay=v->game_is_replay;
    r->start_bindings.scene=&r->saved;
}

/* 0x005409D0 over the host's file-name state. The native builds
 * "maps\<name>", strips any extension, writes the three bytes of
 * 0x00576274 ("map") into 0x00E38AEC and probes with 0x004CE3F0. The scene
 * owns no file system, so the host supplies that context. */
static bool scene_map_exists(void *data,char *path)
{
    PharaohMissionScene *r=data;
    if(r->inputs.custom_map_exists==NULL) return false;
    return pharaoh_scenario_map_exists(r->inputs.custom_map_exists,path);
}

static void read_state(void *data,int32_t file)
{
    PharaohMissionScene *r=data;
    pharaoh_saved_game_state_read(&r->reader.read,file);
    /* 0x004D58B0 indexes mission1.pak by settings->mission_id, so every
     * campaign mission reads from the same package the mission0 path uses and
     * the scenario name only reaches the custom-map branch of 0x005405B0.
     * What this factory cannot host is a custom scenario, whose branch needs
     * map_exists and setup_new_game. Placed buildings and monuments are rebuilt
     * by the load (0x00485F70).*/
    if(r->inputs.settings->is_custom_scenario!=0 ||
        *r->saved.view.current_player<0 || *r->saved.view.current_player>1) {
        r->status=PHARAOH_MISSION_SCENE_UNSUPPORTED;return;
    }
    bind_live(r);
}
static void reset_floodplain(void *data)
{
    PharaohMissionScene *r=data;
    pharaoh_floodplain_settings_initialize(r->saved.view.floodplain_settings);
}
/* 0x00485F70 publishes the images of the buildings already placed, through
 * the host's construction owners: let the host create them first. */
static void building_tiles_with_owners(void *data)
{
    PharaohMissionScene *r=data;
    if(r->bind_owners!=NULL) r->bind_owners(r->owners_user);
    if(r->building_tiles_step.apply!=NULL) r->building_tiles_step.apply(r->building_tiles_step.user_data);
}

void pharaoh_mission_scene_bind_initialize(PharaohMissionScene *r)
{
    pharaoh_saved_game_bind_scene_storage(&r->bindings,&r->saved,&r->reader.read);
    /* Geometry-dependent copies are normalized only after the real reader. */
    const PharaohSavedGameGeometry *g=r->initialize.scenario_geometry;
    r->access.origin=g->grid_start;r->access.width=g->width;r->access.height=g->height;
    r->special_entry.origin=&r->geometry.grid_start;
    pharaoh_saved_game_bind_scene(&r->initialize_operations,&r->bindings);
    r->building_tiles_step=r->initialize_operations.step[PHARAOH_INIT_BUILDING_TILES];
    r->initialize_operations.step[PHARAOH_INIT_BUILDING_TILES]=
        (PharaohSavedGameStepBinding){r,building_tiles_with_owners};
}

static void initialize_state(void *data)
{
    PharaohMissionScene *r=data;
    if(r->status<0) return;
    pharaoh_mission_scene_bind_initialize(r);
    pharaoh_saved_game_initialize(&r->initialize);
    r->status=PHARAOH_MISSION_SCENE_INITIALIZED;
}

/* 7027B8 and 6FDC88 are saved chunks: the scenario start, the menu and the
 * simulation must share those cells. The arrays back a missing chunk. */
static uint8_t *tutorial_flags(PharaohMissionScene *r)
{
    uint8_t *live=pharaoh_saved_scene_native_symbol(&r->saved,
        PHARAOH_SCENE_NATIVE_TUTORIAL_FLAGS,(uint32_t)sizeof(r->tutorial_a));
    return live!=NULL?live:r->tutorial_a;
}
static uint8_t *menu_flags(PharaohMissionScene *r)
{
    uint8_t *live=pharaoh_saved_scene_native_symbol(&r->saved,
        PHARAOH_SCENE_NATIVE_MENU_FLAGS,(uint32_t)sizeof(r->tutorial_b));
    return live!=NULL?live:r->tutorial_b;
}

static void configure(PharaohMissionScene *r)
{
    const PharaohMissionSceneInputs *in=&r->inputs;
    const PharaohMissionSceneProgram *p=in->program;
    const PharaohMapSurfaceContext *tables=p->surface_tables;
    const PharaohSavedSceneViews *v=&r->saved.view;
    r->image_tables=pharaoh_surface_image_initial_tables;
    r->surface=(PharaohMapSurfaceContext){
        .map=&r->map,.geometry=&r->grid,.border_size=&r->geometry.grid_border,
        .orientation=&r->map_orientation,.editor_active=&r->editor_active,
        .force_paved_roads=&r->force_paved,
        .entry_x=r->saved.destinations[122],.entry_y=r->saved.destinations[123],
        .exit_x=r->saved.destinations[124],.exit_y=r->saved.destinations[125],
        .entry_tile=r->saved.destinations[132],.exit_tile=r->saved.destinations[133],
        .row_x_start=r->row_x_start,.row_x_end=r->row_x_end,.row_start_offset=r->row_start,
        .area_x=&r->area_x,.area_y=&r->area_y,.area_offset=&r->area_offset,.channels_refresh_pending=&r->channels_pending,
        .current_tile=&r->current_tile,.adjacent=r->adjacent,.scan_x=&r->scan_x,.scan_y=&r->scan_y,
        /* 0x00487450 reads the metadata's climate byte 0x00784CB0, not the
           scene's current climate: an editor map load keeps the latter. */
        .climate=(const int16_t *)(const void *)
            &((const PharaohScenarioMetadata *)(const void *)v->metadata)->saved_difficulty,
        .water_revalidation_pending=&r->water_revalidation,.blocked_grid=v->walker_ids,
        .flood_tiles=r->flood_world.tiles,.groups=in->groups,.footprints=tables->footprints,
        .placement_failed=&r->placement_failed,.selection=&r->image_selection,
        .rings=tables->rings,.distance_offsets=tables->distance_offsets,
        .pyramid_style=(const uint32_t *)(const void *)&r->pyramid_style,
        .pyramid_regular=pharaoh_pyramid_regular_special,.pyramid_style_five=pharaoh_pyramid_mastaba_special,
        .pyramid_queue_count=&r->pyramid_queue_count,.pyramid_queue=r->pyramid_queue,
        .pyramid_stage3_offset=&r->pyramid_stage3,.pyramid_complex_offsets=pharaoh_pyramid_complex_temple_offsets,
        .pyramid_placement=&r->pyramid_placement,.undo=&r->undo,.snapshot_calls=&r->snapshot_calls,
        .preview_count=&PreviewSampleSquares[2],.preview_offsets=PreviewPixelOffsets};
    pharaoh_map_surface_bind_image_tables(&r->surface,&r->image_tables);
    r->undo=(PharaohMapBuildingUndo){v->buildings,r->undo_buildings,r->undo_ids,&r->undo_count,&r->undo_available};
    r->view_state=(PharaohCityViewState){.viewport=&r->projection.viewport,
        .visible_minimum_x=&r->view_visible_minimum_x,.visible_minimum_y=&r->view_visible_minimum_y,
        .visible_maximum_x=&r->view_visible_maximum_x,.visible_maximum_y=&r->view_visible_maximum_y,
        /* The native view camera is the saved camera 0x00BCA2BC/0x00BCA2C0
           that saved games and maps load. */
        .camera_x=v->camera_x,.camera_y=v->camera_y,
        .redraw_requested=&r->view_redraw_requested,.orientation=&r->map_orientation};
    r->view=(PharaohCityViewContext){.state=&r->view_state,.projection=&r->projection,
        .map_image_grid=(const int32_t *)v->images,.map_bounds=&r->grid.bounds,.screen_width=in->screen_width,
        .event_54_suppress_flood=in->editor_flag,.scroll_requested=in->scroll_requested};
    pharaoh_city_view_set_viewport_with_sidebar(&r->view);
    /* The first layout centres the camera; later layouts keep the saved camera. */
    r->view_state.rendered_camera_x=&r->view_rendered_camera_x;
    r->view_state.rendered_camera_y=&r->view_rendered_camera_y;
    r->initialize=(PharaohSavedGameInitializeContext){
        .geometry=&r->geometry,.current_climate=&r->current_climate,
        .map_view_orientation=&r->map_orientation,.flood_revalidation_pending=&r->water_revalidation,
        .removal_undo=&r->removal_undo.signed_value,.city_overlay=&r->overlay,.previous_city_overlay=&r->previous_overlay,
        .briefing=in->briefing,.message_scroll_position=&r->message_scroll,.message_list_scroll=&r->message_list_scroll,
        .ui_flag=&r->ui_flag,.health_recompute_distances=&r->health_pending,.warship_wharf_count=&r->warship_wharves,
        .scenario_mode=&r->scenario_mode,.custom_value_78d828=&r->custom_value};
    r->monument_assets=(PharaohSceneMonumentAssets){.libraries=in->libraries,.mission_id=&in->settings->mission_id,
        .scenario_name="Nubt",.pyramid_style=&r->pyramid_style,.extra_script_monument=(int32_t *)(void *)&r->phrase_bank.extra_script_monument,.mausoleum_size=&r->mausoleum_size};
    r->enemy_assets=(PharaohSceneEnemyAssets){.libraries=in->libraries,.enemy_models=in->figure_models->enemy_models,.figure_models=in->figure_models->figure_models};
    r->sound=(PharaohCitySoundInitializeContext){r->sound_records,&r->sound_tick,in->clock_user_data,in->get_time};
    r->assets=(PharaohSceneAssetBindings){in->settings,in->building_models,in->figure_models,in->tax_model,&r->monument_assets,&r->enemy_assets,&r->sound};
    r->records=(PharaohSceneRecords){.grid=&r->grid,.row_x_start=r->row_x_start,.row_x_end=r->row_x_end,.row_start_offset=r->row_start,
        .first_garden_image=(const int32_t *)(const void *)&in->groups[328].first_image,.derived_flag=&r->derived_flag,
        .state_pair_first=&r->state_pair[0],.state_pair_second=&r->state_pair[1],.route_reset_values=r->route_reset,
        .highest_storage=&r->highest_storage,.anchor_x=&r->anchor_x,.anchor_y=&r->anchor_y,.active_transport_count=&r->transport_count,
        .building_properties=(const int32_t *)(const void *)p->building_properties,.construction_size=&r->construction_size,
        .add_building_to_map=construction,.construction_user_data=r,.message_problems=&r->message_problem,
        .get_tick=in->get_time,.clock_user_data=in->clock_user_data,.view=&r->view,
        .extra_camera_bounds_enabled=&r->extra_camera_bounds};
    r->routing=(PharaohSceneRouting){.geometry=&r->geometry,.citizen=r->routing_cells[0],.noncitizen=r->routing_cells[1],
        .water=r->routing_cells[2],.walls=r->routing_cells[3],.cleared_building_image=&in->groups[0].first_image,
        .flood_image_base=&in->groups[528].first_image,.buildings_without_id_cleared=&r->buildings_without_id};
    r->roads=(PharaohRoadNetworkContext){.geometry=&r->geometry,.citizen_routing=(const int8_t *)r->routing_cells[0],.regions=r->regions,.shades=r->shades,.queue=r->road_queue};
    r->road_access=(PharaohRoadAccessContext){.ring_offsets=p->road_tables!=NULL?p->road_tables->ring_offsets:NULL,.ring_xy=p->road_tables!=NULL?p->road_tables->ring_xy:NULL};
    r->access=(PharaohRoadAccessMap){.routing_distance=r->route_distance,.region_color=r->regions,
        .perimeter_offsets=p->access_tables!=NULL?p->access_tables->perimeter_offsets:NULL,.coordinate_offsets=p->access_tables!=NULL?p->access_tables->coordinate_offsets:NULL,
        .result_x=&r->area_x,.result_y=&r->area_y,.last_tile=&r->last_access_tile}; /* one native pair 0x00D3B4E4/0x00D3B4E0 */
    /* 0x00481210 reads the entrance rows 0x005F3878/0x005F5498 and the pyramid
     * layout directions 0x005E4EF8 for every placed monument. */
    r->special_entry=(PharaohSpecialEntryMap){.buildings=r->saved.view.buildings,
        .mastaba_entries=(const PharaohMastabaEntranceRow *)(const void *)
            &pharaoh_pyramid_entrance_words[PHARAOH_MASTABA_ENTRANCE_FIRST_WORD],
        .pyramid_entries=(const PharaohPyramidEntranceRow *)(const void *)pharaoh_pyramid_entrance_words,
        .layout_directions=(const PharaohPyramidEntranceDirection *)(const void *)
            &pharaoh_pyramid_image_initial_data.regular[0][0],
        .pyramid_style=&r->pyramid_style,.origin=&r->geometry.grid_start};
    r->route_search=(PharaohRoutingSearchState){.distance=r->route_distance,.queue_items=r->route_queue,.land_citizen=(const int8_t *)r->routing_cells[0]};
    r->repair.routing=&r->route_search;
    r->occupancy=(PharaohOccupancyState){.offsets=(const PharaohOccupancyOffset *)(const void *)tables->footprints,
        .objects=(const uint8_t *const *)(const void *)r->flood_world.tiles,.buildings=v->buildings};
    r->counts_context=(PharaohSceneCounts){.roads=&r->roads,.access=&r->road_access,
        .total_buildings=r->counts.total,.active_buildings=r->counts.active,
        .service_totals=r->counts.services_total,.service_actives=r->counts.services_active,
        .occupancy=&r->occupancy};
    r->ui=(PharaohSceneUi){.build_menu=&r->menu,.active_buildings=r->counts.active,.coverage=&r->coverage};
    r->supply.allowed_buildings=(const int16_t *)(const void *)
        ((const PharaohScenarioMetadata *)(const void *)v->metadata)->allowed_buildings;
    r->resources=(PharaohResourceAvailabilityContext){.supply=&r->supply,.resource_count=&r->resource_count,.resources=r->resource_ids,.food_count=&r->food_count,.foods=r->food_ids};
    r->empire_catalog=*p->empire_images;
    /*004425C0 reloads these live SG3 group first-image values.*/
    r->empire_catalog.default_city_group=(int32_t)in->groups[274].first_image;
    r->empire_catalog.rank_ten_city_group=(int32_t)in->groups[436].first_image;
    r->empire_catalog.type_two_city_group=(int32_t)in->groups[433].first_image;
    r->empire_catalog.type_four_city_group=(int32_t)in->groups[438].first_image;
    r->empire_images=(PharaohEmpireImagesContext){.catalog=&r->empire_catalog,
        .default_image_base=(const int32_t *)(const void *)&in->groups[459].first_image,
        .default_image_limit=(const int32_t *)(const void *)&in->groups[460].first_image,.images=in->images,.image_count=in->image_count};
    r->economy=(PharaohSceneEconomy){&r->resources,&r->empire_images};
    r->complex=p->complex_tables!=NULL?*p->complex_tables:(PharaohComplexProgressContext){0};
    r->pyramid=p->pyramid_tables!=NULL?*p->pyramid_tables:(PharaohPyramidSummaryContext){0};
    r->pyramid.style=&r->pyramid_style;r->pyramid.frontier_count=&r->frontier_count;r->pyramid.frontier_parts=r->frontier;
    r->demand=(PharaohMonumentResourceDemand){.complex=&r->complex,.pyramid=&r->pyramid};
    r->requirements=(PharaohMonumentBuildRequirements){&r->demand,pharaoh_monument_definitions,
        &r->base_progress[0],&r->base_progress[1],&r->base_progress[2],&r->base_progress[3]};
    r->menu=(PharaohBuildMenuContext){.supply=&r->supply,.monuments=&r->requirements,.settings=in->settings,
        .tutorial_rules=p->menu_tables->tutorial_rules,.tutorial_flags=tutorial_flags(r),
        .is_custom_scenario=&in->settings->is_custom_scenario,.cheat_allow_all=&r->cheat_allow_all,.editor_active=(const int32_t *)(const void *)&r->editor_active,
        .final_mission_id=p->menu_tables->final_mission_id,.types=p->menu_tables->types,.enabled=r->menu_enabled,.selected_category=&r->selected_category,
        .sidebar_buttons={r->sidebar[0],r->sidebar[1]}};
    memcpy(r->sidebar[0],p->menu_tables->sidebar_buttons[0],sizeof(r->sidebar[0]));
    memcpy(r->sidebar[1],p->menu_tables->sidebar_buttons[1],sizeof(r->sidebar[1]));
    r->granary=(PharaohGranarySupplyContext){.resource_totals=r->granary_totals,.candidates=&r->granary_candidates,.candidate_count=&r->granary_candidate_count};
    r->storage=(PharaohSceneStorage){.granary_supply=&r->granary,.monuments=&r->monument_slots,.asset_monuments=&r->monument_assets};
    r->export_keep=(PharaohExportKeepContext){.monuments=&r->demand,.categories=p->export_categories,.population_limits=p->export_limits,.export_keep=r->export_amounts};
    r->kingdom=(PharaohBuildingAccessContext){.access=&r->access,.pyramid=&r->special_entry,.repair=&r->repair,
        .event_popup=&r->event_popup,.removal_undo=&r->removal_undo.value,.operations=&r->kingdom_operations};
    /* 0x0046D840 refreshes gatehouses, temple complexes and water buildings
     * already placed by the mission while it loads. */
    pharaoh_rotated_bind_temple_images(&r->rotated_operations,&r->temple_images);
    r->construction.libraries=in->libraries; /* 0x00F55BB0 */
    {
        /* 0x005E4588: the obelisk stage scripts, four small then six large. */
        static const char *const obelisk_scripts[10]={"Obelisk3x3a","Obelisk3x3b",
            "Obelisk3x3c","Obelisk3x3d","Obelisk5x5a","Obelisk5x5b","Obelisk5x5c",
            "Obelisk5x5d","Obelisk5x5e","Obelisk5x5f"};
        r->construction_support.libraries=in->libraries;
        r->construction_support.obelisk_scripts=obelisk_scripts;
    }
    r->construction.temple_scripts=pharaoh_temple_complex_library_names;
    r->construction.pyramid_images=&r->bindings.pyramid_images; /* bound by 0x0046F7B0 setup */
    r->rotated=(PharaohRotatedBuildingContext){.venue=&r->venue,
        .water_footprint=&r->rotated_footprint,.water_lift=&r->rotated_water_lift,
        .properties=p->building_properties,.operations=&r->rotated_operations};
    r->flood_memory=(PharaohFloodMemory){r->memory.user_data,r->memory.allocate,r->memory.release};
    r->flood_lists=(PharaohFloodListsContext){.world=&r->flood_world,.memory=&r->flood_memory};
    r->flood_build=(PharaohFloodBuildContext){.map=&r->map,.surface=&r->surface};
    r->bindings=(PharaohSceneInitializeBindings){.initialize=&r->initialize,.assets=&r->assets,.records=&r->records,
        .routing=&r->routing,.counts=&r->counts_context,.ui=&r->ui,.storage=&r->storage,.economy=&r->economy,
        .surface=&r->surface,.kingdom=&r->kingdom,.rotated=&r->rotated,.export_keep=&r->export_keep,
        .floods=&r->flood_build,.flood_lists=&r->flood_lists,.flood_operations=&r->flood_operations};
    r->text.catalog=in->text;
    r->messages=(PharaohCityMessageScenarioReset){.queue=r->message_queue,.messages_used=r->saved.destinations[79],
        .shown_index=&r->message_shown,.scroll_position=&r->message_scroll,.list_scroll=&r->message_list_scroll,
        .posted_once=&r->message_posted,.fire_last_time=&r->message_fire,.collapse_last_time=&r->message_collapse,
        .reserved1=&r->message_reserved[0],.reserved2=&r->message_reserved[1],.count_problem=&r->message_problem_count,
        .queue_reserved=&r->message_reserved[2],.problem=&r->message_problem,.get_time=in->get_time,.clock_user_data=in->clock_user_data};
    r->record_apply.special_positions=&r->special_positions;
    r->record_apply.current_text=&r->text.current;
    r->record_operations=(PharaohMissionRecordApplyOperations){.user_data=r,.select_text=select_record_text,.finalize_records=finalize_records};
    r->profile=(PharaohWalkerActionProfileState){.entries=r->profiles,.query_counter=in->query_counter,.get_tick_count=in->get_tick,.clock_user_data=in->clock_user_data};
    pharaoh_walker_action_profile_bind_cells(&r->profile,&r->profile_cells);
    r->start_bindings=(PharaohScenarioStartBindings){&r->saved,&r->menu,&r->messages,&r->record_apply,&r->record_operations,&r->profile,in->query_frequency};
    r->start=(PharaohScenarioStartMissionContext){.user_data=r,
        /* 0x0057626C is "maps\\", the prefix 0x005405B0 puts in front of the
         * scenario name before the custom-map branch reads it. */
        .path_prefix="maps\\",.map_exists=scene_map_exists,.settings=in->settings,
        .tutorial_legions_message_posted=&r->tutorial_legions,.current_window_id=in->window_id,.window_redraw_requested=in->redraw_requested,
        .player_name_destination=r->player_name,.difficulty_percentages=p->difficulty_percentages,
        .starting_favor_by_difficulty=p->starting_favor,.salary_by_rank=p->salary_by_rank,.campaign_index=p->campaign_index,
        .tutorial_first_mission=&r->tutorial_first,.tutorial_first_five=&r->tutorial_five,
        .tutorial_ready_flags={&r->tutorial_ready[0],&r->tutorial_ready[1],&r->tutorial_ready[2],&r->tutorial_ready[3],&r->tutorial_ready[4],&r->tutorial_ready[5],&r->tutorial_ready[6]},
        .tutorial_rules=p->menu_tables->tutorial_rules,.tutorial_rule_count=26,
        .tutorial_flags_a=tutorial_flags(r),.tutorial_flags_a_count=26,.tutorial_flags_b=menu_flags(r),.tutorial_flags_b_count=15};
    r->load_operations=(PharaohCampaignMissionLoadOperations){r,read_state,reset_floodplain,initialize_state};
    r->load=(PharaohCampaignMissionLoadContext){in->package_files,in->settings,&r->cheats_used,&r->load_operations};
    r->entry=(PharaohCampaignMissionEntry){&r->load,&r->start,in->briefing,"Nubt"};
    bind_live(r);
    pharaoh_scenario_bind_start_steps(&r->start,&r->start_bindings);
    pharaoh_campaign_mission_bind_entry(&r->entry,&(PharaohBriefingOperations){0});
}

/* 0x00448960 and 0x0051F780, the event object's element callbacks. */
static void construct_scene_event(void *context,void *element)
{(void)context;(void)pharaoh_editor_event_initialize(element);}
static void destroy_scene_event(void *context,void *element)
{(void)context;(void)element;}

PharaohMissionScene *pharaoh_mission_scene_create(const PharaohMissionSceneInputs *in)
{
    if(in==NULL || in->program==NULL || in->settings==NULL || in->briefing==NULL ||
       in->window_id==NULL || in->redraw_requested==NULL || in->text==NULL || in->package_files==NULL ||
       in->building_models==NULL || in->figure_models==NULL || in->tax_model==NULL || in->libraries==NULL ||
       in->groups==NULL || in->images==NULL || in->image_count==NULL || in->get_time==NULL ||
       in->get_tick==NULL || in->query_counter==NULL || in->query_frequency==NULL) return NULL;
    const PharaohMissionSceneProgram *p=in->program;
    if(p->surface_tables==NULL || p->menu_tables==NULL || p->empire_images==NULL ||
       p->building_properties==NULL || p->export_categories==NULL || p->export_limits==NULL ||
       p->campaign_index==NULL || p->difficulty_percentages==NULL || p->starting_favor==NULL || p->salary_by_rank==NULL) return NULL;
    const PharaohSavedSceneMemory memory=in->memory!=NULL?*in->memory:(PharaohSavedSceneMemory){NULL,allocate,release};
    if(memory.allocate==NULL || memory.release==NULL) return NULL;
    PharaohMissionScene *r=memory.allocate(memory.user_data,(uint32_t)sizeof(*r));
    if(r==NULL) return NULL;
    memset(r,0,sizeof(*r));r->memory=memory;r->inputs=*in;
    pharaoh_crt_random_seed(&r->random,in->random_seed);
    if(!pharaoh_saved_scene_storage_open(&r->saved,in->settings,&r->memory)) {
        memory.release(memory.user_data,r);return NULL;
    }
    {
        /* 0x004483A0, the static constructor of the event object 0x00785D70:
           each event's id is its index and the invasion record is reset. A
           map started from the map selection (the editor's too) clears its
           invasions 0x004B8C90 before any file fills the object. */
        static const PharaohCrtEhVectorHost eh_host={NULL,NULL};
        const PharaohEventManagerInitContext events={&eh_host,construct_scene_event,
            destroy_scene_event,NULL};
        uint8_t *const manager=pharaoh_saved_scene_native_symbol(&r->saved,
            PHARAOH_SCENE_NATIVE_EVENT_MANAGER,sizeof(PharaohScenarioEventObject));
        if(manager!=NULL) (void)pharaoh_event_manager_static_init(&events,manager);
    }
    /* Native51/52 destinations ARE these mutable service counters. */
    r->saved.destinations[51]=r->counts.services_total;
    r->saved.destinations[52]=r->counts.services_active;
    /* Saved chunk 147 (0x00D38360) is Floods +0x32C40, not a second copy. */
    r->saved.destinations[147]=&r->flood_world.settings;
    r->saved.view.floodplain_settings=
        &r->flood_world.settings;
    PharaohSavedSceneReaderInputs reader=in->reader;
    reader.compressed.scratch_input=r->codec_scratch;
    reader.random=&r->random;reader.pyramid_style=&r->pyramid_style;
    reader.default_resource_prices=in->program->default_resource_prices;
    reader.pyramid_parts=(const int32_t *)pharaoh_pyramid_part_counts;
    reader.mastaba_parts=(const int32_t *)pharaoh_mastaba_part_counts;
    pharaoh_saved_scene_reader_bind(&r->reader,&r->saved,&reader);
    configure(r);r->status=PHARAOH_MISSION_SCENE_READY;
    return r;
}
void pharaoh_mission_scene_destroy(PharaohMissionScene *r)
{
    if(r==NULL) return;
    pharaoh_floods_reset(&r->flood_lists);
    pharaoh_saved_scene_reader_close(&r->reader);
    pharaoh_saved_scene_storage_close(&r->saved);
    const PharaohSavedSceneMemory memory=r->memory;
    memory.release(memory.user_data,r);
}
int32_t pharaoh_mission_scene_load_nubt(PharaohMissionScene *r)
{
    if(r==NULL) return PHARAOH_MISSION_SCENE_IO_FAILED;
    /* The name reaches only the custom-map branch of 0x005405B0, which this
     * factory still rejects; the campaign branch takes its mission from
     * settings->mission_id, so any campaign mission is admitted here. */
    if(r->inputs.settings->is_custom_scenario!=0 ||
        r->status!=PHARAOH_MISSION_SCENE_READY) return PHARAOH_MISSION_SCENE_UNSUPPORTED;
    pharaoh_scenario_start_mission(&r->start,"Nubt",0);
    if(r->status==PHARAOH_MISSION_SCENE_INITIALIZED) r->status=PHARAOH_MISSION_SCENE_LOADED;
    else if(r->status==PHARAOH_MISSION_SCENE_READY) r->status=PHARAOH_MISSION_SCENE_IO_FAILED;
    return r->status;
}
int32_t pharaoh_mission_scene_status(const PharaohMissionScene *r)
{return r!=NULL?r->status:PHARAOH_MISSION_SCENE_IO_FAILED;}
PharaohCampaignMissionEntry *pharaoh_mission_scene_entry(PharaohMissionScene *r)
{return &r->entry;}
PharaohMissionRecordsState *pharaoh_mission_scene_mission_records(PharaohMissionScene *r)
{return &r->saved.mission_records;}
PharaohMissionSpecialPositions *pharaoh_mission_scene_special_positions(PharaohMissionScene *r)
{return &r->special_positions;}
PharaohCrtRandom *pharaoh_mission_scene_random(PharaohMissionScene *r)
{return &r->random;}

/* Borrow the actual Native world owners. Platform UI, cursor/font/layout and
 * complete operations remain with the caller; no shadow world or callbacks. */
void pharaoh_mission_scene_bind_building_info_world(PharaohMissionScene *r,
    PharaohBuildingInfoLiveContext *ui,PharaohBuildingInfoLiveInitContext *init)
{
    static const int32_t neighbours[9]={0,-228,228,1,-1,-229,-227,227,229};
    PharaohSavedSceneViews *v=&r->saved.view;
    ui->buildings=v->buildings;ui->walkers=v->walkers;
    ui->formations=r->saved.destinations[24];
    ui->storage=(PharaohBuildingStorageRecord *)(void *)v->storages;
    ui->food_count=&r->food_count;ui->foods=r->food_ids;
    ui->resource_count=&r->resource_count;ui->resources=r->resource_ids;
    ui->phrase_counts=r->phrase_bank.weights;ui->tutorial_flags=menu_flags(r);
    ui->current_window=r->inputs.window_id;ui->redraw_requested=r->inputs.redraw_requested;
    init->ui=ui;init->models=r->inputs.building_models->building_models;
    init->editor_active=(const int32_t *)(const void *)&r->editor_active;
    init->pending_warning_count=&r->info_warning_state;
    init->grid_start=&r->geometry.grid_start;
    init->building_ids=v->building_ids;init->walker_ids=v->walker_ids;
    init->rubble_types=r->saved.destinations[168];init->canals=v->canal_water;
    init->bitfields=v->properties;init->sprites=r->saved.destinations[18];
    init->terrain=v->terrain;
    init->entry_flag=r->saved.destinations[132];init->exit_flag=r->saved.destinations[133];
    init->neighbours=neighbours;init->sentry_request=r->saved.destinations[116];
}

/* Actual saved and routing owners; the A835FC combat-strength grid is this
 * scene's own cell, written by the soldier-strength pass 0x004BA090. */
void pharaoh_mission_scene_bind_debug_grid_values(PharaohMissionScene *r,
    PharaohCityDebugGridValues *g)
{
    const PharaohSavedSceneViews *const v=&r->saved.view;
    *g=(PharaohCityDebugGridValues){
        .building_ids=v->building_ids,.walker_ids=v->walker_ids,
        .building_damage=r->saved.destinations[18],.terrain=v->terrain,
        .images=v->images,.service_visits=v->service_visits,
        .routing_distance=(const uint32_t *)(const void *)r->route_distance,
        .bitfields=v->properties,.edges=v->edges,.canals=v->canal_water,
        .random=v->random,.sprites=r->saved.destinations[14],
        .elevation=r->saved.destinations[17],.desirability=r->saved.destinations[16],
        .soldier_strength=r->soldier_strength,
        .old_types=r->saved.destinations[168],
        .land_citizen=(const int8_t *)(const void *)r->routing_cells[0],
        .land_noncitizen=(const int8_t *)(const void *)r->routing_cells[1],
        .water=(const int8_t *)(const void *)r->routing_cells[2],
        .walls=(const int8_t *)(const void *)r->routing_cells[3],
        .road_network=r->regions,.road_segment=r->shades};
}

/* These descriptors borrow the same saved world and D3B4E4/E0 area scratch
 * as the actual Native482650/47FD30 consumers. No private scan substitutes. */
void pharaoh_mission_scene_bind_info_industry_world(PharaohMissionScene *r,
    PharaohInfoIndustryLiveContext *industry,PharaohFoodSupplyQueryContext *food,
    PharaohMapHouseWaterContext *water)
{
    const PharaohSavedSceneViews *const v=&r->saved.view;
    *food=(PharaohFoodSupplyQueryContext){
        .buildings=v->buildings,.models=r->inputs.building_models->building_models,
        .players=(const PharaohFoodSupplyPlayer *)(const void *)v->players,
        .current_player=(const uint32_t *)(const void *)v->current_player,
        .first_ratio_price=(const uint32_t *)r->saved.destinations[52]+8,
        .second_ratio_price=(const uint32_t *)r->saved.destinations[52]+7,
        .cities=(const PharaohEmpireCityRecord *)r->saved.destinations[50],
        .trade_amounts=(const PharaohEmpireTradeAmounts *)r->saved.destinations[114],
        .map_origin=&r->geometry.grid_start,.current_tile=&r->current_tile,
        .soil_values=r->saved.destinations[135],.footprints=r->surface.footprints,
        .occupancy=&r->occupancy};
    *water=(PharaohMapHouseWaterContext){
        .buildings=v->buildings,.building_ids=v->building_ids,
        .map_width=r->map.width,.map_height=r->map.height,.map_origin=r->map.origin,
        .result_x=&r->area_x,.result_y=&r->area_y};
    industry->food=food;industry->house_water=water;
    industry->players=v->players;
    industry->current_player=(const uint32_t *)(const void *)v->current_player;
    industry->farm_progress_max=r->inputs.program->farm_progress_max;
    industry->month=r->saved.destinations[36];
    industry->flood_season_month=&r->flood_world.season_month;
    industry->harvest_months=r->inputs.program->farm_harvest_months;
}

void pharaoh_mission_scene_bind_info_init_resources(PharaohMissionScene *r,
    PharaohBuildingInfoInitProviders *p)
{p->resources=&r->resources;}

PharaohBuildingInfoPhraseWeightBank *pharaoh_mission_scene_info_phrase_bank(PharaohMissionScene *r)
{return &r->phrase_bank;}

const PharaohSavedSceneStorage *pharaoh_mission_scene_storage(const PharaohMissionScene *r)
{return &r->saved;}
const PharaohSavedGameGeometry *pharaoh_mission_scene_geometry(const PharaohMissionScene *r)
{return &r->geometry;}
/* The saved-game write 004D4E20 transfers the ten histories, clears and
   rebuilds the route samples and compresses through the same scratch the
   reader uses, so it needs this scene's reader, its row tables and that
   buffer. */
PharaohSavedSceneReader *pharaoh_mission_scene_reader(PharaohMissionScene *r)
{return &r->reader;}
uint8_t *pharaoh_mission_scene_codec_scratch(PharaohMissionScene *r)
{return r->codec_scratch;}
const int32_t *pharaoh_mission_scene_row_x_start(const PharaohMissionScene *r)
{return r->row_x_start;}
const int32_t *pharaoh_mission_scene_row_x_end(const PharaohMissionScene *r)
{return r->row_x_end;}
const int32_t *pharaoh_mission_scene_row_start_offset(const PharaohMissionScene *r)
{return r->row_start;}
int32_t pharaoh_mission_scene_row_count(const PharaohMissionScene *r)
{(void)r;return SCENE_ROWS;}
/* The saved-game load 004D5100 clears every map grid through 0046FA40 and
   runs the same initializer the mission start runs, so it needs this scene's
   image tables, its two road-region grids (00A76AEC and 00A69FDC) and the
   initializer and storage owners. */
int32_t *pharaoh_mission_scene_extra_camera_bounds(PharaohMissionScene *r)
{return r!=NULL?&r->extra_camera_bounds:NULL;}
PharaohSavedGameInitializeContext *pharaoh_mission_scene_initialize(PharaohMissionScene *r)
{return &r->initialize;}
PharaohSurfaceImageTables *pharaoh_mission_scene_image_tables(PharaohMissionScene *r)
{return &r->image_tables;}
uint8_t *pharaoh_mission_scene_road_regions(PharaohMissionScene *r)
{return r->regions;}
uint8_t *pharaoh_mission_scene_road_shades(PharaohMissionScene *r)
{return r->shades;}
uint8_t *pharaoh_mission_scene_soldier_strength(PharaohMissionScene *r)
{return r->soldier_strength;}
PharaohConstructionSupportContext *pharaoh_mission_scene_construction_support(
    PharaohMissionScene *r)
{return &r->construction_support;}
PharaohFloodListsContext *pharaoh_mission_scene_flood_lists(PharaohMissionScene *r)
{return &r->flood_lists;}
PharaohMissionRecordApplyState *pharaoh_mission_scene_record_apply(PharaohMissionScene *r)
{return r!=NULL?&r->record_apply:NULL;}
PharaohMissionRecordApplyOperations *pharaoh_mission_scene_record_operations(
    PharaohMissionScene *r)
{return r!=NULL?&r->record_operations:NULL;}
PharaohBuildingAccessOperations *pharaoh_mission_scene_kingdom_operations(
    PharaohMissionScene *r)
{return r!=NULL?&r->kingdom_operations:NULL;}
const PharaohMapGridGeometry *pharaoh_mission_scene_grid_geometry(
    const PharaohMissionScene *r)
{return &r->grid;}
int32_t pharaoh_mission_scene_run_init_step(PharaohMissionScene *r,int32_t step)
{
    const PharaohSavedGameStepBinding *b;
    if(step<0||step>=PHARAOH_INIT_STEP_COUNT) return 0;
    b=&r->initialize_operations.step[step];
    if(b->apply==NULL) return 0;
    b->apply(b->user_data);
    return 1;
}
/* 0x004D5980. Every cell is the one the saved-game load 0x004D52A0 writes:
   the version 0x00E945C0, the revalidation flag 0x00BCA30C and the type-0xB6
   count 0x00BCB9B0 come from the initializer, the rest from storage. */
void pharaoh_mission_scene_build_floods(PharaohMissionScene *r,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1)
{
    if(r!=NULL) pharaoh_floods_build(&r->flood_build,x0,y0,x1,y1);
}
int32_t pharaoh_mission_scene_map_load_reset(PharaohMissionScene *r,
    const struct PharaohRandomGeneratorContext *event_random, void *user,
    void (*update_map)(void *user))
{
    static const int32_t rows=SCENE_ROWS;
    const PharaohSavedSceneViews *v;
    uint8_t *manager;
    PharaohMapLoadResetContext c;
    if(r==NULL||event_random==NULL||update_map==NULL) return 0;
    v=&r->saved.view;
    manager=pharaoh_saved_scene_native_address(&r->saved,0x00785D70u,4u+150u*0x7cu);
    memset(&c,0,sizeof c);
    c.images=v->images;c.terrain=v->terrain;
    c.scratch=(uint32_t *)(void *)v->variation_tag; /* 0x00A43EAC */
    c.row_count=&rows;c.row_x_start=r->row_x_start;c.row_x_end=r->row_x_end;
    c.row_start_offset=r->row_start;c.flood_settings=v->floodplain_settings;
    c.version=r->initialize.file_version;
    c.pending=r->initialize.flood_revalidation_pending;
    c.surface=&r->surface;c.width=&r->geometry.width;c.height=&r->geometry.height;
    c.flood_build=&r->flood_build;
    c.event_count=(const int32_t *)(const void *)manager;
    c.events=manager!=NULL?(PharaohScenarioEvent *)(void *)(manager+4):NULL;
    c.event_random=event_random;
    c.entry_x=pharaoh_saved_scene_native_address(&r->saved,0x00784C60u,2u);
    c.entry_y=pharaoh_saved_scene_native_address(&r->saved,0x00784C62u,2u);
    c.assets=&r->monument_assets;c.players=(uint8_t *)(void *)v->players;
    c.player=v->current_player;c.empire=&r->empire_images;
    c.hit_objects=(PharaohEmpireHitObject *)(void *)v->empire_objects;
    /* 0x004D5980 clears byte 0x0077DE6F + 0x6A * i for i < 60: the last
       store is 0x0077F6DD, inside the 61-record city chunk at 0x0077DE00
       that ends at 0x0077F73A, so the cell spans 59 strides plus a byte. */
    c.route_views=pharaoh_saved_scene_native_address(&r->saved,0x0077DE6Fu,59u*0x6au+1u);
    c.view=&r->view;c.buildings=v->buildings;c.highest_id=r->records.highest_building;
    c.type_b6_count=r->initialize.warship_wharf_count;
    c.user=user;c.update_map=update_map;
    if(c.images==NULL||c.terrain==NULL||c.scratch==NULL||c.flood_settings==NULL||
       c.version==NULL||c.pending==NULL||manager==NULL||c.entry_x==NULL||
       c.entry_y==NULL||c.players==NULL||c.player==NULL||c.hit_objects==NULL||
       c.route_views==NULL||c.buildings==NULL||c.highest_id==NULL||
       c.type_b6_count==NULL) return 0;
    pharaoh_map_load_reset_live(&c);
    return 1;
}
uint32_t *pharaoh_mission_scene_derived_flag(PharaohMissionScene *r)
{return &r->derived_flag;}
/* 0x00540A10 reaches its map through 0x00E37078, not through the path
   0x005405B0 passes it. */
static void scene_setup_new_game(void *data,char *path)
{
    PharaohMissionScene *r=data;
    (void)path;
    (void)r->custom_setup(r->custom_setup_user);
}
void pharaoh_mission_scene_bind_custom_setup(PharaohMissionScene *r,
    void *user, int32_t (*setup)(void *user))
{
    r->custom_setup_user=user;r->custom_setup=setup;
    r->start.setup_new_game=setup!=NULL?scene_setup_new_game:NULL;
}
void pharaoh_mission_scene_bind_owners_hook(PharaohMissionScene *r,
    void *user, void (*bind_owners)(void *user))
{r->owners_user=user;r->bind_owners=bind_owners;}
const PharaohCityViewContext *pharaoh_mission_scene_view(const PharaohMissionScene *r)
{return &r->view;}
const PharaohEmpireImagesContext *pharaoh_mission_scene_empire_images(const PharaohMissionScene *r)
{return &r->empire_images;}
/* The monument-progress owners 0x004F78A0 dispatches to. 0x004F53D0 reads
   the style 0x005E4EF4, the part counts 0x0056F7D8 (style 5: 0x0056F7EC),
   the frontier 0x00EAAC44/0x00EAAF58, the complex-temple offsets 0x005F5D08,
   the grid start 0x00BCA2D8 and the placement result 0x00EAAE90, which is
   `missing_type` of the placement block 0x00EAAE84. The library, caesareum,
   lighthouse and royal-tomb receivers are the scene's base progress. */
void pharaoh_mission_scene_monument_goal_owners(PharaohMissionScene *r,
    struct PharaohMonumentGoalScoreLive *score)
{
    PharaohGodEffectContext *const g=&r->pyramid_completion;
    g->buildings=(PharaohGodEffectBuilding *)(void *)r->saved.view.buildings;
    g->pyramid_style=(uint32_t)r->pyramid_style;
    g->regular_part_counts=(const int32_t *)(const void *)pharaoh_pyramid_part_counts;
    g->style_five_part_counts=(const int32_t *)(const void *)pharaoh_mastaba_part_counts;
    g->frontier_parts=r->frontier;g->frontier_count=&r->frontier_count;
    g->complex_temple_by_variant=pharaoh_pyramid_complex_temple_offsets;
    g->variant_entry_offsets=pharaoh_pyramid_complex_temple_offsets;
    g->grid_start=&r->geometry.grid_start;g->surface=&r->surface;
    g->segment_blocked=(const int32_t *)(const void *)&r->pyramid_placement.missing_type;
    score->buildings=(const PharaohBuildingTypeRecord *)(const void *)r->saved.view.buildings;
    score->pyramid=&r->pyramid;score->pyramid_completion=g;score->complex=&r->complex;
    score->library=&r->base_progress[0];score->caesareum=&r->base_progress[1];
    score->lighthouse=&r->base_progress[2];score->small_tomb=&r->base_progress[3];
    score->medium_tomb=&r->base_progress[3];score->large_tomb=&r->base_progress[3];
    score->grand_tomb=&r->base_progress[3];
}
int32_t *pharaoh_mission_scene_cheat_allow_all(PharaohMissionScene *r)
{return &r->cheat_allow_all;}
const int32_t *pharaoh_mission_scene_pyramid_style(const PharaohMissionScene *r)
{return &r->pyramid_style;}
PharaohPyramidSummaryContext *pharaoh_mission_scene_pyramid_summary(PharaohMissionScene *r)
{return &r->pyramid;}
PharaohSceneMonumentImages *pharaoh_mission_scene_monument_images(PharaohMissionScene *r){return &r->monument_images;}
PharaohComplexProgressContext *pharaoh_mission_scene_complex_progress(PharaohMissionScene *r)
{return &r->complex;}
PharaohBuildingAccessContext *pharaoh_mission_scene_kingdom_access(PharaohMissionScene *r)
{return &r->kingdom;}
int32_t *pharaoh_mission_scene_pyramid_size_selector(PharaohMissionScene *r)
{return r->inputs.program->pyramid_size_selector;}
PharaohOccupancyState *pharaoh_mission_scene_occupancy(PharaohMissionScene *r)
{return &r->occupancy;}
PharaohMapSurfaceContext *pharaoh_mission_scene_surface(PharaohMissionScene *r)
{return &r->surface;}
int32_t (*pharaoh_mission_scene_sound_records(PharaohMissionScene *r))[32]
{return r->sound_records;}
uint32_t *pharaoh_mission_scene_sound_tick(PharaohMissionScene *r)
{return &r->sound_tick;}
PharaohRoadAccessContext *pharaoh_mission_scene_road_access(PharaohMissionScene *r)
{return &r->road_access;}
void pharaoh_mission_scene_bind_map_leaf(PharaohMissionScene *r,PharaohNativeMapLeafContext *leaf)
{
    PharaohSavedSceneViews *v=&r->saved.view;
    *leaf=(PharaohNativeMapLeafContext){
        .buildings=v->buildings,.building_grid=v->building_ids,
        .width=&r->map.width,.height=&r->map.height,
        .origin=(const uint32_t *)(const void *)&r->map.origin,.terrain=v->terrain,
        .row_tiles=r->row_start,.row_left=r->row_x_start,.row_right=r->row_x_end,
        .corner_rotation=v->city_orientation,.bridge_sprites=v->building_damage_grid,
        .markers=v->edges,.bitfields=v->properties,
        .result_x=(uint32_t *)(void *)&r->area_x,.result_y=(uint32_t *)(void *)&r->area_y};
}
const PharaohIndustryQueryContext *pharaoh_mission_scene_farm_query(const PharaohMissionScene *r)
{return &r->counts_context.farm_query;}
const PharaohMissionSceneProgram *pharaoh_mission_scene_program(const PharaohMissionScene *r)
{return r->inputs.program;}
PharaohBuildMenuContext *pharaoh_mission_scene_build_menu_live(PharaohMissionScene *r)
{return &r->menu;}
PharaohSceneRouting *pharaoh_mission_scene_routing(PharaohMissionScene *r)
{return &r->routing;}
PharaohWalkerActionProfileState *pharaoh_mission_scene_walker_profile(PharaohMissionScene *r)
{return &r->profile;}
PharaohRoutingSearchState *pharaoh_mission_scene_route_search(PharaohMissionScene *r)
{return &r->route_search;}
const PharaohMapBuildingUndo *pharaoh_mission_scene_undo(const PharaohMissionScene *r)
{return &r->undo;}
PharaohCityViewContext *pharaoh_mission_scene_city_view(PharaohMissionScene *r)
{return &r->view;}
PharaohRotatedBuildingContext *pharaoh_mission_scene_rotated_buildings(PharaohMissionScene *r)
{return &r->rotated;}
int32_t *pharaoh_mission_scene_map_orientation(PharaohMissionScene *r)
{return &r->map_orientation;}
PharaohConstructionLoadOperations *pharaoh_mission_scene_construction_operations(PharaohMissionScene *r)
{return &r->construction_operations;}
PharaohConstructionLoadContext *pharaoh_mission_scene_construction(PharaohMissionScene *r)
{return &r->construction;}
PharaohMonumentSlotContext *pharaoh_mission_scene_monument_slots(PharaohMissionScene *r)
{return &r->monument_slots;}
const PharaohSceneMonumentAssets *pharaoh_mission_scene_monument_assets(const PharaohMissionScene *r)
{return &r->monument_assets;}
struct PharaohFloodWorld *pharaoh_mission_scene_flood_world(PharaohMissionScene *r)
{return &r->flood_world;}
const int16_t *pharaoh_mission_scene_gods_enabled(const PharaohMissionScene *r)
{return r->ui.god_status;}
const int32_t *pharaoh_mission_scene_export_keep(const PharaohMissionScene *r)
{return r->export_amounts;}
const int32_t *pharaoh_mission_scene_venue_coverage(const PharaohMissionScene *r)
{return r->coverage.entertainment;}
const PharaohRoadAccessMap *pharaoh_mission_scene_access_map(const PharaohMissionScene *r)
{return &r->access;}
const PharaohBuildingImageProperty *pharaoh_mission_scene_building_properties(
    const PharaohMissionScene *r)
{return r->inputs.program->building_properties;}
int32_t pharaoh_mission_scene_flood_state(const PharaohMissionScene *r)
{return r->flood_world.state;}
void pharaoh_mission_scene_determine_available_foods(PharaohMissionScene *r)
{pharaoh_city_resource_determine_available(&r->resources);}
/* 0x005596D0 context: F53E6C/F53E70 resource list and F53E74.. food list. */
const PharaohResourceAvailabilityContext *pharaoh_mission_scene_resource_availability(
    const PharaohMissionScene *r)
{return &r->resources;}
const int32_t *pharaoh_mission_scene_food_count(const PharaohMissionScene *r)
{return &r->food_count;}
const int32_t *pharaoh_mission_scene_food_ids(const PharaohMissionScene *r)
{return r->food_ids;}
/* 0x0078D8D4 granary supply candidates and 0x0078D9A0 count. */
const PharaohGranarySupplyContext *pharaoh_mission_scene_granary_supply(const PharaohMissionScene *r)
{return &r->granary;}
const PharaohCityBuildingCounts *pharaoh_mission_scene_counts(const PharaohMissionScene *r)
{return &r->counts;}
const PharaohBuildMenuContext *pharaoh_mission_scene_build_menu(const PharaohMissionScene *r)
{return &r->menu;}
PharaohSceneUi *pharaoh_mission_scene_ui(PharaohMissionScene *r)
{return r!=NULL?&r->ui:NULL;}

void pharaoh_mission_scene_bind_briefing_hint(PharaohMissionScene *r,
    PharaohBriefingHintContext *hint,PharaohTextSelection *selection)
{
    *hint=(PharaohBriefingHintContext){
        .scenario_mode=&r->inputs.settings->is_custom_scenario,
        .current_player=r->saved.view.current_player,
        .mission_id=&r->inputs.settings->mission_id,
        .tutorial_flags=tutorial_flags(r),
        .active_buildings=(const int32_t *)(const void *)r->counts.active,
        .players=r->saved.view.players,
        .monument_goal=&((const PharaohScenarioMetadata *)(const void *)r->saved.view.metadata)->rating_goals[2],
        .selection=selection};
}

const PharaohCityMessageScenarioReset *pharaoh_mission_scene_messages(const PharaohMissionScene *r)
{return &r->messages;}
int32_t *pharaoh_mission_scene_warning_count(PharaohMissionScene *r)
{return r!=NULL?&r->info_warning_state:NULL;}

PharaohMenuMessageRecord *pharaoh_mission_scene_message_swap(PharaohMissionScene *r)
{return r!=NULL?&r->message_swap:NULL;}

void pharaoh_mission_scene_sort_messages(PharaohMissionScene *r)
{
    const PharaohCityPendingMessageContext c={
        .messages=r->messages.messages,.swap=&r->message_swap,
        .selected_message=r->messages.current_id,.message_count=r->messages.messages_used,
        .scroll_limit=&r->message_scroll,.scroll_index=&r->message_list_scroll};
    pharaoh_city_messages_sort(&c);
}

void pharaoh_mission_scene_bind_camera(PharaohMissionScene *r,PharaohCameraScrollContext *camera)
{
    /* Pinned5E2A60 DWORD1, sole observed xref is the scroll consumer. */
    static const int32_t vertical_step=1;
    camera->large_vertical_step=&vertical_step;
    camera->view=&r->view;
    camera->decay_records=(int32_t (*)[32])(void *)&r->sound_records[1][1];
}

int32_t *pharaoh_mission_scene_current_overlay(PharaohMissionScene *scene)
{ return &scene->overlay; }
int32_t *pharaoh_mission_scene_previous_overlay(PharaohMissionScene *scene)
{ return &scene->previous_overlay; }
