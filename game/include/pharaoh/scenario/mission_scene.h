#ifndef PHARAOH_SCENARIO_MISSION_SCENE_H
#define PHARAOH_SCENARIO_MISSION_SCENE_H

#include "pharaoh/commerce/empire_images.h"
#include "pharaoh/scenario/map_file_exists.h"
#include "pharaoh/scenario/campaign_mission_load.h"
#include "pharaoh/scenario/saved_scene_reader.h"
#include "pharaoh/scenario/scene_initialize_bindings.h"
#include "pharaoh/scenario/scenario_start_bindings.h"
#include "pharaoh/map/surface_image_tables.h"
#include "pharaoh/building/construction_support.h"
#include "pharaoh/simulation/flood_build.h"
#include "pharaoh/map/scene_grid.h"
#include "pharaoh/map/surface_tiles.h"
#include "pharaoh/runtime/text_loading.h"
#include "pharaoh/map/road_access.h"
#include "pharaoh/ui/briefing_hint.h"
#include "pharaoh/core/crt_random.h"
#include "pharaoh/commerce/resource_supply.h"
#include "pharaoh/commerce/granary_supply.h"
#include "pharaoh/map/native_leaf_queries.h"
#include "pharaoh/map/rotated_buildings.h"
#include "pharaoh/simulation/industry_queries.h"

/* Borrowed program/asset catalogues, not live scene storage. Only the table
 * fields named below are used; transient pointers in these templates are
 * ignored and replaced by owned records in the factory. */
typedef struct PharaohMissionSceneProgram {
    const PharaohMapSurfaceContext *surface_tables; /*footprints/rings/distance_offsets*/
    const PharaohRoadAccessContext *road_tables; /*ring_offsets/ring_xy*/
    const PharaohRoadAccessMap *access_tables; /*perimeter/coordinate offsets*/
    const PharaohComplexProgressContext *complex_tables; /*constant data; scene supplies live pools/targets*/
    const PharaohPyramidSummaryContext *pyramid_tables; /*constant data; scene supplies live pools/work fields*/
    const PharaohBuildMenuContext *menu_tables; /*types/tutorial_rules/sidebar initial rows/final mission*/
    const PharaohEmpireCityImageCatalog *empire_images;
    const PharaohBuildingImageProperty *building_properties; /*237 five-DWORD rows*/
    const int32_t (*default_resource_prices)[2]; /*native005D2E60, five pairs*/
    const uint32_t *export_categories; /*six values*/
    const uint32_t (*export_limits)[6]; /*four population rows*/
    const PharaohCampaignIndex *campaign_index;
    const int32_t *difficulty_percentages,*starting_favor,*salary_by_rank;
    const int32_t *farm_progress_max,*farm_harvest_months; /*0x00BCA34C/56F5B8*/
    int32_t *pyramid_size_selector; /*Native5E6970; same cell for city input and preview*/
} PharaohMissionSceneProgram;

typedef struct PharaohMissionSceneInputs {
    const PharaohMissionSceneProgram *program;
    PharaohSettingsFile *settings;
    const int32_t *editor_flag; /* the host's 0x00605A3C */
    uint32_t *scroll_requested; /* the host's 0x00E38DCC */
    PharaohBriefingState *briefing;
    uint8_t *window_id,*redraw_requested;
    const PharaohTextCatalog *text;
    const PharaohFileReadPartContext *package_files;
    PharaohSavedSceneReaderInputs reader;
    const PharaohSavedSceneMemory *memory; /*NULL selects the CRT heap*/
    PharaohBuildingModelLoadContext *building_models;
    PharaohFigureModelLoadContext *figure_models;
    PharaohTaxSentimentModelLoadContext *tax_model;
    const PharaohSpriteLibraryLoadContext *libraries;
    const PharaohSpriteGroupRecord *groups;
    const PharaohSpriteImageRecord *images;
    const int32_t *image_count;
    void *clock_user_data;
    PharaohCityMessageGetTime get_time;
    PharaohProfileGetTickCount get_tick;
    PharaohProfileQueryCounter query_counter,query_frequency;
    uint32_t random_seed;
    int32_t screen_width;
    /* The custom-scenario arm of 0x005405B0 asks 0x005409D0 whether
       "maps\<name>.map" exists. 0x005409D0 works on the host's own
       file-name state (the extension cell 0x00E38AEC, filled from
       0x00576274 "map") and the 0x004CE3F0 probe, which the scene cannot
       reach; NULL leaves that arm rejected. */
    const PharaohMapFileExistsContext *custom_map_exists;
} PharaohMissionSceneInputs;

