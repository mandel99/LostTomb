#include "pharaoh/runtime/file_exists_media_fallback.h"
#include "pharaoh/scenario/scenario_metadata.h"
#include "pharaoh/ui/window_ids.h"
#include "pharaoh/runtime/file_extension_operations.h"
#include "pharaoh/platform/windows_mission_runtime.h"
#include "pharaoh/platform/windows_clock.h"
#include "pharaoh/runtime/crt_heap_alloc.h"
#include "pharaoh/platform/windows_simulation.h"
#include "pharaoh/platform/windows_editor.h"
#include "pharaoh/ui/city_message_queue.h"
#include "pharaoh/platform/windows_city_construction.h"
#include "pharaoh/platform/windows_custom_scenario.h"
#include "pharaoh/platform/windows_startup_dispatch.h"
#include "pharaoh/runtime/autosave_dispatch.h"
#include "pharaoh/ui/player_selection.h"
#include "pharaoh/platform/windows_cheats.h"
#include "pharaoh/platform/windows_city_keys.h"
#include "pharaoh/platform/windows_display_mode.h"
#include "pharaoh/ui/placement_cost.h"
#include "pharaoh/ui/cheat_actions.h"
#include "pharaoh/ui/build_menu.h"
#include "pharaoh/platform/windows_debug_panels.h"
#include "pharaoh/scenario/scenario_start_mission.h"
#include "pharaoh/runtime/camera_scroll.h"
#include "pharaoh/runtime/game_tick_gate.h"
#include "pharaoh/platform/windows_advisors.h"
#include <mmsystem.h>
#include "pharaoh/platform/windows_city_ui.h"
#include "pharaoh/platform/windows_menu_state.h"
#include "pharaoh/scenario/mission_scene_program.h"
#include "pharaoh/scenario/campaign_continue.h"
#include "pharaoh/ui/mission_intermezzo.h"
#include "pharaoh/ui/bitmap_font.h"
#include "pharaoh/runtime/mouse_update.h"
#include "pharaoh/core/pk_explode_data.h"
#include "pharaoh/scenario/scenario_save_live.h"
#include "pharaoh/scenario/saved_game_schema.h"
#include "pharaoh/scenario/saved_routes.h"
#include "pharaoh/scenario/load_extensions.h"
#include "pharaoh/scenario/saved_scene_native.h"
#include "pharaoh/scenario/scenario_metadata.h"
#include "pharaoh/editor/validation.h"
#include "pharaoh/map/terrain_queries.h"
#include "pharaoh/map/image_context.h"
#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/core/percentage_scale.h"
#include "pharaoh/ui/image_button_input.h"
#include "pharaoh/runtime/sound_stream_fade.h"
#include "pharaoh/runtime/game_frame_live.h"
#include "pharaoh/runtime/animation_frame_state.h"
#include "pharaoh/rendering/city_ground.h"
#include "pharaoh/rendering/city_top.h"
#include "pharaoh/rendering/overlay_tiles.h"
#include "pharaoh/rendering/overlay_top.h"
#include "pharaoh/rendering/house_status_overlay.h"
#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/runtime/native_leaf_queries.h"
#include "pharaoh/rendering/city_object_layers.h"
#include "pharaoh/rendering/city_building_ghost.h"
#include "pharaoh/ui/city_debug_grid.h"
#include "pharaoh/ui/city_map_input.h"
#include "pharaoh/monuments/pyramid_placement_tables.h"
#include "pharaoh/platform/windows_message_list.h"
#include "pharaoh/ui/construction_input.h"
#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/rendering/building_stock_draw.h"
#include "pharaoh/rendering/building_animation_offset.h"
#include "pharaoh/rendering/monument_spot_draw.h"
#include "pharaoh/rendering/sun_temple_draw.h"
#include "pharaoh/rendering/obelisk_draw.h"
#include "pharaoh/rendering/abu_simbel_draw.h"
#include "pharaoh/rendering/granary_draw.h"
#include "pharaoh/rendering/temple_annex_draw.h"
#include "pharaoh/rendering/pyramid_draw.h"
#include "pharaoh/rendering/pyramid_walker_draw.h"
#include "pharaoh/rendering/image_draw.h"
#include "pharaoh/building/temple_images.h"
#include "pharaoh/building/occupancy_query.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/population/house_economy.h"
#include "pharaoh/military/shipwright_demand.h"
#include "pharaoh/rendering/open_tomb_overlay.h"
#include "pharaoh/simulation/industry_queries.h"
#include "pharaoh/religion/building_types.h"
#include "pharaoh/map/house_water.h"
#include "pharaoh/map/farm_tiles.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* The year-start autosave of the day tick (0x004D4E20, "last.sav"). */
static int32_t runtime_autosave(void *user,const char *file)
{
    return pharaoh_windows_mission_runtime_save_file(user,file);
}

struct PharaohWindowsMissionRuntime {
    PharaohWindowsStartupHost *host;
    PharaohBriefingState *briefing;
    uint8_t *window;
    PharaohMissionSceneProgramData *program;
    PharaohMissionScene *scene;
    /* Opt-in (LOSTTOMB_SIMULATION=1) city simulation tick binding. */
    PharaohWindowsSimulation *simulation;
    PharaohWindowsCityConstruction *construction; /* map construction owners */
    PharaohWindowsAdvisors *advisors; /* advisor window 7 */
    uint8_t ghost_skipped,ghost_skip_reported,briefing_load_reported,briefing_draw_reported,
        render_city_reported;
    uint8_t simulation_checked,simulation_enabled;
    uint64_t simulation_reported,simulation_logged;
    int32_t simulation_ticks_per_frame; /* diagnostic override; 0 uses the native gate */
    uint32_t simulation_last_tick; /* E94DB8 */
    /* Buffers of the autosave 0x004D5C30: the player directory and profile
       path it builds, and 0x00700998 when no startup dispatch owns it. */
    char autosave_directory[MAX_PATH],autosave_profile[MAX_PATH],autosave_replay_path[260];
    PharaohRouteImage *route_images;
    int32_t image_count;
    /* Saved-game write 0x004D4E20: the 181 live chunk records of the native
       table 0x005E09A0, the encoder state behind 0x0055BC50, the format
       name 0x005E17C4 and the stored scenario name 0x00EA184C. */
    PharaohScenarioWriteChunkLive save_chunks[181];
    PharaohCompressedChunkState save_compression;
    uint32_t save_compression_mode;       /* 0x0126519C */
    uint32_t save_compression_dictionary; /* 0x00603650 */
    uint8_t save_format_name[8];          /* 0x005E17C4 */
    uint8_t save_filename[260];           /* 0x00EA184C */
    int32_t save_row_count;
    /* Saved-game load 0x004D5100: the grid reset 0x0046FA40 context and the
       undo link owners, plus the cells this host has no other owner for. */
    PharaohMapGridResetContext load_grids;
    PharaohCityUndoMaintenanceContext load_maintenance;
    PharaohMapRandomState load_map_random;
    /* The native stream close 0x0055D1E0 is a no-op while the device is off,
       which is the state a failed sound startup leaves behind. */
    PharaohDigitalSoundDeviceState load_sound_off;
    uint8_t load_complete;        /* 0x00D3B1B8 */
    uint8_t load_reported;
    PharaohFileReadPartOperations file_operations;
    PharaohFileReadPartContext files;
    PharaohFileExistsMediaFallbackContext custom_map_files;
    PharaohMapFileExistsContext custom_map_exists;
    /* The custom-scenario chain 0x00540A10 -> 0x004DE820 -> 0x004DE600, made
       once the city simulation and construction hosts exist. */
    PharaohWindowsCustomScenario *custom;
    uint8_t custom_reported,custom_diagnostic_done;
    PharaohBriefingOperations draw;
    PharaohWindowsBriefingRenderer renderer;
    PharaohBriefingHintContext hint;
    PharaohImageButtonRecord accept[1],difficulty[2],back[1],up[1],down[1];
    PharaohImageButtonInputState input;
    uint32_t selected_choice,city_word;
    int32_t focus[4],special_music,music_fade,speech_fade;
    PharaohWindowsMissionCampaignHooks campaign_hooks;
    /* The view cells 0x00D3B56C/0x00D3B568/0x00D3B574/0x00D3B570 the
       choice background 0x0041AAA0 sets for the image draw. */
    int32_t choice_view_x,choice_view_y,choice_view_width,choice_view_height;
    uint8_t transition_mode,io_failed;
    int32_t scroll_drag_position;
    const uint8_t **image_pixels;
    int32_t *image_group_first;
    int16_t *sprite_offset_x,*sprite_offset_y;
    int32_t image_pixel_count;
    /* Library slots the cache was built from; the native draw reads the
       library pixels per image, so a slot reloaded in play (mausoleum and
       sphinx stages) must rebuild the cache. */
    struct {const uint8_t *pixels;uint32_t pixel_bytes,image_count;
        char name[PHARAOH_SPRITE_LIBRARY_NAME_BYTES];} image_libraries[PHARAOH_SPRITE_LIBRARY_COUNT];
    PharaohImageDrawState image_draw_state;
    PharaohSpriteClipState image_clip;
    PharaohImageDrawContext image_draw;
    uint8_t *external_pixels;
    char bitmap_name[PHARAOH_SPRITE_LIBRARY_BITMAP_NAME_BYTES];
    PharaohCityGroundScan ground_scan;
    PharaohCityGroundOperations ground_operations;
    PharaohCityGroundContext ground;
    PharaohBuildingAnimationContext building_animations;
    PharaohBuildingAnimationOffsetContext animation_offset;
    PharaohBuildingStockDrawContext building_stock;
    PharaohCityTopOperations top_operations;
    PharaohCityTopContext top;
    /* Overlay passes 0x004316F0 (ground) and 0x00439F10 (top). */
    PharaohOverlayTileOperations overlay_tile_operations;
    PharaohOverlayTileContext overlay_tiles;
    PharaohOverlayTopOperations overlay_top_operations;
    PharaohOverlayTopContext overlay_top;
    PharaohOverlayColumnDrawContext overlay_column_draw;
    PharaohOverlayColumnContext overlay_columns;
    PharaohHouseStatusOverlayContext house_status;
    PharaohCityObjectLayerOperations high_walker_operations;
    PharaohCityObjectLayerContext high_walkers;
    PharaohCityRenderOperations city_render_operations;
    PharaohCityRenderLiveBindings city_render_live;
    PharaohCityRenderContext city_render;
    PharaohCityBuildingGhostContext building_ghost;
    PharaohCityDebugGridValues debug_grids;
    PharaohCityDebugGridDrawContext debug_grid_draw;
    PharaohWindowsCheatCity cheat_city;
    uint8_t game_paused; /* 0x00E38E60, toggled by the P key 0x0041510D */
    /* Actual775610/78D7D8/DC/D4 and6059E8/994/5A5C/6DE514 program owners.
     * Pinned initial bytes are zero; never reset them during a frame. */
    uint32_t highlight_countdown,debug_building_info,debug_evolve_info,debug_walker_info;
    uint8_t victory_cheated; /* 0x00E38DD7, the Pharaohs Tomb cheat */
    int32_t construction_place_ok,anchor_tile,anchor_x,anchor_y;
    /* Dispatcher map owners, rewritten each frame before the call (see game_frame). */
    PharaohCityViewState map_rendered;
    int32_t map_rendered_camera_x,map_rendered_camera_y;
    PharaohPyramidPreviewContext map_preview;
    PharaohCityMapInputContext map_input;
    uint8_t selection_locked,construction_royal_tomb;
    PharaohCityPixelHit mouse_hit; /* actual70E3F8..408, distinct from scan.tile70E488 */
    int32_t mouse_tile_x,mouse_tile_y; /* BCA2C8/CC, distinct from BCA304/308 anchors */
    /* Native 0x006059D4..0x006059E8 in order: the drag cells, the drag flag and
     * the tool, which the construction loader clears as one block. */
    int32_t construction_start_y,construction_end_y,construction_start_x,construction_end_x;
    uint32_t construction_drag_started;
    int32_t construction_tool;
    int32_t ferry_state,ferry_first_building; /* genuine BSS0 BCA310/BC9800 owners */
    PharaohFarmTileDrawContext farm_tiles;
    PharaohMonumentSpotDrawContext monument_spot_draw;
    PharaohMonumentSpotDrawOperations monument_spot_operations;
    PharaohMonumentSpotGroupDrawContext monument_spots;
    PharaohSunTempleDrawContext sun_temple;
    PharaohObeliskDrawContext obelisk;
    PharaohAbuSimbelDrawContext abu_simbel;
    PharaohGranaryDrawContext granary_draw;
    PharaohTempleAnnexDrawContext temple_annex;
    PharaohPyramidCoordinateTableStorage pyramid_coordinate_storage;
    PharaohPyramidWalkerDrawContext pyramid_walker;
    PharaohWalkerOverlayContext walker_overlay;
    PharaohWalkerDrawOperations walker_operations;
    PharaohWalkerDrawContext walker_draw;
    PharaohPyramidDrawContext pyramid_draw;
    uint16_t top_pass_sequence;
    PharaohAnimationFrameState animation_frames;
    uint32_t ambient_scores[12],ambient_total;
    uint32_t farm_game_day;
    int32_t farm_game_tick;
    int32_t diagnostic_frame_status;
    uint32_t navigation_tick;
    uint32_t marked_tile,marked_x,marked_y,advance_animation,last_animation_tick,debug_invalid;
    uint16_t tint;
    int32_t sound_suppressed,building_sound_ids[256];
    int32_t selected_walker_x,selected_walker_y;
    uint8_t skip_walker_draw;
    int32_t walker_image_direction;
    /* Native6DE515,605B3D and78D5EC have pinned zero initial values. */
    uint8_t alternate_overlay,walker_layer_cycle_enabled;
    uint32_t walker_layer_cycle_counter;
    int32_t city_sound_id; /* 0x007028F8 */
};

/* ---- Overlay passes ---------------------------------------------------- */
static void overlay_draw_image(void *data,int32_t image,int32_t x,int32_t y) /* 0x0053E590 */
{
    PharaohWindowsMissionRuntime *const r=data;
    r->ground_operations.draw_image(r->ground_operations.image_user_data,image,x,y);
}
static void overlay_draw_top(void *data,int32_t image,int32_t x,int32_t y) /* 0x0053F250 */
{
    PharaohWindowsMissionRuntime *const r=data;
    r->ground_operations.draw_top(r->ground_operations.top_user_data,image,x,y);
}
static uint8_t overlay_shows_building(void *data,int32_t building) /* 0x00431690 */
{
    PharaohWindowsMissionRuntime *const r=data;
    return pharaoh_building_overlay_allows(pharaoh_mission_scene_storage(r->scene)->view.buildings,
        (const volatile uint32_t *)(const void *)pharaoh_mission_scene_current_overlay(r->scene),
        pharaoh_overlay_building_types,building);
}
static int32_t overlay_storage_amount(void *data,int32_t building,int32_t resource) /* 0x0045D510 */
{
    PharaohWindowsMissionRuntime *const r=data;
    return pharaoh_storageyard_resource_amount(
        pharaoh_mission_scene_storage(r->scene)->view.buildings,building,resource);
}
static void overlay_ground_desirability(void *data,int32_t x,int32_t y,uint32_t mode) /* 0x00433760 */
{pharaoh_overlay_draw_desirability(&((PharaohWindowsMissionRuntime *)data)->overlay_tiles,x,y,(uint8_t)mode);}
static void overlay_ground_fertility(void *data,int32_t x,int32_t y) /* 0x00434E10 */
{pharaoh_overlay_draw_fertility_ground(&((PharaohWindowsMissionRuntime *)data)->overlay_tiles,x,y);}
static void overlay_goods(void *data,int32_t x,int32_t y,int32_t resource,int32_t house) /* 0x00434AA0 */
{pharaoh_overlay_draw_goods_ground(&((PharaohWindowsMissionRuntime *)data)->overlay_tiles,x,y,resource,house);}
static void overlay_ground_goods(void *data,int32_t x,int32_t y,uint32_t resource,uint32_t house)
{overlay_goods(data,x,y,(int32_t)resource,(int32_t)house);}
static void overlay_ground_water(void *data,int32_t x,int32_t y) /* 0x00431CE0 */
{pharaoh_overlay_draw_water_ground(&((PharaohWindowsMissionRuntime *)data)->overlay_tiles,x,y);}
static void overlay_ground_irrigation(void *data,int32_t x,int32_t y) /* 0x00432620 */
{pharaoh_overlay_draw_irrigation_ground(&((PharaohWindowsMissionRuntime *)data)->overlay_tiles,x,y);}
static void overlay_ground_problems(void *data,int32_t building,int32_t x,int32_t y,uint32_t mode) /* 0x00432D30 */
{pharaoh_overlay_draw_building_problems(&((PharaohWindowsMissionRuntime *)data)->overlay_tiles,building,x,y,(int32_t)mode);}
static void overlay_top_water(void *data,int32_t x,int32_t y) /* 0x00432320 */
{pharaoh_overlay_draw_water_top(&((PharaohWindowsMissionRuntime *)data)->overlay_tiles,x,y);}
static void overlay_top_desirability(void *data,int32_t x,int32_t y) /* 0x004339C0 */
{pharaoh_overlay_draw_desirability_top(&((PharaohWindowsMissionRuntime *)data)->overlay_tiles,x,y);}
static void overlay_top_fertility(void *data,int32_t x,int32_t y) /* 0x00435050 */
{pharaoh_overlay_draw_fertility_top(&((PharaohWindowsMissionRuntime *)data)->overlay_tiles,x,y);}
/* Overlay leaves the tile and top passes call without a null check. */
static int32_t overlay_special_service(void *data,int32_t building) /* 0x00459FF0 */
{
    const PharaohWindowsMissionRuntime *const r=data;
    return pharaoh_building_has_special_service_kind(
        pharaoh_mission_scene_storage(r->scene)->view.buildings,building);
}
static uint32_t overlay_resource_permitted(void *data,int32_t building) /* 0x00459240 */
{
    const PharaohWindowsMissionRuntime *const r=data;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(r->scene);
    return pharaoh_building_resource_is_permitted(saved->view.buildings,building,
        saved->view.players[*saved->view.current_player].resource_permissions); /* +0x28B6 */
}
static uint8_t overlay_floodplain_farm(void *data,int32_t building) /* 0x00488050 */
{
    const PharaohWindowsMissionRuntime *const r=data;
    return (uint8_t)pharaoh_building_is_floodplain_farm(
        pharaoh_mission_scene_farm_query(r->scene),building);
}
static void overlay_evolve_text(void *data,int32_t building) /* 0x00454190 */
{
    PharaohWindowsMissionRuntime *const r=data;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(r->scene);
    static const uint32_t no_influence=0;
    const uint32_t *const influence=(const uint32_t *)
        pharaoh_saved_scene_native_address(saved,0x00EADCD4u,4);
    const PharaohHouseEconomyContext economy={
        (PharaohHouseEconomyRecord *)(void *)saved->view.buildings,r->host->house_models,
        saved->view.players,
        (const uint32_t *)(const void *)saved->view.current_player,
        pharaoh_mission_scene_food_count(r->scene),pharaoh_mission_scene_food_ids(r->scene),
        influence!=NULL?influence:&no_influence};
    pharaoh_house_update_evolve_text(&economy,building);
}
static uint8_t overlay_boat_needed(void *data,int32_t *building) /* 0x00460FB0 */
{
    const PharaohWindowsMissionRuntime *const r=data;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(r->scene);
    return pharaoh_shipwright_boat_needed(saved->view.buildings,saved->view.walkers,building);
}
static void overlay_top_tomb(void *data,int32_t x,int32_t y) /* 0x00432820 */
{
    PharaohWindowsMissionRuntime *const r=data;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(r->scene);
    const PharaohImageDrawContext *const d=&r->image_draw;
    const PharaohUpperSpriteDrawContext upper={d->images,d->image_pixels,*d->image_count,d->clip,
        d->surface_pixels,d->pitch_bytes,*d->tint,&d->state->source.pixels};
    const PharaohCityGroundScan *const s=&r->ground_scan; /* 0x0070E440 */
    const PharaohOpenTombOverlayContext tomb={.terrain=saved->view.terrain,
        .image_ids=(const int32_t *)(const void *)saved->view.images,
        .footprint_sizes=saved->view.properties,
        .current_tile=(const int32_t *)(const void *)&s->tile,
        .water_tile_image=(const int32_t *)(const void *)&r->host->sprite_tags[556].image_index, /* 0x00F56D14 */
        .active_image=(int32_t *)(void *)&r->host->bitmap_current_glyph,
        .tile_width=(const int32_t *)(const void *)&s->tile_x[3],
        .tile_height=(const int32_t *)(const void *)&s->tile_y[3],
        .size2_x=(const int32_t *)(const void *)&s->tile_x[2],
        .size2_y=(const int32_t *)(const void *)&s->tile_y[2],
        .size3_x=(const int32_t *)(const void *)&s->tile_x[1],
        .size3_y=(const int32_t *)(const void *)&s->tile_y[1],
        .size4_x=(const int32_t *)(const void *)&s->tile_x[0],
        .size4_y=(const int32_t *)(const void *)&s->tile_y[0],.upper_sprite=&upper};
    pharaoh_map_draw_open_tomb_overlay_top(&tomb,x,y);
}
static void overlay_top_column(void *data,uint32_t overlay,int32_t building,int32_t x,int32_t y)
{pharaoh_overlay_draw_building_column(&((PharaohWindowsMissionRuntime *)data)->overlay_columns,
    overlay,building,x,y);}
static uint32_t overlay_can_produce(void *data,int32_t resource) /* 0x00443B90 */
{
    PharaohWindowsMissionRuntime *const r=data;
    return pharaoh_empire_can_produce_resource(
        pharaoh_mission_scene_resource_availability(r->scene)->supply,resource);
}
static uint32_t overlay_can_import(void *data,int32_t resource) /* 0x004439C0 */
{
    PharaohWindowsMissionRuntime *const r=data;
    const PharaohEmpireSupplyContext *const supply=
        pharaoh_mission_scene_resource_availability(r->scene)->supply;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(r->scene);
    const PharaohScenarioPlayerRuntime *const player=
        &saved->view.players[*saved->view.current_player];
    return pharaoh_empire_can_import_resource_potentially(supply->cities,supply->route_limits,
        resource,player->ra_trade_bonus_months,player->ra_trade_penalty_months,
        player->ra_trade_minor_penalty_months);
}
static int32_t overlay_tax_income(void *data,int32_t building) /* 0x0046F1C0 */
{
    PharaohWindowsMissionRuntime *const r=data;
    return pharaoh_building_house_tax_income(
        pharaoh_mission_scene_storage(r->scene)->view.buildings,building);
}
static void overlay_status_top(void *data,int32_t building,int32_t x,int32_t y) /* 0x00435E70 */
{pharaoh_overlay_draw_building_status_top(&((PharaohWindowsMissionRuntime *)data)->overlay_tiles,
    building,x,y);}
static void overlay_house_status(void *data,int32_t building,int32_t x,int32_t y) /* 0x004360A0 */
{pharaoh_house_status_overlay_draw(&((PharaohWindowsMissionRuntime *)data)->house_status,
    building,x,y);}
static uint8_t top_is_farm(void *data,int32_t building)
{
    const PharaohWindowsMissionRuntime *const r=data;
    return (uint8_t)pharaoh_building_is_farm(
        pharaoh_mission_scene_storage(r->scene)->view.buildings,building);
}
static uint8_t animation_is_floodplain_farm(void *data,int32_t building)
{
    const PharaohWindowsMissionRuntime *const r=data;
    const PharaohSavedSceneStorage *const s=pharaoh_mission_scene_storage(r->scene);
    if(!pharaoh_building_is_farm(s->view.buildings,building)) return 0;
    return (uint8_t)pharaoh_building_has_active_occupant(
        pharaoh_mission_scene_occupancy(r->scene),building);
}
static uint8_t top_is_floodplain_farm(void *data,int32_t building)
{return (uint8_t)animation_is_floodplain_farm(data,building);}
static int32_t farm_is_on_floodplain(void *data,int32_t building)
{return animation_is_floodplain_farm(data,building);}
static int32_t top_farm_near_water(void *data,int32_t building)
{
    PharaohWindowsMissionRuntime *const r=data;
    return (int32_t)pharaoh_building_region_has_terrain_4(
        pharaoh_mission_scene_occupancy(r->scene),building);
}
static int32_t top_farm_has_water_access(void *data,int32_t building)
{
    PharaohWindowsMissionRuntime *const r=data;
    return pharaoh_farm_has_water_access(
        pharaoh_mission_scene_storage(r->scene)->view.buildings,building);
}
static void top_draw_farm(void *data,int32_t building,int32_t x,int32_t y,
    int32_t extra)
{
    PharaohWindowsMissionRuntime *const r=data;
    pharaoh_map_draw_farm(&r->farm_tiles,building,x,y,(uint8_t)extra);
}
static int32_t top_is_palace(void *data,int32_t building)
{
    const PharaohWindowsMissionRuntime *const r=data;
    return pharaoh_building_stores_treasury_funds(
        pharaoh_mission_scene_storage(r->scene)->view.buildings,building);
}
static int32_t top_main_building(void *data,int32_t building)
{
    const PharaohWindowsMissionRuntime *const r=data;
    const PharaohBuildingTypeRecord *const buildings=
        pharaoh_mission_scene_storage(r->scene)->view.buildings;
    return pharaoh_building_main_part_id(buildings,building);
}
static int32_t top_houses_water(void *data,int32_t building,int32_t radius)
{
    PharaohWindowsMissionRuntime *const r=data;
    int32_t x=0,y=0;
    const PharaohSavedSceneStorage *const s=pharaoh_mission_scene_storage(r->scene);
    const PharaohSavedGameGeometry *const g=pharaoh_mission_scene_geometry(r->scene);
    const PharaohMapHouseWaterContext context={s->view.buildings,s->view.building_ids,
        g->width,g->height,g->grid_start,&x,&y};
    return pharaoh_map_houses_water_in_radius(&context,building,radius);
}
static int32_t top_animation_offset(void *data,int32_t image,int32_t tile)
{return pharaoh_building_animation_offset(&((PharaohWindowsMissionRuntime *)data)->animation_offset,image,tile);}
static void top_building_stock(void *data,int32_t building,int32_t x,int32_t y)
{pharaoh_building_draw_stock(&((PharaohWindowsMissionRuntime *)data)->building_stock,building,x,y);}
static void top_draw_image(void *data,int32_t image,int32_t x,int32_t y)
{pharaoh_image_draw(&((PharaohWindowsMissionRuntime *)data)->image_draw,(uint32_t)image,(uint32_t)x,(uint32_t)y);}
static int32_t top_royal_tomb_table(void *data,int32_t chamber_kind)
{(void)data;return pharaoh_royal_tomb_spot_table(chamber_kind);}
static void top_sphinx_spots(void *data,int32_t x,int32_t y)
{pharaoh_sphinx_draw_work_spots(&((PharaohWindowsMissionRuntime *)data)->monument_spots,x,y);}
static void top_sun_temple_spots(void *data,int32_t x,int32_t y)
{pharaoh_sun_temple_draw_work_spots(&((PharaohWindowsMissionRuntime *)data)->monument_spots,x,y);}
static void top_library_spots(void *data,int32_t x,int32_t y)
{pharaoh_library_draw_work_spots(&((PharaohWindowsMissionRuntime *)data)->monument_spots,x,y);}
static void top_abu_simbel_spots(void *data,int32_t x,int32_t y)
{pharaoh_abu_simbel_draw_work_spots(&((PharaohWindowsMissionRuntime *)data)->monument_spots,x,y);}
static void top_caesareum_spots(void *data,int32_t x,int32_t y)
{pharaoh_caesareum_draw_work_spots(&((PharaohWindowsMissionRuntime *)data)->monument_spots,x,y);}
static void top_lighthouse_spots(void *data,int32_t x,int32_t y)
{pharaoh_lighthouse_draw_work_spots(&((PharaohWindowsMissionRuntime *)data)->monument_spots,x,y);}
static void top_royal_tomb_spots(void *data,int32_t x,int32_t y,int32_t building)
{pharaoh_royal_tomb_draw_work_spots(&((PharaohWindowsMissionRuntime *)data)->monument_spots,x,y,building);}
static void top_sun_temple_blocks(void *data,int32_t building,int32_t x,int32_t y)
{pharaoh_sun_temple_draw_stage_blocks(&((PharaohWindowsMissionRuntime *)data)->sun_temple,building,x,y);}
static void top_obelisk(void *data,int32_t building,int32_t x,int32_t y)
{pharaoh_obelisk_draw_overlay(&((PharaohWindowsMissionRuntime *)data)->obelisk,building,x,y);}
static void top_abu_simbel_built(void *data,int32_t building,int32_t x,int32_t y)
{pharaoh_abu_simbel_draw_built_parts(&((PharaohWindowsMissionRuntime *)data)->abu_simbel,building,x,y);}
static void top_determine_foods(void *data)
{pharaoh_mission_scene_determine_available_foods(((PharaohWindowsMissionRuntime *)data)->scene);}
static void top_granary_stores(void *data,int32_t building,int32_t tile,int32_t x,int32_t y)
{pharaoh_granary_draw_stores(&((PharaohWindowsMissionRuntime *)data)->granary_draw,building,(uint32_t)tile,x,y);}
static int32_t top_god_with_status(void *data,int32_t status)
{
    PharaohWindowsMissionRuntime *const r=data;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(r->scene);
    return pharaoh_city_god_with_status(
        (const int16_t *)(const void *)((const PharaohScenarioMetadata *)(const void *)
            saved->view.metadata)->god_status,status);
}
static void top_project_tile(void *data,int32_t x,int32_t y,
    int32_t *pixel_x,int32_t *pixel_y)
{
    PharaohWindowsMissionRuntime *const r=data;
    const PharaohCityViewContext *const view=pharaoh_mission_scene_view(r->scene);
    pharaoh_city_view_tile_to_pixel(view->state,view->projection,
        view->map_bounds,x,y,pixel_x,pixel_y);
}
static void top_temple_annex(void *data,int32_t building,int32_t x,int32_t y)
{
    (void)x;(void)y;
    pharaoh_temple_complex_draw_annex(
        &((PharaohWindowsMissionRuntime *)data)->temple_annex,building);
}
static void top_pyramid_walker_offset(void *data,int32_t walker,
    int32_t *x,int32_t *y)
{pharaoh_pyramid_walker_pixel_offset(&((PharaohWindowsMissionRuntime *)data)->pyramid_walker,walker,x,y);}
static void top_walker_number(void *data,int32_t value,int32_t prefix,
    const char *suffix,int32_t x,int32_t y,int32_t font,int32_t color)
{
    PharaohWindowsMissionRuntime *const r=data;(void)suffix;
    (void)r->draw.draw_number(r->draw.user_data,value,prefix,x,y,font,color);
}
static void top_draw_walker(void *data,int32_t walker,int32_t x,int32_t y,
    uint32_t selection)
{pharaoh_city_draw_walker(&((PharaohWindowsMissionRuntime *)data)->walker_draw,walker,x,y,selection);}
static void top_draw_pyramid(void *data,int32_t image,int32_t x,int32_t y,
    int32_t building)
{pharaoh_pyramid_draw_part(&((PharaohWindowsMissionRuntime *)data)->pyramid_draw,image,x,y,building);}

/* resize==0 (inside a frame): the arrays the frame's contexts hold are
   rewritten in place; a changed image count waits for the next frame. */
static int32_t rebuild_image_pixels(PharaohWindowsMissionRuntime *r,int32_t resize)
{
    PharaohWindowsStartupHost *const h=r->host;
    const int32_t count=(int32_t)h->loaded_libraries->next_image;
    const uint8_t **pixels;
    int32_t libraries_same=1;
    for(int32_t k=0;k<PHARAOH_SPRITE_LIBRARY_COUNT;++k) {
        const PharaohSpriteLibrary *const library=&h->loaded_libraries->items[k];
        if(r->image_libraries[k].pixels!=library->pixels||
            r->image_libraries[k].pixel_bytes!=library->pixel_bytes||
            r->image_libraries[k].image_count!=library->image_count||
            strcmp(r->image_libraries[k].name,library->name)!=0) libraries_same=0;
    }
    if(libraries_same && count==r->image_pixel_count && r->image_pixels!=NULL &&
        r->image_group_first!=NULL && r->sprite_offset_x!=NULL &&
        r->sprite_offset_y!=NULL) return 1;
    if(resize==0&&(count!=r->image_pixel_count||r->image_pixels==NULL||
        r->image_group_first==NULL||r->sprite_offset_x==NULL||r->sprite_offset_y==NULL)) return 1;
    pixels=calloc((size_t)count,sizeof(*pixels));
    int16_t *const offset_x=calloc((size_t)count,sizeof(*offset_x));
    int16_t *const offset_y=calloc((size_t)count,sizeof(*offset_y));
    int32_t *const group_first=calloc(PHARAOH_WINDOWS_STARTUP_TAG_CAPACITY,
        sizeof(*group_first));
    if(pixels==NULL || offset_x==NULL || offset_y==NULL || group_first==NULL) {
        free(pixels);free(offset_x);free(offset_y);free(group_first);return 0;
    }
    for(int32_t i=0;i<count;++i) {
        const PharaohSpriteImageRecord *const image=&h->sprite_images[i];
        if(image->is_external==0 && image->library_index<PHARAOH_SPRITE_LIBRARY_COUNT) {
            const PharaohSpriteLibrary *const library=
                &h->loaded_libraries->items[image->library_index];
            if(library->pixels!=NULL && image->pixel_offset<=library->pixel_bytes &&
                image->pixel_bytes<=library->pixel_bytes-image->pixel_offset)
                pixels[i]=library->pixels+image->pixel_offset;
        }
        offset_x[i]=image->sprite_offset_x;offset_y[i]=image->sprite_offset_y;
    }
    for(int32_t i=0;i<PHARAOH_WINDOWS_STARTUP_TAG_CAPACITY;++i)
        group_first[i]=(int32_t)h->sprite_tags[i].image_index;
    if(resize==0) {
        memcpy((void *)r->image_pixels,pixels,(size_t)count*sizeof(*pixels));
        memcpy(r->image_group_first,group_first,PHARAOH_WINDOWS_STARTUP_TAG_CAPACITY*sizeof(*group_first));
        memcpy(r->sprite_offset_x,offset_x,(size_t)count*sizeof(*offset_x));
        memcpy(r->sprite_offset_y,offset_y,(size_t)count*sizeof(*offset_y));
        free(pixels);free(offset_x);free(offset_y);free(group_first);
    } else {
        free(r->image_pixels);free(r->image_group_first);
        free(r->sprite_offset_x);free(r->sprite_offset_y);
        r->image_pixels=pixels;r->image_group_first=group_first;
        r->sprite_offset_x=offset_x;r->sprite_offset_y=offset_y;r->image_pixel_count=count;
    }
    for(int32_t k=0;k<PHARAOH_SPRITE_LIBRARY_COUNT;++k) {
        const PharaohSpriteLibrary *const library=&h->loaded_libraries->items[k];
        r->image_libraries[k].pixels=library->pixels;
        r->image_libraries[k].pixel_bytes=library->pixel_bytes;
        r->image_libraries[k].image_count=library->image_count;
        memcpy(r->image_libraries[k].name,library->name,sizeof library->name);
    }
    return 1;
}



static void draw_city_footprint(void *data)
{
    PharaohWindowsMissionRuntime *const r=data;
    /* Preflight below admits only the currently bound tool0 domain. */
    if(r->ghost_skipped) return;
    (void)pharaoh_city_building_ghost(&r->building_ghost);
}
static void draw_city_grid_value(void *data,int32_t x,int32_t y)
{
    PharaohWindowsMissionRuntime *const r=data;
    pharaoh_city_debug_draw_grid_value(&r->debug_grid_draw,x,y);
}

static int32_t read_file(void *data,int32_t file,void *out,uint32_t bytes)
{
    PharaohWindowsMissionRuntime *r=data;
    const int32_t result=pharaoh_windows_startup_handle_read(file,out,bytes);
    if(result!=(int32_t)bytes) r->io_failed=1;
    return result;
}
static int32_t seek_file(void *data,int32_t file,int32_t offset,int32_t origin)
{(void)data;return pharaoh_windows_startup_handle_seek(file,offset,origin);}
static void *allocate(void *data,uint32_t size)
{(void)data;return malloc(size);}
static void release(void *data,void *allocation)
{(void)data;free(allocation);}
static void move(void *out,const void *in,uint32_t bytes)
{memmove(out,in,bytes);}
/* The route samples come from the game's CRT heap, as the save path and the
   empire editor allocate them. */
static void *route_samples_new(void *data,uint32_t size) /* 0x00561A1D */
{return pharaoh_crt_operator_new(&((PharaohWindowsMissionRuntime *)data)->host->crt.heap,size);}
static void route_samples_free(void *data,void *samples) /* 0x00561A2B */
{pharaoh_crt_free(&((PharaohWindowsMissionRuntime *)data)->host->crt.heap,samples);}
static void select_message(void *data,int32_t group,int32_t id)
{
    PharaohWindowsMissionRuntime *r=data;
    pharaoh_text_select(&r->host->text_selection,group,id);
}
static void select_secondary_message(void *data,int32_t group,int32_t id)
{
    PharaohWindowsMissionRuntime *r=data;
    pharaoh_text_select_secondary(&r->host->text_selection,group,id);
}
static void read_error(void *data,const char *title,const char *body,int32_t argument)
{
    PharaohWindowsMissionRuntime *r=data;
    (void)title;(void)body;(void)argument;r->io_failed=1;
    OutputDebugStringA("LostTomb: saved scene read failed\n");
}
static void codec_error(void *data,const char *message)
{
    PharaohWindowsMissionRuntime *r=data;r->io_failed=1;
    OutputDebugStringA(message);
}
static uint32_t clock_tick(void *data)
{(void)data;return pharaoh_windows_tick_count_ms();}
static int32_t clock_counter(void *data,int64_t *out)
{LARGE_INTEGER value;(void)data;const int result=QueryPerformanceCounter(&value);if(result)*out=value.QuadPart;return result;}
static int32_t clock_frequency(void *data,int64_t *out)
{LARGE_INTEGER value;(void)data;const int result=QueryPerformanceFrequency(&value);if(result)*out=value.QuadPart;return result;}

/* Exact logical fields from the pinned tables579788,5C81B0,5797B0,
 *5C7DF8,5C7E20. The gaps between native arrays are deliberately not packed:
 *00425990's post-table trigger is supplied separately from its real address. */