typedef struct PharaohMissionScene PharaohMissionScene;
enum PharaohMissionSceneStatus {
    PHARAOH_MISSION_SCENE_READY=1,
    PHARAOH_MISSION_SCENE_INITIALIZED=2,
    PHARAOH_MISSION_SCENE_LOADED=3,
    PHARAOH_MISSION_SCENE_IO_FAILED=-1,
    PHARAOH_MISSION_SCENE_UNSUPPORTED=-2
};

/* Mission0/Nubt only. This owner supplies the actual reader, flood reset,
 * all45 initialization providers and the real scenario-start final steps.
 * Active-building/custom/monument-carry scenes are explicitly unsupported;
 * missing construction/kingdom/ferry child providers are never no-op stubs.
 * Models/libraries/program tables and platform IO/clocks remain borrowed. */
PharaohMissionScene *pharaoh_mission_scene_create(const PharaohMissionSceneInputs *inputs);
void pharaoh_mission_scene_destroy(PharaohMissionScene *scene);
int32_t pharaoh_mission_scene_load_nubt(PharaohMissionScene *scene);
int32_t pharaoh_mission_scene_status(const PharaohMissionScene *scene);

/* The entry can be passed directly to pharaoh_campaign_mission_bind_entry.
 * All returned views are owned by scene and remain valid until destroy. */
PharaohCampaignMissionEntry *pharaoh_mission_scene_entry(PharaohMissionScene *scene);
/* 0x006FDCB8 (finished and started records) and 0x0070278C. */
PharaohMissionRecordsState *pharaoh_mission_scene_mission_records(PharaohMissionScene *scene);
PharaohMissionSpecialPositions *pharaoh_mission_scene_special_positions(PharaohMissionScene *scene);
const PharaohSavedSceneStorage *pharaoh_mission_scene_storage(const PharaohMissionScene *scene);
const PharaohSavedGameGeometry *pharaoh_mission_scene_geometry(const PharaohMissionScene *scene);
/* Live owners the saved-game write 004D4E20 binds: the reader holding the
   ten histories and their allocator, the codec scratch and the row tables
   the terrain pass walks. */
PharaohSavedSceneReader *pharaoh_mission_scene_reader(PharaohMissionScene *scene);
uint8_t *pharaoh_mission_scene_codec_scratch(PharaohMissionScene *scene);
const int32_t *pharaoh_mission_scene_row_x_start(const PharaohMissionScene *scene);
const int32_t *pharaoh_mission_scene_row_x_end(const PharaohMissionScene *scene);
const int32_t *pharaoh_mission_scene_row_start_offset(const PharaohMissionScene *scene);
int32_t pharaoh_mission_scene_row_count(const PharaohMissionScene *scene);
/* Live owners the saved-game load 004D5100 binds: the initializer it reruns,
   the 11 image tables 0x005CA658..0x005CC678 and the road-region grids
   0x00A76AEC/0x00A69FDC that 0046FA40 clears, and the storage owner the
   three undo link passes rebuild. */
PharaohSavedGameInitializeContext *pharaoh_mission_scene_initialize(PharaohMissionScene *scene);
/* Binds the initialize operations and storage views over the scene without
   reading a file: a map started from the map selection (the editor's too)
   needs them before any saved game was read. */
void pharaoh_mission_scene_bind_initialize(PharaohMissionScene *scene);
PharaohSurfaceImageTables *pharaoh_mission_scene_image_tables(PharaohMissionScene *scene);
uint8_t *pharaoh_mission_scene_road_regions(PharaohMissionScene *scene);
uint8_t *pharaoh_mission_scene_road_shades(PharaohMissionScene *scene);
/* 0x00A835FC: the soldier-strength grid 0x004BA090 writes. */
uint8_t *pharaoh_mission_scene_soldier_strength(PharaohMissionScene *scene);
struct PharaohConstructionSupportContext;
PharaohConstructionSupportContext *pharaoh_mission_scene_construction_support(
    PharaohMissionScene *scene);