static void button(PharaohImageButtonRecord *b,int16_t x,int16_t width,int16_t height,
    int16_t trigger,int16_t group,int16_t offset,uint32_t action,uint32_t parameter)
{
    memset(b,0,sizeof(*b));b->x=x;b->width=width;b->height=height;
    b->trigger=trigger;b->image_group=group;b->image_offset=offset;b->enabled=1;
    const uint32_t right=UINT32_C(0x0051f780),zero=0;
    memcpy((uint8_t *)b+16,&action,4);memcpy((uint8_t *)b+20,&right,4);
    memcpy((uint8_t *)b+28,&parameter,4);memcpy((uint8_t *)b+32,&zero,4);
}
static void fade_speech(void *data,int32_t channel)
{
    PharaohWindowsMissionRuntime *r=data;
    PharaohSoundStreamFadeContext fade={&r->host->sound.state,
        &r->host->sound.stream_operations,&r->host->sound.ready,
        &r->music_fade,&r->speech_fade};
    pharaoh_sound_stream_fade_to_stop(&fade,(uint32_t)channel);
}
static PharaohCampaignContinueState continue_state(PharaohWindowsMissionRuntime *r)
{
    /* 0x007027A4 is the byte the host keeps as campaign_status (the
       mission advance clears it, the pick 0x00419090 sets it); the
       continue owner reads its low byte. */
    r->selected_choice=r->host->campaign_status;
    const PharaohSavedSceneStorage *s=pharaoh_mission_scene_storage(r->scene);
    PharaohScenarioPlayerRuntime *p=&s->view.players[*s->view.current_player];
    return (PharaohCampaignContinueState){
        .index=&r->host->campaign_index,.settings=&r->host->settings,
        .current_window_id=r->window,.transition_mode=&r->transition_mode,
        .redraw_requested=&r->host->graphics.redraw_requested,.selected_choice=&r->selected_choice,
        .focus_ids={&r->focus[0],&r->focus[1],&r->focus[2],&r->focus[3]},
        .previous_city_overlay=pharaoh_mission_scene_previous_overlay(r->scene),
        .city_state_word=&p->city_state_word,
        .difficulty=&p->difficulty,.maximum_difficulty=r->host->settings.difficulty,
        .special_music_playing=&r->special_music};
}
/* The difficulty owner reloads the models of the host and the scene. */
typedef struct DifficultyTarget {
    PharaohWindowsStartupHost *host;
    const PharaohMissionScene *scene;
} DifficultyTarget;
static void difficulty_buildings(void *data)
{
    const DifficultyTarget *t=data;
    (void)pharaoh_building_model_load(&t->host->building_model_context);
}
static void difficulty_figures(void *data)
{
    const DifficultyTarget *t=data;
    (void)pharaoh_figure_model_load(&t->host->figure_model_context);
}
static void difficulty_taxes(void *data)
{
    const DifficultyTarget *t=data;
    (void)pharaoh_tax_sentiment_model_load(&t->host->tax_model_context);
}
static void difficulty_images(void *data)
{
    const DifficultyTarget *t=data;
    const PharaohSavedSceneStorage *s=pharaoh_mission_scene_storage(t->scene);
    PharaohSceneEnemyAssets assets={&t->host->sprite_libraries,
        &((PharaohScenarioMetadata *)(void *)s->view.metadata)->predator_variant,
        &t->host->enemy_models,&t->host->figure_models};
    pharaoh_scene_initialize_enemy_properties(&assets);
}
static int32_t adjust(void *data,int32_t value,int32_t percent)
{(void)data;return pharaoh_adjust_by_percentage(value,percent);}
void pharaoh_windows_adjust_difficulty(PharaohWindowsStartupHost *host,
    const PharaohMissionScene *scene,uint8_t window,uint32_t parameter)
{
    DifficultyTarget t={host,scene};
    const PharaohSavedSceneStorage *s=pharaoh_mission_scene_storage(scene);
    PharaohScenarioPlayerRuntime *p=&s->view.players[*s->view.current_player];
    int32_t value=((const PharaohScenarioMetadata *)(const void *)s->view.metadata)->initial_funds;
    const PharaohMapSelectionOperations ops={.user_data=&t,
        .refresh_difficulty_a=difficulty_buildings,.refresh_difficulty_b=difficulty_figures,
        .refresh_difficulty_c=difficulty_taxes,.reload_map_assets=difficulty_images,.adjust_value=adjust};
    pharaoh_map_selection_adjust_difficulty((int32_t)parameter,&host->settings.difficulty,
        window,value,pharaoh_mission_scene_program(scene)->difficulty_percentages,
        &p->treasury,&host->graphics.redraw_requested,&ops);
}
static void continue_store_records(void *data)
{
    const PharaohWindowsMissionRuntime *r=data;
    if(r->campaign_hooks.store_mission_records!=NULL)
        r->campaign_hooks.store_mission_records(r->campaign_hooks.user_data);
}
static void continue_begin_briefing(void *data)
{
    const PharaohWindowsMissionRuntime *r=data;
    if(r->campaign_hooks.begin_briefing!=NULL)
        r->campaign_hooks.begin_briefing(r->campaign_hooks.user_data);
}
/* The native reads past the campaign table on a bad link; report it once. */
static void campaign_selection_failure(void *data,uint32_t origin)
{
    static int32_t reported;
    char line[96];
    (void)data;
    if(reported!=0) return;
    reported=1;
    (void)snprintf(line,sizeof line,"LostTomb: campaign link out of range at 0x%08X\n",
        (unsigned)origin);
    pharaoh_windows_diagnostic_log(line);
}
static void dispatch_button(void *data,uint32_t action)
{
    PharaohWindowsMissionRuntime *r=data;
    const uint32_t parameter=r->input.primary_parameter;
    if(action==UINT32_C(0x00418220)) {
        PharaohCampaignContinueState state=continue_state(r);
        const PharaohCampaignContinueOperations ops={.user_data=r,
            .store_mission_records=continue_store_records,
            .begin_briefing=continue_begin_briefing,.fade_music=fade_speech,
            .selection_failure=campaign_selection_failure};
        pharaoh_campaign_continue(&state,&ops);
    } else if(action==UINT32_C(0x00418350)) {
        PharaohCampaignContinueState state=continue_state(r);
        pharaoh_campaign_briefing_back(&state);
    } else if(action==UINT32_C(0x00402e50)) {
        pharaoh_windows_adjust_difficulty(r->host,r->scene,*r->window,parameter);
    } else if(action==UINT32_C(0x004c7e90)) {
        if(parameter==0 && r->briefing->scroll_position>0) --r->briefing->scroll_position;
        else if(parameter==1 && r->briefing->scroll_position<r->briefing->scroll_maximum) ++r->briefing->scroll_position;
        pharaoh_rich_text_reset_links(&r->renderer.text);r->briefing->scroll_drag=0;
        r->host->graphics.redraw_requested=2;
    }
    /* Every table's right callback0051F780 is the proven empty native RET. */
}
static int32_t handle_buttons(void *data,int32_t x,int32_t y,
    enum PharaohBriefingButtonTable table,int32_t count)
{
    PharaohWindowsMissionRuntime *r=data;
    PharaohImageButtonRecord *buttons=table==PHARAOH_BRIEFING_ACCEPT_BUTTON?r->accept:
        table==PHARAOH_BRIEFING_DIFFICULTY_BUTTONS?r->difficulty:r->back;
    const int16_t after=table==PHARAOH_BRIEFING_ACCEPT_BUTTON?31:
        table==PHARAOH_BRIEFING_DIFFICULTY_BUTTONS?4:288;
    return pharaoh_image_buttons_handle_mouse(x,y,buttons,count,after,&r->input);
}
static uint8_t has_choices(void *data)
{
    PharaohWindowsMissionRuntime *r=data;
    return r->draw.campaign_has_choices(r->draw.user_data);
}
static void create_city_hosts(PharaohWindowsMissionRuntime *r);
static void bind_city_owners(void *user)
{
    PharaohWindowsMissionRuntime *const r=user;
    if(!r->simulation_checked) create_city_hosts(r);
}

static void handle_scroll(void *data)
{
    PharaohWindowsMissionRuntime *r=data;PharaohBriefingState *b=r->briefing;
    r->up[0].enabled=b->scroll_up_enabled;r->down[0].enabled=b->scroll_down_enabled;
    if(pharaoh_image_buttons_handle_mouse(b->panel_x+560,b->panel_y+168,r->up,1,39,&r->input)!=0) return;
    if(pharaoh_image_buttons_handle_mouse(b->panel_x+560,b->panel_y+382,r->down,1,18,&r->input)!=0) return;
    PharaohRichTextScrollbarState scroll={r->input.cursor_x,r->input.cursor_y,r->input.left_down,
        b->text_x,b->text_y,b->text_width_blocks,b->text_height_blocks,b->scroll_maximum,
        b->scroll_position,0,0,0};
    if(pharaoh_rich_text_handle_scrollbar(&scroll,&r->renderer.text)!=0) {
        b->scroll_position=scroll.scroll_position;b->scroll_drag=scroll.dragging;
        r->scroll_drag_position=scroll.drag_position;
        r->host->graphics.redraw_requested=scroll.redraw_requested;
    }
}

PharaohWindowsMissionRuntime *pharaoh_windows_mission_runtime_create(
    PharaohWindowsStartupHost *host,PharaohBriefingState *briefing,uint8_t *window)
{
    PharaohWindowsMissionRuntime *r=calloc(1,sizeof(*r));if(r==NULL) return NULL;
    r->host=host;r->briefing=briefing;r->window=window;
    r->program=pharaoh_mission_scene_program_create(&host->campaign_index,
        (const uint32_t (*)[6])(const void *)host->trade_recommendations);
    r->image_count=(int32_t)host->loaded_libraries->next_image;
    r->route_images=calloc((size_t)r->image_count,sizeof(*r->route_images));
    if(r->program==NULL || r->route_images==NULL) {pharaoh_windows_mission_runtime_destroy(r);return NULL;}
    for(int32_t i=0;i<r->image_count;++i) {
        r->route_images[i].width=host->sprite_images[i].width;
        r->route_images[i].height=host->sprite_images[i].height;
    }
    /* The file-path scratch, the media root and the directory reset are single
       native globals; the host owns them, so the runtime borrows. */
    r->custom_map_files=(PharaohFileExistsMediaFallbackContext){
        &host->file_size,&host->media_root,&host->directory_reset};
    r->custom_map_exists=(PharaohMapFileExistsContext){&host->file_path,
        &r->custom_map_files,"map"};
    r->file_operations=(PharaohFileReadPartOperations){seek_file,read_file};
    r->files=(PharaohFileReadPartContext){&host->file_size,&r->file_operations,r,
        &host->media_root,&host->directory_reset,&host->text_selection,
        host->media_root_path};
    PharaohMissionSceneInputs inputs={.program=pharaoh_mission_scene_program_data(r->program),
        .settings=&host->settings,.editor_flag=(const int32_t *)(const void *)&host->editor_flag_605a3c,
        .scroll_requested=&host->city_scroll_requested,.briefing=briefing,.window_id=window,
        .redraw_requested=&host->graphics.redraw_requested,.text=&host->text_catalog,
        .package_files=&r->files,.building_models=&host->building_model_context,
        .figure_models=&host->figure_model_context,.tax_model=&host->tax_model_context,
        .libraries=&host->sprite_libraries,
        .groups=(const PharaohSpriteGroupRecord *)(const void *)host->sprite_tags,
        .images=host->sprite_images,
        .image_count=(const int32_t *)(const void *)&host->loaded_libraries->next_image,.clock_user_data=r,
        .get_time=clock_tick,.get_tick=clock_tick,.query_counter=clock_counter,.query_frequency=clock_frequency,
        .random_seed=GetTickCount(),.screen_width=host->graphics.render_width,
        .custom_map_exists=&r->custom_map_exists};
    inputs.reader.io=(PharaohChunkIoContext){.read_raw=read_file,.allocate=allocate,.free=release,
        .move=move,.set_message=select_message,
        .set_secondary_message=select_secondary_message,.show_error=read_error,.user_data=r,
        .message_body=&host->text_selection.current,.message_title=&host->text_selection.current};
    if(host->crt.process_heap!=NULL) {
        inputs.reader.route_user_data=r;
        inputs.reader.route_allocate=route_samples_new;
        inputs.reader.route_free=route_samples_free;
    }
    inputs.reader.compressed=(PharaohCompressedChunkState){.explode_tables=&pharaoh_pk_explode_tables,
        .crc_table=pharaoh_compression_crc_table,.report_error=codec_error,.error_user_data=r};
    inputs.reader.route_images=r->route_images;inputs.reader.route_image_count=r->image_count;
    r->scene=pharaoh_mission_scene_create(&inputs);
    if(r->scene==NULL) {pharaoh_windows_mission_runtime_destroy(r);return NULL;}
    /* 0x00414BD0 resizes the city view and the external-image cell. */
    pharaoh_windows_display_mode_bind_mission(pharaoh_mission_scene_city_view(r->scene),
        &r->external_pixels);
    /* Flood list records come from the game's CRT heap (operator new
     * 0x00561A1D, delete 0x00561A2B) before the first load builds them. */
    if(host->crt.process_heap!=NULL) pharaoh_mission_scene_flood_lists(r->scene)->heap=&host->crt.heap;
    pharaoh_mission_scene_bind_briefing_hint(r->scene,&r->hint,&host->text_selection);
    pharaoh_mission_scene_bind_owners_hook(r->scene,r,bind_city_owners);
    pharaoh_campaign_mission_bind_entry(pharaoh_mission_scene_entry(r->scene),&r->draw);
    {
        /* 0x0041A180 loads 0x00E37078 with 0x007027B4 as the previous game
           left them; carry the host's copies into this scene. */
        uint8_t *const replay=pharaoh_windows_mission_runtime_replay_cell(r);
        char *const name=pharaoh_windows_mission_runtime_map_name_cell(r);
        if(replay!=NULL) *replay=host->game_is_replay;
        pharaoh_mission_scene_mission_records(r->scene)->finished=host->mission_finished;
        *pharaoh_mission_scene_special_positions(r->scene)=host->special_positions;
        if(name!=NULL) {
            if(host->scenario_name[0]!='\0') (void)strncpy_s(name,64,host->scenario_name,_TRUNCATE);
            else (void)strncpy_s(name,64,"Nubt",_TRUNCATE);
            pharaoh_mission_scene_entry(r->scene)->scenario_name=name;
        }
    }
    pharaoh_windows_startup_host_bind_briefing_renderer(&r->renderer,host,briefing,
        (const uint32_t *)(const void *)&host->settings.is_custom_scenario,&r->hint,
        (const uint8_t *)host->media_root_path,&r->draw);
    button(r->accept,0,27,27,4,461,0,UINT32_C(0x00418220),1);
    button(&r->difficulty[0],0,17,17,4,481,0,UINT32_C(0x00402e50),0);
    button(&r->difficulty[1],17,17,17,4,285,0,UINT32_C(0x00402e50),1);
    button(r->back,0,31,20,4,359,8,UINT32_C(0x00418350),0);
    button(r->up,0,39,26,6,365,8,UINT32_C(0x004c7e90),0);
    button(r->down,0,39,26,6,365,12,UINT32_C(0x004c7e90),1);
    r->input.user_data=r;r->input.dispatch=dispatch_button;
    return r;
}
void pharaoh_windows_mission_runtime_destroy(PharaohWindowsMissionRuntime *r)
{
    if(r==NULL) return;
    {
        const uint8_t *const replay=pharaoh_windows_mission_runtime_replay_cell(r);
        const char *const name=pharaoh_windows_mission_runtime_map_name_cell(r);
        if(replay!=NULL) r->host->game_is_replay=*replay;
        if(r->scene!=NULL) {
            r->host->mission_finished=pharaoh_mission_scene_mission_records(r->scene)->finished;
            r->host->special_positions=*pharaoh_mission_scene_special_positions(r->scene);
        }
        if(name!=NULL) (void)strncpy_s(r->host->scenario_name,sizeof r->host->scenario_name,name,_TRUNCATE);
    }
    pharaoh_windows_cheats_bind_city(NULL);
    pharaoh_windows_city_keys_bind(r->host,NULL);
    pharaoh_windows_display_mode_release_mission(&r->external_pixels);
    /* The city UI outlives the mission; drop the repaint owner with the context
       it draws from. */
    pharaoh_windows_city_ui_bind_city_render(r->host,NULL,NULL);
    /* Glyphs and inline images take the menu sprite path again once the
       image draw of this runtime is gone. */
    if(r->host->game_image_draw==&r->image_draw) r->host->game_image_draw=NULL;
    pharaoh_windows_custom_scenario_destroy(r->custom);
    pharaoh_windows_city_construction_destroy(r->construction);
    pharaoh_windows_advisors_destroy(r->advisors);
    pharaoh_windows_simulation_destroy(r->simulation);
    pharaoh_mission_scene_destroy(r->scene);pharaoh_mission_scene_program_destroy(r->program);
    free(r->image_pixels);free(r->image_group_first);
    free(r->sprite_offset_x);free(r->sprite_offset_y);
    free(r->route_images);free(r);
}
const PharaohMissionScene *pharaoh_windows_mission_runtime_scene(const PharaohWindowsMissionRuntime *r)
{return r->scene;}

PharaohImageDrawContext *pharaoh_windows_mission_runtime_image_draw(PharaohWindowsMissionRuntime *r)
{return &r->image_draw;}

void pharaoh_windows_mission_runtime_briefing(PharaohWindowsMissionRuntime *r,
    int32_t mouse_x,int32_t mouse_y,uint8_t left_pressed,uint8_t right_pressed,uint8_t left_down)
{
    PharaohBriefingState *b=r->briefing;PharaohWindowsStartupHost *h=r->host;
    b->origin_x=(h->graphics.render_width-640)/2;b->origin_y=(h->graphics.render_height-480)/2;
    b->window_width=h->graphics.render_width;b->window_height=h->graphics.render_height;
    b->current_window_id=*r->window;b->redraw_requested=h->graphics.redraw_requested;
    b->difficulty=h->settings.difficulty;
    /* 0041A180 loads the full mission before reading any scenario goal. The
     * draw controller owns the started test, so populate its goal snapshot
     * after invoking exactly that same bound load on the first frame. */
    if(b->started==0) {
        b->started=1;r->draw.load_selected_mission(r->draw.load_user_data);
        r->image_count=(int32_t)h->loaded_libraries->next_image;
        b->current_window_id=*r->window;
        b->redraw_requested=h->graphics.redraw_requested;
        if(b->current_window_id==WindowCity) return;
    }
    if(r->io_failed || pharaoh_mission_scene_status(r->scene)<0) {
        /* One report: a briefing that cannot load leaves the screen frozen. */
        if(r->briefing_load_reported==0) {
            char line[120];r->briefing_load_reported=1;
            (void)snprintf(line,sizeof(line),
                "LostTomb: briefing load failed io %u scene status %d\n",
                (unsigned)r->io_failed,(int)pharaoh_mission_scene_status(r->scene));
            pharaoh_windows_diagnostic_log(line);
        }
        return;
    }
    const PharaohScenarioMetadata *m=(const PharaohScenarioMetadata *)(const void *)
        pharaoh_mission_scene_storage(r->scene)->view.metadata;
    PharaohBriefingScenario goals;
    goals.population_enabled=m->population_goal_enabled;goals.population=m->population_goal;
    goals.houses=m->house_goal;goals.houses_level=m->house_level;
    memcpy(goals.rating_values,m->rating_goals,sizeof goals.rating_values);
    memcpy(goals.rating_enabled,m->rating_goal_enabled,sizeof goals.rating_enabled);
    pharaoh_briefing_draw(b,&goals,&r->draw);
    if(r->briefing_draw_reported==0) {
        r->briefing_draw_reported=1;
        pharaoh_windows_diagnostic_log("LostTomb: briefing drawn\n");
    }
    r->input.cursor_x=mouse_x;r->input.cursor_y=mouse_y;r->input.left_pressed=left_pressed;
    r->input.right_pressed=right_pressed;r->input.left_down=left_down;
    const PharaohBriefingWindowInputOperations input={r,handle_buttons,has_choices,handle_scroll};
    pharaoh_briefing_window_input(*r->window,b->panel_x,b->panel_y,&input);
    /* 0x004D75D0 draws the start briefing 0x35 and the mission review 0x3B
       alike; only the start has the back button. */
    if(*r->window!=WindowMissionBriefing&&*r->window!=WindowMissionBriefingAlt) return;
    pharaoh_windows_startup_host_draw_image_buttons(h,b->panel_x+564,b->panel_y+410,r->accept,1);
    pharaoh_windows_startup_host_draw_image_buttons(h,b->panel_x+110,b->panel_y+416,r->difficulty,2);
    if(*r->window==WindowMissionBriefing&&has_choices(r)) pharaoh_windows_startup_host_draw_image_buttons(h,b->panel_x+10,b->panel_y+412,r->back,1);
    if(b->scroll_maximum>0) {
        pharaoh_windows_startup_host_draw_image_buttons(h,b->panel_x+554,b->panel_y+168,r->up,1);
        pharaoh_windows_startup_host_draw_image_buttons(h,b->panel_x+554,b->panel_y+382,r->down,1);
        int32_t percent=b->scroll_position<1?0:b->scroll_position>=b->scroll_maximum?100:
            pharaoh_scale_value_to_percent(b->scroll_position,b->scroll_maximum).value;
        int32_t offset=pharaoh_adjust_by_percentage(b->text_height_blocks*16-77,percent);
        if(b->scroll_drag!=0) offset=r->scroll_drag_position;
        r->draw.draw_background(r->draw.user_data,284,39,
            b->text_x+b->text_width_blocks*16+6,b->text_y+26+offset);
    }
}

PharaohWindowsMissionMusicCells pharaoh_windows_mission_runtime_music_cells(
    PharaohWindowsMissionRuntime *r)
{
    return (PharaohWindowsMissionMusicCells){&r->music_fade,&r->speech_fade,
        &r->special_music};
}