PharaohFloodListsContext *pharaoh_mission_scene_flood_lists(PharaohMissionScene *scene);
/* The mission record apply 0x00418BF0 of the scenario start: the city binds
   its current player, the monument receivers and the rebuild calls. */
struct PharaohMissionRecordApplyState *pharaoh_mission_scene_record_apply(
    PharaohMissionScene *scene);
struct PharaohMissionRecordApplyOperations *pharaoh_mission_scene_record_operations(
    PharaohMissionScene *scene);
/* The calls of the kingdom road access step 0x00457AF0 the city binds. */
struct PharaohBuildingAccessOperations *pharaoh_mission_scene_kingdom_operations(
    PharaohMissionScene *scene);
const PharaohMapGridGeometry *pharaoh_mission_scene_grid_geometry(
    const PharaohMissionScene *scene);
/* Run the scene's bound save-load initializer step `step` (PHARAOH_INIT_*), which
   the simulation ticks reuse for the same native owners. 0 when unbound. */
int32_t pharaoh_mission_scene_run_init_step(PharaohMissionScene *scene, int32_t step);
/* 0x004D5980, the map-load reset the custom map load 0x004DE600 ends with,
   over this scene's cells. event_random is the generator 0x00D3B364 with
   its pool 0x00D3B1C8 and index 0x00D3B1C4 that 0x00448A90 draws from;
   update_map is 0x004860D0. 0 when a cell is unresolved. */
struct PharaohRandomGeneratorContext;
/* 0x00EA1820, the flag 0x004E7E20 derives and 0x004E7E10 clears. */
uint32_t *pharaoh_mission_scene_derived_flag(PharaohMissionScene *scene);
/* Bind 0x00540A10, the new-game setup 0x005405B0 calls for a custom map;
   until then that call stays NULL and 0x005405B0 keeps the loaded game. */
void pharaoh_mission_scene_bind_custom_setup(PharaohMissionScene *scene,
    void *user, int32_t (*setup)(void *user));
/* Called once the scene views are bound for a load and before its building
   tiles are rebuilt, so the host can create the owners the rebuild uses. */
void pharaoh_mission_scene_bind_owners_hook(PharaohMissionScene *scene,
    void *user, void (*bind_owners)(void *user));
/* 0x004BE160 over this scene's flood lists for tiles x0,y0..x1,y1. */
void pharaoh_mission_scene_build_floods(PharaohMissionScene *scene,
    int32_t x0, int32_t y0, int32_t x1, int32_t y1);
int32_t pharaoh_mission_scene_map_load_reset(PharaohMissionScene *scene,
    const struct PharaohRandomGeneratorContext *event_random, void *user,
    void (*update_map)(void *user));
const PharaohCityViewContext *pharaoh_mission_scene_view(const PharaohMissionScene *scene);
/* The same view and rotated-image context, writable for the map rotation 0x00409EB0. */
PharaohCityViewContext *pharaoh_mission_scene_city_view(PharaohMissionScene *scene);
/* 0x006FDC50: Alt+D widens the editor camera bounds and the minimap view. */
int32_t *pharaoh_mission_scene_extra_camera_bounds(PharaohMissionScene *scene);
PharaohRotatedBuildingContext *pharaoh_mission_scene_rotated_buildings(PharaohMissionScene *scene);
int32_t *pharaoh_mission_scene_map_orientation(PharaohMissionScene *scene); /* 0x00BCA2E0 */
/* The empire image context and its catalog of city image groups. */
const PharaohEmpireImagesContext *pharaoh_mission_scene_empire_images(
    const PharaohMissionScene *scene);