void pharaoh_windows_mission_runtime_bind_campaign_hooks(PharaohWindowsMissionRuntime *r,
    const PharaohWindowsMissionCampaignHooks *hooks)
{
    r->campaign_hooks=*hooks;
}

/* Mouse hit 0x004CF620 against the cursor of this frame. */
static int32_t choice_mouse_inside(void *data,int32_t x,int32_t y,int32_t width,int32_t height)
{
    const PharaohWindowsMissionRuntime *r=data;
    return pharaoh_mouse_inside_rect(r->input.cursor_x,r->input.cursor_y,x,y,width,height);
}
static void choice_draw_sprite(void *data,int32_t image,int32_t x,int32_t y)
{
    const PharaohWindowsMissionRuntime *r=data;
    pharaoh_windows_startup_host_draw_image(r->host,image,x,y);
}
/* 0x004CCBB0 through the briefing's language draw. */
static void choice_draw_language(void *data,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t font,int32_t color)
{
    const PharaohWindowsMissionRuntime *r=data;
    (void)r->draw.draw_language(r->draw.user_data,group,entry,x,y,font,color);
}
/* 0x004CCFD0 over the briefing's word metrics and the 200-byte line buffer
   0x00E3439C that follows the 256- and 100-byte text buffers. */
static void choice_draw_language_multiline(void *data,int32_t group,int32_t entry,
    int32_t x,int32_t y,int32_t width,int32_t font,int32_t color)
{
    PharaohWindowsMissionRuntime *r=data;
    PharaohWindowsStartupHost *const h=r->host;
    const PharaohBitmapFont *const f=pharaoh_windows_startup_host_native_font(h,font);
    if(f==NULL) return;
    const PharaohBitmapWrappedNativeContext drawing={f,&h->text_input.drawing,
        &r->renderer.text,(uint8_t *)(void *)(h->bitmap_text_buffers+256+100),
        &r->renderer.text.maximum_line_width};
    const PharaohBitmapTextCatalogWrappedNativeContext catalog={&h->text_selection,
        &drawing,&h->text_selection.current};
    pharaoh_bitmap_text_draw_catalog_wrapped_native(&catalog,group,entry,x,y,width,font,
        (uint16_t)color);
}
/* 0x0047D350, the fanfare request of the pick, returns at once. */
static void choice_fanfare(void *data,const char *path,uint32_t one,uint32_t zero)
{(void)data;(void)path;(void)one;(void)zero;}

void pharaoh_windows_mission_runtime_mission_choice(PharaohWindowsMissionRuntime *r,
    int32_t mouse_x,int32_t mouse_y,uint8_t left_pressed,uint8_t left_released,uint8_t left_down)
{
    enum {
        CHOICE_BACKGROUND_GROUP=12,   /* 0x00F55C14 */
        CHOICE_LINK_GROUP=13,         /* 0x00F55C1C */
        CHOICE_MARKER_GROUP=20,       /* 0x00F55C54 */
        CHOICE_TEXT_FONT=640,         /* 0x00F56FB4 */
        CHOICE_DESCRIPTION_FONT=635   /* 0x00F56F8C */
    };
    PharaohWindowsStartupHost *const h=r->host;
    PharaohBriefingState *const b=r->briefing;
    const int32_t origin_x=(h->graphics.render_width-640)/2;  /* 0x00E38DA8 */
    const int32_t origin_y=(h->graphics.render_height-480)/2; /* 0x00E38DA4 */
    r->input.cursor_x=mouse_x;r->input.cursor_y=mouse_y;r->input.left_pressed=left_pressed;
    r->input.right_pressed=0;r->input.left_down=left_down;
    PharaohMissionChoiceRenderState state={.index=&h->campaign_index,.settings=&h->settings,
        .selected_choice=h->campaign_status,.origin_x=origin_x,.origin_y=origin_y,
        .screen_width=h->graphics.render_width,.screen_height=h->graphics.render_height,
        .choice_background_image=(int32_t)h->sprite_tags[CHOICE_BACKGROUND_GROUP].image_index,
        .choice_link_image_base=(int32_t)h->sprite_tags[CHOICE_LINK_GROUP].image_index,
        .marker_image_base=(int32_t)h->sprite_tags[CHOICE_MARKER_GROUP].image_index,
        .large_font=CHOICE_TEXT_FONT,.black_font=CHOICE_DESCRIPTION_FONT,
        .panel_x=&b->panel_x,.panel_y=&b->panel_y,                /* 0x006FDCA0/0x006FDC9C */
        .view_x=&r->choice_view_x,.view_y=&r->choice_view_y,
        .view_width=&r->choice_view_width,.view_height=&r->choice_view_height};
    const PharaohMissionChoiceRenderOperations draw={r,choice_mouse_inside,choice_draw_sprite,
        choice_draw_language,choice_draw_language_multiline};
    /* Outside a game frame the glyphs take the menu sprite path. */
    PharaohImageDrawContext *const game_draw=h->game_image_draw;
    h->game_image_draw=NULL;
    /* 0x004D71C0: the background on a requested redraw, which it clears. */
    if(h->graphics.redraw_requested!=0) {
        pharaoh_mission_choice_draw(&state,&draw);
        h->graphics.redraw_requested=0;
    }
    /* 0x004D75D0: the accept button once a choice is picked, then the markers. */
    if(h->campaign_status!=0)
        pharaoh_windows_startup_host_draw_image_buttons(h,b->panel_x+580,b->panel_y+410,
            r->accept,1);
    pharaoh_mission_choice_draw_markers(&state,&draw);
    h->game_image_draw=game_draw;
    /* 0x004D8310: the accept button 0x00579788 (0x00418220), else the pick. */
    if(h->campaign_status!=0&&
        handle_buttons(r,b->panel_x+580,b->panel_y+410,PHARAOH_BRIEFING_ACCEPT_BUTTON,1)!=0)
        return;
    PharaohMissionChoiceInputState pick={.index=&h->campaign_index,.settings=&h->settings,
        .input_enabled=left_released,.origin_x=origin_x,.origin_y=origin_y,
        .selected_choice=&h->campaign_status,.redraw_requested=&h->graphics.redraw_requested};
    const PharaohMissionChoiceInputOperations pick_ops={r,choice_mouse_inside,choice_fanfare,
        campaign_selection_failure};
    pharaoh_mission_choice_handle_input(&pick,&pick_ops);
}

static uint32_t navigation_clock(void *data)
{(void)data;return pharaoh_windows_time_ms();}

/* Pinned DWORD table 0x005E1C50: windows that suspend the simulation. The
   delay table at 0x005E1DB4 follows its 89 entries. */
static const int32_t tick_window_suppression[PHARAOH_GAME_TICK_WINDOW_COUNT]={
    1,0,0,1,1,1,0,1,0,1,1,1,1,1,1,1,1,1,0,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,0,
    1,1,1,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,0,0};
static const int32_t tick_speed_delays[PHARAOH_GAME_TICK_SPEED_LEVEL_COUNT]={
    0,20,35,55,80,110,160,240,350,500};

/* Native 4DDCB0 ahead of one simulation tick. The pause E38E60 is the P key
   of the window procedure (0x0041510D); the special-window permission D3A6C4
   applies to windows 12h/23h, which never reach this frame, and stays zero. */
static int32_t simulation_due(PharaohWindowsMissionRuntime *r)
{
    const PharaohGameTickGateOperations clock={r,navigation_clock};
    PharaohGameTickGateState gate={.last_ready_tick=r->simulation_last_tick,
        .game_speed=r->host->settings.game_speed,.active_window_id=*r->window,
        .native_tick_pause_flag=r->game_paused,
        .window_tick_suppression=tick_window_suppression,
        .native_tick_blocker_a=(int32_t)r->construction_drag_started,
        .native_tick_blocker_b=(int32_t)r->host->city_scroll_requested,
        .speed_delay_ticks=tick_speed_delays};
    const int32_t due=pharaoh_game_tick_gate_poll(&gate,&clock);
    r->simulation_last_tick=gate.last_ready_tick;
    return due!=0;
}

static void diagnostic_custom_map(PharaohWindowsMissionRuntime *r);

/* The native construction, image and simulation owners are globals, so a
   mission that starts with placed buildings rebuilds their tiles while it
   loads. The scene creates the host owners once its views are bound for the
   first load (bind_city_owners); otherwise the first city frame does. */
/* The farm tile context of 0x00488C20. Native globals are live from the
 * start, and the saved-game building tile step (0x00485F70) already draws
 * every farm through 0x00488E60; bind it before the scene loads too. */
static void bind_farm_tiles(PharaohWindowsMissionRuntime *r)
{
    const PharaohWindowsStartupHost *const h=r->host;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(r->scene);
    const PharaohCityViewContext *const view=pharaoh_mission_scene_view(r->scene);
    const PharaohSpriteGroupRecord *const groups=
        (const PharaohSpriteGroupRecord *)(const void *)h->sprite_tags;
    /* Native mission start resets gameTimeDay and gameTimeTick to zero.
     * Their simulation-tick owner is not connected in this runtime yet. */
    r->farm_tiles=(PharaohFarmTileDrawContext){
        .surface=pharaoh_mission_scene_surface(r->scene),.draw=&r->image_draw,
        .meadow_farm_image_first=(int32_t)groups[494].first_image,
        .tile_half_width=view->state->viewport->tile_half_width,
        .tile_half_height=view->state->viewport->tile_half_height,
        .tile_height=view->state->viewport->tile_height,.user_data=r,
        .has_water_access=top_farm_has_water_access,
        .sprites=saved->destinations[14],
        .floodplain_farm_image_first=(int32_t)groups[306].first_image,
        .laborer_work_image_first=(int32_t)groups[157].first_image,
        .laborer_grown_image_first=(int32_t)groups[158].first_image,
        .laborer_harvest_image_first=(int32_t)groups[159].first_image,
        .farm_max_progress=2000,
        .flood_state=(int32_t)pharaoh_mission_scene_flood_state(r->scene),
        .game_day=(int32_t)r->farm_game_day,.game_tick=r->farm_game_tick,
        .locusts_countdown=saved->destinations[40]!=NULL?
            *(const int32_t *)saved->destinations[40]:0,
        .reed_gatherer_image_first=(int32_t)groups[293].first_image,
        .cattle_ranch_image_first=(int32_t)groups[374].first_image,
        .groups=groups,
        .is_on_floodplain=farm_is_on_floodplain,
        .is_near_water=top_farm_near_water};
}

static void create_city_hosts(PharaohWindowsMissionRuntime *r)
{
    const PharaohCityViewContext *const view=pharaoh_mission_scene_view(r->scene);
    char flag[8];
    const DWORD n=GetEnvironmentVariableA("LOSTTOMB_SIMULATION",flag,sizeof flag);
    r->simulation_checked=1;
    r->simulation_enabled=(uint8_t)!(n>0&&n<sizeof flag&&flag[0]=='0');
    r->simulation=pharaoh_windows_simulation_create(r->host,r->scene);
    pharaoh_windows_simulation_bind_autosave(r->simulation,runtime_autosave,r);
    if(r->simulation!=NULL)
    {
        (void)pharaoh_windows_simulation_bind_messages(r->simulation,&r->host->media_root,&r->host->directory_reset,
            &r->renderer.text);
        bind_farm_tiles(r);
        pharaoh_windows_simulation_bind_farm_draw(r->simulation,&r->farm_tiles);
        {
            const PharaohWindowsCityConstructionCells cells={.tool=&r->construction_tool,
                .place_ok=&r->construction_place_ok,.anchor_tile=&r->anchor_tile,
                .anchor_x=&r->anchor_x,.anchor_y=&r->anchor_y,
                .map_x=&r->mouse_tile_x,.map_y=&r->mouse_tile_y,
                .selection_locked=&r->selection_locked,
                .drag_started=&r->construction_drag_started,
                .start_x=&r->construction_start_x,.end_x=&r->construction_end_x,
                .start_y=&r->construction_start_y,.end_y=&r->construction_end_y,
                .ferry_state=&r->ferry_state,.ferry_first_building=&r->ferry_first_building,
                .editor_active=view->event_54_suppress_flood,
                .current_window=r->window,.game_paused=&r->game_paused};
            r->construction=pharaoh_windows_city_construction_create(r->host,r->scene,
                r->simulation,&cells);
            pharaoh_windows_diagnostic_log(r->construction!=NULL?
                "LostTomb: city construction host bound\n":
                "LostTomb: city construction host unavailable (no message channel)\n");
            const PharaohWindowsUnitSelectionCells units=
                pharaoh_windows_city_construction_unit_selection(r->construction);
            pharaoh_windows_simulation_bind_player_cells(r->simulation,&r->construction_tool,&units);
        }
    }
    r->advisors=pharaoh_windows_advisors_create(r->host,r->scene,r->simulation,r->window);
    pharaoh_windows_city_construction_bind_popup(r->construction,
        pharaoh_windows_advisors_popup(r->advisors));
    pharaoh_windows_advisors_bind_runtime_cells(r->advisors,r->animation_frames.update_due,
        &r->image_draw_state,&r->image_clip);
    r->simulation_ticks_per_frame=0;
    if(GetEnvironmentVariableA("LOSTTOMB_SIMULATION_TICKS_PER_FRAME",flag,sizeof flag)>0) {
        const long ticks=strtol(flag,NULL,10);
        if(ticks>0&&ticks<=10000) r->simulation_ticks_per_frame=(int32_t)ticks;
    }
}

/* 0x004D5C30 children: the player directory 0x005169C0, the mission save
   0x004D4E20, the profile path 0x00516A20 and its write 0x0041B8A0. */
static char *autosave_directory(void *user)
{
    PharaohWindowsMissionRuntime *const r=user;
    return pharaoh_player_directory_path(r->autosave_directory,r->host->settings.player_name);
}
static void autosave_write(void *user,const char *path)
{
    (void)pharaoh_windows_mission_runtime_save_file(user,path);
}
static uint32_t autosave_profile_path(void *user)
{
    PharaohWindowsMissionRuntime *const r=user;
    return (uint32_t)(uintptr_t)pharaoh_player_record_path(r->autosave_profile,
        r->host->settings.player_name);
}
static void autosave_save_profile(void *user,uint32_t path)
{
    PharaohWindowsMissionRuntime *const r=user;
    (void)path; /* the host's profile write recomputes the same path 0x00516A20 */
    pharaoh_windows_startup_host_save_profile(r->host);
}
/* Frame 0x004D6B60 runs the autosave dispatch 0x004D5C30 after each tick:
   the first tick of a mission writes autosave.sav, or autosave_replay.sav
   that the replay row 0x00418510 loads when 0x007027B4 is 1. */
static void mission_autosave(PharaohWindowsMissionRuntime *r)
{
    const PharaohSavedSceneStorage *const s=pharaoh_mission_scene_storage(r->scene);
    if(s==NULL||s->view.players==NULL||s->view.current_player==NULL||
       s->view.game_is_replay==NULL) return;
    PharaohScenarioPlayerRuntime *const p=&s->view.players[*s->view.current_player];
    const PharaohAutosaveDispatchState state={
        .event_54_suppress_flood=(const int32_t *)(const void *)
            &r->host->editor_flag_605a3c,                          /* 0x00605A3C */
        .current_player_save_state=(int32_t *)(void *)&p->city_state_word, /* 0x00EA5F8C */
        .save_state_blocker=&r->host->settings.autosave,           /* 0x00E38EEC */
        .replay_save_mode=s->view.game_is_replay,                  /* 0x007027B4 */
        .replay_save_path=r->host->replay_save_path!=NULL?r->host->replay_save_path:
            r->autosave_replay_path};                              /* 0x00700998 */
    const PharaohAutosaveDispatchOperations operations={r,autosave_directory,
        autosave_write,autosave_profile_path,autosave_save_profile};
    pharaoh_autosave_dispatch(&state,&operations);
}

/* With "Compliance Now Possible" chosen in the Popup Messages dialog (bit 3 of
   0x00E38EF0), the message policy 0x004E0F90 sends the request itself through
   0x0044C1A0, the dispatch the overseers use. */
static void bind_message_requests(PharaohWindowsMissionRuntime *r)
{
    enum { PopupComplianceOff = 8 };
    PharaohWindowsCityMessages *const messages=
        pharaoh_windows_simulation_city_messages(r->simulation);
    const PharaohRequestDispatchContext *requests;
    if(messages==NULL||(r->host->settings.message_filter&PopupComplianceOff)==0) return;
    requests=pharaoh_windows_advisors_request_dispatch(r->advisors);
    if(requests!=NULL) messages->policy.requests=requests;
}

/* Initialize the shared city owners on the first city frame, then run the
   simulation at the native game speed. LOSTTOMB_SIMULATION=0 disables it;
   LOSTTOMB_SIMULATION_TICKS_PER_FRAME forces ticks for diagnostics. */
static void run_simulation(PharaohWindowsMissionRuntime *r)
{
    char text[160]="";
    uint64_t unbound;
    if(!r->simulation_checked) create_city_hosts(r);
    if(r->custom_diagnostic_done==0) diagnostic_custom_map(r);
    if(r->simulation==NULL||r->simulation_enabled==0) return;
    const int32_t ticks=r->simulation_ticks_per_frame>0?r->simulation_ticks_per_frame:
        simulation_due(r);
    if(ticks==0) return;
    /* Native has one window id, E38DDA; the host mirrors it. A message the
       tick publishes (0x004E0CF0) opens window 5 in the host copy, so take
       that back, as the queue step below does. */
    r->host->current_window_id=*r->window;
    /* A tick that changes the window (a popup, the victory dialog or video)
       ends this frame's ticks, as one native tick per frame would. */
    for(int32_t i=0;i<ticks&&r->host->current_window_id==*r->window;++i) {
        bind_message_requests(r);
        pharaoh_windows_simulation_tick(r->simulation);
        mission_autosave(r);
    }
    if(r->host->current_window_id!=*r->window)*r->window=r->host->current_window_id;
    unbound=pharaoh_windows_simulation_unbound_tick_steps(r->simulation)^
        (pharaoh_windows_simulation_unbound_day_steps(r->simulation)<<1)^
        pharaoh_windows_simulation_unbound_callbacks(r->simulation);
    if(unbound!=r->simulation_reported) {
        r->simulation_reported=unbound;
        wsprintfA(text,"LostTomb simulation unbound: tick %08lx%08lx day %08lx%08lx callbacks %08lx\r\n",
            (unsigned long)(pharaoh_windows_simulation_unbound_tick_steps(r->simulation)>>32),
            (unsigned long)pharaoh_windows_simulation_unbound_tick_steps(r->simulation),
            (unsigned long)(pharaoh_windows_simulation_unbound_day_steps(r->simulation)>>32),
            (unsigned long)pharaoh_windows_simulation_unbound_day_steps(r->simulation),
            (unsigned long)pharaoh_windows_simulation_unbound_callbacks(r->simulation));
        pharaoh_windows_diagnostic_log(text);
    }
    {
        /* Optional diagnostic log: date after every tick plus the report above. */
        char path[MAX_PATH],line[96];
        const DWORD n=GetEnvironmentVariableA("LOSTTOMB_SIMULATION_LOG",path,sizeof path);
        if(n>0&&n<sizeof path) {
            int32_t date[4];
            HANDLE file=CreateFileA(path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,
                FILE_ATTRIBUTE_NORMAL,NULL);
            if(file!=INVALID_HANDLE_VALUE) {
                DWORD written;
                pharaoh_windows_simulation_date(r->simulation,date);
                wsprintfA(line,"tick %ld day %ld month %ld year %ld\r\n",(long)date[0],
                    (long)date[1],(long)date[2],(long)date[3]);
                (void)WriteFile(file,line,(DWORD)lstrlenA(line),&written,NULL);
                if(unbound==r->simulation_reported&&r->simulation_logged!=unbound) {
                    r->simulation_logged=unbound;
                    (void)WriteFile(file,text,(DWORD)lstrlenA(text),&written,NULL);
                }
                CloseHandle(file);
            }
        }
    }
}

/* 0x004DDDC0 for the windows that draw over the city (the message dialog's
   background case, and the editor sidebar). The renderer context is this
   runtime's, rebuilt by the city branch of the frame below; the dialog windows
   return before that, so they repaint from the context the last city frame
   left. Nothing is drawn until one city frame has built it. */