int32_t *pharaoh_mission_scene_current_overlay(PharaohMissionScene *scene);
int32_t *pharaoh_mission_scene_previous_overlay(PharaohMissionScene *scene);
/* 0x00605A0C, the every-building-allowed cell the build menu reads. */
int32_t *pharaoh_mission_scene_cheat_allow_all(PharaohMissionScene *scene);
const int32_t *pharaoh_mission_scene_pyramid_style(const PharaohMissionScene *scene);
/* Live pyramid summary (frontier 0x00EAAC44/0x00EAAF58) and complex monument progress. */
PharaohPyramidSummaryContext *pharaoh_mission_scene_pyramid_summary(PharaohMissionScene *scene);
struct PharaohSceneMonumentImages *pharaoh_mission_scene_monument_images(PharaohMissionScene *scene);
PharaohComplexProgressContext *pharaoh_mission_scene_complex_progress(PharaohMissionScene *scene);
/* The building access context 0x004E0030.. the kingdom entry checks use. */
PharaohBuildingAccessContext *pharaoh_mission_scene_kingdom_access(PharaohMissionScene *scene);
struct PharaohMonumentGoalScoreLive;
/* Fill the progress owners 0x004F78A0 uses (pyramid, 0x004F53D0, complex,
   library, caesareum, lighthouse and royal tombs) from this scene. */
void pharaoh_mission_scene_monument_goal_owners(PharaohMissionScene *scene,
    struct PharaohMonumentGoalScoreLive *score);
/* Borrowed Native5E6970 cell; bind city-input obelisk_size and preview tool to this same pointer. */
int32_t *pharaoh_mission_scene_pyramid_size_selector(PharaohMissionScene *scene);
PharaohOccupancyState *pharaoh_mission_scene_occupancy(PharaohMissionScene *scene);
PharaohMapSurfaceContext *pharaoh_mission_scene_surface(PharaohMissionScene *scene);
/* The city sound records 0x00702900 (70 x 32 DWORDs) and their last play tick 0x007028FC. */
int32_t (*pharaoh_mission_scene_sound_records(PharaohMissionScene *scene))[32];
uint32_t *pharaoh_mission_scene_sound_tick(PharaohMissionScene *scene);
PharaohRoadAccessContext *pharaoh_mission_scene_road_access(PharaohMissionScene *scene);
/* Simulation-host views of scene-owned state (map leaf queries share the
 * native area iteration cells; the farm query is the counts owner's). */
void pharaoh_mission_scene_bind_map_leaf(PharaohMissionScene *scene,
    PharaohNativeMapLeafContext *leaf);
const PharaohIndustryQueryContext *pharaoh_mission_scene_farm_query(const PharaohMissionScene *scene);
const PharaohMissionSceneProgram *pharaoh_mission_scene_program(const PharaohMissionScene *scene);
PharaohBuildMenuContext *pharaoh_mission_scene_build_menu_live(PharaohMissionScene *scene);
PharaohSceneRouting *pharaoh_mission_scene_routing(PharaohMissionScene *scene);
/* Walker action profile 0x00489A80 state owned by the scenario start. */
struct PharaohWalkerActionProfileState;
struct PharaohWalkerActionProfileState *pharaoh_mission_scene_walker_profile(PharaohMissionScene *scene);
/* Shared route scratch: distances 0x00EED760 and queue 0x00F203A0. */
struct PharaohRoutingSearchState;
struct PharaohRoutingSearchState *pharaoh_mission_scene_route_search(PharaohMissionScene *scene);
/* Undo backup: ids 0x00BA746C, count 0x00BC95F0, available 0x00BC968C. */
struct PharaohMapBuildingUndo;
const struct PharaohMapBuildingUndo *pharaoh_mission_scene_undo(const PharaohMissionScene *scene);
struct PharaohConstructionLoadContext;
struct PharaohConstructionLoadOperations *pharaoh_mission_scene_construction_operations(
    PharaohMissionScene *scene);
struct PharaohConstructionLoadContext *pharaoh_mission_scene_construction(PharaohMissionScene *scene);
/* Player monument slots owned by the loaded mission. */
struct PharaohMonumentSlotContext;
struct PharaohMonumentSlotContext *pharaoh_mission_scene_monument_slots(PharaohMissionScene *scene);
const PharaohSceneMonumentAssets *pharaoh_mission_scene_monument_assets(const PharaohMissionScene *scene);
struct PharaohFloodWorld;
struct PharaohFloodWorld *pharaoh_mission_scene_flood_world(PharaohMissionScene *scene);
const int16_t *pharaoh_mission_scene_gods_enabled(const PharaohMissionScene *scene);
/* The 0x00775810 export-keep amounts (36 DWORDs) written by init step 0x00443330. */
const int32_t *pharaoh_mission_scene_export_keep(const PharaohMissionScene *scene);
/* Native 0x0078D5F0: five entertainment venue coverage DWORDs. */
const int32_t *pharaoh_mission_scene_venue_coverage(const PharaohMissionScene *scene);
/* Road-access map 0x0047FE60 family; results land in its result_x/result_y. */
struct PharaohRoadAccessMap;
const struct PharaohRoadAccessMap *pharaoh_mission_scene_access_map(const PharaohMissionScene *scene);
const PharaohBuildingImageProperty *pharaoh_mission_scene_building_properties(
    const PharaohMissionScene *scene);