static void runtime_render_city(void *data)
{
    PharaohWindowsMissionRuntime *const r=data;
    if(r==NULL) return;
    (void)rebuild_image_pixels(r,0);
    if(!pharaoh_city_render_bound_for_current_mode(&r->city_render)) {
        if(r->render_city_reported==0) {
            r->render_city_reported=1;
            pharaoh_windows_diagnostic_log(
                "LostTomb: city repaint 0x004DDDC0 asked for before the city frame bound it\n");
        }
        return;
    }
    pharaoh_city_render_current_view(&r->city_render);
}

/* The city cells of the -debug keys of 0x004158D4. */
static void cheat_city_god_effect(void *data,int32_t god,int32_t unused,int32_t forced)
{
    (void)unused;
    (void)pharaoh_windows_simulation_god_effect(((PharaohWindowsMissionRuntime *)data)->simulation,
        god,forced);
}
static int cheat_city_hippo_stomp(void *data)
{
    PharaohWindowsMissionRuntime *const r=data;
    return pharaoh_windows_simulation_hippo_stomp(r->simulation,r->window,
        &r->mouse_tile_x,&r->mouse_tile_y);
}
static int cheat_city_ancient_astronauts(void *data)
{
    return pharaoh_windows_simulation_ancient_astronauts(
        ((PharaohWindowsMissionRuntime *)data)->simulation);
}
static int cheat_city_mock_attack(void *data,int which)
{
    return pharaoh_windows_simulation_mock_attack(
        ((PharaohWindowsMissionRuntime *)data)->simulation,which);
}
static void cheat_city_refresh_build_menu(void *data) /* 0x00404350, 0x004051A0 */
{
    PharaohBuildMenuContext *const menu=
        pharaoh_mission_scene_build_menu_live(((PharaohWindowsMissionRuntime *)data)->scene);
    pharaoh_build_menu_update(menu);
    pharaoh_sidebar_update_build_buttons(menu);
}

static void music_set_volume(void *data,int32_t volume) /* 0x0055F38D */
{
    PharaohWindowsStartupHost *const h=data;
    pharaoh_digital_sound_set_music_volume(&h->sound.state,volume,
        &h->sound.stream_operations);
}
static void music_play(void *data,const char *path,int32_t channel,int32_t loops) /* 0x0055F449 */
{
    PharaohWindowsStartupHost *const h=data;
    (void)pharaoh_digital_sound_stream_play(&h->sound.state,path,(uint32_t)channel,
        (uint32_t)loops,&h->sound.stream_operations);
}
static uint32_t music_milliseconds(void *data) /* timeGetTime */
{
    (void)data;
    return pharaoh_windows_time_ms();
}

/* Frame 0x004D6B60 from 0x004D6EE0: with at most 15 enemies and 4 boats
   out the battle music 0x00E92BF0 ends with a music fade, and when the
   music stream is idle and 0x00F55B94 blocks nothing the city window runs
   the music manager 0x00539820 at 0x004D6F26 for the mission 0x00E38EA8,
   the current player's population, the music switch 0x00E38E64 and the
   music volume 0x00E38EC8. A larger attack starts the battle track on the
   music stream once. The frame's tail then steps the music fade. */
static void mission_music_frame(PharaohWindowsMissionRuntime *r,uint8_t window)
{
    PharaohWindowsStartupHost *const h=r->host;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(r->scene);
    uint32_t *delay_ms=NULL;
    PharaohMusicManager *const music=pharaoh_windows_game_input_music(h->game_input,&delay_ms);
    _Static_assert(sizeof(PharaohScenarioPlayerRuntime)==sizeof(PharaohFramePlayerLive),
        "native player stride");
    if(music==NULL) return;
    const PharaohScenarioPlayerRuntime *const player=
        &saved->view.players[*saved->view.current_player];
    const PharaohFramePlayerLive *const frame_player=
        (const PharaohFramePlayerLive *)(const void *)player;
    if(frame_player->enemies<=15&&frame_player->boats_out<=4) {
        if(music->battle_active==1) {
            r->music_fade=1;
            music->battle_active=0;
        }
        if(pharaoh_digital_sound_stream_is_playing(&h->sound.state,0,
                &h->sound.stream_operations)==0&&r->special_music==0&&
                window==WindowCity) {
            PharaohMusicUpdateState update={.manager=music,
                .random=pharaoh_mission_scene_random(r->scene),
                .sound_ready=h->sound.ready,
                .window_active=h->settings.sound_music_enabled,
                .category_index=h->settings.mission_id,
                .population=player->population,
                .volume=h->settings.sound_music_volume,.delay_ms=delay_ms,
                .user_data=h,.set_volume=music_set_volume,.play_stream=music_play,
                .milliseconds=music_milliseconds};
            pharaoh_music_manager_update(&update);
        }
    } else if(h->sound.ready!=0&&music->battle_active==0&&
            h->settings.sound_music_enabled!=0) {
        (void)pharaoh_digital_sound_stream_play(&h->sound.state,
            "audio\\music\\battle.mp3",0,0,&h->sound.stream_operations); /* 0x005E1DE0 */
        music->battle_active=1;
    }
    if(r->music_fade!=0) {
        const PharaohSoundStreamFadeContext fade={&h->sound.state,
            &h->sound.stream_operations,&h->sound.ready,&r->music_fade,&r->speech_fade};
        pharaoh_sound_stream_fade_down(&fade,0);
    }
}

void pharaoh_windows_mission_runtime_bind_message_box(PharaohWindowsMissionRuntime *r,
    PharaohMessageBoxModalState *state,const PharaohMessageBoxModalOperations *operations)
{
    if(r!=NULL) pharaoh_windows_advisors_bind_message_box(r->advisors,state,operations);
}
void pharaoh_windows_mission_runtime_bind_message_video(PharaohWindowsMissionRuntime *r,
    PharaohSmackerWindowVideoState *video,const PharaohSmackerWindowVideoStopOperations *stop)
{
    if(r!=NULL) pharaoh_windows_advisors_bind_message_video(r->advisors,video,stop);
}
const int32_t *pharaoh_windows_mission_runtime_message_video(PharaohWindowsMissionRuntime *r)
{
    PharaohWindowsCityMessages *const m=r!=NULL&&r->simulation!=NULL?
        pharaoh_windows_simulation_city_messages(r->simulation):NULL;
    return m!=NULL?(const int32_t *)(const void *)&m->show_video:NULL;
}
int32_t pharaoh_windows_mission_runtime_message_video_input(PharaohWindowsMissionRuntime *r,
    int32_t mouse_x,int32_t mouse_y)
{
    return r!=NULL?pharaoh_windows_advisors_message_video_input(r->advisors,mouse_x,mouse_y):0;
}
int32_t pharaoh_windows_mission_runtime_game_frame(
    PharaohWindowsMissionRuntime *r,int32_t mouse_x,int32_t mouse_y,
    uint8_t left_down,uint8_t right_went_down)
{
    PharaohWindowsStartupHost *const h=r->host;
    const uint8_t entry_window=*r->window;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(r->scene);
    const PharaohCityViewContext *const view=pharaoh_mission_scene_view(r->scene);
    uint8_t *surface;
    int32_t pitch;
    r->diagnostic_frame_status=-1;
    if(r->io_failed || pharaoh_mission_scene_status(r->scene)<0) return 0;
    /* The camera bounds read the live 0x006FDC50 that Alt+D toggles. */
    pharaoh_mission_scene_city_view(r->scene)->debug_extra_camera_bounds_enabled=
        *pharaoh_mission_scene_extra_camera_bounds(r->scene);
    if(h->game_input==NULL) return 0;
    r->cheat_city=(PharaohWindowsCheatCity){.user_data=r,
        .allow_all=pharaoh_mission_scene_cheat_allow_all(r->scene),
        .god_effect=cheat_city_god_effect,.refresh_build_menu=cheat_city_refresh_build_menu,
        .hippo_stomp=cheat_city_hippo_stomp,.ancient_astronauts=cheat_city_ancient_astronauts,
        .mock_attack=cheat_city_mock_attack};
    pharaoh_windows_cheats_bind_city(&r->cheat_city);
    {
        const PharaohWindowsCityKeyCity keys={r->scene,r->simulation,r->advisors,
            r->window,&r->game_paused,r->construction,
            &r->selection_locked,&r->alternate_overlay};
        pharaoh_windows_city_keys_bind(h,&keys);
    }
    pharaoh_windows_advisors_bind_victory_cheated(r->advisors,&r->victory_cheated);
    /* Frame 0x004D6B60 updates the city sound records 0x0041D560 at 0x004D6CEB, then
       tries the random tile sound 0x0053ACF0 on the city window. */
    pharaoh_sound_city_play(pharaoh_mission_scene_sound_records(r->scene),
        (int32_t)h->game_input->mouse.current_time,
        (int32_t *)(void *)pharaoh_mission_scene_sound_tick(r->scene),&r->city_sound_id);
    mission_music_frame(r,entry_window);
    if(entry_window==WindowCity) pharaoh_windows_simulation_ambient_frame(r->simulation,&r->mouse_hit);
    pharaoh_windows_simulation_ambient_stream(r->simulation,entry_window,r->ambient_scores,
        &r->ambient_total);
    /* 0x0040F2C0 reads 0x00605A0C on every animated building. */
    r->animation_offset.cheat_allow_all=*r->cheat_city.allow_all;
    r->diagnostic_frame_status=-2;
    if(rebuild_image_pixels(r,1)==0) return 0;
    r->diagnostic_frame_status=-3;
    if(pharaoh_windows_startup_host_begin_game_frame(h,&surface,&pitch)==0) return 0;
    r->diagnostic_frame_status=-4;
    r->image_clip.clip_x_min=0;r->image_clip.clip_y_min=0;
    r->image_clip.clip_x_max=h->graphics.render_width;
    r->image_clip.clip_y_max=h->graphics.render_height;
    r->image_clip.window_width=h->graphics.render_width;
    r->image_draw=(PharaohImageDrawContext){
        .images=h->sprite_images,.image_pixels=r->image_pixels,
        .image_count=&r->image_pixel_count,.libraries=h->loaded_libraries->items,
        .state=&r->image_draw_state,.clip=&r->image_clip,
        .surface_pixels=surface,.pitch_bytes=pitch,.tint=&r->tint,
        .solid_color=h->text_input.drawing.color,.screen_width=&h->graphics.render_width,
        .screen_height=&h->graphics.render_height,
        .special_image=(const int32_t *)(const void *)&h->sprite_tags[0].image_index+
            (0x00f56db4u-0x00f55bb4u)/4u, /* the world map background 0x00F56DB4 */
        .pixel_mode=&h->sprite_pixels.pixel_mode,.window_id=r->window,
        .files=&r->files,.pixel_memory=&h->sprite_pixels,
        .external_pixels=&r->external_pixels,.bitmap_name_scratch=r->bitmap_name};
    h->game_image_draw=&r->image_draw;
    const PharaohCityMessageScenarioReset *const messages=pharaoh_mission_scene_messages(r->scene);
    const PharaohWindowsCityUiScene ui_scene={saved,view,
        pharaoh_mission_scene_build_menu(r->scene),pharaoh_mission_scene_current_overlay(r->scene),
        messages->messages_used,messages->count_problem,&r->tint,r->scene,&r->renderer.text,
        pharaoh_windows_simulation_minimap_dirty(r->simulation),
        &r->selected_walker_x,&r->selected_walker_y,&r->game_paused,
        &r->construction_royal_tomb};
    /* E92E0C is the actual shared timeGetTime sample already published by
     * the Native mouse-update binding, not a second render clock. The game
     * frame 0x004D6B60 updates the animation slots (0x0040F270) before it
     * dispatches any window, so the advisor pages and the world map see them. */
    pharaoh_animation_frame_state_update(&r->animation_frames,
        h->game_input->mouse.current_time);
    /* Native 4D71C0 draws the window 7 background on a redraw request. */
    const uint8_t redraw_at_entry=h->graphics.redraw_requested;
    /* The sidebar background in begin_frame is 4D71C0's city case; advisor-owned
       windows draw their own background instead (0x50/0x4F only cover part of the page). */
    if(pharaoh_windows_advisors_owns_window(entry_window)) h->graphics.redraw_requested=0;
    if(pharaoh_windows_city_ui_begin_frame(h,&r->image_draw,&ui_scene,
        r->window,r->image_group_first)==0) {
        pharaoh_windows_startup_host_end_game_frame(h);
        return 0;
    }
    pharaoh_windows_city_ui_bind_advisor_hook(h,pharaoh_windows_advisors_open,r->advisors);
    {
        int32_t *panel_x,*panel_y;
        pharaoh_windows_advisors_panel_cells(r->advisors,&panel_x,&panel_y);
        pharaoh_windows_city_ui_bind_info_dialogs(h,pharaoh_windows_advisors_popup(r->advisors),
            pharaoh_windows_advisors_dialog_close(r->advisors),
            pharaoh_windows_simulation_message_queue(r->simulation),panel_x,panel_y);
    }
    if(h->editor_flag_605a3c==1) {
        pharaoh_windows_city_ui_bind_editor_route(h,pharaoh_windows_advisors_editor_route(r->advisors));
        pharaoh_windows_city_ui_bind_editor_popup(h,pharaoh_windows_advisors_editor_popup,r->advisors);
        pharaoh_windows_advisors_bind_empire_load(r->advisors,
            pharaoh_windows_custom_scenario_empire_load_slot,r->custom);
        pharaoh_windows_city_ui_bind_empire_load(h,pharaoh_windows_custom_scenario_empire_load_slot,r->custom);
    }
    pharaoh_windows_city_ui_bind_city_render(h,runtime_render_city,r);
    {
        /* File row 0 (0x004023A0) clears these scene cells and reads 0x007027B4. */
        PharaohWindowsMenuRestartCells *const cells=pharaoh_windows_city_ui_restart_cells(h);
        if(cells!=NULL) {
            cells->sweep_countdown=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_SWEEP_COUNTDOWN,4);
            cells->frog_plague_countdown=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_SOUND_COUNTDOWN_SECOND,4);
            cells->pyramid_countdown=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_PYRAMID_COUNTDOWN,4);
            cells->hail_countdown=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_SOUND_COUNTDOWN_THIRD,4);
            cells->construction_tool=&r->construction_tool;
            cells->city_overlay=pharaoh_mission_scene_current_overlay(r->scene);
            cells->previous_city_overlay=pharaoh_mission_scene_previous_overlay(r->scene);
            cells->entry_mode=saved->view.game_is_replay;
            cells->mission_records=(PharaohMissionRecordsState *)(void *)&saved->mission_records;
        }
    }
    if(pharaoh_windows_advisors_owns_window(entry_window)) {
        /* Native window 7 and its labor priority popup 0x2A: advisor background, foreground and input only. */
        h->graphics.redraw_requested=redraw_at_entry;
        const PharaohGameTickGateOperations clock={r,navigation_clock};
        const PharaohCameraScrollInput scroll={&mouse_x,&mouse_y,&h->graphics.render_width,
            &h->graphics.render_height,&h->city_scroll_requested,&h->key_scroll_west,
            &h->key_scroll_east,&h->key_scroll_north,&h->key_scroll_south,
            &r->navigation_tick,&h->settings.scroll_speed,&clock};
        const int32_t drawn=pharaoh_windows_advisors_frame(r->advisors,mouse_x,mouse_y,&scroll);
        pharaoh_windows_startup_host_end_game_frame(h);
        r->diagnostic_frame_status=drawn?1:-11;
        return drawn;
    }
    /* Window 0x55, the cheat prompt: no background (0x004D71C0 default), the
       prompt 0x0041D210 and its input 0x0041D310 over the frozen city. */
    if(entry_window==WindowCheatInput) {
        const int32_t player=*saved->view.current_player;
        PharaohScenarioPlayerRuntime *const record=saved->view.players!=NULL&&player>=0&&
            player<PHARAOH_SAVED_PLAYER_RECORDS?&saved->view.players[player]:NULL;
        PharaohWindowsSimulationNewGameCells game_cells={0};
        pharaoh_windows_simulation_new_game_cells(r->simulation,&game_cells);
        PharaohCheatEventOperations events;
        const int events_bound=pharaoh_windows_simulation_cheat_operations(r->simulation,&events);
        const PharaohWindowsCheatCells cells={
            .text=pharaoh_windows_custom_scenario_cheat_text(r->custom),
            .force_win=game_cells.force_win,
            .victory_cheated=&r->victory_cheated,
            .treasury=record!=NULL?&record->treasury:NULL,
            .player_value=record!=NULL?&record->city_score_base:NULL,
            .warnings=pharaoh_windows_simulation_city_warnings(r->simulation),
            .events=events_bound?&events:NULL};
        const int32_t drawn=pharaoh_windows_cheats_frame(h,r->window,&cells);
        pharaoh_windows_startup_host_end_game_frame(h);
        r->diagnostic_frame_status=drawn?1:-12;
        return drawn;
    }
    /* Window 0x11, the message list: 0x004E1870 on a redraw, 0x004E1A50 and
       0x004E1E10 over the frozen city. */
    if(entry_window==WindowMessageList&&pharaoh_windows_message_list_frame(h,r->scene,
           r->simulation,r->window,redraw_at_entry)) {
        pharaoh_windows_startup_host_end_game_frame(h);
        r->diagnostic_frame_status=1;
        return 1;
    }
    /* 0x004D8310 cases 0x56/0x0b/0x0c: the option windows opened from the
       Options menu rows. They run their own input over the frozen city. */
    if(pharaoh_windows_city_ui_options_input(h,mouse_x,mouse_y)||
       pharaoh_windows_city_ui_editor_window_input(h)) {
        pharaoh_windows_city_ui_draw_foreground(h);
        pharaoh_windows_startup_host_end_game_frame(h);
        r->diagnostic_frame_status=1;
        return 1;
    }
    if(entry_window==WindowCityOverlayMenu)
        (void)pharaoh_windows_city_ui_overlay_menu_input(h,mouse_x,mouse_y);
    if(entry_window==WindowBuildingInfo) {
        if(!pharaoh_windows_city_ui_empty_info_input(h)) {
            r->diagnostic_frame_status=-7;pharaoh_windows_startup_host_end_game_frame(h);return 0;
        }
    }
    /* 0x004D8310 cases 0x1E/0x49/0x1F/0x20, the unit command windows: the map
       select 0x00405F80, the minimap 0x00406190/0x004061E0 while the sidebar is
       expanded, the camera scroll 0x004CF660/0x004DDDE0; a right click returns
       to the city (the transport/warship command clears its active cell) and
       clears the warnings 0x004E2AB0, a left press runs the target owner. */
    if(entry_window==WindowLegionCommand||entry_window==WindowFortLegionCommand||
       entry_window==WindowTransportCommand||entry_window==WindowWarshipCommand) {
        PharaohCityViewState rendered=*view->state;
        int32_t rendered_camera_x=(int32_t)r->ground_scan.camera_column;
        int32_t rendered_camera_y=(int32_t)r->ground_scan.camera_row;
        rendered.camera_x=&rendered_camera_x;rendered.camera_y=&rendered_camera_y;
        PharaohMapSurfaceContext *const map_surface=pharaoh_mission_scene_surface(r->scene);
        PharaohPyramidPreviewContext preview={.surface=map_surface,
            .tool=pharaoh_mission_scene_pyramid_size_selector(r->scene),
            .selected_tile=map_surface->current_tile,.anchor_tile=(uint32_t *)(void *)&r->anchor_tile,
            .anchor_x=&r->anchor_x,.anchor_y=&r->anchor_y};
        pharaoh_pyramid_preview_bind_tables(&preview);
        const PharaohCityMapInputContext select={&rendered,view->projection,&r->mouse_hit,
            &mouse_x,&mouse_y,&r->mouse_tile_x,&r->mouse_tile_y,&r->selection_locked,
            &r->construction_tool,&preview};
        pharaoh_city_view_mouse_select(&select);
        if(!pharaoh_windows_city_ui_minimap_input(h,mouse_x,mouse_y,left_down,right_went_down)) {
            const PharaohGameTickGateOperations clock={r,navigation_clock};
            const PharaohCameraScrollInput scroll={&mouse_x,&mouse_y,&h->graphics.render_width,
                &h->graphics.render_height,&h->city_scroll_requested,&h->key_scroll_west,
                &h->key_scroll_east,&h->key_scroll_north,&h->key_scroll_south,
                &r->navigation_tick,&h->settings.scroll_speed,&clock};
            PharaohCameraScrollContext camera;
            pharaoh_mission_scene_bind_camera(r->scene,&camera);
            pharaoh_camera_scroll_apply(&camera,pharaoh_camera_scroll_direction(&scroll));
            if(h->game_input->mouse.right_button_released) { /* E38DF8 */
                const PharaohWindowsUnitSelectionCells units=
                    pharaoh_windows_city_construction_unit_selection(r->construction);
                *r->window=WindowCity;
                if(entry_window==WindowTransportCommand&&units.transport_active!=NULL)
                    *units.transport_active=0; /* D05708 */
                if(entry_window==WindowWarshipCommand&&units.warship_active!=NULL)
                    *units.warship_active=0; /* D0570C */
                pharaoh_windows_city_ui_clear_warnings(h);
                h->graphics.redraw_requested=1;
            } else {
                pharaoh_city_view_mouse_select(&select);
                if(h->game_input->mouse.left_button_pressed) /* E38E03 */
                    pharaoh_windows_city_keys_unit_target(h,entry_window,&r->mouse_tile_x,
                        &r->mouse_tile_y);
            }
        }
    }
    /* Native city branch orders camera scrolling before sidebar navigation.
       Full menu/construction dispatch is a separate pending owner. */
    if(entry_window==WindowCity || entry_window==WindowCitySidebarSlide || entry_window==WindowCityBuildMenu) {
        run_simulation(r);
    }
    if(entry_window==WindowCity || entry_window==WindowCitySidebarSlide || entry_window==WindowCityTopMenu || entry_window==WindowCityBuildMenu) {
        const PharaohGameTickGateOperations clock={r,navigation_clock};
        const PharaohCameraScrollInput scroll={&mouse_x,&mouse_y,&h->graphics.render_width,
            &h->graphics.render_height,&h->city_scroll_requested,&h->key_scroll_west,
            &h->key_scroll_east,&h->key_scroll_north,&h->key_scroll_south,
            &r->navigation_tick,&h->settings.scroll_speed,&clock};
        PharaohCameraScrollContext camera;
        pharaoh_mission_scene_bind_camera(r->scene,&camera);
        /* Map owners for the dispatcher: this frame's last-rendered view (camera
           from the ground scan), the pyramid preview, and the map input that
           borrows them. They persist in r; each frame overwrites them before use. */
        {
            PharaohMapSurfaceContext *const map_surface=pharaoh_mission_scene_surface(r->scene);
            r->map_rendered=*view->state;
            r->map_rendered_camera_x=(int32_t)r->ground_scan.camera_column;
            r->map_rendered_camera_y=(int32_t)r->ground_scan.camera_row;
            r->map_rendered.camera_x=&r->map_rendered_camera_x;r->map_rendered.camera_y=&r->map_rendered_camera_y;
            r->map_preview=(PharaohPyramidPreviewContext){.surface=map_surface,
                .tool=pharaoh_mission_scene_pyramid_size_selector(r->scene),
                .selected_tile=map_surface->current_tile,.anchor_tile=(uint32_t *)(void *)&r->anchor_tile,
                .anchor_x=&r->anchor_x,.anchor_y=&r->anchor_y};
            pharaoh_pyramid_preview_bind_tables(&r->map_preview);
            r->map_input=(PharaohCityMapInputContext){&r->map_rendered,view->projection,&r->mouse_hit,
                &mouse_x,&mouse_y,&r->mouse_tile_x,&r->mouse_tile_y,&r->selection_locked,
                &r->construction_tool,&r->map_preview};
        }
        /* Native 4D8310 for windows 1,3,6. It is skipped (returns 0) while the
           host lacks a real owner for any dispatcher member. */
        const int city_input=entry_window==WindowCity||entry_window==WindowCityTopMenu||
            entry_window==WindowCityBuildMenu;
        /* The bulldozer may open the demolition question (window 0x3F). */
        if(city_input) pharaoh_windows_advisors_arm_popup(r->advisors);
        const int32_t dispatched=city_input?
            pharaoh_windows_city_ui_ingame_dispatch(h,mouse_x,mouse_y,&scroll,&camera,
                &r->map_input,&r->construction_place_ok,r->simulation,r->construction):0;
        if(city_input) pharaoh_windows_advisors_show_popup(r->advisors);
        if(entry_window==WindowCitySidebarSlide)
            pharaoh_windows_city_ui_sidebar_slide_input(h,mouse_x,mouse_y,&scroll,&camera);
        else if(entry_window==WindowCity&&dispatched==0)
            pharaoh_camera_scroll_apply(&camera,pharaoh_camera_scroll_direction(&scroll));
        const int32_t navigation=entry_window==WindowCity?
            (dispatched!=0||pharaoh_windows_city_ui_navigation(h,mouse_x,mouse_y,left_down,right_went_down)!=0):1;
        if(!navigation&&r->construction_tool==0) {
            /*430790 uses last-rendered70E474/478, not the independently
             * scrollable camera70E3D4/3D8. This is a scalar view descriptor. */
            PharaohCityViewState rendered=*view->state;
            int32_t rendered_camera_x=(int32_t)r->ground_scan.camera_column;
            int32_t rendered_camera_y=(int32_t)r->ground_scan.camera_row;
            rendered.camera_x=&rendered_camera_x;rendered.camera_y=&rendered_camera_y;
            PharaohMapSurfaceContext *const map_surface=pharaoh_mission_scene_surface(r->scene);
            PharaohPyramidPreviewContext preview={.surface=map_surface,
                .tool=pharaoh_mission_scene_pyramid_size_selector(r->scene),
                .selected_tile=map_surface->current_tile,.anchor_tile=(uint32_t *)(void *)&r->anchor_tile,
                .anchor_x=&r->anchor_x,.anchor_y=&r->anchor_y};
            pharaoh_pyramid_preview_bind_tables(&preview);
            const PharaohCityMapInputContext select={&rendered,view->projection,&r->mouse_hit,
                &mouse_x,&mouse_y,&r->mouse_tile_x,&r->mouse_tile_y,&r->selection_locked,&r->construction_tool,&preview};
            pharaoh_city_view_mouse_select(&select);r->construction_place_ok=0;
            if(*map_surface->current_tile!=0&&h->game_input->mouse.right_button_released&&
               !h->game_input->mouse.left_button_pressed&&!h->game_input->mouse.left_button_down&&
               !h->game_input->mouse.left_button_released) {
                const PharaohConstructionInputContext cancel={.current_window=r->window,
                    .redraw=&h->graphics.redraw_requested,.tool=&r->construction_tool,
                    .drag_started=&r->construction_drag_started,.start_x=&r->construction_start_x,
                    .end_x=&r->construction_end_x,.start_y=&r->construction_start_y,.end_y=&r->construction_end_y,
                    .ferry_state=&r->ferry_state,.ferry_first_building=&r->ferry_first_building,
                    .buildings=saved->view.buildings};
                if(pharaoh_construction_cancel_live(&cancel)==0&&
                   pharaoh_windows_city_ui_open_empty_terrain(h,r->scene,r->simulation,
                       r->construction,&r->mouse_tile_x,&r->mouse_tile_y)<0) {
                    OutputDebugStringA("LostTomb: selected information tile needs unbound providers\n");
                    r->diagnostic_frame_status=-9;pharaoh_windows_startup_host_end_game_frame(h);return 0;
                }
            }
        }
    }
    memset(&r->ground_operations,0,sizeof(r->ground_operations));
    pharaoh_city_ground_bind_sprite_draw(&r->ground_operations,&r->image_draw);
    /* The overlay ground cases of 0x004316F0 over the overlay tile context. */
    r->ground_operations.user_data=r;
    r->ground_operations.draw_overlay_27=overlay_ground_desirability;
    r->ground_operations.draw_overlay_28=overlay_ground_fertility;
    r->ground_operations.draw_resource_overlay=overlay_ground_goods;
    r->ground_operations.draw_overlay_45=overlay_ground_water;
    r->ground_operations.draw_overlay_51=overlay_ground_irrigation;
    r->ground_operations.draw_building_overlay=overlay_ground_problems;
    /* Native globals F56BD4/F56BDC/F56D24/F57224/F572EC are the live
     * first-image members of groups 516/517/558/718/743 (image-field base
     * F55BB4): a library reloaded after this bind moves them. */
    const PharaohSpriteGroupRecord *const groups=
        (const PharaohSpriteGroupRecord *)(const void *)h->sprite_tags;
    r->marked_tile=UINT32_C(0xffffffff);
    r->ground=(PharaohCityGroundContext){
        .scan=&r->ground_scan,.cells=(const uint32_t *)(const void *)view->projection->cells,
        .neighbor_cells=(const uint32_t *)(const void *)view->projection->cells,
        .building_ids=saved->view.building_ids,.walker_ids=saved->view.walker_ids,
        .images=saved->view.images,.terrain=saved->view.terrain,
        .footprints=saved->view.properties,.property_flags=saved->view.edges,
        .buildings=saved->view.buildings,.walkers=saved->view.walkers,
        .current_image=&h->bitmap_current_glyph,.ambient_scores=r->ambient_scores,
        .ambient_total=&r->ambient_total,.tint=&r->tint,.marked_tile=&r->marked_tile,
        .advance_animation=&r->advance_animation,.debug_invalid=&r->debug_invalid,
        .overlay=(const uint32_t *)(const void *)pharaoh_mission_scene_current_overlay(r->scene),
        .marked_x=&r->marked_x,.marked_y=&r->marked_y,
        .alternate_overlay=&r->alternate_overlay,
        .water_image=&groups[516].first_image,.water_variant_a=&groups[558].first_image,
        .water_variant_b=&groups[718].first_image,.cleared_image=&groups[517].first_image,
        .royal_tomb_image=&groups[743].first_image,
        .sweep_countdown=saved->destinations[131],.sweep_start=saved->destinations[107],
        .building_sound_ids=r->building_sound_ids,.sound_suppressed=&r->sound_suppressed,
        /* The ground draw marks the same records 0x00702900 the mission set up. */
        .sound_views=(PharaohCitySoundViewRecord *)(void *)pharaoh_mission_scene_sound_records(r->scene),
        .operations=&r->ground_operations};
    {
        r->building_animations=(PharaohBuildingAnimationContext){&r->image_draw,groups,saved->view.walkers};
        r->building_stock=(PharaohBuildingStockDrawContext){saved->view.buildings,groups,
            &r->image_draw,(const uint32_t *)(const void *)saved->view.city_orientation};
        r->monument_spot_draw=(PharaohMonumentSpotDrawContext){
            .scripts=pharaoh_monument_animation_scripts,
            .groups=groups,.images=h->sprite_images,
            .image_record_count=r->image_pixel_count,
            .map_orientation=*saved->view.city_orientation};
        r->monument_spot_operations=(PharaohMonumentSpotDrawOperations){r,top_draw_image};
        r->monument_spots=(PharaohMonumentSpotGroupDrawContext){
            .draw=&r->monument_spot_draw,.sphinx=saved->monument_data.sphinx,
            .sun_temple=saved->monument_data.sun_temple,
            .library=saved->monument_data.library,.abu_simbel=saved->monument_data.abu_simbel,
            .caesareum=saved->monument_data.caesareum,
            .lighthouse=saved->monument_data.lighthouse,
            .royal_tomb=saved->monument_data.royal_tomb,
            .buildings=saved->view.buildings,
            .royal_tomb_spot_table=top_royal_tomb_table,
            .operations=&r->monument_spot_operations,
            .library_position_variant=(int32_t *)(void *)&saved->monument_data.library_position_variant};
        r->sun_temple=(PharaohSunTempleDrawContext){saved->view.buildings,
            (int32_t)groups[568].first_image,r,top_draw_image};
        r->obelisk=(PharaohObeliskDrawContext){
            .buildings=saved->view.buildings,.spot_draw=&r->monument_spot_draw,
            .small_spots=saved->monument_data.small_obelisk,
            .large_spots=saved->monument_data.large_obelisk,
            .operations=&r->monument_spot_operations,
            .ground_image_first=(int32_t)groups[568].first_image};
        r->abu_simbel=(PharaohAbuSimbelDrawContext){
            .buildings=saved->view.buildings,.map_orientation=*saved->view.city_orientation,
            .part_a_image_first=(int32_t)groups[826].first_image,
            .part_b_image_first=(int32_t)groups[827].first_image,
            .user_data=r,.draw_image=top_draw_image};
        r->granary_draw=(PharaohGranaryDrawContext){
            .buildings=saved->view.buildings,.edge_flags=saved->view.edges, /* 0x00B67D1C */
            .food_count=pharaoh_mission_scene_food_count(r->scene),
            .food_list=pharaoh_mission_scene_food_ids(r->scene),
            .food_pile_image=(const int32_t *)(const void *)&groups[283].first_image,
            .user_data=r,.determine_available_foods=top_determine_foods,
            .draw_image=top_draw_image};
        r->temple_annex=(PharaohTempleAnnexDrawContext){
            .buildings=saved->view.buildings,
            .parts=(const PharaohTempleAnnexPart *)(const void *)
                pharaoh_temple_image_tables.gate_parts,
            .orientation_parts=(const int32_t *)(const void *)
                &pharaoh_temple_image_tables.gate_order[0][0],
            .god_image_groups=(const int32_t *)(const void *)
                pharaoh_temple_image_tables.gate_gods,
            .groups=groups,.draw=&r->image_draw,
            .map_orientation=*saved->view.city_orientation,
            .statue_image_first=(int32_t)groups[489].first_image,
            .tint=&r->tint,.user_data=r,
            .god_with_status=top_god_with_status,.project_tile=top_project_tile};
        pharaoh_pyramid_coordinate_tables_init(&r->pyramid_coordinate_storage,
            &pharaoh_pyramid_image_initial_data);
        r->pyramid_walker=(PharaohPyramidWalkerDrawContext){
            .walkers=saved->view.walkers,.buildings=saved->view.buildings,
            .view=view->state,.projection=view->projection,.bounds=view->map_bounds,
            .tables=&r->pyramid_coordinate_storage.tables,
            .pyramid_style=(const uint32_t *)(const void *)
                pharaoh_mission_scene_pyramid_style(r->scene),
            .anchor_orientation=(const uint32_t *)(const void *)
                saved->view.city_orientation};
        r->walker_overlay=(PharaohWalkerOverlayContext){
            .overlay=pharaoh_mission_scene_current_overlay(r->scene),.current_player=saved->view.current_player,
            .walkers=saved->view.walkers,.buildings=saved->view.buildings,
            .players=saved->view.players};
        r->walker_operations=(PharaohWalkerDrawOperations){
            .user_data=r,.pyramid_walker_offset=top_pyramid_walker_offset,
            .draw_number=top_walker_number};
        r->walker_draw=(PharaohWalkerDrawContext){
            .walkers=saved->view.walkers,
            .formations=(const PharaohFormationDrawRecord *)saved->destinations[24],
            .groups=groups,.draw=&r->image_draw,.overlay=&r->walker_overlay,
            .orientation=(const uint32_t *)(const void *)saved->view.city_orientation,
            .tile_half_width=&view->state->viewport->tile_half_width,
            .tile_half_height=&view->state->viewport->tile_half_height,
            .selected_x=&r->selected_walker_x,.selected_y=&r->selected_walker_y,
            .skip_draw=&r->skip_walker_draw,
            .image_direction=&r->walker_image_direction,
            .operations=&r->walker_operations};
        r->pyramid_draw=(PharaohPyramidDrawContext){
            .buildings=saved->view.buildings,.building_ids=saved->view.building_ids,
            .walker_ids=saved->view.walker_ids,.random=saved->view.random,
            .groups=groups,.draw=&r->image_draw,.walker=&r->walker_draw,
            .layout=&pharaoh_pyramid_image_initial_data,
            .style=(const uint32_t *)(const void *)
                pharaoh_mission_scene_pyramid_style(r->scene),
            .orientation=(const uint32_t *)(const void *)saved->view.city_orientation,
            .tile_half_width=&view->state->viewport->tile_half_width,
            .tile_half_height=&view->state->viewport->tile_half_height};
        r->animation_offset=(PharaohBuildingAnimationOffsetContext){
            .building_ids=saved->view.building_ids,.sprites=saved->destinations[14],
            .buildings=saved->view.buildings,.models=h->building_models,
            .images=h->sprite_images,.image_count=r->image_pixel_count,
            .animation_should_advance=r->animation_frames.update_due,.cheat_allow_all=0,
            .user_data=r,.is_floodplain_farm=animation_is_floodplain_farm,
            .houses_water_in_radius=top_houses_water,.is_palace=top_is_palace,
            .main_building=top_main_building};
        bind_farm_tiles(r);
        memset(&r->top_operations,0,sizeof(r->top_operations));
        r->top_operations.user_data=r;
        r->top_operations.draw_pyramid=top_draw_pyramid;
        r->top_operations.is_farm=top_is_farm;
        r->top_operations.draw_farm=top_draw_farm;
        r->top_operations.draw_0041fff0=top_sphinx_spots;
        r->top_operations.draw_abu_simbel=top_abu_simbel_built;
        r->top_operations.draw_004e5e90=top_obelisk;
        r->top_operations.draw_00542e10=top_sun_temple_blocks;
        r->top_operations.draw_00420050=top_sun_temple_spots;
        r->top_operations.draw_004206f0=top_library_spots;
        r->top_operations.draw_00420a30=top_abu_simbel_spots;
        r->top_operations.draw_00420d60=top_caesareum_spots;
        r->top_operations.draw_00421060=top_lighthouse_spots;
        r->top_operations.draw_00421920=top_royal_tomb_spots;
        r->top_operations.draw_walker=top_draw_walker;
        r->top_operations.draw_granary_stores=top_granary_stores;
        r->top_operations.draw_004c0160=top_temple_annex;
        r->top_operations.animation_offset=top_animation_offset;
        r->top_operations.is_floodplain_farm=top_is_floodplain_farm;
        r->top_operations.draw_building_details=top_building_stock;
        r->top=(PharaohCityTopContext){.ground=&r->ground,.draw=&r->image_draw,
            .animations=&r->building_animations,.sprites=saved->destinations[14],
            .orientation=(const uint32_t *)(const void *)saved->view.city_orientation,
            .pass_sequence=&r->top_pass_sequence,.operations=&r->top_operations};
        r->high_walker_operations=(PharaohCityObjectLayerOperations){
            .user_data=r,.draw_walker=top_draw_walker,.draw_grid_value=draw_city_grid_value};
        r->high_walkers=(PharaohCityObjectLayerContext){
            .ground=&r->ground,.cycle_enabled=&r->walker_layer_cycle_enabled,
            .cycle_counter=&r->walker_layer_cycle_counter,
            .debug_grid_a=&r->debug_building_info,.debug_grid_b=&r->debug_evolve_info,
            .debug_grid_c=&r->debug_walker_info,
            .operations=&r->high_walker_operations};
        r->building_ghost=(PharaohCityBuildingGhostContext){
            .tool=&r->construction_tool,.native_605994=&r->construction_place_ok,
            .native_e38dcc=(const int32_t *)(const void *)&h->city_scroll_requested,
            .editor=view->event_54_suppress_flood,.placement_byte=&r->selection_locked,
            .special_tool=&r->construction_royal_tomb,.selected_tile=&r->anchor_tile,
            .tile_x=&r->anchor_x,.tile_y=&r->anchor_y};
        pharaoh_mission_scene_bind_debug_grid_values(r->scene,&r->debug_grids);
        r->debug_grid_draw=(PharaohCityDebugGridDrawContext){
            .tile=&r->ground_scan.tile,.mode=&h->settings.debug_grid_overlay,
            .grids=&r->debug_grids,.buildings=saved->view.buildings,
            .walkers=saved->view.walkers,
            .font=pharaoh_windows_startup_host_native_font(h,634),
            .text=&h->text_input.drawing,.number_text=h->bitmap_text_buffers,
            .font_id=(const int32_t *)(const void *)&h->sprite_tags[634].image_index,
            .suffix=" "}; /* Native57C048 */
        const int debug_active=r->debug_building_info||r->debug_evolve_info||r->debug_walker_info;
        /* The construction host binds the ghost of its bound tools. Any other
           tool still renders the city, without the ghost. */
        r->ghost_skipped=r->construction_tool!=0&&
            (pharaoh_windows_city_construction_bind_ghost(r->construction,&r->building_ghost,
                &r->image_draw)==0||
             pharaoh_city_building_ghost_support(&r->building_ghost).status!=
                PHARAOH_BUILDING_GHOST_READY);
        if(r->ghost_skipped&&r->ghost_skip_reported==0) {
            r->ghost_skip_reported=1;
            pharaoh_windows_diagnostic_log("LostTomb: building ghost skipped while a construction tool is selected (ghost owners unbound)\n");
        }
        if((!r->ghost_skipped&&
           pharaoh_city_building_ghost_support(&r->building_ghost).status!=PHARAOH_BUILDING_GHOST_READY)||
           (debug_active&&!pharaoh_city_debug_grid_bound_for_current_mode(&r->debug_grid_draw))) {
            r->diagnostic_frame_status=-5;
            pharaoh_windows_startup_host_end_game_frame(h);
            return 0;
        }
        r->city_render_live=(PharaohCityRenderLiveBindings){
            .camera_x=&r->ground_scan.camera_column,.camera_y=&r->ground_scan.camera_row,
            .grid_origin=&r->ground_scan.reserved_44,
            .clip_left=&r->image_clip.clip_x_min,.clip_right=&r->image_clip.clip_x_max,
            .clip_top=&r->image_clip.clip_y_min,.clip_bottom=&r->image_clip.clip_y_max,
            .last_animation_tick=&r->last_animation_tick,.advance_animation=&r->advance_animation,
            .highlight_countdown=&r->highlight_countdown,.scan=&r->ground_scan};
        memset(&r->city_render_operations,0,sizeof(r->city_render_operations));
        pharaoh_city_render_bind_ground(&r->city_render_operations,&r->ground);
        pharaoh_city_render_bind_top(&r->city_render_operations,&r->top);
        r->overlay_tile_operations=(PharaohOverlayTileOperations){.user_data=r,
            .draw_image=overlay_draw_image,.draw_top=overlay_draw_top,
            .shows_building=overlay_shows_building,.tile_to_pixel=top_project_tile,
            .is_farm=top_is_farm,.storage_amount=overlay_storage_amount,
            .draw_storage_goods=top_granary_stores,.draw_farm_crops=top_draw_farm,
            .has_special_service=overlay_special_service,
            .resource_is_permitted=overlay_resource_permitted,
            .is_floodplain_farm=overlay_floodplain_farm,.update_evolve_text=overlay_evolve_text,
            .wharf_needs_boat=overlay_boat_needed};
        r->overlay_tiles=(PharaohOverlayTileContext){.scan=&r->ground_scan,
            .terrain=saved->view.terrain,.images=saved->view.images,
            .footprints=saved->view.properties,.building_ids=saved->view.building_ids,
            .edges=saved->view.edges,.random=saved->view.random,
            .desirability=(const int8_t *)pharaoh_saved_scene_native_address(saved,0x00AC2D4Cu,1),
            .buildings=(uint8_t *)(void *)saved->view.buildings,
            /* 0x00BCD600 is eight bytes into the walker records. */
            .walkers=(const uint8_t *)(const void *)saved->view.walkers+8,
            .model_workers=(const uint8_t *)(const void *)&h->building_models[0].laborers,
            .image_groups=(const int32_t (*)[2])(const void *)h->sprite_tags, /* 0x00F55BB0 */
            .size_offsets={pharaoh_overlay_tile_offsets,pharaoh_overlay_tile_offsets+4,
                pharaoh_overlay_tile_offsets+13,pharaoh_overlay_tile_offsets+29,
                pharaoh_overlay_tile_offsets+54},
            .edge_kinds=pharaoh_overlay_edge_kinds,.part_offsets=pharaoh_overlay_part_offsets,
            .view_orientation=(const int32_t *)(const void *)saved->view.city_orientation,
            .overlay=(const uint32_t *)(const void *)pharaoh_mission_scene_current_overlay(r->scene),
            .active_image=&h->bitmap_current_glyph,
            .fertility=(const uint8_t *)pharaoh_saved_scene_native_address(saved,0x00A5D4CCu,1),
            .ops=&r->overlay_tile_operations};
        r->overlay_top_operations=(PharaohOverlayTopOperations){.user_data=r,
            .shows_building=overlay_shows_building,.draw_water_top=overlay_top_water,
            .draw_desirability_top=overlay_top_desirability,
            .draw_fertility_top=overlay_top_fertility,.draw_resource=overlay_goods,
            .draw_tomb_top=overlay_top_tomb};
        r->overlay_top_operations.draw_column=overlay_top_column;
        r->overlay_column_draw=(PharaohOverlayColumnDrawContext){.images=&r->image_draw,
            .column_image_base=(const int32_t *)(const void *)&h->sprite_tags[372].image_index, /* 0x00F56754 */
            .image_count=&r->image_pixel_count,
            .image_records=(const uint8_t *)(const void *)h->sprite_images,
            .active_image=(int32_t *)(void *)&h->bitmap_current_glyph,
            .buildings=saved->view.buildings};
        r->overlay_columns=(PharaohOverlayColumnContext){.column=&r->overlay_column_draw,
            .buildings=(const uint8_t *)(const void *)saved->view.buildings,
            .images=saved->view.images,.edges=saved->view.edges,.tile=&r->ground_scan.tile,
            .active_image=(int32_t *)(void *)&h->bitmap_current_glyph,
            .orientation=(const int32_t *)(const void *)saved->view.city_orientation,
            .part_offsets=pharaoh_overlay_part_offsets,
            /* 0x0070CDF4: the food types of the house model table 0x0070CDCC. */
            .house_food_types=(const uint8_t *)(const void *)&h->house_models[0].food_types,
            .coin_image_base=(const int32_t *)(const void *)&h->sprite_tags[464].image_index, /* 0x00F56A34 */
            .user_data=r,.is_farm=top_is_farm,.tile_to_pixel=top_project_tile,
            .can_produce=overlay_can_produce,.can_import_potentially=overlay_can_import,
            .house_tax_income=overlay_tax_income,.status_top=overlay_status_top,
            .house_status=overlay_house_status};
        r->house_status=(PharaohHouseStatusOverlayContext){.buildings=saved->view.buildings,
            .images=&r->image_draw,.tile_images=saved->view.images,
            .current_cell=(const int32_t *)(const void *)&r->ground_scan.tile,
            .active_image=(int32_t *)(void *)&h->bitmap_current_glyph,
            .tile_width=(const int32_t *)(const void *)&r->ground_scan.tile_x[3], /* 0x0070E45C */
            .sickness_image=(const int32_t *)(const void *)&h->sprite_tags[366].image_index, /* 0x00F56724 */
            .frog_image=(const int32_t *)(const void *)&h->sprite_tags[742].image_index}; /* 0x00F572E4 */
        r->overlay_top=(PharaohOverlayTopContext){&r->top,&r->overlay_top_operations};
        pharaoh_city_render_bind_overlay_top(&r->city_render_operations,&r->overlay_top);
        pharaoh_city_render_bind_object_layers(&r->city_render_operations,&r->high_walkers);
        r->city_render_operations.draw_footprint=draw_city_footprint;
        r->city_render_operations.pass_user_data[PHARAOH_CITY_PASS_FOOTPRINT]=r;
        r->city_render=(PharaohCityRenderContext){
            .viewport=view->state->viewport,.view=view->state,
            .grid_origin=&pharaoh_mission_scene_geometry(r->scene)->grid_start,
            .saved_camera_x=view->state->camera_x,.saved_camera_y=view->state->camera_y,
            .current_tick=&h->game_input->mouse.current_time,
            .overlay=pharaoh_mission_scene_current_overlay(r->scene),
            .alternate_base=&r->alternate_overlay,.screen_width=&h->graphics.render_width,
            .screen_height=&h->graphics.render_height,.operations=&r->city_render_operations,
            .live=&r->city_render_live};
        if(!pharaoh_city_render_bound_for_current_mode(&r->city_render)) {
            r->diagnostic_frame_status=-6;
            pharaoh_windows_startup_host_end_game_frame(h);
            return 0;
        }
        /* 0x004D75D0 renders the city under the top menu dropdown (window 3),
           the build menu popup (window 6), the overlay menu (window 8) and
           the unit command windows too.
           A library this frame's input or simulation reloaded (the mausoleum
           image query 0x004DF360 does) refreshes the pixel cache first. */
        /* The editor's map dialog (0x00605A38 non-zero) replaces the render. */
        const int editor_dialog=h->editor_flag_605a3c!=0&&
            pharaoh_windows_editor_cells()->preview!=0;
        if((*r->window==WindowCity&&!editor_dialog)||*r->window==WindowCityTopMenu||
           *r->window==WindowCityBuildMenu||*r->window==WindowCityOverlayMenu||
           *r->window==WindowLegionCommand||*r->window==WindowFortLegionCommand||
           *r->window==WindowTransportCommand||*r->window==WindowWarshipCommand) {
            (void)rebuild_image_pixels(r,0);
            pharaoh_city_render_current_view(&r->city_render);
        }
    }
    if(*r->window==WindowBuildingInfo) {
        if(!pharaoh_windows_city_ui_draw_empty_info(h,&r->city_render)) {
            r->diagnostic_frame_status=-8;pharaoh_windows_startup_host_end_game_frame(h);return 0;
        }
    } else if(*r->window==WindowCitySidebarSlide) {
        if(!pharaoh_windows_city_ui_sidebar_slide(h,&r->city_render)) {
            r->diagnostic_frame_status=-10;pharaoh_windows_startup_host_end_game_frame(h);return 0;
        }
    } else pharaoh_windows_city_ui_draw_foreground(h);
    /* 0x004D75D0 window 1 (editor off): the construction cost 0x0043E1A0 after
       the mission status, at the anchor tile 0x00BCA300/0x00BCA304/0x00BCA308. */
    if(*r->window==WindowCity&&h->editor_flag_605a3c==0) {
        uint32_t *const cost=pharaoh_windows_city_construction_preview_cost(r->construction);
        const PharaohBitmapFont *const cost_font=pharaoh_windows_startup_host_native_font(h,634);
        if(cost!=NULL&&cost_font!=NULL) {
            const PharaohPlacementCostContext placement={.city=view,.bounds=view->map_bounds,
                .active=&r->anchor_tile,.tile_x=&r->anchor_x,.tile_y=&r->anchor_y,
                .hidden=(const int32_t *)(const void *)&h->city_scroll_requested, /* E38DCC */
                .cost=(int32_t *)(void *)cost,.players=saved->view.players,
                .current_player=saved->view.current_player,
                .screen_width=&h->graphics.render_width,.screen_height=&h->graphics.render_height,
                .font_image=(const int32_t *)(const void *)&h->sprite_tags[634].image_index, /* F56F84 */
                .clip=&r->image_clip,.font=cost_font,.text=&h->text_input.drawing,
                .number_text=h->bitmap_text_buffers};
            pharaoh_placement_cost_draw(&placement);
        }
    }
    /* 0x004D75D0 window 1: the debug panels after the sidebar (-debug only). */
    if(*r->window==WindowCity)
        pharaoh_windows_debug_panels_draw(h,saved,view,
            (int32_t *)(void *)pharaoh_mission_scene_surface(r->scene)->current_tile);
    /* 0x004D75D0 window 1 (editor off): 0x004E1320 opens the next queued
       message. Its dialog writes the host copy of E38DDA; take that back. */
    if(*r->window==WindowCity&&h->editor_flag_605a3c==0) {
        const PharaohCityMessageQueueContext *const queue=
            pharaoh_windows_simulation_message_queue(r->simulation);
        if(queue!=NULL) {
            h->current_window_id=*r->window;
            pharaoh_city_message_queue_process(queue);
            if(h->current_window_id!=*r->window)*r->window=h->current_window_id;
        }
    }
    /* 0x004E2720 after the top bar and the sidebar: the tutorial hint strip
       and the city warnings; other windows clear the warnings. */
    if(r->simulation!=NULL) pharaoh_windows_city_ui_draw_warnings(h,r->simulation,r->window,&r->hint);
    if(*r->window==WindowCity||*r->window==WindowBuildingInfo) {
        /* Mouse help after the city input, as 0x004D6B60 orders it. The surface's
           current tile is the host's 0x00BCA2C4, as the pyramid preview uses it. */
        PharaohMapSurfaceContext *const tip_surface=pharaoh_mission_scene_surface(r->scene);
        const PharaohWindowsTooltipOwner owner={
            .players=(const uint8_t *)(const void *)saved->view.players,
            .current_player=(const int32_t *)(const void *)saved->view.current_player,
            .editor_active=(const int32_t *)(const void *)&h->editor_flag_605a3c,
            .editor_preview=&pharaoh_windows_editor_cells()->preview,
            .scenario_mode=&h->settings.is_custom_scenario,
            .hover_tile=tip_surface!=NULL?
                (const int32_t *)(const void *)tip_surface->current_tile:NULL,
            .overlay=pharaoh_mission_scene_current_overlay(r->scene),
            .walker_grid=saved->view.walker_ids,.building_grid=saved->view.building_ids,
            .terrain_grid=saved->view.terrain,.walkers=saved->view.walkers,
            .buildings=saved->view.buildings,
            .fertility=pharaoh_saved_scene_native_address(saved,0x00A5D4CCu,1),
            .desirability=pharaoh_saved_scene_native_address(saved,0x00AC2D4Cu,1),
            .supply=pharaoh_mission_scene_resource_availability(r->scene)!=NULL?
                pharaoh_mission_scene_resource_availability(r->scene)->supply:NULL};
        pharaoh_windows_city_ui_tooltip_frame(h,&owner);
    }
    pharaoh_windows_startup_host_end_game_frame(h);
    r->diagnostic_frame_status=1;
    return 1;
}