PharaohCrtRandom *pharaoh_mission_scene_random(PharaohMissionScene *scene);
int32_t pharaoh_mission_scene_flood_state(const PharaohMissionScene *scene);
void pharaoh_mission_scene_determine_available_foods(PharaohMissionScene *scene);
const PharaohResourceAvailabilityContext *pharaoh_mission_scene_resource_availability(
    const PharaohMissionScene *scene);
const int32_t *pharaoh_mission_scene_food_count(const PharaohMissionScene *scene);
const int32_t *pharaoh_mission_scene_food_ids(const PharaohMissionScene *scene);
const PharaohGranarySupplyContext *pharaoh_mission_scene_granary_supply(
    const PharaohMissionScene *scene);
const PharaohCityBuildingCounts *pharaoh_mission_scene_counts(const PharaohMissionScene *scene);
const PharaohBuildMenuContext *pharaoh_mission_scene_build_menu(const PharaohMissionScene *scene);
/* The scene-owned 0x00468170 context; its coverage rows are 0x0078D5F0..0x0078D61C. */
struct PharaohSceneUi *pharaoh_mission_scene_ui(PharaohMissionScene *scene);
void pharaoh_mission_scene_bind_briefing_hint(PharaohMissionScene *scene,
    PharaohBriefingHintContext *hint,PharaohTextSelection *selection);
const PharaohCityMessageScenarioReset *pharaoh_mission_scene_messages(const PharaohMissionScene *scene);
/* 0x00E950D8, the count of active city warnings. */
int32_t *pharaoh_mission_scene_warning_count(PharaohMissionScene *scene);
/* Runtime scratch used by native 4E1640 while sorting the saved message bank. */
PharaohMenuMessageRecord *pharaoh_mission_scene_message_swap(PharaohMissionScene *scene);
void pharaoh_mission_scene_sort_messages(PharaohMissionScene *scene);
/* Actual initialized702900 record bank; camera uses its702984 view. */
struct PharaohCameraScrollContext;
void pharaoh_mission_scene_bind_camera(PharaohMissionScene *,struct PharaohCameraScrollContext *);
/* Data ownership only: caller owns the actual224-byte UI state and supplies
 * platform input/drawing/operation providers before invoking any dispatcher. */
struct PharaohBuildingInfoLiveContext;
struct PharaohBuildingInfoLiveInitContext;
void pharaoh_mission_scene_bind_building_info_world(PharaohMissionScene *,
    struct PharaohBuildingInfoLiveContext *,struct PharaohBuildingInfoLiveInitContext *);

struct PharaohCityDebugGridValues;
void pharaoh_mission_scene_bind_debug_grid_values(PharaohMissionScene *,
    struct PharaohCityDebugGridValues *);

struct PharaohBuildingInfoInitProviders;
void pharaoh_mission_scene_bind_info_init_resources(PharaohMissionScene *,
    struct PharaohBuildingInfoInitProviders *);

struct PharaohBuildingInfoPhraseWeightBank;
struct PharaohBuildingInfoPhraseWeightBank *pharaoh_mission_scene_info_phrase_bank(PharaohMissionScene *);

struct PharaohInfoIndustryLiveContext;
struct PharaohFoodSupplyQueryContext;
struct PharaohMapHouseWaterContext;
void pharaoh_mission_scene_bind_info_industry_world(PharaohMissionScene *,
    struct PharaohInfoIndustryLiveContext *,struct PharaohFoodSupplyQueryContext *,
    struct PharaohMapHouseWaterContext *);

#endif