int32_t pharaoh_windows_mission_runtime_diagnostic_begin_game(PharaohWindowsMissionRuntime *r)
{
    /* Diagnostic fixture: the first campaign mission, as selected by the
     * Begin Family History path. Do not inherit a saved custom-map setting. */
    /* LOSTTOMB_DIAGNOSTIC_MISSION=n selects campaign mission n instead (diagnostics only). */
    int32_t mission=0;
    {char text[16];const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_MISSION",text,sizeof text);
     if(n>0&&n<sizeof text)mission=atoi(text);}
    r->host->settings.is_custom_scenario=0;
    r->host->settings.current_mission_id=mission;
    r->host->settings.mission_id=(int8_t)mission;
    if(r->briefing->started==0){
        r->briefing->started=1;
        r->draw.load_selected_mission(r->draw.load_user_data);
    }
    if(r->io_failed||pharaoh_mission_scene_status(r->scene)<0)return 0;
    dispatch_button(r,UINT32_C(0x00418220));
    return *r->window==WindowCity;
}

int32_t *pharaoh_windows_mission_runtime_tool_cell(PharaohWindowsMissionRuntime *r)
{return r!=NULL?&r->construction_tool:NULL;}
int32_t *pharaoh_windows_mission_runtime_mouse_tile(PharaohWindowsMissionRuntime *r,int32_t row)
{return r==NULL?NULL:row?&r->mouse_tile_y:&r->mouse_tile_x;}

PharaohMissionRecordsState *pharaoh_windows_mission_runtime_mission_records(PharaohWindowsMissionRuntime *r)
{return r!=NULL&&r->scene!=NULL?pharaoh_mission_scene_mission_records(r->scene):NULL;}

PharaohMissionSpecialPositions *pharaoh_windows_mission_runtime_special_positions(PharaohWindowsMissionRuntime *r)
{return r!=NULL&&r->scene!=NULL?pharaoh_mission_scene_special_positions(r->scene):NULL;}

uint8_t *pharaoh_windows_mission_runtime_replay_cell(PharaohWindowsMissionRuntime *r)
{
    const PharaohSavedSceneStorage *const s=r!=NULL&&r->scene!=NULL?
        pharaoh_mission_scene_storage(r->scene):NULL;
    return s!=NULL?s->view.game_is_replay:NULL;
}

int32_t pharaoh_windows_mission_runtime_diagnostic_frame_status(const PharaohWindowsMissionRuntime *r)
{return r->diagnostic_frame_status;}

/* ---- Saved-game write 0x004D4E20 ------------------------------------- */

/* 0x00407F90 takes only the route, so the loaded scene's map objects and
   route images reach it through the one runtime that is saving. */
static PharaohWindowsMissionRuntime *save_route_runtime;
static void bind_custom_scenario(PharaohWindowsMissionRuntime *r);

static void save_bind_route(PharaohEmpireRouteRecord *route)
{
    PharaohWindowsMissionRuntime *const r = save_route_runtime;
    if (r == NULL) return;
    pharaoh_saved_route_bind_cities((PharaohEditorRoute *)(void *)route,
        &pharaoh_mission_scene_reader(r->scene)->routes);
}

static int32_t save_write_bytes(void *user_data, uint32_t file,
    const void *source, uint32_t byte_count)
{
    PharaohWindowsMissionRuntime *const r = user_data;
    return pharaoh_crt_write_descriptor_live(&r->host->crt.write, file,
        source, byte_count);
}

static void save_codec_error(void *user_data, const char *message)
{
    (void)user_data;
    pharaoh_windows_diagnostic_log(message);
}

/* The cells both writers share: the scene's chunks, rows, routes and the CRT. */
static void save_live_fill(PharaohWindowsMissionRuntime *r, PharaohScenarioSaveLive *live)
{
    PharaohSavedSceneReader *const reader = pharaoh_mission_scene_reader(r->scene);
    const PharaohSavedSceneStorage *const storage = pharaoh_mission_scene_storage(r->scene);
    /* 0x0055BC50 encodes through the same scratch the reader decodes with,
       in binary mode over a 4096-byte dictionary. */
    r->save_compression_mode = 0;
    r->save_compression_dictionary = 0x1000u;
    r->save_compression = (PharaohCompressedChunkState){
        .scratch_input = pharaoh_mission_scene_codec_scratch(r->scene),
        .explode_tables = &pharaoh_pk_explode_tables,
        .crc_table = pharaoh_compression_crc_table,
        .report_error = save_codec_error, .error_user_data = r,
        .write = save_write_bytes, .write_user_data = r,
        .compression_mode = &r->save_compression_mode,
        .compression_dictionary = &r->save_compression_dictionary };
    r->save_row_count = pharaoh_mission_scene_row_count(r->scene);
    memset(live, 0, sizeof *live);
    live->version = storage->destinations[4];
    live->chunk_count = storage->destinations[5];
    live->format_name = r->save_format_name;
    live->format_source = (const uint8_t *)"MAPS";
    live->current_filename = (const uint8_t *)r->host->settings.player_name;
    live->saved_filename = r->save_filename;
    live->routes = (PharaohEmpireRouteRecord *)(void *)storage->view.routes;
    live->full_chunks = r->save_chunks;
    live->working_chunks = storage->destinations[6];
    live->histories = reader->histories;
    live->snapshots = (PharaohSavedHistory *)(void *)
        storage->view.history_snapshots;
    live->history_memory = &reader->history_memory;
    live->directory = &r->host->directory_reset;
    live->terrain = (uint32_t *)(void *)storage->view.terrain;
    live->row_count = &r->save_row_count;
    live->row_x_start = pharaoh_mission_scene_row_x_start(r->scene);
    live->row_x_end = pharaoh_mission_scene_row_x_end(r->scene);
    live->row_start_offset = pharaoh_mission_scene_row_start_offset(r->scene);
    live->heap = &r->host->crt.heap;
    live->lowio = &r->host->crt.lowio;
    live->write = &r->host->crt.write;
    live->compression = &r->save_compression;
    live->warning = r->simulation != NULL ?
        pharaoh_windows_simulation_city_warnings(r->simulation) : NULL;
    live->open_shared = pharaoh_windows_crt_runtime_open_shared;
    live->bind_route = save_bind_route;
}

int32_t pharaoh_windows_mission_runtime_save_file(
    PharaohWindowsMissionRuntime *r, const char *path)
{
    PharaohScenarioSaveLive live;
    int32_t result;

    if (r == NULL || r->scene == NULL || r->host == NULL) return 1;
    pharaoh_saved_game_schema_bind_write(r->save_chunks,
        pharaoh_mission_scene_storage(r->scene)->destinations);
    save_live_fill(r, &live);
    save_route_runtime = r;
    result = pharaoh_scenario_save_full_live(&live, path);
    save_route_runtime = NULL;
    return result;
}

/* Image groups 0x00F569D4 and 0x00F565DC, which the map save keeps in the
   scenario's hut, meeting and crops images. */
enum { MapSaveNativeImageTag = 452, MapSaveCropsImageTag = 325 };

int32_t pharaoh_windows_mission_runtime_save_map(
    PharaohWindowsMissionRuntime *r, const char *path)
{
    PharaohScenarioWriteChunkLive chunks[PHARAOH_WINDOWS_MAP_CHUNKS];
    PharaohWindowsEditorFertility fertility;
    PharaohScenarioSaveLive live;
    const PharaohSavedSceneStorage *storage;
    PharaohScenarioMetadata *m;
    uint8_t *format_name;
    const uint8_t *format_source;
    int32_t result;

    if (r == NULL || r->scene == NULL || r->host == NULL) return 1;
    storage = pharaoh_mission_scene_storage(r->scene);
    if (!pharaoh_windows_custom_scenario_map_write_table(r->custom, chunks,
            &format_name, &format_source) ||
        !pharaoh_windows_editor_bind_fertility(&fertility, r->host, r->scene,
            r->simulation)) {
        pharaoh_windows_diagnostic_log("LostTomb: map save 0x004D5520 unbound\n");
        return 1;
    }
    save_live_fill(r, &live);
    m = (PharaohScenarioMetadata *)(void *)storage->view.metadata; /* 0x007848D8 */
    live.format_name = format_name;                 /* 0x005E17C4 */
    live.format_source = format_source;             /* 0x005E17CC */
    live.short_chunks = chunks;                     /* 0x005E17D8 */
    live.image_a = (const uint32_t *)(const void *)
        &r->host->sprite_tags[MapSaveNativeImageTag].image_index;
    live.image_b = (const uint32_t *)(const void *)
        &r->host->sprite_tags[MapSaveCropsImageTag].image_index;
    live.image_copy_a = (uint32_t *)(void *)&m->hut_image;
    live.image_copy_a2 = (uint32_t *)(void *)&m->meeting_image;
    live.image_copy_b = (uint32_t *)(void *)&m->crops_image;
    live.map_flag = &m->scenario_flag;
    live.map_counter = pharaoh_saved_scene_native_symbol(storage,
        PHARAOH_SCENE_NATIVE_FOOD_EDITOR, sizeof(uint32_t));
    live.surface = pharaoh_mission_scene_surface(r->scene);
    live.fertility = &fertility.all;
    if (live.map_counter == NULL || live.surface == NULL) return 1;
    save_route_runtime = r;
    result = pharaoh_scenario_save_short_live(&live, path);
    save_route_runtime = NULL;
    return result;
}

int32_t pharaoh_windows_mission_runtime_bind_map_validation(PharaohWindowsMissionRuntime *r,
    PharaohEditorValidationMap *map)
{
    const PharaohSavedSceneStorage *storage;
    const PharaohSavedGameGeometry *geometry;
    PharaohMapSurfaceContext *surface;
    PharaohScenarioMetadata *m;
    if (r == NULL || r->scene == NULL || map == NULL) return 0;
    storage = pharaoh_mission_scene_storage(r->scene);
    geometry = pharaoh_mission_scene_geometry(r->scene);
    surface = pharaoh_mission_scene_surface(r->scene);
    map->kinds = pharaoh_windows_simulation_editor_terrain_kinds(r->simulation);
    if (storage == NULL || geometry == NULL || surface == NULL || surface->map == NULL ||
            map->kinds == NULL) return 0;
    m = (PharaohScenarioMetadata *)(void *)storage->view.metadata; /* 0x007848D8 */
    map->terrain = surface->map->terrain;                /* 0x00AF598C */
    map->grid_base = &geometry->grid_start;              /* 0x00BCA2D8 */
    map->kind_points = m->short_entry_x;                 /* 0x00784B64 */
    map->kind_points32 = m->wide_entry_x;                /* 0x00784CC0 */
    map->road_points = m->fishing_point_x;               /* 0x00784B74 */
    map->allowed_pair = &m->land_exit_x;                 /* 0x00784C64 */
    map->road_pair = &m->river_entry_x;                  /* 0x00784C8C */
    /* 0x00784BC0 read as WORD lists, as the paint's point tools write it. */
    map->points = (const int16_t *)(const void *)m->invasion_point_x;
    return 1;
}

int32_t pharaoh_windows_mission_runtime_load_map(PharaohWindowsMissionRuntime *r)
{
    if (r == NULL || r->scene == NULL) return 0;
    bind_custom_scenario(r);
    if (!pharaoh_windows_custom_scenario_bound(r->custom)) return 0;
    pharaoh_windows_custom_scenario_load_map(r->custom); /* 0x004DE600 */
    return 1;
}

/* ---- Saved-game load 0x004D5100 -------------------------------------- */

/* The 18 grids 0x0046FA40 clears, in its own order. Fifteen are saved chunks
   and are resolved through the native descriptor table 0x005E09A0; the
   soldier-strength grid 0x00A835FC and the road region grids 0x00A76AEC and
   0x00A69FDC are not saved, and the scene owns those three cells. */
static const uint32_t load_grid_addresses[PHARAOH_MAP_RESET_GRID_COUNT] = {
    0x00B7482Cu, 0x00B67D1Cu, 0x00B4E6FCu, 0x00AF598Cu, 0x00A5D4CCu,
    0x00AE8E7Cu, 0x00B350DCu, 0x00B285CCu, 0x00ADC36Cu, 0x00ACF85Cu,
    0x00AC2D4Cu, 0x00AB623Cu, 0x00A9CC1Cu, 0x00A9010Cu, 0x00A835FCu,
    0x00A76AECu, 0x00A69FDCu, 0x00A509BCu
};

static void *load_grid_chunk(const PharaohSavedSceneStorage *storage,
    uint32_t address)
{
    uint32_t index;
    for (index = 0; index < PHARAOH_SAVED_SCENE_CHUNKS; ++index) {
        if (pharaoh_saved_scene_native_addresses[index] == address) {
            return storage->destinations[index];
        }
    }
    return NULL;
}

/* 0x004D5100 opens the file through the CRT 0x00568EC2, so 0x004D4360 reads
   its chunks with the CRT 0x005660ED. The scene's own reader is bound to the
   startup host's handle table, which knows nothing of that descriptor, so the
   external reader is swapped for the duration of the load. */
static int32_t load_read_chunk(void *user_data, int32_t file, void *out,
    uint32_t byte_count)
{
    PharaohWindowsMissionRuntime *const r = user_data;
    return pharaoh_crt_read_descriptor_live(&r->host->crt.read,
        (uint32_t)file, out, byte_count);
}

static void load_floods_reset(void *user_data)
{
    PharaohWindowsMissionRuntime *const r = user_data;
    pharaoh_floods_reset(pharaoh_mission_scene_flood_lists(r->scene));
}

static void load_image_context_reset(void *user_data, void *table,
    int32_t count)
{
    (void)user_data;
    pharaoh_map_image_context_reset(table, count);
}

static void load_terrain_outside(void *user_data)
{
    PharaohWindowsMissionRuntime *const r = user_data;
    pharaoh_map_terrain_initialize_outside(
        pharaoh_mission_scene_grid_geometry(r->scene),
        pharaoh_mission_scene_storage(r->scene)->view.terrain);
}

static void load_random_init(void *user_data)
{
    PharaohWindowsMissionRuntime *const r = user_data;
    pharaoh_map_random_init(
        pharaoh_mission_scene_storage(r->scene)->view.random,
        &r->load_map_random);
}

/* 0x00475B80 takes its grass base from 0x00F56B54, the cached first image of
   sprite group 500. */
static void load_alternate_terrain(void *user_data)
{
    PharaohWindowsMissionRuntime *const r = user_data;
    const PharaohSavedSceneViews *const v =
        &pharaoh_mission_scene_storage(r->scene)->view;
    pharaoh_map_property_init_alternate_terrain(v->random, v->properties,
        v->images, pharaoh_mission_scene_row_count(r->scene),
        pharaoh_mission_scene_row_x_start(r->scene),
        pharaoh_mission_scene_row_x_end(r->scene),
        pharaoh_mission_scene_row_start_offset(r->scene),
        (int32_t)r->host->sprite_tags[500].image_index);
}

/* The 0x0046FA40 context over this scene's grids, image tables and map
   callbacks; the saved-game load and the custom map load 0x004DE600 both
   clear the grids through it. */
static void prepare_load_grids(PharaohWindowsMissionRuntime *r)
{
    const PharaohSavedSceneStorage *storage;
    PharaohSurfaceImageTables *tables;
    uint32_t index;
    storage = pharaoh_mission_scene_storage(r->scene);
    tables = pharaoh_mission_scene_image_tables(r->scene);
    for (index = 0; index < PHARAOH_MAP_RESET_GRID_COUNT; ++index) {
        r->load_grids.grids[index] =
            load_grid_chunk(storage, load_grid_addresses[index]);
    }
    r->load_grids.grids[14] =
        pharaoh_mission_scene_soldier_strength(r->scene);
    r->load_grids.grids[15] = pharaoh_mission_scene_road_regions(r->scene);
    r->load_grids.grids[16] = pharaoh_mission_scene_road_shades(r->scene);
    r->load_grids.distance_grid = (uint32_t *)storage->view.variation_tag;
    /* 0x00484EE0 is called over the 11 tables in the native clear order
       0x005CA658, 0x005CA958, 0x005CAC58, 0x005CB9D8, 0x005CBCD8, 0x005CBDC8,
       0x005CBEA8, 0x005CC158, 0x005CC268, 0x005CC378, 0x005CC678. */
    r->load_grids.image_tables[0] = tables->water;
    r->load_grids.image_tables[1] = tables->water_auxiliary;
    r->load_grids.image_tables[2] = tables->bank;
    r->load_grids.image_tables[3] = tables->terrain_4000;
    r->load_grids.image_tables[4] = tables->terrain_4000_flood;
    r->load_grids.image_tables[5] = tables->elevation_auxiliary;
    r->load_grids.image_tables[6] = tables->fault;
    r->load_grids.image_tables[7] = tables->floodplain;
    r->load_grids.image_tables[8] = tables->dirt_road;
    r->load_grids.image_tables[9] = tables->paved_road;
    r->load_grids.image_tables[10] = tables->channel;
    r->load_grids.user = r;
    r->load_grids.floods_reset = load_floods_reset;
    r->load_grids.image_context_reset = load_image_context_reset;
    r->load_grids.terrain_initialize_outside = load_terrain_outside;
    r->load_grids.random_init = load_random_init;
    r->load_grids.alternate_terrain_init = load_alternate_terrain;
}

static void reset_custom_grids(void *runtime)
{
    PharaohWindowsMissionRuntime *const r = runtime;
    prepare_load_grids(r);
    pharaoh_map_grids_clear_all(&r->load_grids);
}

int32_t pharaoh_windows_mission_runtime_load_file(
    PharaohWindowsMissionRuntime *r, const char *path)
{
    const PharaohSavedSceneStorage *storage;
    PharaohSavedSceneReader *reader;
    PharaohBuildingAllocationContext *allocation;
    PharaohSaveLoadLive live;

    if (r == NULL || r->scene == NULL || r->host == NULL) return 1;
    /* A load from the main menu comes before any city frame: the shared
       city owners must exist first, as for a map started from the menu. */
    if (!r->simulation_checked) create_city_hosts(r);
    allocation = pharaoh_windows_simulation_building_allocation(r->simulation);
    if (allocation == NULL || allocation->highest_id == NULL) {
        /* The three undo link passes 0x0045B4F0/0x0045B610/0x0045B6F0 rebuild
           the storage, ferry and repair queues of the loaded city, which this
           host only owns while the city simulation is bound. */
        if (r->load_reported == 0) {
            r->load_reported = 1;
            pharaoh_windows_diagnostic_log(
                "LostTomb: saved-game load needs the city simulation\n");
        }
        return 1;
    }
    prepare_load_grids(r);
    storage = pharaoh_mission_scene_storage(r->scene);
    reader = pharaoh_mission_scene_reader(r->scene);
    r->load_maintenance.support =
        pharaoh_mission_scene_construction_support(r->scene);
    r->load_maintenance.allocation = allocation;
    r->load_maintenance.highest_building_id =
        (const int32_t *)allocation->highest_id;
    r->load_sound_off.sound_disabled = 1;
    memset(&live, 0, sizeof live);
    live.flood = storage->view.floodplain_settings;
    live.grids = &r->load_grids;
    live.directory = &r->host->directory_reset;
    live.loading_complete = &r->load_complete;
    live.open_shared = pharaoh_windows_crt_runtime_open_shared;
    live.sound = r->host->sound.ready != 0 ? &r->host->sound.state :
        &r->load_sound_off;
    live.sound_ops = &r->host->sound.stream_operations;
    live.music_flag = pharaoh_windows_simulation_sound_playing(r->simulation);
    live.read = &reader->read;
    live.lowio = &r->host->crt.lowio;
    /* No scene was initialized yet when the main menu is the first load. */
    if (pharaoh_mission_scene_initialize(r->scene)->operations == NULL)
        pharaoh_mission_scene_bind_initialize(r->scene);
    live.initialize = pharaoh_mission_scene_initialize(r->scene);
    live.maintenance = &r->load_maintenance;
    live.input_name = r->host->settings.player_name;
    live.saved_name = (char *)r->save_filename;
    /* The difficulty and treasury cells belong to the mission load
       0x004D51B0; the saved-game load 0x004D5100 never reads them. */
    {
        const PharaohChunkRead host_read = reader->io.external.read_raw;
        int32_t result;
        reader->io.external.read_raw = load_read_chunk;
        result = pharaoh_saved_game_load_file(&live, path);
        reader->io.external.read_raw = host_read;
        /* 0x0041861D closes its load by setting both redraw cells
           0x00E38DDA and 0x00E38DCA, so a load asks for the full repaint.
           It does not by itself fix the sidebar minimap; see NEXT.md. */
        if (result == 0) r->host->graphics.redraw_requested = 1;
        return result;
    }
}

static int32_t run_custom_setup(void *user)
{
    const int32_t done = pharaoh_windows_custom_scenario_setup(
        ((PharaohWindowsMissionRuntime *)user)->custom);
    pharaoh_windows_diagnostic_log(done != 0 ?
        "LostTomb: custom setup 0x00540A10 ran\n" :
        "LostTomb: custom setup 0x00540A10 skipped\n");
    return done;
}

static void bind_custom_scenario(PharaohWindowsMissionRuntime *r)
{
    const PharaohCityViewContext *view;
    PharaohWindowsCustomScenarioInputs inputs;
    if (r->custom != NULL) return;
    if (r->simulation == NULL || r->construction == NULL) {
        if (r->custom_reported == 0) {
            r->custom_reported = 1;
            pharaoh_windows_diagnostic_log(
                "LostTomb: custom scenario needs the city simulation\n");
        }
        return;
    }
    /* No saved game was read yet when the map selection is the first start. */
    if (pharaoh_mission_scene_initialize(r->scene)->operations == NULL)
        pharaoh_mission_scene_bind_initialize(r->scene);
    view = pharaoh_mission_scene_view(r->scene);
    inputs = (PharaohWindowsCustomScenarioInputs){
        .host = r->host, .scene = r->scene,
        /* 0x00605A3C, the editor DWORD the construction host reads too. */
        .editor_mode = (const uint32_t *)(const void *)view->event_54_suppress_flood,
        .simulation = r->simulation, .construction = r->construction,
        .runtime = r, .reset_grids = reset_custom_grids,
        .construction_tool = &r->construction_tool,
        .debug_78d7d4 = &r->debug_walker_info,
        .debug_78d7d8 = &r->debug_building_info,
        .debug_78d7dc = &r->debug_evolve_info,
        .victory_cheated = &r->victory_cheated};
    r->custom = pharaoh_windows_custom_scenario_create(&inputs);
    if (pharaoh_windows_custom_scenario_bound(r->custom))
        pharaoh_mission_scene_bind_custom_setup(r->scene, r, run_custom_setup);
}

char *pharaoh_windows_mission_runtime_map_name_cell(PharaohWindowsMissionRuntime *r)
{
    if (r == NULL || r->scene == NULL) return NULL;
    return pharaoh_saved_scene_native_address(
        pharaoh_mission_scene_storage(r->scene), 0x00E37078u, 64u);
}

void pharaoh_windows_mission_runtime_start_custom_map(
    PharaohWindowsMissionRuntime *r, const char *name, int32_t mode)
{
    PharaohCampaignMissionEntry *entry;
    if (r == NULL || r->scene == NULL || name == NULL) return;
    /* A map started from the map selection (the editor's included) comes
       before any city frame: the shared city owners 0x00540A10 resets must
       exist first, as the first city frame would create them. */
    if (!r->simulation_checked) create_city_hosts(r);
    {
        /* The map selection's name is the scenario name 0x00E37078 the
           setup 0x00540A10 and the editor title read. */
        char *const cell = pharaoh_windows_mission_runtime_map_name_cell(r);
        if (cell != NULL && cell != name) (void)strncpy_s(cell, 64, name, _TRUNCATE);
    }
    bind_custom_scenario(r);
    entry = pharaoh_mission_scene_entry(r->scene);
    if (entry == NULL || entry->start == NULL) return;
    pharaoh_scenario_start_mission(entry->start, name, (char)mode);
    r->host->graphics.redraw_requested = 1;
    {
        char line[160];
        (void)snprintf(line, sizeof line,
            "LostTomb: custom map %.64s mode %d bound %d editor %u custom %d setup %d\n",
            name, (int)mode, (int)pharaoh_windows_custom_scenario_bound(r->custom),
            (unsigned)r->host->editor_flag_605a3c,
            (int)r->host->settings.is_custom_scenario,
            (int)(entry->start->setup_new_game != NULL));
        pharaoh_windows_diagnostic_log(line);
    }
}

/* Process-launch diagnostic: LOSTTOMB_DIAGNOSTIC_CUSTOM_MAP=<name> runs the
   custom arm of 0x00418510 once on the first city frame, with 0x00E38EBC set
   for the call, and logs the state 0x004DE820 leaves. */
static void diagnostic_custom_map(PharaohWindowsMissionRuntime *r)
{
    char name[64],line[256];
    char *cell;
    const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_CUSTOM_MAP",name,sizeof name);
    const PharaohSavedSceneStorage *storage;
    PharaohSavedGameInitializeContext *init;
    int32_t previous,treasury,year,funds;
    uint8_t *replay;
    r->custom_diagnostic_done=1;
    if(n==0||n>=sizeof name) return;
    cell=pharaoh_windows_mission_runtime_map_name_cell(r);
    replay=pharaoh_windows_mission_runtime_replay_cell(r);
    if(cell==NULL||replay==NULL) {
        pharaoh_windows_diagnostic_log("LostTomb: custom map diagnostic has no scene\n");
        return;
    }
    memset(cell,0,64);memcpy(cell,name,n);
    previous=r->host->settings.is_custom_scenario;
    r->host->settings.is_custom_scenario=1;
    *replay=0; /* 0x00418610 */
    pharaoh_windows_mission_runtime_start_custom_map(r,cell,0);
    r->host->settings.is_custom_scenario=previous;
    storage=pharaoh_mission_scene_storage(r->scene);
    init=pharaoh_mission_scene_initialize(r->scene);
    treasury=storage->view.players[1].treasury;
    memcpy(&year,pharaoh_saved_scene_native_address(storage,0x0078D7BCu,4u),4);
    memcpy(&funds,pharaoh_saved_scene_native_address(storage,0x007848F8u,4u),4);
    snprintf(line,sizeof line,
        "LostTomb: custom map %s: bound %d map %dx%d start %d border %d climate %d "
        "funds %d treasury %d year %d title \"%.40s\" window %u\n",
        cell,pharaoh_windows_custom_scenario_bound(r->custom),
        init->geometry->width,init->geometry->height,init->geometry->grid_start,
        init->geometry->grid_border,*init->current_climate,funds,treasury,year,
        (const char *)pharaoh_saved_scene_native_address(storage,0x00784914u,64u),
        (unsigned)*r->window);
    pharaoh_windows_diagnostic_log(line);
}
