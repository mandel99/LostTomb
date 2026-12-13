/* Host binding of the city simulation ticks to a loaded mission scene. */
#include "pharaoh/platform/windows_city_construction.h"
#include "pharaoh/platform/windows_simulation.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/platform/windows_timed_window.h"
#include "pharaoh/ui/window_ids.h"
#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/building/building_state_ids.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pharaoh/building/tick_counters.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/religion/bast_blessing.h"
#include "pharaoh/commerce/resource_supply.h"
#include "pharaoh/commerce/storage_withdraw.h"
#include "pharaoh/building/lifecycle.h"
#include "pharaoh/core/static_objects.h"
#include "pharaoh/city/labor.h"
#include "pharaoh/city/labor_unemployment.h"
#include "pharaoh/walker/create.h"
#include "pharaoh/walker/walker_more_actions.h"
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/military/herd_initialize_live.h"
#include "pharaoh/population/native_settlements.h"
#include "pharaoh/editor/terrain_kinds.h"
#include "pharaoh/editor/validation.h"
#include "pharaoh/building/allocation.h"
#include "pharaoh/building/house_health.h"
#include "pharaoh/building/house_merge.h"
#include "pharaoh/map/building_tiles.h"
#include "pharaoh/map/surface_tiles.h"
#include "pharaoh/population/house_economy.h"
#include "pharaoh/population/house_evolve.h"
#include "pharaoh/population/house_consumption.h"
#include "pharaoh/population/house_food_consumption.h"
#include "pharaoh/population/player_census_live.h"
#include "pharaoh/population/displaced.h"
#include "pharaoh/population/demography_tables.h"
#include "pharaoh/building/housing_warnings.h"
#include "pharaoh/simulation/debt_penalty.h"
#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/simulation/flood_canals.h"
#include "pharaoh/city/sentiment_update_live.h"
#include "pharaoh/city/prosperity.h"
#include "pharaoh/runtime/city_warning.h"
#include "pharaoh/religion/god_effects.h"
#include "pharaoh/walker/random_destination_live.h"
#include "pharaoh/simulation/flood_simulation.h"
#include "pharaoh/runtime/ambient_tile_live.h"
#include "pharaoh/building/lifecycle_data.h"
#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/building/record_leaf_queries.h"
#include "pharaoh/building/construction_commit.h"
#include "pharaoh/building/temple_images.h"
#include "pharaoh/map/ferry_routing.h"
#include "pharaoh/map/surface_queries.h"
#include "pharaoh/walker/naval_walkers_live.h"
#include "pharaoh/walker/ferry_boarding.h"
#include "pharaoh/walker/transport_unload_live.h"
#include "pharaoh/walker/cart_pusher_live.h"
#include "pharaoh/walker/cross_country_roamers_live.h"
#include "pharaoh/walker/entertainer_live.h"
#include "pharaoh/walker/entertainer_destination.h"
#include "pharaoh/walker/marker_walkers_live.h"
#include "pharaoh/walker/cart_image_live.h"
#include "pharaoh/commerce/delivery_finish_live.h"
#include "pharaoh/commerce/industry_delivery.h"
#include "pharaoh/commerce/storage_delivery_destination.h"
#include "pharaoh/commerce/storage_queries.h"
#include "pharaoh/commerce/granary_repair.h"
#include "pharaoh/building/occupancy_query.h"
#include "pharaoh/map/road_access.h"
#include "pharaoh/ui/city_undo_live.h"
#include "pharaoh/population/house_image_refresh.h"
#include "pharaoh/scenario/scene_routing.h"
#include "pharaoh/commerce/warehouse_trade.h"
#include "pharaoh/platform/windows_city_ui.h"
#include "pharaoh/scenario/tutorial_complete.h"
#include "pharaoh/city/food_supply.h"
#include "pharaoh/city/food_rate.h"
#include "pharaoh/population/criminals.h"
#include "pharaoh/ui/cheat_actions.h"
#include "pharaoh/city/cell_collapse.h"
#include "pharaoh/editor/event_list.h"
#include "pharaoh/events/event_actions.h"
#include "pharaoh/events/event_followup.h"
#include "pharaoh/events/invasion_event.h"
#include "pharaoh/map/construction_region_images.h"
#include "pharaoh/map/surface_tiles.h"
#include "pharaoh/map/terrain_queries.h"
#include "pharaoh/military/invasion_launch.h"
#include "pharaoh/runtime/city_rotation.h"
#include "pharaoh/runtime/native_leaf_queries.h"
#include "pharaoh/runtime/sound_effect_request.h"
#include "pharaoh/ui/city_message_publish.h"
#include "pharaoh/walker/combat_init.h"
#include "pharaoh/commerce/empire_images.h"
#include "pharaoh/commerce/trade_mode_live.h"
#include "pharaoh/commerce/undo_store_probe.h"
#include "pharaoh/events/flood_change_event.h"
#include "pharaoh/events/gift_event.h"
#include "pharaoh/events/earthquake_tile.h"
#include "pharaoh/events/earthquake_step.h"
#include "pharaoh/events/request_due_months.h"
#include "pharaoh/military/legion_requests.h"
#include "pharaoh/military/request_recall_live.h"
#include "pharaoh/scenario/request_travel.h"
#include "pharaoh/simulation/disease.h"
#include "pharaoh/building/special_access.h"
#include "pharaoh/religion/effect_spawn_live.h"
#include "pharaoh/walker/target_extensions.h"
#include "pharaoh/walker/target_search_live.h"
#include "pharaoh/walker/tile_target_live.h"
#include "pharaoh/walker/animal_choices.h"
#include "pharaoh/walker/water_destination_live.h"
#include "pharaoh/map/building_access_queries.h"
#include "pharaoh/city/finance_money.h"
#include "pharaoh/population/house_services.h"
#include "pharaoh/building/farm_growth.h"
#include "pharaoh/building/industry_production.h"
#include "pharaoh/map/farm_tiles.h"
#include "pharaoh/building/dock_access.h"
#include "pharaoh/map/route_targets_and_paths.h"
#include "pharaoh/map/routing_search.h"
#include "pharaoh/map/vegetation_growth_live.h"
#include "pharaoh/city/health_rating_live.h"
#include "pharaoh/city/rating_updates.h"
#include "pharaoh/monuments/goal_score_live.h"
#include "pharaoh/monuments/pyramid_placement_tables.h"
#include <math.h>
#include "pharaoh/monuments/definitions.h"
#include "pharaoh/monuments/pyramid_images.h"
#include "pharaoh/scenario/definition_counts.h"
#include "pharaoh/scenario/scene_ui.h"
#include "pharaoh/simulation/culture_ratings.h"
#include "pharaoh/city/advisor_finance.h"
#include "pharaoh/ui/advisor_initialize.h"
#include "pharaoh/commerce/luxury_goods.h"
#include "pharaoh/commerce/trader_spawn.h"
#include "pharaoh/simulation/debt_bailout.h"
#include "pharaoh/core/x87_numeric.h"
#include "pharaoh/map/terrain_updates_live.h"
#include "pharaoh/runtime/walker_action_profile.h"
#include "pharaoh/scenario/mission_outcome_live.h"
#include "pharaoh/simulation/flood_list_process.h"
#include "pharaoh/simulation/flood_season_live.h"
#include "pharaoh/simulation/flood_season_updates.h"
#include "pharaoh/simulation/flood_tile_live.h"
#include "pharaoh/walker/update_cycle_live.h"
#include "pharaoh/walker/migrant_actions_live.h"
#include "pharaoh/walker/combat_steps.h"
#include "pharaoh/walker/service_actions_live.h"
#include "pharaoh/walker/herd_actions_live.h"
#include "pharaoh/walker/service_roam_live.h"
#include "pharaoh/walker/target_herd_live.h"
#include "pharaoh/map/animal_neighbor_live.h"
#include "pharaoh/population/service_provision.h"
#include "pharaoh/walker/route_direction_live.h"
#include "pharaoh/walker/route_to_destination_live.h"
#include "pharaoh/walker/service_dispatch_live.h"
#include "pharaoh/walker/terrain_check_live.h"
#include "pharaoh/walker/bedouin_live.h"
#include "pharaoh/walker/enemy_soldier_live.h"
#include "pharaoh/walker/lumberjack_live.h"
#include "pharaoh/walker/reed_gatherer_live.h"
#include "pharaoh/map/terrain_target_search.h"
#include "pharaoh/walker/route_closest.h"
#include "pharaoh/walker/hunter_live.h"
#include "pharaoh/walker/spear_live.h"
#include "pharaoh/walker/arrow_live.h"
#include "pharaoh/walker/bird_live.h"
#include "pharaoh/walker/locust_live.h"
#include "pharaoh/walker/fishing_boat_live.h"
#include "pharaoh/walker/wall_sentry_live.h"
#include "pharaoh/walker/warehouseman_live.h"
#include "pharaoh/walker/trader_live.h"
#include "pharaoh/walker/market_buyer_live.h"
#include "pharaoh/walker/predator_live.h"
#include "pharaoh/walker/soldier_live.h"
#include "pharaoh/walker/service_choices_live.h"
#include "pharaoh/monuments/royal_tomb_queries.h"
#include "pharaoh/monuments/resource_consumption_live.h"
#include "pharaoh/monuments/pyramid_entrance_tables.h"
#include "pharaoh/monuments/completion_live.h"
#include "pharaoh/monuments/pyramid_tile_query.h"
#include "pharaoh/monuments/scenario_slots.h"
#include "pharaoh/monuments/monument_laborer_checks.h"
#include "pharaoh/monuments/base_progress.h"
#include "pharaoh/monuments/build_requirements.h"
#include "pharaoh/rendering/monument_scene_data.h"
#include "pharaoh/walker/tomb_artisan_live.h"
#include "pharaoh/walker/hunter_target_live.h"
#include "pharaoh/platform/windows_cheats.h"
#include "pharaoh/platform/windows_editor.h"
#include "pharaoh/commerce/buyer_next_stop.h"
#include "pharaoh/commerce/buyer_load.h"
#include "pharaoh/commerce/bazaar_sources.h"
#include "pharaoh/commerce/export_yard_search.h"
#include "pharaoh/commerce/trader_records.h"
#include "pharaoh/commerce/ship_buy_from_yard.h"
#include "pharaoh/commerce/ship_sell_from_yard.h"
#include "pharaoh/commerce/yard_import_capacity.h"
#include "pharaoh/walker/fishing_live.h"
#include "pharaoh/walker/fishing_trade_live.h"
#include "pharaoh/building/walker_generation_live.h"
#include "pharaoh/walker/combat_reset.h"
#include "pharaoh/commerce/market_selection.h"
#include "pharaoh/commerce/market_storage_search.h"
#include "pharaoh/military/recruitment_live.h"
#include "pharaoh/military/academy_queries.h"
#include "pharaoh/military/shipwright_demand.h"
#include "pharaoh/walker/laborer_work_live.h"
#include "pharaoh/rendering/overlay_metrics.h"
#include "pharaoh/building/occupancy_query.h"
#include "pharaoh/simulation/industry_production.h"
#include "pharaoh/core/ring_queue.h"
#include "pharaoh/map/entertainer_distances.h"
#include "pharaoh/monuments/scenario_slots.h"
#include "pharaoh/military/boat_dock_states.h"
#include "pharaoh/walker/warship_helpers_live.h"
#include "pharaoh/walker/warship_patrol_live.h"
#include "pharaoh/platform/windows_ship_targets.h"
#include "pharaoh/core/dynamic_queue_growth.h"
#include "pharaoh/simulation/flood_end.h"
#include "pharaoh/ui/walker_phrase_live.h"
#include "pharaoh/commerce/storage_gathering_rank.h"
#include "pharaoh/walker/fireman_live.h"
#include "pharaoh/walker/combat_target_live.h"
#include "pharaoh/walker/chain_callbacks.h"
#include "pharaoh/walker/herd_target_live.h"
#include "pharaoh/walker/fishing_spot_live.h"
#include "pharaoh/walker/explosion_live.h"
#include "pharaoh/walker/noble_live.h"
#include "pharaoh/walker/tower_sentry_live.h"
#include "pharaoh/walker/market_trader_live.h"
#include "pharaoh/walker/priest_live.h"
#include "pharaoh/walker/caravan_donkey_live.h"
#include "pharaoh/walker/standard_bearer_live.h"
#include "pharaoh/walker/service_roamers_live.h"
#include "pharaoh/military/naval_behavior.h"
#include "pharaoh/walker/mummy_live.h"
#include "pharaoh/walker/plague_citizen_live.h"
#include "pharaoh/walker/frog_live.h"
#include "pharaoh/walker/law_walkers_live.h"
#include "pharaoh/walker/festival_priest_live.h"
#include "pharaoh/walker/sled_live.h"
#include "pharaoh/walker/sled_puller_live.h"
#include "pharaoh/monuments/pyramid_workers.h"
#include "pharaoh/monuments/pyramid_images.h"
#include "pharaoh/walker/carpenter_live.h"
#include "pharaoh/walker/laborer_live.h"
#include "pharaoh/walker/target_extensions.h"
#include "pharaoh/monuments/pyramid_level_wait_live.h"
#include "pharaoh/monuments/laborer_job_finders.h"
#include "pharaoh/monuments/pyramid_worker_dispatch.h"
#include "pharaoh/monuments/pyramid_frontier_sort.h"
#include "pharaoh/monuments/temple_worker_live.h"
#include "pharaoh/monuments/pyramid_block_work_live.h"
#include "pharaoh/monuments/pyramid_construction.h"
#include "pharaoh/monuments/undo_mausoleum_parts.h"
#include "pharaoh/runtime/ambient_select_live.h"
#include "pharaoh/runtime/sound_volume_step.h"
#include "pharaoh/runtime/sound_stream_fade.h"
#include "pharaoh/monuments/mausoleum_projection.h"
#include "pharaoh/building/kingdom_access.h"
#include "pharaoh/monuments/pyramid_assign_worker.h"
#include "pharaoh/monuments/sphinx_work.h"
#include "pharaoh/monuments/abu_simbel_work.h"
#include "pharaoh/monuments/pyramid_work_tables.h"
#include "pharaoh/monuments/pyramid_demolition.h"
#include "pharaoh/core/crt_qsort.h"
#include "pharaoh/monuments/tomb_work_search.h"
#include "pharaoh/monuments/sun_temple_parts.h"
#include "pharaoh/monuments/tile_removal.h"
#include "pharaoh/monuments/complex_monument_tables.h"
#include "pharaoh/monuments/monument_objects.h"
#include "pharaoh/scenario/scene_monument_images.h"
#include "pharaoh/monuments/image_queries.h"
#include "pharaoh/monuments/monument_work_spots.h"
#include "pharaoh/walker/cross_country_setup.h"
#include "pharaoh/military/enemy_ship_queries.h"
#include "pharaoh/military/transport_boats.h"
#include "pharaoh/events/invasion_warning.h"
#include "pharaoh/walker/follow_and_attack_live.h"
#include "pharaoh/walker/ranged_attack_live.h"
#include "pharaoh/walker/navigation_live2.h"
#include "pharaoh/walker/combat_target_scan_live.h"
#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/core/percentage_scale.h"
#include "pharaoh/map/terrain_queries.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/walker/criminal_live.h"
#include "pharaoh/walker/target_extensions.h"
#include "pharaoh/map/reachability_variants.h"
#include "pharaoh/map/route_extensions.h"
#include "pharaoh/map/weighted_target_live.h"
#include "pharaoh/map/route_targets_and_paths.h"
#include "pharaoh/map/native_leaf_queries.h"
#include "pharaoh/map/routing_search.h"
#include "pharaoh/walker/projectile_target_live.h"
#include "pharaoh/walker/soldier_tick_live.h"
#include "pharaoh/walker/sound.h"
#include "pharaoh/ui/sidebar_layout.h"
#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/platform/windows_city_ui.h"
#include "pharaoh/military/formation_counts.h"
#include "pharaoh/military/army_update.h"
#include "pharaoh/military/enemy_queries.h"
#include "pharaoh/ui/unit_command_ui.h"
#include "pharaoh/map/reachability_variants.h"
#include "pharaoh/map/route_extensions.h"
#include "pharaoh/events/event_month_tick.h"
#include "pharaoh/events/event_wrappers.h"
#include "pharaoh/religion/god_mood_live.h"
#include "pharaoh/runtime/simulation_tick.h"
#include "pharaoh/map/construction_footprint.h"
#include "pharaoh/map/water_lift_propagation.h"
#include "pharaoh/map/house_water.h"
#include "pharaoh/population/food_supply_query.h"
#include "pharaoh/building/farm_harvest.h"
#include "pharaoh/simulation/industry_production.h"
#include "pharaoh/simulation/industry_queries.h"
#include "pharaoh/ui/building_info_industry_live.h"
#include "pharaoh/city/taxes.h"
#include "pharaoh/map/desirability_rebuild.h"
#include "pharaoh/map/service_visit.h"
#include "pharaoh/military/formation_morale_live.h"
#include "pharaoh/population/migration.h"
#include "pharaoh/population/culture_metrics.h"
#include "pharaoh/population/player_census_live.h"
#include "pharaoh/scenario/saved_game_initialize.h"
#include "pharaoh/scenario/saved_scene_native.h"
#include "pharaoh/scenario/scenario_metadata.h"
#include "pharaoh/simulation/day_tick.h"
#include "pharaoh/simulation/finance_calendar.h"
#include "pharaoh/simulation/tick_phases.h"
#include "pharaoh/military/native_orders.h"
#include "pharaoh/military/formation_create_live.h"
#include "pharaoh/military/formation_spawn_live.h"

enum {
    MISSING_ARMIES = 1u << 0, MISSING_GODS = 1u << 1, MISSING_SOUND = 1u << 3,
    MISSING_GOD_EFFECT = 1u << 2, MISSING_INVASION = 1u << 4,
    MISSING_WALKER = 1u << 5, MISSING_MONUMENT_ANIMATION = 1u << 6,
    MISSING_RATINGS = 1u << 7, MISSING_AUTOSAVE = 1u << 8,
    MISSING_OUTCOME = 1u << 11, MISSING_EARTHQUAKE = 1u << 12,
    MISSING_FARM_WARNING = 1u << 13,
    MISSING_MESSAGE = 1u << 9, MISSING_TUTORIAL = 1u << 10
};

/* Runtime-only native globals (not part of the saved chunks). */
typedef struct PharaohSimulationRuntimeGlobals {
    int32_t phase_flag;            /* 0x00F53FD0 */
    int32_t sound_playing;         /* 0x00F55B94 */
    uint32_t flag_78d784;          /* 0x0078D784 */
    uint32_t tick47[4];            /* 0x0078D5C8/0x0078D5CC/0x0078D5DC/0x0078D5E0 */
    uint8_t autosave_done;         /* 0x00E3908C */
    int32_t undo_ready;            /* 0x00BC968C */
    uint32_t event_popup;          /* 0x00E950DC */
    int32_t service_decay_counter; /* 0x00BCA344 */
    int32_t event_counters[20];    /* 0x00E95124..0x00E95170 */
    uint8_t tomb_material_requests[4]; /* 0x006F936C/6F5694/6DEA2C/6E91D4 */
    int32_t map_width, map_height; /* 0x00BCA2D0/0x00BCA2D4 */
    int32_t well_count, well_index; /* 0x0078D7F0/0x0078D7F4 when not saved */
    int32_t desirability_mark;      /* 0x00BC9768 */
    uint32_t fire_spread_direction; /* 0x0078D808, not in a saved chunk */
    int32_t highest_walker;         /* 0x00BCD5F0, rebuilt from the walker table */
    uint8_t farm_schedule[10];      /* 0x00BCA350 */
    int32_t criminal_tick;          /* 0x00978D80 when not saved */
    int32_t menu_item_counts[PHARAOH_TUTORIAL_MENU_BUTTON_COUNT]; /* 0x006FDC58 */
    uint32_t food_editor_active;    /* 0x00784BBC when not saved */
    uint32_t tile_rows, tile_columns; /* 0x00BC9738/0x00BC973C */
    uint32_t search_tile;           /* ring actor search cursor */
    int32_t build_rotation;         /* 0x00BC9714, owned by construction UI natively */
    uint32_t ferry_state, first_ferry; /* 0x00BCA310/0x00BC9800 until the runtime binds */
    PharaohBuildingRepairQueueEntry repair_queue[10]; /* 0x009783C0 when not saved */
    int32_t expansion_x, expansion_y; /* 0x0078D770/0x0078D76C */
    uint32_t stock_totals[12];      /* 0x0078D590 */
    int32_t soldiers_available;     /* 0x00BCB9AC when not saved */
    int32_t special_spawned;        /* 0x0078D584 when not saved */
    uint8_t generation_reset;       /* 0x00BCA348 when not saved */
    int32_t gather_resource;        /* 0x0078D58C when not saved */
    int32_t priest_names[5];        /* 0x00D056A0..0x00D056B0 */
    int32_t flood_state;            /* copy of 0x00D386D4 for the laborer search */
    /* Command-window ship selection 0x00D05700/04/08/0C: owned by the city
       construction host; no selection reaches the simulation yet. */
    int32_t selected_transport, selected_warship, transport_selected, warship_selected;
    int32_t house_cursor, house_status, routing_dirty; /* 0x0078D838/0x0078D7E4/0x0078D588 */
    int32_t houses_frozen;          /* 0x00978D70 when not saved */
    uint32_t negative_influence;    /* 0x00EADCD4 when not saved */
    int32_t building_tool;          /* 0x00BC9690 when not saved */
    int32_t current_walker_id;      /* 0x00D056F8, not in a saved chunk */
    uint8_t flood_revalidation;     /* 0x00BCA30C when not saved */
    uint32_t placement_cursor, undo_cursor; /* 0x00BC9728/0x00BC9684 when not saved */
    int32_t undo_ticks, tiles_out_of_range; /* 0x00BC9688/0x00BC9734 when not saved */
    int32_t last_fire_tick, last_collapse_tick, fire_message_flag; /* 0x00E950F0/EC/E0 */
    int32_t fire_count, collapse_count; /* 0x00E95178/0x00E9517C when not saved */
    int32_t dock_count, obelisk_state, burning_count; /* 0x00BCB9B0/0x00775678/0x0078D7FC, not saved */
    int32_t paved_refresh_pending;  /* 0x0077567C when not saved */
    uint32_t roads_placed;          /* 0x00BC971C */
    uint8_t zero_byte;
    uint8_t vegetation_found[4];    /* 0x00978D98..0x00978D9B */
    PharaohAnimationTickCounters animation; /* 0x00D3B40C..0x00D3B430 */
    uint32_t active_walkers;        /* 0x00D056F4 */
    int32_t walker_move_mode;       /* 0x00BCD5E8 */
    uint32_t service_row, service_column, service_cursor; /* 0x00D3B4E0/E4, 0x00BC9768 scratch */
    uint32_t bridge_turn;           /* 0x00BC96C8, written by the rotation 0x00409EB0 */
    int32_t maximum_crime, maximum_tax; /* 0x009AB9DC/0x009AB9E8 */
    int32_t maximum_wall, maximum_nearby; /* 0x009AB9E0/0x009AB9E4 */
    uint32_t roam_choices[8];       /* 0x00BC97C0 */
    int32_t animal_result_y;        /* 0x00D3B4E0 search scratch */
    int32_t distance_x, distance_y; /* 0x00D3B4FC/0x00D3B4F8 distance scratch */
    int32_t walker_direction, walker_cart_direction; /* 0x00E94E00/0x00BCB9A0 */
    uint8_t reverse_path[500];      /* 0x00F533C8 */
    uint32_t adjacent_tile, adjacent_flags[8]; /* 0x00BC9768/0x00BC97C0 flood scratch */
    int32_t recede_tick, last_recede_tick; /* 0x005DF75C/0x005DF760, native initial -1 */
    double flood_year_scale;        /* 0x00D05718 */
    uint8_t population_failure, force_win; int8_t outcome; /* 0x00EA17FC/0x00E38DD8/0x00E38DD9 */
    uint8_t outcome_flags[3];
    int32_t outcome_tool, outcome_video, victory_alternate; /* 0x006059E8/0x00F54118/0x00E3907C */
    int32_t dock_warning_timer;     /* 0x00E9519C, runtime only */
    uint8_t invasion_search_flag;   /* 0x0078A634, outside the saved chunk */
    int32_t current_event_index;    /* 0x005D9A40, native initial -1 */
    int32_t culture_lowest, culture_lowest_index, culture_bonus; /* 0x005C9348/0x00705738/0x00705734 */
    int32_t lift_count, lift_cursor; /* 0x0078D83C/0x0078D840 */
    int32_t lift_orientation, lift_raw_orientation; /* 0x00BC96DC/0x00BC96D8 scratch */
    int32_t canal_queue[1000], canal_head, canal_tail; /* 0x0078C414/410/40C */
    int32_t candidate_count;        /* 0x0096E6B0 search scratch */
    int32_t enemy_count;            /* 0x00BCA844 constable scratch */
    int32_t enemy_ids[100];         /* 0x00BCA6B4 constable scratch */
    int32_t enemy_offsets[100];     /* 0x00BCA524 constable scratch */
    int32_t candidate_tiles[4000];  /* 0x0096E6B4 search scratch */
    int32_t candidate_buildings[4000]; /* 0x00972534 search scratch */
    int32_t route_source, route_tail, route_head; /* 0x00EAE004/008/00C search scratch */
    uint8_t deferred_visits[PHARAOH_ANIMAL_ROUTING_QUEUE_LENGTH]; /* 0x00EAE010 */
    int32_t formation_event_ids[49]; /* 0x00BCA45C scratch of 0x004B7C80 */
    uint8_t formation_event_flags[49]; /* 0x00BCA428 scratch of 0x004B7C80 */
    int32_t win_house_count;        /* 0x00EADB28, stored by 0x004F6AD0, not saved */
    /* The god-effect cells outside the saved chunks. */
    int32_t plague_house, plague_active; /* 0x0070E12C/0x0070E138 */
    int32_t malaria_house, disease_house; /* 0x0070E128/0x0070E124 */
    int32_t malaria_pending, disease_pending; /* 0x0070E134/0x0070E130 */
    int32_t workshop_gold[2];            /* gold delivered/total; Ptah never adds gold */
    uint8_t mummy_revenge;               /* 0x00EA137C when not saved */
    int32_t ranged_target_x, ranged_target_y; /* 0x00D3B4E4/0x00D3B4E0 soldier scratch */
    int32_t ranged_limit;                /* 0x00BCD5EC */
    int32_t weighted_route_count;        /* 0x00EADFD8, weighted route searches */
    int32_t army_totals[4];              /* copy of 0x00D05630..0x00D0563C for 0x004B8CF0 */
    int32_t soldier_strength_ticks;      /* 0x00D0562C */
    int32_t legion_move_offsets[16];     /* 0x00BCA360 */
    int32_t legion_result_x, legion_result_y; /* 0x00BCB9A8/0x00BCB9A4 */
    uint32_t walker_sound_enabled;       /* closed gate while the walker catalog is not loaded */
    PharaohSidebarClipPositions sidebar_edges; /* 0x00F53F64/0x00F53F60 */
    int32_t sidebar_expanded;            /* 0x00F53F78 before the city UI exists */
    PharaohDigitalSoundRequest walker_sound_request; /* 0x00E92DA8 */
    uint32_t math_bypass;                /* 0x012663C0 */
    int32_t math_errno;                  /* 0x01266430 */
} PharaohSimulationRuntimeGlobals;

struct PharaohWindowsSimulation {
    PharaohWindowsStartupHost *host;
    PharaohMissionScene *scene;
    const PharaohSavedSceneStorage *saved;
    PharaohSimulationRuntimeGlobals g;
    PharaohTickPhaseContext tick;
    PharaohTickPhaseOperations tick_ops;
    PharaohDayTickContext day;
    PharaohDayTickOperations day_ops;
    PharaohLifecycleContext lifecycle;
    PharaohMigrationContext migration;
    PharaohDisplacedPopulationContext displaced;
    PharaohHousingWarningContext migration_warnings;
    int32_t (*autosave)(void *user, const char *file); /* 0x004D4E20 writer */
    int32_t ambient_stream_current; /* 0x00F55B80 (zero-initialized) */
    PharaohWindowsTombImages tomb_overlay_images[4];
    PharaohCityOverlayRefreshContext tomb_overlay;
    void *autosave_user;
    PharaohServiceVisitDecayState service_decay;
    PharaohNativeMapLeafContext map_leaf;
    PharaohDesirabilityRingContext desirability_rings;
    PharaohDesirabilityRebuildContext desirability;
    PharaohCityLaborContext labor;
    PharaohUnemploymentContext unemployment;
    PharaohWalkerTileChainContext tile_chain;
    PharaohCityRotationContext rotation;          /* map rotation 0x00409EB0 */
    PharaohCityRotationWalkerContext rotation_walkers;
    PharaohWalkerCreateContext walker_create;
    /* 0x00D05640 + 4 * slot: each counter is its own saved DWORD chunk. */
    int32_t *name_slots[PHARAOH_WALKER_NAME_COUNTER_COUNT];
    PharaohWalkerNameCounters name_counters;
    int names_ok;
    PharaohWindowsCityMessages messages;
    /* The city input's ship selection, NULL until it is bound. */
    const int32_t *selected_transport, *transport_active, *selected_warship, *warship_active;
    PharaohInfoIndustryLiveContext industry_info;
    PharaohFoodSupplyQueryContext food;
    PharaohMapHouseWaterContext house_water;
    PharaohFarmGrowthContext farm_growth;
    PharaohIndustryProductionContext production;
    PharaohIndustryProductionOperations production_ops;
    PharaohCriminalContext criminals;
    PharaohTutorialMenuCountsContext menu_counts;
    PharaohTutorialCompletionContext tutorial;
    PharaohTutorialMissionMessagesContext tutorial_messages;
    PharaohTempleWageBonusContext food_requested_city, food_selected_city;
    PharaohFoodRateContext food_rate;
    PharaohCityFoodContext food_player_one;
    PharaohCityFoodUpdateContext food_update;
    PharaohWarehouseTradeContext warehouse;
    PharaohMapBuildingTilesContext tiles;
    PharaohHouseHealthContext health;
    PharaohBuildingAllocationContext allocation;
    PharaohHouseMergeContext merge;
    PharaohHouseImageRefreshContext image_refresh;
    PharaohHouseEconomyContext economy;
    PharaohHouseEvolveContext evolve;
    PharaohHouseConsumptionContext consumption;
    PharaohFerryContext ferry;
    PharaohFerryLive ferry_walker;                 /* type 76 */
    PharaohWaterTargetContext fishing_water;
    PharaohFishingBoatLive fishing_boat;           /* type 25 */
    PharaohWalkerTargetLive wall_target;
    PharaohWallSentryLive wall_sentry;             /* type 42 */
    PharaohWaterTargetContext storage_distance;    /* 0x0045DC50 */
    PharaohStorageSourceContext storage_source;    /* 0x0045BB50 */
    PharaohStorageGatheringContext gathering;      /* 0x0045B880 */
    PharaohStorageGatheringOperations gathering_ops;
    uint32_t picked_food;                          /* 0x0078D99C */
    PharaohWarehousemanLive warehouseman;          /* type 9 */
    PharaohWalkerPhraseContext trade_checks;       /* 0x004434E0..0x0045D180 */
    PharaohTraderYardContext trader_yard;          /* 0x004450C0 */
    PharaohTraderYardOperations trader_yard_ops;
    int32_t trade_scratch[2][36];                  /* 0x00775780, 0x007756F0 */
    const PharaohTradePrice *trade_prices;         /* 0x005D2C48 */
    PharaohTraderWalkerLive trader;                /* types 19 and 58 */
    PharaohWaterTargetContext ship_water;          /* 0x004808A0, 0x004809B0 */
    int32_t ship_blocked_messages;                 /* 0x00E95184 */
    PharaohTradeShipLive trade_ship;               /* type 20 */
    PharaohImportYardContext import_yard;          /* 0x00445670 */
    PharaohImportYardOperations import_yard_ops;
    PharaohExportYardContext export_yard;          /* 0x00445AC0 */
    PharaohExportYardOperations export_yard_ops;
    PharaohYardImportContext yard_import;          /* 0x004454D0 */
    PharaohFishingTradeLive dock_import;           /* 0x00495840 */
    PharaohFishingContext dock_export;             /* 0x00495950 */
    PharaohShipBuyContext ship_buy;                /* 0x00445980 */
    PharaohShipBuyOperations ship_buy_ops;
    PharaohShipSellContext ship_sell;              /* 0x00445E50 */
    PharaohShipSellOperations ship_sell_ops;
    PharaohDockPusherLive dock_pusher;             /* type 38 */
    PharaohBazaarSourceContext bazaar_sources;     /* 0x00456760 */
    PharaohBazaarSourceOperations bazaar_source_ops;
    PharaohBuyerLoadContext buyer_load;            /* 0x00496C70/0x00496DE0 */
    PharaohBuyerDispatchContext buyer_dispatch;    /* 0x00495CF0 */
    PharaohBuyerDestinationContext buyer_destination; /* 0x00495C10 */
    PharaohBuyerNextStopBindings buyer_next;       /* 0x00496060 */
    PharaohMarketBuyerLive market_buyer;           /* type 39 */
    PharaohWorkCampContext gen_camp;
    PharaohGuildSpawnContext gen_guild;
    PharaohFarmHarvestContext gen_farm;
    PharaohMapTerrainView gen_map;
    PharaohWaterSupplyImageContext gen_water_supply;
    PharaohRecruiterSpawnContext gen_recruiter;
    PharaohWalkerCombatResetContext gen_combat_reset;  /* 0x00461F90 */
    PharaohMarketImageContext gen_market_image;        /* 0x004673C0 */
    PharaohMarketStorageSearchContext gen_market_search; /* 0x00456FC0 */
    PharaohYardDispatchContext gen_yard;               /* 0x0045BF00 */
    PharaohYardDispatchOperations gen_yard_ops;
    PharaohRecruitmentLiveContext gen_recruitment;     /* 0x004B70C0 */
    PharaohLaborerWorkLive gen_laborer;                /* 0x004BEEB0 */
    PharaohLaborerWorkOperations gen_laborer_ops;
    PharaohWalkerGenerationLive generation;            /* 0x00462180 */
    PharaohBoatDockContext boat_dock;                  /* 0x004A4950/0x004A4A80 */
    PharaohWarshipHelpersLive warship_helpers;
    PharaohWarshipPatrolLive warship_patrol;           /* 0x004A6300 */
    PharaohTransportShipLive transport_ship;           /* type 77 */
    PharaohWarshipLive warship;                        /* type 78 */
    int generation_bound;
    int32_t *gen_image_grid;                           /* 0x00B7482C */
    const int32_t (*gen_groups)[2];                    /* 0x00F55BB4 */
    const PharaohBuildingStorageRecord *gen_yard_storages; /* 0x007900B8 */
    struct {                                           /* 0x00456FC0 search scratch */
        int32_t counts[27], nearest[27];               /* 0x0096E644, 0x0089B6D8 */
        int32_t tiles[27 * 4000], storages[27 * 4000]; /* 0x0089B744, 0x00904EC4 */
    } market_scratch;
    PharaohFerryMapContext ferry_shore;
    PharaohFerryMapContext ferry_map; /* landing routes of 0x0047CBD0 */
    PharaohFerryBoardingContext ferry_boarding;
    PharaohTransportUnloadLive ferry_unload;
    const PharaohFormationValueRow *ferry_rows;    /* 0x009784DC */
    struct {                                       /* type 4 */
        PharaohCartPusherLive live;
        PharaohCartImageContext image;
        PharaohDeliveryDestinationLive destination;
        PharaohDeliveryFinishLive finish;
        PharaohIndustryDeliveryContext industry;
        PharaohIndustryDeliveryOperations industry_ops;
        PharaohFoodDestinationContext food;        /* .base: storage yard search */
        PharaohStorageDestinationOperations storage_ops;
        PharaohFoodDestinationOperations food_ops;
        PharaohStorageWithdrawContext stock;
        PharaohCityUndoStorageContext storage;
        uint8_t *tutorial_flags;                   /* 0x007027B8 */
        int32_t understaffed;                      /* 0x00D05628 */
    } cart;
    PharaohCrossCountryRoamerLive cross_roamer;   /* types 7 and 8 */
    PharaohEntertainerLive entertainer;           /* types 15-18 and 105 */
    PharaohEntertainerDestinationContext entertainer_venue;
    PharaohRouteTilePlacementContext roads;
    PharaohConstructionCommitContext undo_commit;
    PharaohCityUndoLiveContext undo_live;
    PharaohCityUndoPlayerExtras undo_extras[8];
    PharaohWaterRoutingContext water_routing;
    PharaohWaterRoutingContext legion_water; /* water line over the route search scalars */
    PharaohDockAccessContext dock_access;
    PharaohWaterTargetContext fighting;
    PharaohAnimalRoutingContext land_routing;
    PharaohVegetationGrowthLive vegetation;
    PharaohBuildingFootprintMap lift_footprint;
    PharaohWaterLiftImageState lift_image;
    PharaohFloodCanalContext canals;
    PharaohConstructionFootprintContext lift_placement;
    PharaohWaterLiftContext lifts;
    PharaohWaterLiftOperations lift_ops;
    PharaohMapWaterSearch flood_search;
    PharaohFloodEndContext flood_end;
    PharaohFloodTileLiveContext flood_tile;
    PharaohFloodProcessOperations flood_process;
    PharaohFloodSeasonNumeric flood_numeric;
    PharaohFloodSeasonContext flood_begin;
    PharaohFloodSeasonLive flood_season;
    PharaohUndoTickLive undo_timer;
    PharaohWalkerUpdateCycleLive walker_cycle;
    PharaohWalkerContactContext walker_contact;
    PharaohWalkerMotionContext walker_motion;
    PharaohSecondaryRoadContext secondary_road;
    PharaohRoutePathBindings route_paths;
    PharaohRouteBacktrackContext route_backtrack;
    PharaohRouteDestinationLive route_destination;
    PharaohNativeOrderRouteContext legion_route; /* 0x00518400 for terrain usage 9 */
    PharaohWalkerRouteDirectionContext route_direction;
    PharaohTerrainCheckLive terrain_check;
    PharaohWalkerServiceDispatch walker_service;
    PharaohWallServiceLive walker_wall;
    PharaohNearbyServiceContext walker_nearby;
    PharaohDiseaseUpdateContext disease;
    struct GodEffectBinding *active_gods; /* the binding of a running health update */
    PharaohWalkerRouteTickLive route_tick;
    PharaohSpeedScheduleContext walker_speed;
    PharaohMigrantActionContext migrants;
    PharaohServiceActionContext services;
    PharaohServiceRoamingOperations roam_ops;
    PharaohServiceRoamingContext roaming;
    PharaohWalkerMeleeContext roam_melee;
    PharaohFormationCountContext soldier_formations;
    PharaohWalkerSoundContext walker_sound;
    PharaohAmbientTileLive ambient;
    PharaohCityPixelHit *ambient_hit; /* the mouse hit 0x0070E3F8 */
    PharaohCrtMathEnvironment walker_math;
    PharaohProjectileCreateContext projectiles;
    PharaohProjectilePathContext projectile_path;
    PharaohProjectileTargetLive ranged_target;
    PharaohSoldierTickContext soldier;
    PharaohEnemySoldierLive enemy_soldier;
    PharaohBedouinLive bedouin;
    PharaohEnemyQueryContext army_enemy;
    PharaohLegionNativeContext army_legion;
    PharaohArmyOperations army_operations;
    PharaohArmyUpdateContext army;
    PharaohTerrainTargetSearch terrain_targets;
    PharaohLumberjackLive lumberjack;
    PharaohReedGathererLive reed_gatherer;
    PharaohClosestRouteContext closest_route;
    PharaohCriminalTargetLive criminal_target;
    PharaohThiefLive thief;
    PharaohTombRobberLive tomb_robber;            /* type 24 */
    PharaohRobberTargetContext robber_target;
    PharaohSpecialEntryMap robber_pyramid;
    PharaohWindowsTombImageBinder tomb_images;
    void *tomb_images_data;
    /* Royal tomb job objects 0x006F9320/0x006F5648/0x006DE9E0/0x006E9188: the
       host keeps their fetch flag (+0x4C); the rest is the bound C below. */
    PharaohMonumentJobObject tomb_jobs[4];
    uint8_t tomb_fetch[4];
    PharaohMonumentLaborerContext monument_laborer;
    PharaohMonumentStageContext monument_stage;
    PharaohTombArtisanLive tomb_artisan;          /* type 108 */
    PharaohHerdTargetContext hunter_prey;
    PharaohHunterLive hunter;
    PharaohSpearLive spear;
    PharaohArrowLive arrow;                       /* types 59 and 61 */
    PharaohBirdLive bird;                         /* type 68 */
    PharaohPredatorLive predator;                 /* types 82-84, 102-104 */
    PharaohSoldierLive player_soldier;            /* types 11-13 */
    PharaohLocustLive locust;                     /* type 107 */
    PharaohFiremanLive fireman;                   /* type 10 */
    PharaohWalkerFireDispatchContext fire_dispatch;
    PharaohFireSearchState fire_search;           /* 0x0078D7F8/0x0078D800 scratch */
    PharaohJavelinLive javelin;                   /* type 60 */
    PharaohBallistaLive ballista;                 /* type 62 */
    PharaohCombatTargetContext combat_target;
    PharaohWalkerChainCallbackContext chain_callbacks;
    PharaohFishingSpotLive fishing_spot;
    PharaohExplosionLive explosion;
    PharaohNobleLive noble;
    PharaohTowerSentryLive tower_sentry;
    PharaohMarketTraderLive market_trader;
    PharaohPriestLive priest;
    PharaohCaravanDonkeyLive caravan_donkey;
    PharaohStandardBearerLive standard_bearer;
    PharaohServiceRoamerLive service_roamer;
    PharaohStaticImageLive static_image;
    PharaohWaterTargetContext sentry_tiles;
    PharaohMapFlagLive map_flag;                  /* type 36 */
    PharaohRiverBoatLive river_boat;              /* type 37 */
    PharaohWaterDriftLive water_drift;            /* type 67 */
    PharaohWaterTargetContext drift_water;
    PharaohFormationSentryLive formation_sentry;  /* type 57 */
    PharaohNavalContext naval;
    PharaohEnemyShipContext enemy_ship;
    PharaohTransportContext naval_transport;
    PharaohWalkerNavigationLive2 naval_navigation;
    PharaohCombatTargetScanContext naval_scan;
    PharaohEnemyWarshipAttackLive naval_attack;
    PharaohRangedAttackLive naval_ranged;
    PharaohEventQueryContext naval_query;
    PharaohEventCalendarView naval_calendar;
    PharaohInvasionWarningContext naval_warning;
    PharaohNativeLegionOrderContext naval_orders;
    PharaohGodEffectContext patrol;
    PharaohMummyLive mummy;
    PharaohPlagueCitizenLive plague_citizen;
    PharaohShowmanRetireLive showman_retire;
    PharaohFrogLive frog;
    const int32_t (*misc_groups)[2];
    PharaohConstableLive constable;
    PharaohMagistrateLive magistrate;
    PharaohFestivalPriestLive festival_priest;
    PharaohMonumentWorkerMotionContext monument_motion;
    PharaohFollowerLive follower;
    PharaohSledLive sled;
    PharaohSledPullerLive sled_puller;
    /* Guild builders 79-81 (0x004A7600, 0x004A7EA0, 0x004A8800). */
    PharaohPyramidFrontierSortState frontier_sort;
    PharaohPyramidWorkerSelectionContext pyramid_selection;
    PharaohLaborerJobContext laborer_jobs;
    PharaohLaborerDispatchContext laborer_dispatch;
    PharaohLaborerPriorityLive laborer_priority;
    PharaohMonumentJobObject complex_jobs[4]; /* caesareum, lighthouse, library, Abu Simbel */
    uint8_t complex_fetch[4];
    PharaohMonumentCheckObject complex_checks[3];
    PharaohPyramidImageContext pyramid_images;
    PharaohPyramidDemolitionContext pyramid_demolition;
    PharaohPyramidConstructionContext pyramid_construction;
    PharaohPyramidEntryContext pyramid_entry;     /* 0x004F5F10 */
    PharaohPyramidPartsContext pyramid_parts;     /* 0x004EE780 */
    PharaohPyramidAssignContext pyramid_assign;
    PharaohPyramidWorkerDispatchContext pyramid_dispatch;
    PharaohTempleWorkerLive temple_worker;
    PharaohPyramidBlockWorkContext block_work;
    PharaohSphinxWorkContext sphinx_work;
    PharaohObeliskWorkContext obelisk_work;
    PharaohAbuSimbelWorkContext abu_simbel_work;
    PharaohCarpenterLive carpenter;
    PharaohBricklayerLive bricklayer;
    PharaohStonemasonLive stonemason;
    PharaohLaborerLive laborer;                   /* type 85, 0x004A98B0 */
    /* Sun temple work (0x00541DE0): its monument object, image update and work spots. */
    PharaohMonumentJobObject sun_temple_job;
    PharaohMonumentWorkSpotContext sun_temple_spots;
    PharaohSunTempleWorkContext sun_temple_work;
    /* Mausoleum images and work (0x004DFBB0, 0x004E0050). */
    /* Caesareum, lighthouse, library and Abu Simbel (complex_jobs order): their
       part records, image updates and work spots. */
    PharaohSceneMonumentImages *monument_images; /* scene-owned, shared with the loader */
    PharaohMonumentTileContext monument_tiles;
    PharaohLifecycleMonumentParts monument_parts;
    PharaohEditorTerrainKindState monument_terrain;
    PharaohMonumentWorkSpotContext complex_spots[3];
    PharaohServiceChoicesContext roam_choices;
    PharaohWalkerRoadTurnContext road_turn;
    PharaohServiceRoamContext roam;
    PharaohHouseServiceContext house_service;
    PharaohEditorTerrainKindContext animal_terrain;
    PharaohAnimalCandidateContext animal_candidate;
    PharaohAnimalNeighborLive animal_neighbor;
    PharaohMapRingActorSearch animal_search;
    PharaohHerdActionLive herd_react;
    PharaohHerdAnimalContext herd;
    int walkers_ok;
    PharaohMissionOutcomeLive outcome;
    PharaohSimulationTickOperations native_ops;
    PharaohSimulationTickContext native_tick;
    const uint8_t *elevation;       /* 0x00AB623C */
    int messages_bound;
    PharaohLaborTypeCategory labor_types[PHARAOH_BUILDING_MODEL_RECORD_COUNT];
    PharaohLaborBuildingModel labor_models[PHARAOH_BUILDING_MODEL_RECORD_COUNT];
    const uint32_t *yearly_imports_total, *yearly_exports_total;
    const uint32_t *interest_rate;
    PharaohCrtRandom *random;
    uint32_t *fire_spread_direction;
    int16_t house_ids[PHARAOH_BUILDING_RECORD_COUNT];
    int32_t house_count, house_index;
    uint64_t unbound_tick, unbound_day;
    uint32_t unbound_callbacks;
    /* Contexts of 0x0040A160, rebuilt by pharaoh_windows_simulation_bind_advisors. */
    PharaohCityTaxContext advisor_taxes;
    PharaohAdvisorFinanceContext advisor_finance;
    PharaohAdvisorReasonState advisor_reasons;
    PharaohFormationCountContext advisor_formations;
    PharaohCompletedMonumentContext advisor_monuments;
    PharaohCultureRatingContext advisor_culture;
    PharaohProsperityExplanationContext advisor_prosperity;
    PharaohKingdomExplanationContext advisor_kingdom;
};

static void *native(PharaohWindowsSimulation *s, PharaohSavedSceneNativeSymbol symbol,
    uint32_t bytes)
{
    return pharaoh_saved_scene_native_symbol(s->saved, symbol, bytes);
}

/* Native 0x005DA44C: nine (labor category, priority weight) pairs. */
static const PharaohLaborWeight labor_weights[9] = {
    {0, 4}, {1, 3}, {6, 2}, {3, 3}, {5, 1}, {8, 2}, {7, 1}, {2, 1}, {4, 1}};

_Static_assert(sizeof(PharaohBuildingModelRecord) == 40, "native model stride 0x28");

static void *native_or(PharaohWindowsSimulation *s, PharaohSavedSceneNativeSymbol symbol,
    uint32_t bytes, void *runtime)
{
    void *saved = native(s, symbol, bytes);
    return saved != NULL ? saved : runtime;
}

/* ---- industry production 0x00455900 (this = 0x00BCA350) ---- */

static void production_prepare_farms(void *data)
{
    PharaohWindowsSimulation *s = data;
    pharaoh_industry_update_month_schedule(s->g.farm_schedule,
        (const int32_t (*)[4])(const void *)
            pharaoh_mission_scene_program(s->scene)->farm_harvest_months,
        (uint32_t)*s->day.month, (uint32_t)*s->day.day);
}

static uint8_t production_floodplain_farm(void *data, int32_t building)
{
    PharaohWindowsSimulation *s = data;
    return (uint8_t)pharaoh_building_is_floodplain_farm(
        pharaoh_mission_scene_farm_query(s->scene), building);
}

static uint32_t production_resource_blocked(void *data, int32_t building)
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_building_resource_is_permitted(s->saved->view.buildings, building,
        s->labor.resource_flags);
}

static uint8_t production_paused(void *data, int32_t building)
{
    return pharaoh_farm_grow(&((PharaohWindowsSimulation *)data)->farm_growth, building);
}

static int32_t production_god_group(void *data, int32_t god)
{
    return pharaoh_building_group_index(((PharaohWindowsSimulation *)data)->saved->view.buildings,
        god);
}

static uint8_t production_temple_upgrade(void *data, int32_t god, int32_t level)
{
    return (uint8_t)pharaoh_temple_upgrade_present(
        ((PharaohWindowsSimulation *)data)->saved->view.buildings, god, (uint32_t)level);
}

static uint8_t production_is_farm(void *data, int32_t building)
{
    return (uint8_t)pharaoh_building_is_farm(
        ((PharaohWindowsSimulation *)data)->saved->view.buildings, building);
}

/* ---- money values 0x004684E0 / 0x0045A140 ---- */

/* Native 0x005DA498 (mansions by savings) and 0x005DA4F0 (palaces by treasury). */
static const PharaohFinanceMoneyShareRow mansion_shares[PHARAOH_FINANCE_SHARE_ROWS] = {
    {1, {0x4d, 0, 0, 0, 0}, 1}, {1, {0x4e, 0, 0, 0, 0}, 2}, {1, {0x4f, 0, 0, 0, 0}, 3}};
static const PharaohFinanceMoneyShareRow palace_shares[PHARAOH_FINANCE_SHARE_ROWS] = {
    {2, {0x56, 0x57, 0, 0, 0}, 2}, {1, {0xb8, 0, 0, 0, 0}, 3},
    {5, {0xbb, 0xbc, 0xbd, 0x54, 0x55}, 50}};

/* Native 0x005DA330. The last row's year-10 entry is index 50. */
static const int32_t debt_penalties[51] = {
    684, -2, -5, -7, -10, -15, -20, -27, -35, -47, -50,
    -3, -7, -12, -20, -30, -35, -40, -45, -50, -50,
    -5, -10, -20, -35, -50, -50, -50, -50, -50, -50,
    -10, -25, -40, -50, -50, -50, -50, -50, -50, -50,
    -15, -35, -50, -50, -50, -50, -50, -50, -50, -50
};

/* Low-byte native values at 0x005D199C; sentiment uses five difficulty rows. */
static const int32_t sentiment_base_mood[5] = {0x50,0x46,0x3c,0x37,0x32};

/* Native tables at 0x005DA544 and 0x005DA554, read from the pinned EXE
   (REA evidence ev_5fa9e52b / ev_749d6988). */
static const int32_t festival_percent[4] = {15,20,30,35};
static const int32_t festival_types[4][12] = {
    {51,53}, {24,25,26,27,28,29},
    {60,61,62,63,64,65,66,67,68,69,70,71},
    {31,30,33,32,36,34,33}
};

_Static_assert(sizeof(PharaohGodEffectBuilding)==sizeof(PharaohBuildingTypeRecord),
    "festival building view stride");
_Static_assert(sizeof(PharaohGodEffectWalker)==PHARAOH_WALKER_RECORD_SIZE,
    "festival walker view stride");

/* Match the live active-count rows consumed by 0x00461950 for its four
   native celebrant type lists. Other count rows are not observed by the
   festival call and are deliberately left zero. */
static void festival_active_counts(const PharaohBuildingTypeRecord *buildings,
    int32_t highest,int32_t counts[237])
{
    memset(counts,0,237u*sizeof(*counts));
    for(int32_t id=1;id<=highest;id++){
        const PharaohBuildingTypeRecord *b=&buildings[id];
        int32_t kind=b->building_type;
        if(b->state!=BuildingStateInUse&&b->state!=BuildingStateCreated)continue;
        if(b->house_size){if(b->house_population&&kind<237)++counts[kind];continue;}
        if((kind>=0x41&&kind<=0x45)||(kind>=0x9c&&kind<=0xa0)){
            if(pharaoh_building_follow_link(buildings,id)==id&&b->num_workers>0&&kind<237)
                ++counts[kind];
        }else if(kind==0x1e){
            if(pharaoh_building_follow_link(buildings,id)==id&&b->num_workers>0){
                ++counts[0x1f];++counts[0x1e];
            }
        }else if(kind==0x1f){
            if(pharaoh_building_follow_link(buildings,id)==id&&b->num_workers>0)
                ++counts[0x1f];
        }else if(kind==0x21){
            if(b->num_workers>0){++counts[0x1f];++counts[0x1e];++counts[0x21];}
        }else if(kind==0x20){
            if(b->num_workers>0)++counts[0x20];
        }else if(kind<237&&b->num_workers>0){
            ++counts[kind];
        }
    }
}

static uint32_t money_value(void *data, int32_t building)
{
    PharaohWindowsSimulation *s = data;
    return (uint32_t)pharaoh_city_finance_building_money_value(s->saved->view.buildings,
        building, s->saved->view.players[*s->tick.current_player].personal_savings,
        s->saved->view.players[*s->tick.current_player].treasury,
        mansion_shares, palace_shares,
        (const int32_t *)(const void *)pharaoh_mission_scene_counts(s->scene)->total);
}

/* ---- house culture 0x00454E20/0x00454FA0 and entertainment 0x004550E0 ---- */

static void building_desirability_step(PharaohWindowsSimulation *s)
{
    const PharaohBuildingDesirabilityContext desirability = {
        (uint8_t *)(void *)s->saved->view.buildings,
        s->lifecycle.highest_building_id, s->desirability_rings.desirability,
        s->elevation,
        pharaoh_mission_scene_surface(s->scene)->footprints
    };
    pharaoh_buildings_update_desirability(&desirability);
}

static void entertainment_step(PharaohWindowsSimulation *s)
{
    const PharaohEntertainmentCultureContext culture = {
        (const uint8_t *)(const void *)s->saved->view.buildings,
        (uint8_t *)(void *)s->saved->view.players, s->tick.current_player
    };
    pharaoh_entertainment_calculate_culture(&culture);
}

/* ---- house merge / evolve helpers (0x0046B840 family, 0x005DA3D4) ---- */

/* Native 0x005DA2C4 expansion deltas (x, y), 0x005DA2E4 neighbour offsets and
   0x005DA2F4 square tile offsets for 2x2/3x3/4x4 houses. */
static const int32_t expansion_deltas[8] = {0, 0, -1, -1, -1, 0, 0, -1};
static const int32_t expansion_directions[4] = {0, -229, -1, -228};
static const int32_t expansion_tiles[16] = {
    0, 1, 228, 229, 2, 230, 458, 457, 456, 3, 231, 459, 687, 686, 685, 684};

static PharaohWindowsSimulation *sim(void *data) { return data; }

static void debug_output(void *data, const char *message)
{
    (void)data;
    OutputDebugStringA(message); /* native call [0x0056F0F8] */
}

static int32_t merge_collect(void *data, int32_t house, int32_t tiles)
{
    PharaohWindowsSimulation *s = sim(data);
    return pharaoh_building_house_collect_expansion_stock(
        (PharaohHouseExpansionRecord *)(void *)s->saved->view.buildings, s->saved->view.terrain,
        s->saved->view.building_ids, expansion_tiles, pharaoh_mission_scene_geometry(s->scene)->grid_start,
        s->g.expansion_x, s->g.expansion_y, house, tiles, s->g.stock_totals);
}
static void merge_clear(void *data, int32_t house, int32_t x, int32_t y)
{ pharaoh_map_clear_building_tiles(&sim(data)->tiles, house, x, y); }
static void merge_place(void *data, int32_t house, int32_t x, int32_t y, int32_t w, int32_t h,
    int32_t image, int32_t flags)
{
    pharaoh_map_place_surface_square(pharaoh_mission_scene_surface(sim(data)->scene),
        (uint16_t)house, x, y, w, h, (uint32_t)image, (uint32_t)flags);
}
static int32_t merge_allocate(void *data, uint32_t player, int32_t type, int32_t x, int32_t y,
    int32_t a, int32_t b)
{ return pharaoh_building_allocate(&sim(data)->allocation, player, (uint32_t)type, x, y, a, b); }
static void refresh_gardens(void *data)
{ pharaoh_map_refresh_gardens(pharaoh_mission_scene_surface(sim(data)->scene)); }
static void merge_citizen_rect(void *data, int32_t x0, int32_t y0, int32_t x1, int32_t y1,
    int32_t flag)
{
    pharaoh_map_routing_update_citizen_rect(pharaoh_mission_scene_routing(sim(data)->scene),
        x0, y0, x1, y1, (uint8_t)flag);
}
static void merge_noncitizen_rect(void *data, int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    PharaohWindowsSimulation *s = sim(data);
    pharaoh_map_routing_update_land_noncitizen_rect(
        pharaoh_mission_scene_routing(s->scene), x0, y0, x1, y1);
}

static int32_t evolve_merge(void *data, int32_t house)
{ return pharaoh_house_try_merge(&sim(data)->merge, house); }
static int32_t evolve_refresh(void *data)
{ return pharaoh_house_refresh_selected_image(&sim(data)->image_refresh); }
static int32_t evolve_desirability(void *data, int32_t house)
{
    PharaohWindowsSimulation *s = sim(data);
    return pharaoh_house_check_desirability(s->saved->view.buildings, s->host->house_models, house);
}
static uint32_t evolve_requirements(void *data, int32_t house, uint32_t next)
{ return pharaoh_house_check_requirements(&sim(data)->economy, house, next); }
static void evolve_change(void *data, int32_t house, int32_t type)
{
    pharaoh_house_change_type_image(pharaoh_mission_scene_surface(sim(data)->scene),
        &pharaoh_house_image_initial_data, house, (int16_t)type);
}
static uint32_t evolve_can_expand(void *data, int32_t house, int32_t tiles)
{
    PharaohWindowsSimulation *s = sim(data);
    return pharaoh_building_house_can_expand(
        (PharaohHouseExpansionRecord *)(void *)s->saved->view.buildings, s->saved->view.terrain,
        s->saved->view.building_ids, expansion_directions, expansion_tiles, expansion_deltas,
        house, tiles, &s->g.expansion_x, &s->g.expansion_y);
}
static void evolve_split_neighbours(void *data, int32_t house, int32_t tiles)
{ pharaoh_house_split_neighbours(&sim(data)->merge, house, tiles); }
static void evolve_expand_2x2(void *data, int32_t house, int32_t people)
{ pharaoh_house_expand_to_2x2(&sim(data)->merge, house, (int16_t)people); }
static void evolve_expand_3x3(void *data, int32_t house, int32_t people)
{ pharaoh_house_expand_to_3x3(&sim(data)->merge, house, (int16_t)people); }
static void evolve_expand_4x4(void *data, int32_t house, int32_t people)
{ pharaoh_house_expand_to_4x4(&sim(data)->merge, house, (int16_t)people); }
static void evolve_split_2x2(void *data, int32_t house)
{ pharaoh_house_split_2x2(&sim(data)->merge, house); }
static void evolve_shrink_3x3(void *data, int32_t house)
{ pharaoh_house_shrink_3x3(&sim(data)->merge, house); }
static void evolve_shrink_4x4(void *data, int32_t house)
{ pharaoh_house_shrink_4x4(&sim(data)->merge, house); }

/* ---- lifecycle 0x004525F0 / fire 0x00468B70 / ruins 0x00469730 ---- */

/* 0x0047C480 and 0x00477A40 under a removed monument. */
static void monument_remove_tile(void *data, int32_t building, int32_t x, int32_t y)
{ pharaoh_map_clear_building_tiles(&sim(data)->tiles, building, x, y); }
static void monument_set_terrain(void *data, int32_t x, int32_t y, uint32_t terrain)
{ pharaoh_editor_terrain_set_rock_kind(&sim(data)->monument_terrain, x, y, terrain); }

/* The monument branches of the lifecycle 0x004525F0 over the scene's objects. */
static void bind_monument_tiles(PharaohWindowsSimulation *s)
{
    const PharaohSavedSceneViews *const v = &s->saved->view;
    const PharaohSavedGameGeometry *const geometry = pharaoh_mission_scene_geometry(s->scene);
    const PharaohMapSurfaceContext *const surface = pharaoh_mission_scene_surface(s->scene);
    PharaohSceneMonumentImages *const m = pharaoh_mission_scene_monument_images(s->scene);
    PharaohWindowsEditorCells *const editor = pharaoh_windows_editor_cells();
    const PharaohRoyalTombPartDesc *tombs[4];
    int32_t last_part[4];

    for (int32_t k = 0; k < 4; ++k) {
        const PharaohMonumentPlacementObject *const object = &m->tomb_placement[k];
        tombs[k] = (const PharaohRoyalTombPartDesc *)(const void *)object->parts;
        last_part[k] = (int32_t)*object->special_part; /* object +0x50 */
    }
    s->monument_terrain = (PharaohEditorTerrainKindState){.terrain = v->terrain,
        .grid_origin = (const uint32_t *)(const void *)&geometry->grid_start,
        .current_grid_offset = surface->current_tile, .same_kind = &editor->paint_blocked,
        .changed_kind = &editor->paint_changed};
    s->monument_tiles = (PharaohMonumentTileContext){
        .buildings = (const PharaohMonumentStageBuilding *)(const void *)v->buildings,
        .map_grid_start = &geometry->grid_start,
        .tile_rows = (int32_t *)(void *)&s->g.tile_rows,
        .tile_columns = (int32_t *)(void *)&s->g.tile_columns,
        .building_ids = v->building_ids, .terrain = v->terrain, .bitfields = v->properties,
        .canals = v->canal_water, .building_damage = v->building_damage_grid,
        .edge = v->edges, .sprite = (int16_t *)(void *)v->heat_grid,
        .small_tomb_descs = tombs[0], .medium_tomb_descs = tombs[1],
        .large_tomb_descs = tombs[2], .grand_tomb_descs = tombs[3],
        .small_last_part = last_part[0], .medium_last_part = last_part[1],
        .large_last_part = last_part[2], .grand_last_part = last_part[3],
        .remove_tile = monument_remove_tile, .set_terrain = monument_set_terrain,
        .user_data = s};
#define PART_SIZES(table) (const PharaohMonumentPartDesc *)(const void *)(table)
    s->monument_parts = (PharaohLifecycleMonumentParts){
        .library = PART_SIZES(&m->library_object.parts[0].preserved_word_2),
        .abu_simbel = PART_SIZES(&m->abu_simbel_object.parts[0].preserved_word_2),
        .caesareum = PART_SIZES(&m->caesareum_object.parts[0].preserved_word_2),
        .lighthouse = PART_SIZES(&pharaoh_lighthouse_parts[0].size)};
#undef PART_SIZES
    s->lifecycle.monument_tiles = &s->monument_tiles;
    s->lifecycle.monument_parts = &s->monument_parts;
}

/* ---- tutorial completion 0x00417AE0 ---- */

/* The completion redraws the live sidebar; it exists once the city UI opened. */
static int tutorial_ready(PharaohWindowsSimulation *s)
{
    const PharaohSidebarBackgroundState *state;
    const PharaohSidebarBackgroundOperations *operations;
    if (!s->messages_bound || !pharaoh_windows_city_ui_sidebar(s->host, &state, &operations))
        return 0;
    s->tutorial.sidebar = state;
    s->tutorial.sidebar_operations = operations;
    return 1;
}

/* ---- criminals 0x00469B90 ---- */

static void names_load(PharaohWindowsSimulation *s);
static void names_store(PharaohWindowsSimulation *s);

static void criminal_select_text(void *data, int32_t group, int32_t entry)
{
    pharaoh_text_select(&((PharaohWindowsSimulation *)data)->host->text_selection, group, entry);
}

/* 0x00D3B4E4/0x00D3B4E0 is one native result pair: the scene's area cells, which the
   road access map writes too. The host scratch pair stands in only without a surface. */
static int32_t *result_cell_x(PharaohWindowsSimulation *s)
{
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    return surface != NULL && surface->area_x != NULL ? surface->area_x : &s->g.ranged_target_x;
}

static int32_t *result_cell_y(PharaohWindowsSimulation *s)
{
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    return surface != NULL && surface->area_y != NULL ? surface->area_y : &s->g.ranged_target_y;
}

static int32_t criminal_road_within(void *data, int32_t x, int32_t y, int32_t size,
    int32_t distance)
{
    return (int32_t)pharaoh_map_road_exists_within_distance(
        pharaoh_mission_scene_access_map(((PharaohWindowsSimulation *)data)->scene),
        x, y, (uint32_t)size, distance);
}

static int32_t create_walker(void *data, uint8_t owner, int32_t type, int32_t x, int32_t y,
    int8_t direction)
{
    PharaohWindowsSimulation *s = data;
    int32_t id;
    names_load(s);
    id = pharaoh_walker_create(&s->walker_create, owner, type, x, y, direction);
    names_store(s);
    return id;
}

/* Gather the separately saved walker name counters before a step that may
   create walkers, and scatter them back afterwards. */
static void names_load(PharaohWindowsSimulation *s)
{
    for (int32_t i = 0; i < PHARAOH_WALKER_NAME_COUNTER_COUNT; ++i)
        s->name_counters.by_slot[i] = *s->name_slots[i];
}

static void names_store(PharaohWindowsSimulation *s)
{
    for (int32_t i = 0; i < PHARAOH_WALKER_NAME_COUNTER_COUNT; ++i)
        *s->name_slots[i] = s->name_counters.by_slot[i];
}

static int32_t highest_building(PharaohWindowsSimulation *s)
{
    const int32_t *highest = native(s, PHARAOH_SCENE_NATIVE_HIGHEST_BUILDING, 4);
    return highest != NULL ? *highest : 0;
}

/* ---- day tick (0x00452370) ---- */

static int init_step(PharaohWindowsSimulation *s, int32_t step)
{
    return pharaoh_mission_scene_run_init_step(s->scene, step) != 0;
}

static void finance_load(const PharaohWindowsSimulation *s, PharaohFinanceLedger *f)
{
    const PharaohScenarioPlayerRuntime *city=&s->saved->view.players[*s->tick.current_player];
    memset(f,0,sizeof *f);
    f->treasury=city->treasury; f->worker_count=(uint32_t)city->labor_employed;
    f->wage_rate=city->wage_rate; f->wages_current_year=city->wages_current_year;
    f->wages_previous_year=city->wages_previous_year; f->wage_units_current_year=(uint32_t)city->wage_units_current_year;
    f->wage_units_previous_year=(uint32_t)city->wage_units_previous_year; f->trade_income_current_year=city->trade_income_current_year;
    f->trade_income_previous_year=city->trade_income_previous_year; f->trade_expense_current_year=city->trade_expense_current_year;
    f->trade_expense_previous_year=city->trade_expense_previous_year; f->construction_current_year=city->construction_current_year;
    f->construction_previous_year=city->construction_previous_year; f->interest_current_year=city->interest_current_year;
    f->interest_previous_year=city->interest_previous_year; f->salary_value=(uint32_t)city->salary;
    f->salary_enabled=(uint32_t)city->salary_enabled; f->salary_current_year=city->salary_current_year;
    f->salary_previous_year=city->salary_previous_year; f->salary_total=(uint32_t)city->personal_savings;
    f->sundries_current_year=city->sundries_current_year; f->sundries_previous_year=city->sundries_previous_year;
    f->festival_cost_current_year=city->festival_cost_current_year;
    f->festival_cost_previous_year=city->festival_cost_previous_year;
    f->festival_events_current_year=(uint32_t)city->festival_events_current_year;
    f->requests_festivals_current_year=(uint32_t)city->special_expenses_current_year;
    f->requests_festivals_previous_year=(uint32_t)city->special_expenses_previous_year;
}

static void finance_store(PharaohWindowsSimulation *s, const PharaohFinanceLedger *f)
{
    PharaohScenarioPlayerRuntime *player=&s->saved->view.players[*s->tick.current_player];
    player->treasury=f->treasury; player->wages_current_year=f->wages_current_year;
    player->wages_previous_year=f->wages_previous_year; player->wage_units_current_year=(uint32_t)(f->wage_units_current_year);
    player->wage_units_previous_year=(int32_t)(f->wage_units_previous_year); player->trade_income_current_year=f->trade_income_current_year;
    player->trade_income_previous_year=f->trade_income_previous_year; player->trade_expense_current_year=f->trade_expense_current_year;
    player->trade_expense_previous_year=f->trade_expense_previous_year; player->construction_current_year=f->construction_current_year;
    player->construction_previous_year=f->construction_previous_year; player->interest_current_year=f->interest_current_year;
    player->interest_previous_year=f->interest_previous_year; player->salary_current_year=f->salary_current_year;
    player->salary_previous_year=f->salary_previous_year; player->personal_savings=(int32_t)(f->salary_total);
    player->sundries_current_year=f->sundries_current_year; player->sundries_previous_year=f->sundries_previous_year;
    player->festival_cost_current_year=f->festival_cost_current_year;
    player->festival_cost_previous_year=f->festival_cost_previous_year;
    player->festival_events_current_year=(uint32_t)(f->festival_events_current_year);
    player->special_expenses_current_year=(uint32_t)(f->requests_festivals_current_year);
    player->special_expenses_previous_year=(uint32_t)(f->requests_festivals_previous_year);
}

static void finance_step(PharaohWindowsSimulation *s, PharaohDayTickStep step)
{
    PharaohFinanceLedger f;
    const PharaohScenarioPlayerRuntime *city=&s->saved->view.players[*s->tick.current_player];
    finance_load(s,&f);
    switch(step) {
    case DayStepWages: pharaoh_finance_pay_monthly_wages(&f); break;
    case DayStepInterest:
        pharaoh_finance_pay_monthly_interest(&f,s->saved->view.buildings,
            (uint16_t)city->temple_complex_enabled,(int32_t)(uint32_t)city->temple_complex_building_id,*s->interest_rate);
        break;
    case DayStepSalary: pharaoh_finance_pay_monthly_salary(&f); break;
    case DayStepRollWages: pharaoh_finance_rollover_wages(&f); break;
    case DayStepRollTrade: pharaoh_finance_rollover_trade(&f); break;
    case DayStepRollConstruction: pharaoh_finance_rollover_construction(&f); break;
    case DayStepRollInterest: pharaoh_finance_rollover_interest(&f); break;
    case DayStepRollSalary: pharaoh_finance_rollover_salary(&f); break;
    case DayStepRollSundries: pharaoh_finance_rollover_sundries(&f); break;
    case DayStepRollRequests: pharaoh_finance_rollover_requests_festivals(&f); break;
    default: return;
    }
    finance_store(s,&f);
}

static void trade_stats_step(PharaohWindowsSimulation *s)
{
    PharaohScenarioPlayerRuntime *city=&s->saved->view.players[*s->tick.current_player];
    PharaohYearlyTradeStats stats={
        (uint32_t)city->imports_current_year,(uint32_t)city->imports_previous_year,(uint32_t)city->imports_accumulator,
        (uint32_t)city->exports_current_year,(uint32_t)city->exports_previous_year,(uint32_t)city->exports_accumulator};
    pharaoh_empire_update_yearly_trade_stats(&stats,*s->yearly_imports_total,*s->yearly_exports_total);
    city->imports_current_year=(uint32_t)(stats.imports_current); city->imports_previous_year=(uint32_t)(stats.imports_previous);
    city->imports_accumulator=(uint32_t)(stats.imports_accumulator); city->exports_current_year=(uint32_t)(stats.exports_current);
    city->exports_previous_year=(uint32_t)(stats.exports_previous); city->exports_accumulator=(uint32_t)(stats.exports_accumulator);
}

static void yearly_trade_step(PharaohWindowsSimulation *s)
{
    pharaoh_empire_city_reset_yearly_trade_amounts(
        (const PharaohEmpireCityRecord *)(const void *)s->saved->destinations[50],
        (PharaohEmpireTradeAmounts *)(void *)s->saved->destinations[114]);
}

static void tribute_step(PharaohWindowsSimulation *s)
{
    PharaohScenarioPlayerRuntime *city=&s->saved->view.players[*s->tick.current_player];
    PharaohFinanceTributeState state={
        .treasury=(int32_t)(uint32_t)city->treasury,
        .population=(uint32_t)city->population,
        .carried_income_previous=city->carried_income_previous_year,
        .carried_income_current=city->carried_income_current_year,
        .secondary_income_previous=city->gold_income_previous_year,
        .secondary_income_current=city->gold_income_current_year,
        .income_components={city->taxes_previous_year,city->trade_income_previous_year},
        .expense_components={city->salary_previous_year,city->interest_previous_year,
            city->construction_previous_year,city->wages_previous_year,city->trade_expense_previous_year},
        .scenario_rank=(uint32_t)city->initial_rank,
        .tribute_due=city->tribute_due,
        .tribute_unpaid=(uint32_t)city->tribute_unpaid,
        .tribute_unpaid_years=(uint32_t)city->tribute_unpaid_years,
        .provisional_tribute=city->provisional_tribute,
        .net_current_year=(uint32_t)city->net_current_year};
    pharaoh_finance_pay_tribute(&state);
    city->treasury=(int32_t)(uint32_t)state.closing_treasury;
    city->carried_income_previous_year=(uint32_t)state.carried_income_previous;
    city->carried_income_current_year=(uint32_t)state.carried_income_current;
    city->gold_income_previous_year=(uint32_t)state.secondary_income_previous;
    city->gold_income_current_year=(uint32_t)state.secondary_income_current;
    city->provisional_tribute=(uint32_t)state.provisional_tribute;
    city->tribute_due=(uint32_t)state.tribute_due;
    city->tribute_unpaid=(int32_t)state.tribute_unpaid;
    city->tribute_unpaid_years=(int32_t)state.tribute_unpaid_years;
    city->income_previous_year=(uint32_t)state.closing_income;
    city->expenses_previous_year=(uint32_t)state.closing_expense;
}

static PharaohFoodRateContext food_rate_for_player(PharaohWindowsSimulation *s,
    uint32_t player)
{
    PharaohScenarioPlayerRuntime *requested=&s->saved->view.players[player];
    PharaohScenarioPlayerRuntime *selected=&s->saved->view.players[*s->tick.current_player];
    s->food_requested_city=(PharaohTempleWageBonusContext){s->saved->view.buildings,
        (const uint16_t *)(const void *)&requested->temple_complex_enabled,
        &requested->temple_complex_building_id};
    s->food_selected_city=(PharaohTempleWageBonusContext){s->saved->view.buildings,
        (const uint16_t *)(const void *)&selected->temple_complex_enabled,
        &selected->temple_complex_building_id};
    return (PharaohFoodRateContext){&s->food_requested_city,&s->food_selected_city};
}

static PharaohPlayerCensusLive sentiment_census(PharaohWindowsSimulation *s)
{
    return (PharaohPlayerCensusLive){
        .players=s->saved->view.players,
        .current_player=(const int32_t *)(const void *)s->tick.current_player,
        .people_at_age={
            s->saved->view.players[0].people_at_age,
            s->saved->view.players[1].people_at_age},
        .random_pool=s->host->game_random_generator.pool,
        .random_pool_index=s->host->game_random_generator.pool_index,
        .buildings=s->saved->view.buildings};
}

static int32_t sentiment_wage_bonus(void *data)
{
    PharaohWindowsSimulation *s=data;
    (void)food_rate_for_player(s,*s->tick.current_player);
    return pharaoh_city_temple_complex_wage_bonus(&s->food_requested_city);
}

static int32_t sentiment_house_population(void *data,int32_t player)
{
    PharaohWindowsSimulation *s=data;
    return pharaoh_house_population_calculate_types(s->saved->view.buildings,
        highest_building(s),(PharaohHousePopulationPlayerMetrics *)(void *)
            &s->saved->view.players[player]);
}

static void sentiment_remove_census(void *data,int32_t player,int32_t people)
{
    PharaohPlayerCensusLive c=sentiment_census(data);
    pharaoh_population_remove_from_census(c.people_at_age[player],people,
        c.random_pool,*c.random_pool_index);
}

static int32_t sentiment_housing_mood(void *data)
{
    PharaohPlayerCensusLive c=sentiment_census(data);
    return pharaoh_population_ratio_penalty(&c);
}

static void sentiment_post_warning(void *data,int32_t message,int32_t a,int32_t b)
{
    PharaohWindowsSimulation *s=data;
    (void)a;(void)b;
    pharaoh_city_warning_post(&s->messages.warnings,message);
}

static int festival_month_step(PharaohWindowsSimulation *s)
{
    int32_t counters[18],*counter_slots[18],active_counts[237];
    PharaohRoadAccessContext *road=s->lifecycle.road_access;
    if(!s->messages_bound||!s->names_ok||s->tick.current_player==NULL||
       s->lifecycle.highest_building_id==NULL||road==NULL||road->ring_offsets==NULL||
       road->ring_xy==NULL||road->players==NULL||road->terrain==NULL||
       road->building_ids==NULL||s->walker_create.walkers==NULL||
       s->walker_create.ferry_queues==NULL||s->walker_create.group_children==NULL||
       s->walker_create.formations==NULL||s->walker_create.name_counters==NULL||
       s->walker_create.random==NULL||s->walker_create.tile_chain==NULL||
       s->walker_create.created_sequence==NULL||s->walker_create.highest_walker_id==NULL)
        return 0;
    for(int32_t i=0;i<18;i++){
        counter_slots[i]=pharaoh_saved_scene_native_symbol_element(s->saved,
            PHARAOH_SCENE_NATIVE_CELEBRANT_COUNTERS,(uint32_t)i,4,4);
        if(counter_slots[i]==NULL)return 0;
        counters[i]=*counter_slots[i];
    }
    festival_active_counts(s->saved->view.buildings,*s->lifecycle.highest_building_id,
        active_counts);
    PharaohGodEffectContext c={
        .buildings=(PharaohGodEffectBuilding *)(void *)s->saved->view.buildings,
        .highest_building_id=s->lifecycle.highest_building_id,
        .walkers=(PharaohGodEffectWalker *)(void *)s->saved->view.walkers,
        .cities=(PharaohGodEffectCity *)(void *)s->saved->view.players,
        .current_player=s->tick.current_player,.walker_create=&s->walker_create,
        .road_access=road,.messages=&s->messages.publish,.event54_popup=&s->g.event_popup,
        .active_building_counts=active_counts,.celebrant_percent=festival_percent,
        .celebrant_types=festival_types,.celebrant_counters=counters};
    names_load(s);
    ReligionManagerFestivalMonthlyUpdate(&c);
    names_store(s);
    for(int32_t i=0;i<18;i++)*counter_slots[i]=counters[i];
    return 1;
}

static int32_t locust_previous_flood_month(void *data)
{
    PharaohWindowsSimulation *s=data;
    return pharaoh_flood_previous_month(*s->day.month);
}

static int locust_event_step(PharaohWindowsSimulation *s)
{
    int32_t *countdown=native(s,PHARAOH_SCENE_NATIVE_LOCUST_COUNTDOWN,4);
    if(countdown==NULL||!s->names_ok||!s->host->sound.ready||
       s->day.month==NULL||s->day.map_width==NULL||s->lifecycle.highest_building_id==NULL||
       s->tick.current_player==NULL||s->host->game_random_generator.values==NULL||
       s->host->game_random_generator.pool==NULL||s->host->game_random_generator.pool_index==NULL||
       s->walker_create.walkers==NULL||s->walker_create.ferry_queues==NULL||
       s->walker_create.group_children==NULL||s->walker_create.formations==NULL||
       s->walker_create.name_counters==NULL||s->walker_create.random==NULL||
       s->walker_create.tile_chain==NULL||s->walker_create.created_sequence==NULL||
       s->walker_create.highest_walker_id==NULL)return 0;
    const PharaohLocustEventContext c={
        .countdown=countdown,.ambient_flag=&s->g.sound_playing,
        .current_month=s->day.month,.map_width=s->day.map_width,
        .highest_building=s->lifecycle.highest_building_id,
        .current_player=(const int32_t *)(const void *)s->tick.current_player,
        .buildings=s->saved->view.buildings,.walkers=s->saved->view.walkers,
        .random=s->host->game_random_generator,.create=&s->walker_create,
        .tile_chain=&s->tile_chain,.sound=&s->host->sound.state,
        .sound_ops=&s->host->sound.stream_operations,.user_data=s,
        .previous_flood_month=locust_previous_flood_month};
    names_load(s);
    pharaoh_locust_event_start_live(&c);
    names_store(s);
    return 1;
}

static void house_food_rebuild(void *data, uint32_t player)
{
    PharaohWindowsSimulation *s=data;
    PharaohScenarioPlayerRuntime *bank=&s->saved->view.players[player];
    PharaohFoodRateContext rate=food_rate_for_player(s,player);
    PharaohCityFoodContext city=s->food_player_one;
    city.population=(const int32_t *)(const void *)&bank->population;
    city.stocks=(uint32_t *)(void *)bank->granary_food_totals;
    city.total_stored=(uint32_t *)(void *)&bank->food_stored_total;
    city.available_types=(uint32_t *)(void *)&bank->food_types_available;
    city.months=(uint32_t *)(void *)&bank->food_months;
    city.staffed_granaries=(uint32_t *)(void *)&bank->staffed_granaries;
    city.under_100=(uint32_t *)(void *)&bank->houses_food_under_100;
    city.under_50=(uint32_t *)(void *)&bank->houses_food_under_50;
    city.under_50_with_food=(uint32_t *)(void *)&bank->houses_food_under_50_with_food;
    city.monthly_need=(int32_t *)(void *)&bank->food_monthly_need;
    city.rate=&rate;
    pharaoh_city_rebuild_food(&city);
}

static int32_t house_food_rate(void *data, uint32_t player)
{
    PharaohWindowsSimulation *s=data;
    PharaohFoodRateContext rate=food_rate_for_player(s,player);
    return pharaoh_city_food_consumption_rate(&rate);
}

static void yearly_tax_step(PharaohWindowsSimulation *s)
{
    PharaohScenarioPlayerRuntime *city=&s->saved->view.players[*s->tick.current_player];
    PharaohFinanceTaxYear taxes={
        (int32_t)(uint32_t)city->taxes_collected[0],(int32_t)(uint32_t)city->taxes_collected[1],
        (int32_t)(uint32_t)city->taxes_uncollected[0],(int32_t)(uint32_t)city->taxes_uncollected[1],
        (int32_t)(uint32_t)city->taxes_current_year,(int32_t)(uint32_t)city->taxes_previous_year};
    pharaoh_finance_handle_year_change(&taxes,s->saved->view.buildings,highest_building(s));
    city->taxes_collected[0]=(uint32_t)((uint32_t)taxes.yearly_collected_plebs);
    city->taxes_collected[1]=(uint32_t)((uint32_t)taxes.yearly_collected_nobles);
    city->taxes_uncollected[0]=(uint32_t)((uint32_t)taxes.yearly_uncollected_plebs);
    city->taxes_uncollected[1]=(uint32_t)((uint32_t)taxes.yearly_uncollected_nobles);
    city->taxes_current_year=(uint32_t)((uint32_t)taxes.taxes_this_year);
    city->taxes_previous_year=(uint32_t)((uint32_t)taxes.taxes_last_year);
}

static void active_counter_step(PharaohWindowsSimulation *s)
{
    PharaohScenarioPlayerRuntime *city=&s->saved->view.players[*s->tick.current_player];
    int32_t active=(int32_t)(uint32_t)city->countdown_active;
    int32_t counter=(int32_t)(uint32_t)city->countdown_value;
    pharaoh_native_active_counter_decrement_004ea740(active,&counter);
    city->countdown_value=(int32_t)((uint32_t)counter);
}

static void population_history_step(PharaohWindowsSimulation *s)
{
    PharaohScenarioPlayerRuntime *city=&s->saved->view.players[*s->tick.current_player];
    pharaoh_population_history_record_month(
        (PharaohPopulationHistory *)(void *)&city->population_history,(int32_t)(uint32_t)city->population);
}

static const int32_t tax_difficulty_scales[5]={50,50,50,50,50};

static PharaohCityTaxContext taxes_context(PharaohWindowsSimulation *s)
{
    PharaohScenarioPlayerRuntime *city=&s->saved->view.players[*s->tick.current_player];
    return (PharaohCityTaxContext){
        .buildings=s->saved->view.buildings,.highest_building_id=s->lifecycle.highest_building_id,
        .metrics=(const PharaohHouseTaxMetric *)(const void *)((const uint8_t *)s->host->house_models+
            offsetof(PharaohHouseModel,tax_multiplier)),.tax_rate=(const int32_t *)(const void *)&city->tax_rate,
        .difficulty=(const uint32_t *)(const void *)&s->host->settings.difficulty,
        .month=(const uint32_t *)(const void *)s->day.month,.difficulty_scales=tax_difficulty_scales,
        .population_collected=(uint32_t *)(void *)city->tax_population_collected,
        .population_uncollected=(uint32_t *)(void *)city->tax_population_uncollected,
        .weighted=(PharaohTaxWeightedBand *)(void *)city->tax_weighted,
        .tier_population=(uint32_t *)(void *)city->tier_population,
        .year_collected=(uint32_t *)(void *)city->taxes_collected,
        .year_uncollected=(uint32_t *)(void *)city->taxes_uncollected,
        .coverage=(uint32_t *)(void *)city->tax_coverage,.treasury=(uint32_t *)(void *)&city->treasury,
        .taxes_this_year=(uint32_t *)(void *)&city->taxes_current_year,.forecast=(uint32_t *)(void *)&city->tax_forecast};
}

static void taxes_step(PharaohWindowsSimulation *s)
{
    const PharaohCityTaxContext taxes=taxes_context(s);
    (void)pharaoh_city_taxes_collect_month(&taxes);
}

/* ---- city ratings 0x0046E180 and health 0x004E81D0 ---- */

/* Native 0x005C9350, eleven 56-byte rows, read from the pinned EXE. */
static const PharaohCultureRatingRecord culture_records[PHARAOH_CULTURE_RATING_RECORD_COUNT] = {
    {0, {5, 15, 25, 40, 55, 75, 100}, {0, 20, 40, 60, 80, 100}},
    {1, {10, 20, 30, 45, 60, 80, 100}, {0, 20, 40, 60, 80, 100}},
    {2, {15, 25, 35, 50, 65, 85, 100}, {0, 20, 40, 60, 80, 100}},
    {3, {50, 55, 65, 75, 85, 95, 100}, {0, 20, 40, 60, 80, 100}},
    {4, {70, 75, 80, 85, 90, 95, 100}, {0, 20, 40, 60, 80, 100}},
    {7, {0, 10, 25, 40, 60, 85, 100}, {0, 20, 40, 60, 80, 100}},
    {5, {40, 45, 50, 60, 75, 85, 100}, {0, 20, 40, 60, 80, 100}},
    {6, {60, 65, 70, 75, 80, 90, 100}, {0, 20, 40, 60, 80, 100}},
    {8, {15, 20, 25, 35, 50, 65, 100}, {0, 20, 40, 60, 80, 90}},
    {10, {20, 25, 30, 40, 55, 70, 100}, {0, 20, 40, 60, 80, 90}},
    {11, {35, 45, 55, 70, 85, 100, 100}, {0, 20, 40, 60, 80, 100}}};

/* Coverage rows 0..11 are 0x0078D5F0..0x0078D61C, the scene coverage struct. */
_Static_assert(offsetof(PharaohCityServiceCoverage, school) == 0x14 &&
    offsetof(PharaohCityServiceCoverage, religion) == 0x1c &&
    offsetof(PharaohCityServiceCoverage, health_75) == 0x20 &&
    offsetof(PharaohCityServiceCoverage, health_78) == 0x2c, "native coverage cells");

/* DWORD of the current player's record by its player-0 native address. */
static PharaohScenarioPlayerRuntime *player_record(PharaohWindowsSimulation *s)
{
    return &s->saved->view.players[*s->tick.current_player];
}

/* The consumers take DWORD cells; the field keeps its native position. */
#define PLAYER_FIELD(s, field) ((int32_t *)(void *)&player_record(s)->field)

/* Scenario metadata chunk 0x007848D8. */
static PharaohScenarioMetadata *scenario_record(const PharaohWindowsSimulation *s)
{
    return (PharaohScenarioMetadata *)(void *)s->saved->view.metadata;
}

/* A field of the saved scenario chunk, absent with the chunk. */
#define SCENARIO_CELL(s, field) \
    (scenario_record(s) != NULL ? (void *)&scenario_record(s)->field : NULL)

static PharaohCultureRatingContext culture_context(PharaohWindowsSimulation *s)
{
    return (PharaohCultureRatingContext){
        .records = culture_records, .coverage = pharaoh_mission_scene_venue_coverage(s->scene),
        .lowest_points = &s->g.culture_lowest, .lowest_index = &s->g.culture_lowest_index,
        .bonus = &s->g.culture_bonus,
        .city_rating = PLAYER_FIELD(s, culture_rating), .city_explanation = PLAYER_FIELD(s, culture_explanation)};
}

static void ratings_culture(void *data)
{
    const PharaohCultureRatingContext c = culture_context(data);
    pharaoh_city_ratings_update_culture_thunk(&c);
}

static void ratings_prosperity_cap(void *data)
{
    PharaohWindowsSimulation *s = data;
    pharaoh_city_ratings_prosperity_cap(s->saved->view.buildings, highest_building(s),
        s->host->house_models, PLAYER_FIELD(s, prosperity_cap));
}

static int32_t ratings_wage_bonus(void *data)
{
    return pharaoh_city_temple_complex_wage_bonus(
        &((PharaohWindowsSimulation *)data)->food_selected_city);
}

static PharaohCompletedMonumentContext ratings_monuments(PharaohWindowsSimulation *s)
{
    return (PharaohCompletedMonumentContext){
        .surface = pharaoh_mission_scene_surface(s->scene),
        .pyramid_anchor_offsets = pharaoh_pyramid_complex_temple_offsets,
        .sphinx_stage = (const int16_t *)(const void *)PLAYER_FIELD(s, sphinx_stage)};
}

static uint8_t ratings_completed_monument(void *data)
{
    const PharaohCompletedMonumentContext c = ratings_monuments(data);
    return pharaoh_city_has_completed_monument(&c);
}

static PharaohProsperityExplanationContext prosperity_context(PharaohWindowsSimulation *s,
    const PharaohCompletedMonumentContext *monuments)
{
    return (PharaohProsperityExplanationContext){
        .income = {PLAYER_FIELD(s, gold_income_previous_year), PLAYER_FIELD(s, carried_income_previous_year),
            PLAYER_FIELD(s, taxes_previous_year), PLAYER_FIELD(s, trade_income_previous_year)},
        .expense = {PLAYER_FIELD(s, construction_previous_year), PLAYER_FIELD(s, salary_previous_year),
            PLAYER_FIELD(s, interest_previous_year), PLAYER_FIELD(s, wages_previous_year), PLAYER_FIELD(s, trade_expense_previous_year)},
        .value_ea44fc = PLAYER_FIELD(s, construction_current_year), .value_ea41e4 = PLAYER_FIELD(s, prosperity_supply_level),
        .unfilled = PLAYER_FIELD(s, labor_unfilled), .unemployment = PLAYER_FIELD(s, unemployment_rate),
        .value_ea5e18 = PLAYER_FIELD(s, wage_units_previous_year), .value_ea447c = PLAYER_FIELD(s, wage_rate_kingdom),
        .value_ea3f78 = PLAYER_FIELD(s, population_in_poor_housing), .value_ea3f7c = PLAYER_FIELD(s, population_in_fine_housing),
        .population = PLAYER_FIELD(s, population), .value_ea5d58 = PLAYER_FIELD(s, tribute_unpaid),
        .value_ea5be8 = PLAYER_FIELD(s, venue_shows[3][0]), .prosperity = PLAYER_FIELD(s, prosperity_rating),
        .cap = PLAYER_FIELD(s, prosperity_cap), .trend = PLAYER_FIELD(s, prosperity_trend),
        .explanation = PLAYER_FIELD(s, prosperity_explanation), .current_year = s->day.year,
        .scenario_start_year = native(s, PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR, 2),
        .temple = &s->food_selected_city, .monuments = monuments};
}

static void ratings_prosperity_explanation(void *data)
{
    PharaohWindowsSimulation *s = data;
    const PharaohCompletedMonumentContext monuments = ratings_monuments(s);
    const PharaohProsperityExplanationContext c = prosperity_context(s, &monuments);
    /* A percentage fault stops before the stores, like the native IDIV fault. */
    (void)pharaoh_city_ratings_prosperity_explanation(&c);
}

static void ratings_kingdom_clear(void *data)
{
    PharaohWindowsSimulation *s = data;
    pharaoh_city_ratings_kingdom_clear_yearly(PLAYER_FIELD(s, kingdom_year_counter_a),
        PLAYER_FIELD(s, kingdom_year_counter_b), PLAYER_FIELD(s, kingdom_year_counter_g), PLAYER_FIELD(s, kingdom_year_counter_c),
        PLAYER_FIELD(s, kingdom_year_counter_d), PLAYER_FIELD(s, kingdom_year_counter_e), PLAYER_FIELD(s, kingdom_year_counter_f));
}

static PharaohKingdomExplanationContext kingdom_context(PharaohWindowsSimulation *s)
{
    return (PharaohKingdomExplanationContext){
        .salary_rank = PLAYER_FIELD(s, rank_clamped), .player_rank = PLAYER_FIELD(s, initial_rank),
        .salary_penalty = PLAYER_FIELD(s, salary_penalty), .tribute_unpaid_years = PLAYER_FIELD(s, tribute_unpaid_years),
        .ignored_request_penalty = PLAYER_FIELD(s, ignored_request_penalty), .tribute_unpaid = PLAYER_FIELD(s, tribute_unpaid),
        .milestone_penalty = PLAYER_FIELD(s, milestone_penalty), .kingdom_change = PLAYER_FIELD(s, kingdom_change),
        .kingdom_explanation = PLAYER_FIELD(s, kingdom_explanation),
        .peace_condition_8 = PLAYER_FIELD(s, enemy_presence_ticks),
        .peace_condition_7 = PLAYER_FIELD(s, kingdom_soldiers_present),
        .peace_condition_6 = PLAYER_FIELD(s, rioters), .peace_rating = PLAYER_FIELD(s, peace_rating),
        .peace_explanation = PLAYER_FIELD(s, peace_explanation)};
}

static void ratings_kingdom_explanation(void *data)
{
    const PharaohKingdomExplanationContext c = kingdom_context(data);
    pharaoh_city_ratings_kingdom_explanation(&c);
}

static const int16_t *monument_goal_ids(const PharaohWindowsSimulation *s)
{
    return SCENARIO_CELL(s, goal_definition_ids);
}

/* The native FSQRT at 0x004F7D02. */
static long double monument_sqrt(long double value) { return sqrtl(value); }

/* 0x004F78A0: the goal ids 0x00784DE0, the resource goals 0x00784DE8 and
   deliveries 0x00784E78 of the metadata chunk, the player goal slots
   0x00EA5FA0 and population 0x00EA5BAA (players 0x00EA1870, stride 0x49D8),
   the goal definitions 0x005D19C8 and the scene's progress owners. */
static double ratings_monument_value(void *data, int32_t maximum)
{
    PharaohWindowsSimulation *const s = data;
    PharaohMonumentGoalScoreLive c = {
        .goal_text_ids = monument_goal_ids(s),
        .resource_goals = native(s, PHARAOH_SCENE_NATIVE_MONUMENT_REQUIRED, 36u * 4u),
        .resource_delivered = native(s, PHARAOH_SCENE_NATIVE_MONUMENT_DELIVERED, 36u * 4u),
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .slots = (const PharaohPlayerGoalSlotsLive *)(const void *)s->saved->view.players->monument_definition_ids,
        .population = (const PharaohPlayerGoalPopulationLive *)(const void *)&s->saved->view.players->sphinx_stage,
        .definitions = (const PharaohGoalDefinitionLive *)(const void *)pharaoh_monument_definitions,
        .sqrt_extended = monument_sqrt};
    pharaoh_mission_scene_monument_goal_owners(s->scene, &c);
    return (double)pharaoh_monument_goal_score_live(&c, (uint8_t)maximum);
}

static int ratings_step(PharaohWindowsSimulation *s, int32_t yearly)
{
    if (native(s, PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR, 2) == NULL) return 0;
    PharaohCityRatingContext c = {
        .players = (uint8_t *)(void *)s->saved->view.players,
        .current_player = s->tick.current_player,
        .current_month = (const int32_t *)(const void *)s->day.month,
        .current_year = (const int32_t *)(const void *)s->day.year,
        .start_year = native(s, PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR, 2),
        .kingdom_fixed = SCENARIO_CELL(s, kingdom_fixed),
        .robber_warning = &s->host->settings.mission_id,
        .kingdom_penalty = &s->host->settings.is_custom_scenario,
        .milestone_years = SCENARIO_CELL(s, rating_milestone_years), .goals = SCENARIO_CELL(s, rating_goals),
        .goal_enabled = SCENARIO_CELL(s, rating_goal_enabled),
        .population_enabled = SCENARIO_CELL(s, population_goal_enabled),
        .population_goal = SCENARIO_CELL(s, population_goal), .user = s,
        .update_culture = ratings_culture, .update_prosperity_cap = ratings_prosperity_cap,
        .temple_wage_bonus = ratings_wage_bonus,
        .has_completed_monument = ratings_completed_monument,
        .prosperity_explanation = ratings_prosperity_explanation,
        .kingdom_clear_yearly = ratings_kingdom_clear,
        .kingdom_explanation = ratings_kingdom_explanation,
        .monument_rating_value = ratings_monument_value};
    pharaoh_city_ratings_update(&c, yearly);
    return 1;
}

/* ---- scenario events 0x0044BA90 and invasions 0x004464F0 ---- */

/* The event processor 0x0044C660 over the live city, below. */
static int events_bind(PharaohWindowsSimulation *s, PharaohEventActionContext *c);
static int walker_generation_step(PharaohWindowsSimulation *s);

static int events_step(PharaohWindowsSimulation *s)
{
    uint8_t *manager = native(s, PHARAOH_SCENE_NATIVE_EVENT_MANAGER, 0x48b6);
    const int16_t *entry_x = SCENARIO_CELL(s, land_entry_x), *entry_y = SCENARIO_CELL(s, land_entry_y);
    PharaohEventActionContext actions;
    int32_t count;
    if (manager == NULL || entry_x == NULL || entry_y == NULL) return 0;
    memcpy(&count, manager, sizeof count);
    if (count != 0 && !events_bind(s, &actions)) return 0;
    PharaohEventRecurrenceContext recurrence = {
        .event_count = (const int32_t *)(const void *)manager,
        .events = (PharaohScenarioEvent *)(void *)(manager + 4),
        .current_year = (const int32_t *)(const void *)s->day.year,
        .start_year = native(s, PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR, 2),
        .random = &s->host->game_random_generator, /* 0x00448A90 inputs */
        .civic_entry_x = *entry_x, .civic_entry_y = *entry_y};
    PharaohEventMonthTickContext c = {.manager = manager,
        .actions = count != 0 ? &actions : NULL, .recurrence = &recurrence,
        .invasion_search_flag = &s->g.invasion_search_flag,
        .current_event_index = &s->g.current_event_index};
    pharaoh_events_month_tick(&c);
    return 1;
}

/* 0x00451540, 0x0044C490 and 0x0044EF90 over the live city, below. */
static void invasion_event(void *data, PharaohScenarioEvent *e);
static void invasion_followup(void *data, PharaohScenarioEvent *e, int32_t linked,
    int16_t phrase);
static void invasion_called_off(void *data, PharaohScenarioEvent *e);

static int invasions_step(PharaohWindowsSimulation *s)
{
    uint8_t *manager = native(s, PHARAOH_SCENE_NATIVE_EVENT_MANAGER, 4);
    if (manager == NULL || !s->messages_bound) return 0;
    PharaohEventScanContext c = {.events = (PharaohScenarioEvent *)(void *)(manager + 4),
        .event_count = (const int32_t *)(const void *)manager, .manager = manager,
        .editor_active = &s->host->editor_flag_605a3c,
        .invasion_search_flag = &s->g.invasion_search_flag,
        .current_event_index = &s->g.current_event_index, .user_data = s,
        .process_invasion = invasion_event};
    pharaoh_events_process_invasions(&c);
    return 1;
}

#include "pharaoh/events/event_queries.h"
#include "pharaoh/ui/message_tokens.h"

/* ---- invasion running 0x00446610 (military advisor) ---- */

static const void *advisor_next_invasion(void *data, const void *previous)
{
    PharaohWindowsSimulation *s = data;
    uint8_t *manager = native(s, PHARAOH_SCENE_NATIVE_EVENT_MANAGER, 4);
    int32_t count;
    memcpy(&count, manager, sizeof count);
    return pharaoh_scenario_invasion_next((PharaohScenarioEvent *)(void *)(manager + 4), count,
        previous, false, &s->g.invasion_search_flag, &s->g.current_event_index);
}

PharaohScenarioEvent *pharaoh_windows_simulation_next_invasion(PharaohWindowsSimulation *s,
    const PharaohScenarioEvent *previous)
{
    return s != NULL ? (PharaohScenarioEvent *)(uintptr_t)advisor_next_invasion(s, previous) : NULL;
}

static bool advisor_event_running(void *data, const void *event)
{
    PharaohWindowsSimulation *s = data;
    const PharaohEventCalendarView calendar = {
        .scenario_start_year = native(s, PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR, 2),
        .current_year = s->day.year, .current_month = s->day.month};
    return pharaoh_event_is_running(event, &calendar) != 0;
}

/* 0x00446610 over the native 0x0044BB90 walk (search flag 78A634, index
   5D9A40) and 0x0044D700. Returns -1 while the owners are unbound. */
int32_t pharaoh_windows_simulation_invasion_running(PharaohWindowsSimulation *s)
{
    if (s == NULL || native(s, PHARAOH_SCENE_NATIVE_EVENT_MANAGER, 4) == NULL ||
        s->day.year == NULL || s->day.month == NULL ||
        native(s, PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR, 2) == NULL) return -1;
    const PharaohMessageTokenContext c = {.next_invasion = advisor_next_invasion,
        .event_is_running = advisor_event_running, .user_data = s};
    return pharaoh_message_invasion_running(&c);
}

/* ---- kingdom bailout 0x004460B0 ---- */

static PharaohAdvisorFinanceContext bailout_finance(PharaohWindowsSimulation *s)
{
#define CELL(field) ((uint32_t *)(void *)&player_record(s)->field)
    /* Every member: 0x0045A8C0/0x0045A930/0x0045A970/0x0045A990/0x0045A7B0. */
    return (PharaohAdvisorFinanceContext){
        .month = (const uint32_t *)(const void *)s->day.month,
        .employed = CELL(labor_employed), .wage_rate = CELL(wage_rate),
        .wages_actual = CELL(wages_current_year), .wages_copy = CELL(wages_expense_current_year),
        .wages_forecast = CELL(wages_forecast), .interest_actual = CELL(interest_current_year),
        .salary_source = CELL(salary_current_year), .interest_copy = CELL(interest_expense_current_year),
        .salary_copy = CELL(salary_expense_current_year),
        .temple_count = (const uint16_t *)(const void *)PLAYER_FIELD(s, temple_complex_enabled),
        .temple_building = PLAYER_FIELD(s, temple_complex_building_id), .buildings = s->saved->view.buildings,
        .income = {CELL(gold_income_current_year), CELL(carried_income_current_year), CELL(taxes_current_year), CELL(trade_income_current_year)},
        .expense = {CELL(special_expenses_current_year), CELL(sundries_current_year), CELL(salary_expense_current_year), CELL(interest_expense_current_year),
            CELL(construction_current_year), CELL(wages_expense_current_year), CELL(trade_expense_current_year)},
        .income_previous = CELL(income_previous_year), .expense_previous = CELL(expenses_previous_year),
        .projection_base = CELL(treasury_copy), .income_total = CELL(income_current_year),
        .expense_total = CELL(expenses_current_year), .net_previous = CELL(net_previous_year),
        .net_current = CELL(net_current_year), .balance = CELL(balance_current_year),
        .treasury = PLAYER_FIELD(s, treasury), .population = PLAYER_FIELD(s, population),
        .tribute = CELL(provisional_tribute)};
#undef CELL
}

static void bailout_totals(void *data)
{
    const PharaohAdvisorFinanceContext c = bailout_finance(data);
    pharaoh_city_finance_calculate_totals(&c);
}

static void bailout_tribute(void *data)
{
    const PharaohAdvisorFinanceContext c = bailout_finance(data);
    pharaoh_city_finance_calculate_tribute(&c);
}

static void bailout_post(void *data, int32_t message)
{
    pharaoh_city_message_post(&((PharaohWindowsSimulation *)data)->messages.publish, message,
        0, 0, NULL, 0);
}

static void bailout_prosperity(void *data)
{
    pharaoh_city_ratings_reduce_prosperity_after_bailout(PLAYER_FIELD((PharaohWindowsSimulation *)data, prosperity_rating),
        PLAYER_FIELD((PharaohWindowsSimulation *)data, prosperity_explanation));
}

static int bailout_step(PharaohWindowsSimulation *s)
{
    uint8_t *manager = native(s, PHARAOH_SCENE_NATIVE_EVENT_MANAGER, 4);
    if (manager == NULL || !s->messages_bound) return 0;
    const PharaohDebtBailoutState c = {
        .players = (uint8_t *)(void *)s->saved->view.players,
        .current_player = s->tick.current_player,
        .bailout_amount = SCENARIO_CELL(s, bailout_amount), .difficulty = &s->host->settings.difficulty,
        .bailout_percent = pharaoh_mission_scene_program(s->scene)->difficulty_percentages,
        .event_popup = &s->g.event_popup, .events = (PharaohScenarioEvent *)(void *)(manager + 4),
        .event_count = (const int32_t *)(const void *)manager,
        .invasion_search_flag = &s->g.invasion_search_flag,
        .current_event_index = &s->g.current_event_index};
    const PharaohDebtBailoutOperations o = {.user_data = s, .finance_totals = bailout_totals,
        .finance_tribute = bailout_tribute, .post = bailout_post,
        .reduce_prosperity = bailout_prosperity, .schedule_followup = invasion_followup,
        .called_off = invasion_called_off};
    pharaoh_city_debt_bailout_tick(&c, &o);
    return 1;
}

/* ---- trade ships and caravans 0x00444C20 ---- */

static uint8_t trade_limit(void *data, int32_t city, int32_t resource)
{
    PharaohWindowsSimulation *s = data;
    const int16_t *bonus = (const int16_t *)(const void *)PLAYER_FIELD(s, ra_trade_bonus_months);
    return pharaoh_empire_city_has_trade_limit(
        (const PharaohEmpireCityRecord *)(const void *)s->saved->view.empire_cities,
        native(s, PHARAOH_SCENE_NATIVE_TRADE_LIMITS, 36u * 4u), city, resource,
        bonus[0], bonus[1], bonus[2]);
}

static int32_t trader_luxury(void *data, uint32_t counts[16])
{
    PharaohWindowsSimulation *s = data;
    const PharaohLuxuryGoodsContext c = {
        .cities = (const PharaohLuxuryTradeCity *)(const void *)s->saved->view.empire_cities,
        .players = (const uint8_t *)(const void *)s->saved->view.players,
        .current_player = (const uint32_t *)(const void *)s->tick.current_player,
        .cultures = pharaoh_empire_culture_table, .city_has_trade_limit = trade_limit,
        .user_data = s};
    return pharaoh_empire_count_luxury_goods_kinds(&c, (int32_t *)(void *)counts);
}

static int32_t trader_walker(void *data, uint8_t owner, int32_t type, int32_t x, int32_t y,
    int32_t direction)
{
    return create_walker(data, owner, type, x, y, (int8_t)direction);
}

static int traders_step(PharaohWindowsSimulation *s)
{
    const int16_t *river = native(s, PHARAOH_SCENE_NATIVE_RIVER_ENTRY, 4);
    /* 0x00705C1C = total building count 0x00705AF0 [75]. */
    const int32_t *docks = (const int32_t *)(const void *)
        &pharaoh_mission_scene_counts(s->scene)->total[75];
    const int32_t *limits = native(s, PHARAOH_SCENE_NATIVE_TRADE_LIMITS, 36u * 4u);
    if (!s->messages_bound || !s->names_ok || river == NULL || limits == NULL
            || s->walker_create.walkers == NULL || s->walker_create.random == NULL) return 0;
    const PharaohTraderSpawnContext c = {
        .players = (uint8_t *)(void *)s->saved->view.players,
        .current_player = s->tick.current_player,
        .population_marker = (const int32_t *)(const void *)
            &pharaoh_mission_scene_counts(s->scene)->services_total[19], /* 0x0078D728 */
        .cities = (uint8_t *)(void *)s->saved->view.empire_cities, .trade_fees = limits,
        .dock_count = docks, .dock_warning_timer = &s->g.dock_warning_timer,
        .event_popup = &s->g.event_popup, .river_entry_x = river, .river_entry_y = river + 1,
        .walkers = (uint8_t *)(void *)s->saved->view.walkers};
    const PharaohTraderSpawnOperations o = {.user_data = s, .count_luxury_kinds = trader_luxury,
        .post = bailout_post, .has_trade_limit = trade_limit, .create_walker = trader_walker};
    pharaoh_trader_spawn_update(&c, &o);
    return 1;
}

/* 0x004F6020 asks 0x004ECEA0 whether the pyramid size keeps a complex
   temple and then whether 0x004ED360 mode 3 leaves its tile free (0x00EAAE90). */
static uint8_t completion_has_temple(void *data, int32_t size)
{
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(sim(data)->scene);
    return (uint8_t)pharaoh_pyramid_has_complex_temple((int32_t)*surface->pyramid_style,
        surface->pyramid_complex_offsets, size);
}

static int32_t completion_temple_free_tile(void *data, const PharaohBuildingTypeRecord *main,
    int32_t size)
{
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(sim(data)->scene);
    const int32_t relative = (int32_t)((uint32_t)surface->pyramid_complex_offsets[size] +
        (uint32_t)main->grid_offset - (uint32_t)surface->map->origin);
    pharaoh_pyramid_map_segment_update(surface, relative % 228, relative / 228, 3, 0);
    return (int32_t)surface->pyramid_placement->missing_tile;
}

/* 0x0046F200: one completed monument per tick posts its message. */
static int monuments_step(PharaohWindowsSimulation *s)
{
    PharaohBuildMenuContext *menu = pharaoh_mission_scene_build_menu_live(s->scene);
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    PharaohWindowsTombImages tombs[4];
    PharaohCityOverlayRefreshContext overlay;
    const PharaohPyramidCompletionOperations pyramid = {.user_data = s,
        .has_complex_temple = completion_has_temple,
        .complex_temple_free_tile = completion_temple_free_tile};
    if (!s->messages_bound || menu == NULL || menu->monuments == NULL || surface == NULL ||
            surface->pyramid_placement == NULL || surface->pyramid_complex_offsets == NULL)
        return 0;
    for (int32_t k = 0; k < 4; ++k)
        if (s->tomb_images == NULL || !s->tomb_images(s->tomb_images_data, k, &tombs[k])) return 0;
    overlay = (PharaohCityOverlayRefreshContext){
        .highest_building_id = (const int32_t *)(const void *)s->lifecycle.highest_building_id,
        .buildings = s->saved->view.buildings,
        .tombs = {&tombs[0].images, &tombs[1].images, &tombs[2].images, &tombs[3].images}};
    const PharaohMonumentBuildRequirements *m = menu->monuments;
#pragma push_macro("complex")
#undef complex
    PharaohComplexProgressContext *complex_progress = m->demand->complex;
#pragma pop_macro("complex")
    const PharaohMonumentCompletionContext c = {.buildings = s->saved->view.buildings,
        .players = (PharaohMonumentCompletionPlayer *)(void *)s->saved->view.players,
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .pyramid_style = (const int32_t *)(const void *)surface->pyramid_style,
        .mastaba_parts = (const int32_t *)(const void *)pharaoh_mastaba_part_counts,
        .pyramid_parts = (const int32_t *)(const void *)pharaoh_pyramid_part_counts,
        .pyramid = &pyramid, .complex = complex_progress,
        .library = m->library, .caesareum = m->caesareum, .lighthouse = m->lighthouse,
        .tombs = {m->royal_tombs, m->royal_tombs, m->royal_tombs, m->royal_tombs},
        .overlay = &overlay, .surface = surface, .message = &s->messages.publish,
        .event54_popup = (int32_t *)(void *)&s->g.event_popup};
    pharaoh_monument_check_completion_live(&c);
    return 1;
}

/* ---- god mood 0x004E9890 ---- */

static void mood_tutorial(void *data, int32_t tutorial)
{
    PharaohWindowsSimulation *s = data;
    if (tutorial_ready(s)) pharaoh_tutorial_set_flag(&s->tutorial, tutorial);
    else s->unbound_callbacks |= MISSING_TUTORIAL;
}

static void mood_timers(void *data)
{
    PharaohWindowsSimulation *s = data;
    pharaoh_city_gods_decrease_effect_timers(s->saved->view.players,
        (int32_t)*s->tick.current_player);
}

/* The inputs of the god-effect dispatcher 0x004C47A0. Every cell is the
   saved chunk, the host owner or a runtime cell of the native global it
   names; a missing one leaves the effect unrun. */
typedef struct GodEffectBinding {
    PharaohGodEffectContext c;
    PharaohStorageWithdrawContext stock;
    PharaohCityUndoStorageContext storage;
    PharaohWorkshopInputState workshop;
    PharaohBastBlessingState bast;
    int32_t counters[18], *counter_slots[18], active_counts[237];
} GodEffectBinding;

static void god_debug_output(void *data, const char *text)
{
    (void)data;
    OutputDebugStringA(text);
}


static int god_effects_bind(PharaohWindowsSimulation *s, GodEffectBinding *b)
{
    PharaohRoadAccessContext *road = s->lifecycle.road_access;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    const PharaohResourceAvailabilityContext *resources =
        pharaoh_mission_scene_resource_availability(s->scene);
    const PharaohCityBuildingCounts *counts = pharaoh_mission_scene_counts(s->scene);
    struct PharaohMonumentGoalScoreLive score;
    if (!s->messages_bound || !s->names_ok || !s->walkers_ok || s->tick.current_player == NULL ||
        s->lifecycle.highest_building_id == NULL || road == NULL || surface == NULL ||
        resources == NULL || counts == NULL || s->random == NULL ||
        s->animal_search.tile_flags == NULL || s->host->sprite_tags == NULL)
        return 0;
    for (int32_t i = 0; i < 18; i++) {
        b->counter_slots[i] = pharaoh_saved_scene_native_symbol_element(s->saved,
            PHARAOH_SCENE_NATIVE_CELEBRANT_COUNTERS, (uint32_t)i, 4, 4);
        if (b->counter_slots[i] == NULL) return 0;
        b->counters[i] = *b->counter_slots[i];
    }
    festival_active_counts(s->saved->view.buildings, *s->lifecycle.highest_building_id,
        b->active_counts);
    memset(&score, 0, sizeof score);
    pharaoh_mission_scene_monument_goal_owners(s->scene, &score);
    const PharaohGodEffectContext *pyramid = score.pyramid_completion;
    PharaohScenarioPlayerRuntime *const p0 = s->saved->view.players; /* player 0 */
    PharaohScenarioPlayerRuntime *const city = &p0[*s->tick.current_player];
    b->stock = (PharaohStorageWithdrawContext){.buildings = s->saved->view.buildings,
        .withdrawn = (uint32_t *)(void *)p0->resources_withdrawn, .stored = (uint32_t *)(void *)p0->resources_stored,
        .tile_images = surface->image_ids, .pile_image_first = &s->host->sprite_tags[StoragePileTag].image_index,
        .extended_pile_image_first = &s->host->sprite_tags[StorageExtendedPileTag].image_index, .empty_image = &s->host->sprite_tags[StorageEmptyTag].image_index,
        .city_cursor = (int16_t *)(void *)&p0->storage_city_cursor};
    b->storage = (PharaohCityUndoStorageContext){.buildings = s->saved->view.buildings,
        .storages = native(s, PHARAOH_SCENE_NATIVE_STORAGE_RECORDS, 0xc4u),
        .highest_building_id = s->lifecycle.highest_building_id,
        .current_player = s->tick.current_player, .stock = &b->stock};
    b->workshop = (PharaohWorkshopInputState){.treasury = (int32_t *)(void *)&city->treasury,
        .gold_delivered = &s->g.workshop_gold[0], .gold_delivery_total = &s->g.workshop_gold[1],
        .scenario_mode = 1, .user_data = s};
    b->bast = (PharaohBastBlessingState){
        .buildings = (PharaohBastBuilding *)(void *)s->saved->view.buildings,
        .available_resources = resources->resources,
        .available_resource_count = resources->resource_count,
        .house_models = (const PharaohBastHouseModel *)(const void *)s->host->house_models};
    b->c = (PharaohGodEffectContext){
        .buildings = (PharaohGodEffectBuilding *)(void *)s->saved->view.buildings,
        .highest_building_id = s->lifecycle.highest_building_id,
        .walkers = (PharaohGodEffectWalker *)(void *)s->saved->view.walkers,
        .cities = (PharaohGodEffectCity *)(void *)s->saved->view.players,
        .current_player = s->tick.current_player, .migration = &s->migration,
        .tutorial = &s->tutorial, .walker_create = &s->walker_create,
        .random = &s->host->game_random_generator,
        .road_map = pharaoh_mission_scene_access_map(s->scene),
        .ring_search = &s->animal_search,
        .map_width = &s->g.map_width, .map_height = &s->g.map_height,
        .debug_output = god_debug_output, .debug_user_data = s,
        /* 0x00E38EC3 is the pyramid speed-up option byte. */
        .pyramid_scenario = &s->host->settings.pyramid_speedup, .pyramid_summary = score.pyramid,
        .pyramid_style = pyramid != NULL ? pyramid->pyramid_style : 0,
        .regular_part_counts = pyramid != NULL ? pyramid->regular_part_counts : NULL,
        .style_five_part_counts = pyramid != NULL ? pyramid->style_five_part_counts : NULL,
        .frontier_parts = pyramid != NULL ? pyramid->frontier_parts : NULL,
        .frontier_count = pyramid != NULL ? pyramid->frontier_count : NULL,
        .complex_temple_by_variant = pyramid != NULL ? pyramid->complex_temple_by_variant : NULL,
        .variant_entry_offsets = pyramid != NULL ? pyramid->variant_entry_offsets : NULL,
        .grid_start = pyramid != NULL ? pyramid->grid_start : NULL, .surface = surface,
        .segment_blocked = pyramid != NULL ? pyramid->segment_blocked : NULL,
        .lifecycle = &s->lifecycle,
        .formations = (PharaohGodFormation *)native(s, PHARAOH_SCENE_NATIVE_FORMATIONS, 0x80),
        .crt_random = s->random,
        .building_count_total = (const int32_t *)(const void *)counts->total,
        .industry_active_count = native(s, PHARAOH_SCENE_NATIVE_INDUSTRY_ACTIVE, 4),
        .storage_deliver = &b->storage,
        .storage_slots = native(s, PHARAOH_SCENE_NATIVE_STORAGE_SLOTS, 4),
        .sound_device = &s->host->sound.state,
        .sound_stream_operations = &s->host->sound.stream_operations,
        .ambient_override = &s->g.sound_playing,
        .hail_ticks = native(s, PHARAOH_SCENE_NATIVE_SOUND_COUNTDOWN_THIRD, 4), .frog_plague_scratch = native(s, PHARAOH_SCENE_NATIVE_SOUND_COUNTDOWN_SECOND, 4),
        .map_origin = pyramid != NULL ? pyramid->grid_start : NULL,
        .plague_house = &s->g.plague_house, .plague_active = &s->g.plague_active,
        .tile_images = surface->image_ids, .pile_image_first = &s->host->sprite_tags[StoragePileTag].image_index,
        .extended_pile_image_first = &s->host->sprite_tags[StorageExtendedPileTag].image_index, .empty_pile_image = &s->host->sprite_tags[StorageEmptyTag].image_index,
        .messages = &s->messages.publish, .event54_popup = &s->g.event_popup,
        .gods_enabled = pharaoh_mission_scene_gods_enabled(s->scene),
        .flood_quality = native(s, PHARAOH_SCENE_NATIVE_FLOOD_QUALITY, 4),
        .locust_countdown = native(s, PHARAOH_SCENE_NATIVE_LOCUST_COUNTDOWN, 4),
        .workshop_state = &b->workshop, .bast = &b->bast, .tile_chain = &s->tile_chain,
        .road_access = road, .active_building_counts = b->active_counts,
        .celebrant_percent = festival_percent, .celebrant_types = festival_types,
        .celebrant_counters = b->counters,
        .pyramid_hurry_flag = (uint8_t *)&s->saved->pyramid_speedup_active, /* 0x00EAAF5C */
        .pyramid_hurry_parts = native(s, PHARAOH_SCENE_NATIVE_PYRAMID_COUNTDOWN, 4)};
    const PharaohGodEffectContext *c = &b->c;
    const char *missing = c->road_map == NULL ? "road map" :
        c->pyramid_summary == NULL || c->frontier_count == NULL ? "pyramid owners" :
        c->formations == NULL ? "formations" : b->storage.storages == NULL ? "storages" :
        c->industry_active_count == NULL ? "industry counts" :
        c->storage_slots == NULL ? "storage slots" :
        c->hail_ticks == NULL || c->frog_plague_scratch == NULL ? "plague cells" :
        c->gods_enabled == NULL ? "gods" : c->flood_quality == NULL ? "flood quality" :
        c->locust_countdown == NULL ? "locusts" : c->pyramid_hurry_parts == NULL ?
        "pyramid hurry" : NULL;
    if (missing != NULL) {
        char text[96];
        snprintf(text, sizeof text, "LostTomb: god effect input unbound: %s\n", missing);
        pharaoh_windows_diagnostic_log(text);
        return 0;
    }
    return 1;
}

static void god_effects_store(PharaohWindowsSimulation *s, GodEffectBinding *b)
{
    for (int32_t i = 0; i < 18; i++) *b->counter_slots[i] = b->counters[i];
    (void)s;
}

static void invasion_post_message(void *data, int32_t message, int32_t a, int32_t b,
    int32_t parameters, int32_t force);

/* 0x0042FB30 through the god-effect owners; the health update lends its own. */
static void disease_infect(void *data, int32_t building)
{
    PharaohWindowsSimulation *s = data;
    GodEffectBinding b;
    if (s->active_gods != NULL) { pharaoh_house_plague_clear(&s->active_gods->c, building); return; }
    if (!god_effects_bind(s, &b)) { s->unbound_callbacks |= MISSING_GOD_EFFECT; return; }
    names_load(s);
    pharaoh_house_plague_clear(&b.c, building);
    names_store(s);
    god_effects_store(s, &b);
}

static void disease_publish(void *data, int32_t message, int32_t building_type,
    int32_t grid_offset, int32_t zero_a, int32_t zero_b) /* 0x004E0CF0 */
{
    invasion_post_message(data, message, building_type, grid_offset, zero_a, zero_b);
}

static void health_post_message(void *data, int32_t message, int32_t a, int32_t b) /* 0x004E2970 */
{
    sentiment_post_warning(data, message, a, b);
}

/* The native IDIV raises the processor fault here. */
static void health_divide_fault(void *data)
{
    volatile int32_t zero = 0, one = 1;
    (void)data;
    one = one / zero;
}

/* 0x004834D0 and 0x004835E0 read only x and y: the venue mode their caller
   pushes as a third argument is left on the stack unread. */
static int32_t musician_service(const PharaohHouseServiceContext *c, int32_t x, int32_t y,
    int32_t mode)
{
    (void)mode;
    return pharaoh_house_service_musician(c, x, y);
}

static int32_t dancer_service(const PharaohHouseServiceContext *c, int32_t x, int32_t y,
    int32_t mode)
{
    (void)mode;
    return pharaoh_house_service_dancer(c, x, y);
}

/* 0x005E4B8C: the health bonus of each population limit, read only by 0x004E81D0. */
static const int32_t health_population_bonus[10][2] = {{200, 100}, {400, 90}, {600, 80},
    {800, 70}, {1000, 60}, {1100, 50}, {1200, 40}, {1300, 30}, {1400, 20}, {1500, 10}};

/* 0x004E81D0. Missions 0 and 1 outside custom scenarios take the fixed-health
   path without disease; every other mission spreads plague and malaria. */
static int health_step(PharaohWindowsSimulation *s)
{
    const int fixed = s->host->settings.mission_id < 2 && s->host->settings.is_custom_scenario == 0;
    GodEffectBinding b;
    PharaohHealthRatingLive c = {
        .players = (PharaohHealthPlayerLive *)(void *)s->saved->view.players,
        .buildings = s->saved->view.buildings,.current_player = s->tick.current_player,
        .robber_warning = &s->host->settings.mission_id,
        .scenario_penalty = &s->host->settings.is_custom_scenario, .user = s};
    if (!fixed) {
        if (s->health.buildings == NULL || s->disease.buildings == NULL ||
            !god_effects_bind(s, &b)) return 0;
        c.recalculate = pharaoh_mission_scene_initialize(s->scene)->health_recompute_distances;
        c.population_bonus = health_population_bonus;
        c.house = &s->health; c.disease = &s->disease; c.gods = &b.c;
        c.random = &s->host->game_random_generator;
        c.post_message = health_post_message; c.divide_fault = health_divide_fault;
        names_load(s);
        s->active_gods = &b;
    }
    pharaoh_city_health_update_rating_live(&c);
    if (!fixed) {
        s->active_gods = NULL;
        names_store(s);
        god_effects_store(s, &b);
    }
    return 1;
}

/* 0x004C47A0 with `forced` its third stack argument; the second is unused. */
int pharaoh_windows_simulation_god_effect(PharaohWindowsSimulation *s, int32_t god,
    int32_t forced)
{
    GodEffectBinding b;
    if (s == NULL || !god_effects_bind(s, &b)) {
        if (s != NULL) s->unbound_callbacks |= MISSING_GOD_EFFECT;
        return 0;
    }
    names_load(s);
    ReligionManagerCheckBlessingWrathTrigger(&b.c, god, forced);
    names_store(s);
    god_effects_store(s, &b);
    return 1;
}

/* ---- the event cheats 0x0041CA80..0x0041CCB0 ---- */

static void cheat_god(void *data, int32_t god, int32_t unused, int32_t forced)
{
    (void)unused;
    (void)pharaoh_windows_simulation_god_effect(data, god, forced);
}

static void cheat_post(void *data, int32_t message, int32_t a, int32_t b, int32_t c, int32_t d)
{
    PharaohWindowsSimulation *s = data;
    (void)c; (void)d;
    if (s->messages_bound)
        pharaoh_city_message_post(&s->messages.publish, message, (uint32_t)a, (uint32_t)b, NULL, 0);
    else
        s->unbound_callbacks |= MISSING_MESSAGE;
}

static void cheat_locusts(void *data) /* 0x004E6EB0 */
{
    PharaohWindowsSimulation *s = data;
    int32_t *countdown = native(s, PHARAOH_SCENE_NATIVE_LOCUST_COUNTDOWN, 4);
    if (countdown != NULL) pharaoh_city_locusts_start(s->saved->view.buildings, countdown);
    else s->unbound_callbacks |= MISSING_GOD_EFFECT;
}

static void cheat_frogs(void *data, int32_t strength) /* 0x004E70B0 */
{
    PharaohWindowsSimulation *s = data;
    GodEffectBinding b;
    if (!god_effects_bind(s, &b)) { s->unbound_callbacks |= MISSING_GOD_EFFECT; return; }
    names_load(s);
    pharaoh_frog_plague(&b.c, strength);
    names_store(s);
    god_effects_store(s, &b);
}

static void cheat_hailstorm(void *data) /* 0x004E6ED0 */
{
    PharaohWindowsSimulation *s = data;
    GodEffectBinding b;
    if (!god_effects_bind(s, &b)) { s->unbound_callbacks |= MISSING_GOD_EFFECT; return; }
    names_load(s);
    pharaoh_hailstorm(&b.c);
    names_store(s);
    god_effects_store(s, &b);
}

static void cheat_health_sweep(void *data, int32_t rate) /* 0x004E7200 */
{
    PharaohWindowsSimulation *s = data;
    const PharaohCityHealthSweepLive c = {.buildings = s->saved->view.buildings,
        .highest = s->lifecycle.highest_building_id,
        .walkers = (PharaohWalkerQueryRecord *)(void *)s->saved->view.walkers,
        .tile_chain = &s->tile_chain, .slot_walkers = s->ferry.slot_walkers,
        .countdown = native(s, PHARAOH_SCENE_NATIVE_SWEEP_COUNTDOWN, 4), .interval = native(s, PHARAOH_SCENE_NATIVE_SWEEP_TOTAL, 4)};
    if (c.highest == NULL || c.slot_walkers == NULL || c.countdown == NULL || c.interval == NULL) {
        s->unbound_callbacks |= MISSING_GOD_EFFECT;
        return;
    }
    pharaoh_city_health_sweep(&c, rate);
}

static void cheat_criminals(void *data, int32_t count) /* 0x00469C60 */
{
    PharaohWindowsSimulation *s = data;
    if (s->criminals.resources == NULL || !s->names_ok) {
        s->unbound_callbacks |= MISSING_GOD_EFFECT;
        return;
    }
    names_load(s);
    pharaoh_criminals_spawn_worst(&s->criminals, count);
    names_store(s);
}

static uint8_t cheat_effect_eligible(void *data, int32_t building) /* 0x004E7C90 */
{
    PharaohWindowsSimulation *s = data;
    const PharaohSpecialRoadBindings c = {.buildings = s->saved->view.buildings,
        .roads = pharaoh_mission_scene_access_map(s->scene)};
    return pharaoh_building_special_road_nearby(&c, building);
}

static void cheat_spawn_effect(void *data, int32_t effect) /* 0x004E7AC0 */
{
    PharaohWindowsSimulation *s = data;
    GodEffectBinding b;
    int32_t *selector = native(s, PHARAOH_SCENE_NATIVE_MUMMY_LIMIT, 4);
    if (selector == NULL || !god_effects_bind(s, &b)) {
        s->unbound_callbacks |= MISSING_GOD_EFFECT;
        return;
    }
    const PharaohEffectSpawnLive c = {.effect_selector = selector,
        .highest_building_id = s->lifecycle.highest_building_id,
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .buildings = s->saved->view.buildings, .random = &s->host->game_random_generator,
        .road = pharaoh_mission_scene_access_map(s->scene), .create = &s->walker_create,
        .god = &b.c, .user = s, .eligible = cheat_effect_eligible};
    names_load(s);
    pharaoh_effect_spawn_live(&c, effect);
    names_store(s);
    god_effects_store(s, &b);
}

/* Ancient Astronauts 0x0041CC80: two months of pyramid work when the most
   advanced pyramid is below 75 % (0x004F5340, 0x004F3AA0). */
int pharaoh_windows_simulation_ancient_astronauts(PharaohWindowsSimulation *s)
{
    GodEffectBinding b;
    if (s == NULL || !god_effects_bind(s, &b)) {
        if (s != NULL) s->unbound_callbacks |= MISSING_GOD_EFFECT;
        return 0;
    }
    if (pharaoh_pyramid_progress_band(&b.c) != 0) MonumentHurryWork(&b.c, 2);
    god_effects_store(s, &b);
    return 1;
}

int pharaoh_windows_simulation_cheat_operations(PharaohWindowsSimulation *s,
    PharaohCheatEventOperations *o)
{
    const PharaohCityViewContext *view;
    uint8_t *revenge;
    if (s == NULL || o == NULL || (view = pharaoh_mission_scene_view(s->scene)) == NULL ||
            view->event_54_suppress_flood == NULL)
        return 0;
    revenge = native(s, PHARAOH_SCENE_NATIVE_CHEAT_REVENGE, 1);
    *o = (PharaohCheatEventOperations){.user_data = s, .god_trigger = cheat_god,
        .post_message = cheat_post, .locusts = cheat_locusts, .frogs = cheat_frogs,
        .hailstorm = cheat_hailstorm, .health_sweep = cheat_health_sweep,
        .spawn_criminals = cheat_criminals, .spawn_effect = cheat_spawn_effect,
        .message_urgent = (int32_t *)(void *)&s->g.event_popup,
        .mummy_state = (const int32_t *)(const void *)view->event_54_suppress_flood,
        .mummy_revenge = revenge != NULL ? revenge : &s->g.mummy_revenge};
    return 1;
}

/* 0x004E9F50 is only called for a god index above 4, which rand() % 5 cannot
   produce; no effect is chosen if that ever changes. */
static int32_t mood_angriest(void *data)
{
    ((PharaohWindowsSimulation *)data)->unbound_callbacks |= MISSING_GOD_EFFECT;
    return 0;
}

/* 0x004C47A0 reads its third stack argument as the forced effect; the
   second (the mood roll) is unused. */
static void mood_effect(void *data, int32_t god, int32_t unused, int32_t forced)
{
    (void)unused;
    (void)pharaoh_windows_simulation_god_effect(data, god, forced);
}

static void gods_mood_step(PharaohWindowsSimulation *s, int32_t advance)
{
    const uint8_t *flags = native(s, PHARAOH_SCENE_NATIVE_TUTORIAL_FLAGS, 26);
    static const int32_t tutorial_text = 1; /* 0x0057953C, read from the pinned EXE */
    if (flags == NULL || s->random == NULL) {
        s->unbound_callbacks |= MISSING_GODS;
        return;
    }
    const PharaohGodMoodLive c = {
        .players = (uint8_t *)(void *)s->saved->view.players,
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .scenario_mode = &s->host->settings.is_custom_scenario,
        .tutorial_flags = flags + 4, .warning_text = &s->host->settings.mission_id,
        .warning_mode = &s->host->settings.campaign, .tutorial_text = &tutorial_text,
        .god_status = pharaoh_mission_scene_gods_enabled(s->scene),
        .god_coverage = pharaoh_mission_scene_venue_coverage(s->scene) + 12, /* 0x0078D620 */
        .difficulty = &s->host->settings.difficulty,
        .effects_enabled = &s->host->settings.gods_enabled,
        .day = (const int32_t *)(const void *)s->day.day,
        .buildings = s->saved->view.buildings, .random = s->random, .user = s,
        .tutorial_complete = mood_tutorial, .decrease_effect_timers = mood_timers,
        .select_angriest = mood_angriest, .apply_effect = mood_effect};
    pharaoh_city_gods_update_mood_live(&c, advance);
}

static void day_step(void *data, PharaohDayTickStep step)
{
    PharaohWindowsSimulation *s = data;
    switch (step) {
    case DayStepHealthRating:
        if (health_step(s)) return;
        break;
    case DayStepInvasions:
        if (invasions_step(s)) return;
        break;
    case DayStepEvents:
        if (events_step(s)) return;
        break;
    case DayStepLandRoutes:
        if (init_step(s, PHARAOH_INIT_CITIZEN_ROUTES)) return;
        break;
    case DayStepDestinations:
        if (init_step(s, PHARAOH_INIT_DESTINATIONS)) return;
        break;
    case DayStepWages: case DayStepInterest: case DayStepSalary:
    case DayStepRollWages: case DayStepRollTrade:
    case DayStepRollConstruction: case DayStepRollInterest:
    case DayStepRollSalary: case DayStepRollSundries:
    case DayStepRollRequests:
        finance_step(s,step);
        return;
    case DayStepYearlyTrade:
        yearly_trade_step(s);
        return;
    case DayStepTradeStats:
        trade_stats_step(s);
        return;
    case DayStepYearFinance:
        yearly_tax_step(s);
        return;
    case DayStepYearHousePopulation:
        pharaoh_city_population_request_yearly_update(
            &s->migration.cities[1].yearly_update_requested,
            s->saved->view.buildings,highest_building(s),
            (PharaohHousePopulationPlayerMetrics *)(void *)&s->saved->view.players[*s->tick.current_player]);
        return;
    case DayStepSentiment: {
        if (!s->messages_bound) break;
        int32_t *tax_mood=s->host->tax_model.by_tax_percentage[0];
        const int32_t *difficulty=native(s,PHARAOH_SCENE_NATIVE_RUNTIME_DIFFICULTY,4);
        const int8_t *warning_mode=native(s,PHARAOH_SCENE_NATIVE_WARNING_MODE,1);
        const int32_t *scenario_mode=native(s,PHARAOH_SCENE_NATIVE_SCENARIO_MODE,4);
        if (difficulty==NULL || warning_mode==NULL || scenario_mode==NULL) break;
        const PharaohSentimentUpdateLive sentiment={
            .players=(uint8_t *)(void *)s->saved->view.players,
            .current_player=(const int32_t *)(const void *)s->tick.current_player,
            .buildings=s->saved->view.buildings,.models=s->host->house_models,
            .tax_mood=&tax_mood[0],.base_mood=sentiment_base_mood,
            .difficulty=difficulty,.warning_mode=warning_mode,
            .scenario_mode=scenario_mode,.user=s,
            .wage_bonus=sentiment_wage_bonus,
            .house_population=sentiment_house_population,
            .remove_census=sentiment_remove_census,
            .housing_mood=sentiment_housing_mood,
            .post_warning=sentiment_post_warning};
        pharaoh_city_sentiment_update_live(&sentiment);
        return;
    }
    case DayStepHousePopulation: {
        PharaohPlayerCensusLive census={
            .players=s->saved->view.players,
            .current_player=(const int32_t *)(const void *)s->saved->view.current_player,
            .buildings=s->saved->view.buildings};
        pharaoh_population_update_house_native_e4(&census);
        return;
    }
    case DayStepMessageDelays:
        pharaoh_native_positive_counters_decrement_004e1850(s->g.event_counters);
        return;
    case DayStepSurvivalCountdown:
        active_counter_step(s);
        return;
    case DayStepPopulationHistory:
        population_history_step(s);
        return;
    case DayStepLocusts:
        if(locust_event_step(s))return;
        break;
    case DayStepFestivals:
        if(festival_month_step(s))return;
        break;
    case DayStepTombMaterials:
        pharaoh_game_tick_update_tomb_material_requests(
            s->saved->view.walkers,s->saved->view.buildings,&s->g.tomb_material_requests[0],
            &s->g.tomb_material_requests[1],&s->g.tomb_material_requests[2],
            &s->g.tomb_material_requests[3]);
        return;
    case DayStepTaxes:
        taxes_step(s);
        return;
    case DayStepDebt: {
        if (!s->messages_bound) break;
        PharaohDebtPenaltyContext debt={
            .players=(uint8_t *)(void *)s->saved->view.players,
            .current_player=s->tick.current_player,
            .difficulty=(const int32_t *)(const void *)native(s,PHARAOH_SCENE_NATIVE_RUNTIME_DIFFICULTY,4),
            .penalties=debt_penalties,
            .kingdom_rating=&s->saved->view.players[*s->tick.current_player].kingdom_rating,
            .event_popup=&s->g.event_popup,.messages=&s->messages.publish};
        if (debt.difficulty==NULL) break;
        pharaoh_city_debt_month_tick(&debt);
        return;
    }
    case DayStepTribute:
        tribute_step(s);
        return;
    case DayStepKingdomGroup: {
        const PharaohBuildingKingdomBindings bindings={
            .players=s->saved->view.players,
            .current_player=(const int32_t *)(const void *)s->tick.current_player,
            .types=s->saved->view.buildings,
            .kingdom_rating=&s->saved->view.players[*s->tick.current_player].kingdom_rating};
        pharaoh_building_update_kingdom_group(&bindings);
        return;
    }
    case DayStepFloodPrediction: {
        if (!s->messages_bound) break;
        PharaohFloodCanalContext flood={
            .world=pharaoh_mission_scene_flood_world(s->scene),
            .buildings=s->saved->view.buildings,
            .messages=&s->messages.publish,.event54_popup=&s->g.event_popup,
            .gods_enabled=pharaoh_mission_scene_gods_enabled(s->scene),
            .players=(const PharaohFloodPlayer *)(const void *)s->saved->view.players,
            .current_player=s->tick.current_player};
        FloodManagerFloodPredictionNotification(&flood);
        return;
    }
    case DayStepHouseFood: {
        if (!tutorial_ready(s)) break;
        const PharaohHouseFoodContext food={
            .buildings=(uint8_t *)(void *)s->saved->view.buildings,
            .highest_building=s->lifecycle.highest_building_id,
            .players=(uint8_t *)(void *)s->saved->view.players,
            .current_player=s->tick.current_player,
            .house_food_types=(const uint8_t *)(const void *)&s->host->house_models[0].food_types,
            .editor_active=s->food_update.editor_active,
            .food_count=pharaoh_mission_scene_food_count(s->scene),
            .food_resources=pharaoh_mission_scene_food_ids(s->scene)};
        const PharaohHouseFoodOperations operations={s,house_food_rebuild,house_food_rate};
        pharaoh_house_food_consumption(&food,&operations);
        return;
    }
    case DayStepMorale:
        pharaoh_formation_update_morale_live(
            (PharaohNativeLegionRecord *)(void *)s->saved->destinations[24]);
        return;
    case DayStepRoads:
        pharaoh_map_refresh_roads(pharaoh_mission_scene_surface(s->scene));
        return;
    case DayStepSortMessages:
        pharaoh_mission_scene_sort_messages(s->scene);
        return;
    case DayStepFireDirection:
        pharaoh_building_maintenance_update_fire_direction(s->random,s->fire_spread_direction);
        return;
    default:
        break;
    }
    s->unbound_day |= 1ull << (uint32_t)step;
}

static void day_refresh_water(void *data, int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t flags)
{
    pharaoh_map_refresh_water(
        pharaoh_mission_scene_surface(((PharaohWindowsSimulation *)data)->scene),
        x1, y1, x2, y2, (uint32_t)flags);
}

static void day_ratings(void *data, int32_t yearly)
{
    PharaohWindowsSimulation *s = data;
    if (!ratings_step(s, yearly)) s->unbound_callbacks |= MISSING_RATINGS;
}

static void day_autosave(void *data, const char *file) /* 0x004D4E20 */
{
    PharaohWindowsSimulation *s = data;
    if (s->autosave == NULL) {
        s->unbound_callbacks |= MISSING_AUTOSAVE;
        return;
    }
    (void)s->autosave(s->autosave_user, file);
}

void pharaoh_windows_simulation_bind_autosave(PharaohWindowsSimulation *s,
    int32_t (*save)(void *user, const char *file), void *user)
{
    if (s == NULL) return;
    s->autosave = save;
    s->autosave_user = user;
}

static void day_post(void *data, int32_t message)
{
    PharaohWindowsSimulation *s = data;
    if (!s->messages_bound) {
        s->unbound_callbacks |= MISSING_MESSAGE;
        return;
    }
    pharaoh_city_message_post(&s->messages.publish, message, 0, 0, NULL, 0);
}

static void day_tutorial(void *data, int32_t tutorial)
{
    PharaohWindowsSimulation *s = data;
    if (!tutorial_ready(s)) {
        s->unbound_callbacks |= MISSING_TUTORIAL;
        return;
    }
    pharaoh_tutorial_set_flag(&s->tutorial, tutorial);
}

/* ---- tick phases (0x00451C50) ---- */

/* ---- water lifts, wells and water supplies 0x004555D0 ---- */

/* Native 0x005CD6C8 (front) and 0x005CD6D8 (back), one view for 0x00487E60. */
static const int32_t lift_offsets[8] = {-228, 2, 456, -1, -227, 230, 457, 227};
/* Native 0x005CD678. */
static const int32_t canal_neighbors[4] = {-228, 1, 228, -1};

static void lift_reset_tiles(void *data)
{
    PharaohWindowsSimulation *s = data;
    const PharaohSavedSceneViews *v = &s->saved->view;
    const PharaohSavedGameGeometry *g = pharaoh_mission_scene_geometry(s->scene);
    pharaoh_map_water_supply_clear_canals(v->terrain, v->properties, v->canal_water, v->images,
        v->building_ids, v->buildings, g->grid_start, g->width, g->height, g->grid_border,
        *s->canals.canal_image_base + 0x30);
}

static uint8_t lift_has_source(void *data, int32_t building)
{
    PharaohWindowsSimulation *s = data;
    return (uint8_t)pharaoh_map_water_lift_has_intake(s->saved->view.terrain,
        s->saved->view.buildings, lift_offsets, building);
}

static void lift_changed(void *data, int32_t building)
{
    PharaohWindowsSimulation *s = data;
    pharaoh_map_update_water_lift_image(s->canals.surface, &s->lift_footprint, &s->lift_image,
        building);
}

static void lift_fill_canals(void *data)
{
    pharaoh_floods_fill_canals(&((PharaohWindowsSimulation *)data)->canals);
}

static int32_t lift_determine_orientation(void *data, int32_t x, int32_t y, uint32_t rotate,
    uint8_t allow)
{
    return pharaoh_map_water_determine_orientation_size2(
        &((PharaohWindowsSimulation *)data)->lift_placement, x, y, rotate, allow);
}

static void lift_irrigate(void *data, int32_t tile)
{
    pharaoh_canal_flood_fill(&((PharaohWindowsSimulation *)data)->canals, tile);
}

static void lift_mark_terrain(void *data, int32_t x, int32_t y, int32_t size, int32_t radius,
    uint32_t bits)
{
    PharaohWindowsSimulation *s = data;
    PharaohMapAreaCursor cursor = {s->canals.surface->area_x, s->canals.surface->area_y,
        s->canals.surface->area_offset};
    pharaoh_map_terrain_or_area(s->canals.surface->map, x, y, size, radius, bits, &cursor);
}

static void lift_place_image(void *data, uint16_t building, int32_t x, int32_t y, int32_t w,
    int32_t h, int32_t image, int32_t flags)
{
    pharaoh_map_place_surface_square(((PharaohWindowsSimulation *)data)->canals.surface, building,
        x, y, w, h, (uint32_t)image, (uint32_t)flags);
}

/* Labor assignment 0x00459670 updates ferry landings (type 0x88) through the
   ferry map, which has no host owner yet. */
static int labor_reaches_ferry(const PharaohWindowsSimulation *s)
{
    const PharaohBuildingTypeRecord *b = s->saved->view.buildings;
    for (int32_t id = 1; s->ferry.map == NULL && id <= *s->lifecycle.highest_building_id; ++id) {
        if (b[id].state == BuildingStateInUse && b[id].building_type == BuildingFerryLanding) return 1;
    }
    return 0;
}

static void vegetation_image(void *data, int32_t tile)
{
    pharaoh_map_set_vegetation_image(
        pharaoh_mission_scene_surface(((PharaohWindowsSimulation *)data)->scene), (uint32_t)tile);
}

static int32_t vegetation_route(void *data, int32_t x, int32_t y, const int32_t *targets,
    int32_t count)
{
    return pharaoh_map_route_find_land_fallback(&((PharaohWindowsSimulation *)data)->land_routing,
        x, y, targets, count);
}

static int lifecycle_bound_ok(const PharaohWindowsSimulation *s);
static int house_bound_ok(const PharaohWindowsSimulation *s);

static void tick_step(void *data, PharaohTickStep step)
{
    PharaohWindowsSimulation *s = data;
    PharaohBuildingTypeRecord *buildings = s->saved->view.buildings;

    switch (step) {
    case TickStepExportKeep:
        if (init_step(s, PHARAOH_INIT_EXPORT_KEEP)) return;
        break;
    case TickStepRoadNetworks:
        if (init_step(s, PHARAOH_INIT_ROAD_NETWORK)) return;
        break;
    case TickStepGranarySupply:
        if (init_step(s, PHARAOH_INIT_GRANARY_STOCKS)) return;
        break;
    case TickStepHighestIds:
        if (init_step(s, PHARAOH_INIT_HIGHEST_BUILDING)) return;
        break;
    case TickStepKingdomAccess:
        if (init_step(s, PHARAOH_INIT_KINGDOM_ACCESS)) return;
        break;
    case TickStepBuildingCounts:
        if (init_step(s, PHARAOH_INIT_BUILDING_COUNTS)) return;
        break;
    case TickStepServiceCoverage:
        if (init_step(s, PHARAOH_INIT_CULTURE_COVERAGE)) return;
        break;
    case TickStepRotatedImages:
        if (init_step(s, PHARAOH_INIT_ROTATED_BUILDINGS)) return;
        break;
    case TickStepFlagReset:
        pharaoh_native_flag_reset_00452150(&s->g.flag_78d784);
        return;
    case TickStepHousesCovered:
        pharaoh_buildings_decay_houses_covered(buildings, highest_building(s));
        return;
    case TickStepWorkshopStock:
        pharaoh_city_workshop_stock_update(&s->lifecycle);
        return;
    case TickStepHousingCapacity:
        pharaoh_housing_rebuild_capacity(&s->migration);
        return;
    case TickStepOvercrowding:
        if (s->displaced.random_pool == NULL || s->displaced.random_pool_index == NULL
                || s->displaced.map_origin == NULL || s->walker_create.walkers == NULL) break;
        names_load(s);
        PopulationManagerHandleHouseOverpopulation(&s->migration);
        names_store(s);
        return;
    case TickStepMigration:
        if (!s->messages_bound || s->migration.population_milestones == NULL
                || s->migration.random_pool == NULL || s->migration.random_pool_index == NULL
                || s->migration.warnings == NULL || s->migration.messages == NULL
                || s->migration.messages->ui == NULL
                || s->migration_warnings.editor_active == NULL
                || s->migration_warnings.scenario_mode == NULL
                || s->migration_warnings.warnings == NULL) break;
        names_load(s);
        PopulationManagerMonthlyUpdate(&s->migration);
        names_store(s);
        return;
    case TickStepWaterAccess:
        pharaoh_city_update_water_access(&s->lifecycle);
        return;
    case TickStepDesirabilityBuildings:
        pharaoh_map_desirability_rebuild_buildings(&s->desirability);
        return;
    case TickStepDesirabilityTerrain:
        pharaoh_map_desirability_add_terrain(&s->desirability);
        return;
    case TickStepLaborDemand:
        pharaoh_city_labor_rebuild_demand(&s->labor);
        return;
    case TickStepProduction:
        if (s->farm_growth.draw == NULL || s->farm_growth.draw->surface == NULL) break;
        pharaoh_industry_production_update(&s->production, &s->production_ops);
        return;
    case TickStepMoneyValues:
        pharaoh_building_refresh_money_values(buildings, s->lifecycle.highest_building_id,
            money_value, s);
        return;
    case TickStepCultureDecay:
    case TickStepHouseCulture: {
        const PharaohHouseCultureContext culture = {
            (uint8_t *)(void *)s->saved->view.buildings,
            s->lifecycle.highest_building_id,
            pharaoh_mission_scene_venue_coverage(s->scene)
        };
        if (step == TickStepCultureDecay) pharaoh_house_decay_culture(&culture);
        else pharaoh_house_calculate_culture(&culture);
        return;
    }
    case TickStepEntertainment:
        entertainment_step(s);
        return;
    case TickStepBuildingDesirability:
        building_desirability_step(s);
        return;
    case TickStepWarehouseStock:
        /* 0x0045AAA0 only rebuilds player 1's storage totals; the trade
           export/withdraw members are not reached from this step. */
        pharaoh_warehouse_update_stock(&s->warehouse);
        return;
    case TickStepLifecycle:
        if (!tutorial_ready(s) || !lifecycle_bound_ok(s)) break;
        names_load(s);
        pharaoh_building_update_lifecycle(&s->lifecycle);
        names_store(s);
        return;
    case TickStepFireDamage:
        if (!tutorial_ready(s) || !lifecycle_bound_ok(s)) break;
        names_load(s);
        BuildingUpdateRisks(&s->lifecycle);
        names_store(s);
        return;
    case TickStepBurningRuins:
        if (!tutorial_ready(s) || !lifecycle_bound_ok(s)) break;
        names_load(s);
        FireManagerProcessBurningBuildings(&s->lifecycle);
        names_store(s);
        return;
    case TickStepHouseEvolve:
        if (!tutorial_ready(s) || !house_bound_ok(s)) break;
        pharaoh_house_tick_evolve(&s->lifecycle);
        return;
    case TickStepFood:
        if (!tutorial_ready(s)) break;
        pharaoh_city_update_food(&s->food_update);
        return;
    case TickStepCriminals:
        pharaoh_criminals_update(&s->criminals);
        return;
    case TickStepUnemployment:
        if (!s->messages_bound) break;
        pharaoh_city_labor_update_unemployment(&s->unemployment);
        return;
    case TickStepDebtBailout:
        if (bailout_step(s)) return;
        break;
    case TickStepTraders:
        if (traders_step(s)) return;
        break;
    case TickStepWalkerGeneration:
        if (walker_generation_step(s)) return;
        break;
    case TickStepMonuments:
        if (monuments_step(s)) return;
        break;
    case TickStepLaborAssign:
        if (s->ferry.buildings == NULL || labor_reaches_ferry(s)) break;
        pharaoh_city_labor_assign_buildings(&s->labor, &s->ferry);
        return;
    case TickStepDockWater:
        if (s->dock_access.river_entry_x == NULL) break;
        pharaoh_docks_refresh_water_access(&s->dock_access);
        return;
    case TickStepWaterLifts:
        if (s->lifts.work_list == NULL || s->lifts.lifts_disabled == NULL
                || s->lifts.desirability == NULL || s->canals.world == NULL) break;
        pharaoh_water_lift_propagation_rebuild(&s->lifts, &s->lift_ops);
        return;
    case TickStepVegetation:
        if (s->vegetation.land_base == NULL || s->land_routing.search_count == NULL) break;
        pharaoh_map_vegetation_grow_live(&s->vegetation);
        return;
    case TickStepLaborShares:
        pharaoh_city_labor_rebuild_building_shares(&s->labor);
        return;
    case TickStepServiceDecay:
        pharaoh_map_service_visit_decay(&s->service_decay);
        return;
    case TickStepTaxCollectorDecay:
        pharaoh_house_service_decay_tax_collector(buildings, highest_building(s));
        return;
    case TickStepResetCounters: {
        PharaohBuildingTick47Counters counters;
        memcpy(&counters, s->g.tick47, sizeof counters);
        pharaoh_building_reset_tick47_counters(&counters);
        memcpy(s->g.tick47, &counters, sizeof counters);
        return;
    }
    case TickStepDay:
        pharaoh_game_day_tick(&s->day, &s->day_ops);
        return;
    case TickStepPyramids:
        /* 0x004F3890: one levelling or block step for every pyramid while any is active. */
        if (s->pyramid_construction.summary != NULL) {
            pharaoh_pyramid_construction_tick(&s->pyramid_construction);
            return;
        }
        break;
    default:
        break;
    }
    s->unbound_tick |= 1ull << (uint32_t)step;
}

static void tick_gods(void *data, int32_t flag)
{
    gods_mood_step(data, flag);
}

static int army_bind(PharaohWindowsSimulation *s);
static void walker_sound_refresh(PharaohWindowsSimulation *s);

static void tick_armies(void *data, int32_t second)
{
    PharaohWindowsSimulation *s = data;
    walker_sound_refresh(s);
    if (!army_bind(s)) {
        s->unbound_callbacks |= MISSING_ARMIES;
        return;
    }
    pharaoh_army_update_all(&s->army, second);
}

static int32_t tick_group(void *data, int32_t value)
{
    return pharaoh_building_group_index(
        ((PharaohWindowsSimulation *)data)->saved->view.buildings, value);
}

static void tick_close_sound(void *data, int32_t channel)
{
    PharaohWindowsSimulation *s = data;
    if (!s->host->sound.ready) {
        s->unbound_callbacks |= MISSING_SOUND;
        return;
    }
    pharaoh_digital_sound_stream_close(&s->host->sound.state, (uint32_t)channel,
        &s->host->sound.stream_operations);
}

static void tick_marsh(void *data, int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    pharaoh_map_refresh_marshland(
        pharaoh_mission_scene_surface(((PharaohWindowsSimulation *)data)->scene), x1, y1, x2, y2);
}

static void tick_attach(void *data, int32_t walker)
{
    pharaoh_walker_attach_to_tile(&((PharaohWindowsSimulation *)data)->tile_chain, walker);
}

/* ---- native tick 0x004D7090 ---- */

static const int32_t outcome_tutorial_mission = 4; /* 0x005795E4, read from the pinned EXE */

static PharaohFloat80 flood_from_int(void *d, int32_t v) { (void)d; return pharaoh_x87_from_i32(v); }
static PharaohFloat80 flood_from_double(void *d, double v) { (void)d; return pharaoh_x87_from_double(v); }
static PharaohFloat80 flood_multiply(void *d, PharaohFloat80 a, PharaohFloat80 b)
{ (void)d; return pharaoh_x87_multiply80(a, b); }
static PharaohFloat80 flood_divide(void *d, PharaohFloat80 a, PharaohFloat80 b)
{ (void)d; return pharaoh_x87_divide80(a, b); }
static PharaohFloat80 flood_subtract(void *d, PharaohFloat80 a, PharaohFloat80 b)
{ (void)d; return pharaoh_x87_subtract80(a, b); }
static uint8_t flood_compare(void *d, PharaohFloat80 a, PharaohFloat80 b)
{ (void)d; return pharaoh_x87_compare_c0(a, b); }
static int32_t flood_truncate(void *d, PharaohFloat80 v)
{ (void)d; return (int32_t)(uint32_t)pharaoh_x87_truncate80(&v); }

static const double flood_list_scale = 100.0;  /* 0x0056F470 */
static const double flood_list_divisor = 25.0; /* 0x0056F678 */

static int32_t flood_scaled_count(void *data, int32_t count, const double *scale,
    const double *divisor)
{
    const PharaohFloat80 factor = pharaoh_x87_from_double(*scale);
    const PharaohFloat80 value = pharaoh_x87_divide80(
        pharaoh_x87_multiply80(pharaoh_x87_from_i32(count), factor),
        pharaoh_x87_multiply80(pharaoh_x87_from_double(*divisor), factor));
    (void)data;
    return (int32_t)(uint32_t)pharaoh_x87_truncate80(&value);
}

static uint8_t flood_fertility(void *data, int32_t depth, double first, double second)
{
    (void)data;
    return (uint8_t)pharaoh_x87_i32_multiply_pair(depth, &first, &second);
}

static void flood_process_tile(void *data, PharaohFloodTile *tile, uint32_t mode)
{
    pharaoh_flood_tile_update_live(&((PharaohWindowsSimulation *)data)->flood_tile, tile,
        (uint8_t)mode);
}

static void flood_process_list(void *data, PharaohFloodList *list, uint32_t mode,
    int32_t percent, uint8_t all)
{
    pharaoh_flood_list_process(list, &((PharaohWindowsSimulation *)data)->flood_process, mode,
        (uint32_t)percent, all);
}

static void flood_clear_list(void *data, PharaohFloodList *list)
{
    const PharaohFloodListAdvanceOperations o = {&((PharaohWindowsSimulation *)data)->flood_process,
        pharaoh_flood_list_process_callback};
    pharaoh_flood_list_advance_recede_pass(list, &o);
}

static void flood_begin(void *data, PharaohFloodWorld *world)
{
    (void)world;
    pharaoh_floods_begin_season(&((PharaohWindowsSimulation *)data)->flood_begin);
}

/* 0x00489510 sums farms and granaries; without them both totals are zero and
   it posts nothing. Its farm owners are not bound to the host yet. */
static int32_t gen_farm_growth(void *data, int32_t building);

static int32_t farm_warning_floodplain(void *data, int32_t building) /* 0x00488050 */
{
    return production_floodplain_farm(data, building);
}

static int32_t farm_warning_produce(void *data, int32_t building, int32_t configured) /* 0x00488140 */
{
    return pharaoh_food_supply_farm_capacity(&((PharaohWindowsSimulation *)data)->food, building,
        (uint8_t)configured);
}

static uint8_t farm_warning_is_farm(void *data, int32_t building) /* 0x00488030 */
{
    return (uint8_t)pharaoh_building_is_farm(((PharaohWindowsSimulation *)data)->saved->view.buildings,
        building);
}

static void farm_warning_post(void *data, int32_t warning) /* 0x004E2970 */
{
    sentiment_post_warning(data, warning, 0, 0);
}

/* Flood day 49 calls 0x00489510 on the farm object 0x00BCA350. */
static void flood_farm_warning(void *data)
{
    PharaohWindowsSimulation *s = data;
    const PharaohScenarioPlayerRuntime *player;
    PharaohFarmStorageContext c = {.buildings = s->saved->view.buildings,
        .operations = {.is_floodplain_farm = farm_warning_floodplain, .is_farm = farm_warning_is_farm,
            .expected_produce = farm_warning_produce, .growth_percentage = gen_farm_growth,
            .show_warning = farm_warning_post},
        .user_data = s};
    if (!s->messages_bound || s->tick.current_player == NULL) {
        s->unbound_callbacks |= MISSING_FARM_WARNING;
        return;
    }
    player = &s->saved->view.players[*s->tick.current_player];
    memcpy(&c.osiris_double_farm_yield, &player->osiris_double_farm_yield, 4); /* 0x00EA6204 */
    pharaoh_farm_warn_food_storage(&c);
}

/* The native IDIV raises the processor fault here. */
static void flood_divide_fault(void *data)
{
    volatile int32_t zero = 0, one = 1;
    (void)data;
    one = one / zero;
}

static void walker_action_unbound(void *data)
{
    ((PharaohWindowsSimulation *)data)->unbound_callbacks |= MISSING_WALKER;
}

/* 0x0051F780 is a single RET (types 0, 72 and 94 of table 0x005DC28C). */
static void walker_action_none(void *data) { (void)data; }

/* Native 0x005DC28C. The action functions are not translated yet. */
static void (*walker_actions[256])(void *);

static void native_undo(void *data)
{
    pharaoh_map_update_undo_timer(&((PharaohWindowsSimulation *)data)->undo_timer);
}

static void native_city(void *data)
{
    PharaohWindowsSimulation *s = data;
    pharaoh_city_tick_phase(&s->tick, &s->tick_ops);
}

static void native_floods(void *data)
{
    PharaohWindowsSimulation *s = data;
    /* Flooded farms are redrawn through the mission renderer (first frame: unset). */
    if (s->farm_growth.draw == NULL || s->farm_growth.draw->surface == NULL) return;
    s->flood_tile.farm_draw = s->farm_growth.draw;
    pharaoh_flood_season_update_live(&s->flood_season);
}

static void native_walkers(void *data)
{
    PharaohWindowsSimulation *s = data;
    if (!lifecycle_bound_ok(s) || s->walker_cycle.profile->get_tick_count == NULL) return;
    pharaoh_walker_update_cycle_live(&s->walker_cycle);
}

/* 0x0041FF60: animate the workers' spots on every monument. The completion
   check 0x0046F200 is a separate step of the city tick phase. */
static void native_monuments(void *data)
{
    PharaohWindowsSimulation *s = data;
    const PharaohConstructionSupportContext *support =
        pharaoh_mission_scene_construction_support(s->scene);
    if (support == NULL || support->animations == NULL || s->random == NULL ||
            s->saved->view.walkers == NULL) {
        s->unbound_callbacks |= MISSING_MONUMENT_ANIMATION;
        return;
    }
    pharaoh_monument_animate_all(support->animations, support->animation_scripts,
        support->animation_script_count,
        (const PharaohWalkerQueryRecord *)(const void *)s->saved->view.walkers, s->random);
}

/* 0x0044BE30 over the live city, below. */
static uint8_t earthquake_step(void *data, PharaohScenarioEvent *event);

static void native_earthquakes(void *data)
{
    PharaohWindowsSimulation *s = data;
    uint8_t *manager = native(s, PHARAOH_SCENE_NATIVE_EVENT_MANAGER, 0x48b6);
    const int16_t *entry = SCENARIO_CELL(s, land_entry_x);
    if (manager == NULL) return;
    PharaohEventScanContext c = {.events = (PharaohScenarioEvent *)(void *)(manager + 4),
        .event_count = (const int32_t *)(const void *)manager, .manager = manager,
        .editor_active = &s->host->editor_flag_605a3c, .entry_point_x = entry,
        .entry_point_y = entry + 1, .user_data = s, .earthquake_due = earthquake_step};
    pharaoh_events_check_earthquakes(&c);
}

static uint8_t outcome_resources(void *data)
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_monument_resources_complete(native(s, PHARAOH_SCENE_NATIVE_MONUMENT_DELIVERED, 36u * 4u), native(s, PHARAOH_SCENE_NATIVE_MONUMENT_REQUIRED, 36u * 4u));
}

/* 0x004EA920: the defeat dialog's replay availability 0x00EA1380. */
static void outcome_lose_prepare(void *data)
{
    PharaohWindowsSimulation *const s = data;
    PharaohWindowsStartupHost *const h = s->host;
    h->replay_available = h->mission_replay_available != NULL ?
        h->mission_replay_available(h->mission_replay_user) : 0;
}

static void outcome_unbound(void *data)
{
    ((PharaohWindowsSimulation *)data)->unbound_callbacks |= MISSING_OUTCOME;
}

/* 0x0041AA20: the lost mission's timed move to window 0x33. */
static void outcome_transition(void *data, int32_t value, int32_t window,
    int32_t duration_ms)
{
    PharaohWindowsSimulation *const s = data;
    pharaoh_windows_timed_window_start(&s->host->current_window_id,
        &s->host->graphics.redraw_requested, (uint32_t)value, (uint8_t)window,
        duration_ms);
}

/* 0x004CF1C0 and 0x00538DC0 through the host's window video. */
static void outcome_clear_video(void *data)
{
    PharaohWindowsSimulation *s = data;
    if (s->host->window_video_clear == NULL) { outcome_unbound(s); return; }
    s->host->window_video_clear(s->host->window_video_user);
}

static void outcome_video(void *data, const char *path, int32_t x, int32_t y, int32_t a, int32_t b)
{
    PharaohWindowsSimulation *s = data;
    if (s->host->window_video_start == NULL) { outcome_unbound(s); return; }
    (void)s->host->window_video_start(s->host->window_video_user, path, x, y, a, b);
}

static void outcome_slot(void *data, int32_t slot)
{
    /* 0x004F52F0 is a pure query here; the native caller ignores its result. */
    (void)data; (void)slot;
}

static void native_outcome(void *data)
{
    PharaohWindowsSimulation *s = data;
    if (!tutorial_ready(s)) return;
    /* F54118 is the host's window video mode once the dispatch binds it. */
    s->outcome.video_mode = s->host->window_video_mode != NULL ?
        s->host->window_video_mode : &s->g.outcome_video;
    pharaoh_mission_evaluate_outcome_live(&s->outcome);
}

/* ---- walker movement 0x004A5DA0 -> 0x004B27E0 ---- */

/* Native 0x005F80FC and 0x005DBF70, read from the pinned EXE. */
static const int32_t walker_steps[8] = {-228, -227, 1, 229, 228, 227, -1, -229};
static const int32_t walker_service_channels[110] = {
    -1, -1, -1, -1, -1, 7, -1, 7, 2, -1, 1, -1, -1, -1, -1, 4, 4, 4, 4, -1, -1, -1,
    -1, -1, -1, -1, 8, 6, -1, 5, 5, 9, 9, 9, 9, -1, -1, -1, -1, 8, 3, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 6, -1,
    8, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0,
    3, 3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 4, -1, -1, -1, -1};

#define REACH(name, function, context) \
    static uint32_t name(void *data, int32_t x, int32_t y, int32_t to_x, int32_t to_y) \
    { return function(&((PharaohWindowsSimulation *)data)->context, x, y, to_x, to_y); }
REACH(reach_citizen, pharaoh_map_reachable_citizen, land_routing)
REACH(reach_secondary, pharaoh_map_reachable_secondary_road, secondary_road)
REACH(reach_road, pharaoh_map_reachable_land_road, land_routing)
REACH(reach_exclude_three, pharaoh_map_reachable_land_exclude_three, land_routing)
REACH(reach_road_or_five, pharaoh_map_reachable_land_road_or_five, land_routing)
REACH(reach_extended, pharaoh_map_reachable_land_extended, land_routing)
REACH(reach_extended_three, pharaoh_map_reachable_land_extended_exclude_three, land_routing)
REACH(reach_open, pharaoh_map_reachable_land_open_terrain, land_routing)
REACH(reach_any, pharaoh_map_reachable_unrestricted, land_routing)
REACH(reach_cost_six, pharaoh_map_reachable_land_cost_six, land_routing)
#undef REACH

static uint32_t path_water_eight(void *data, int32_t x, int32_t y)
{
    return pharaoh_water_routing_fill_eight(&((PharaohWindowsSimulation *)data)->water_routing, x, y);
}

static int32_t path_land(void *data, int32_t directions, int32_t slot, int32_t to_x, int32_t to_y,
    int32_t x, int32_t y)
{
    return pharaoh_map_route_build_land(&((PharaohWindowsSimulation *)data)->route_paths,
        directions, slot, to_x, to_y, x, y);
}

static int32_t path_water(void *data, int32_t slot, int32_t to_x, int32_t to_y, int32_t x,
    int32_t y, int32_t mode)
{
    return pharaoh_map_route_build_water(&((PharaohWindowsSimulation *)data)->route_paths,
        slot, to_x, to_y, x, y, mode);
}

static int32_t path_directional(void *data, int32_t slot, int32_t to_x, int32_t to_y, int32_t x,
    int32_t y, int32_t direction)
{
    return pharaoh_map_backtrack_directional(&((PharaohWindowsSimulation *)data)->route_backtrack,
        slot, to_x, to_y, x, y, direction);
}

/* The movement view starts at 0x00BCD600, eight bytes into the walker record. */
static PharaohWalkerMovementRecord *walker_movement(PharaohWalkerQueryRecord *walkers)
{
    return (PharaohWalkerMovementRecord *)(void *)((uint8_t *)(void *)walkers + 8);
}

static void walker_prepare(void *data, int32_t walker, int32_t flag)
{
    (void)flag;
    (void)pharaoh_walker_dispatch_service_live(&((PharaohWindowsSimulation *)data)->walker_service,
        walker);
}

static void walker_route_start(void *data, int32_t walker)
{
    pharaoh_walker_route_to_destination_live(
        &((PharaohWindowsSimulation *)data)->route_destination, walker);
}

static void walker_route_step(void *data, int32_t walker)
{
    pharaoh_walker_update_route_direction(&((PharaohWindowsSimulation *)data)->route_direction,
        walker);
}

static void walker_route_check(void *data, int32_t walker)
{
    pharaoh_walker_check_next_terrain_live(&((PharaohWindowsSimulation *)data)->terrain_check,
        walker);
}

static int32_t walker_advance(void *data, int32_t walker, int32_t ticks)
{
    pharaoh_walker_route_ticks_live(&((PharaohWindowsSimulation *)data)->route_tick, walker, ticks);
    return 0;
}

static int collapse_context(PharaohWindowsSimulation *s, PharaohCellCollapseContext *c);

/* 0x004690F0: soldiers and enemies (terrain usage 2) heat a wall or gate tile;
   it collapses above the threshold (10 from 0x004B360F). */
static void walker_heat(void *data, int32_t tile, int32_t threshold)
{
    PharaohWindowsSimulation *s = data;
    PharaohCellCollapseContext c;
    if (!collapse_context(s, &c)) {
        s->unbound_callbacks |= MISSING_WALKER;
        return;
    }
    pharaoh_city_cell_add_heat(&c, tile, threshold);
}

static void walker_nearest(void *data, int32_t *x, int32_t *y)
{
    PharaohWindowsSimulation *s = data;
    (void)pharaoh_map_find_nearest_free_land_tile(
        pharaoh_mission_scene_surface(s->scene)->geometry,
        pharaoh_mission_scene_geometry(s->scene)->grid_start, s->land_routing.land_routes,
        s->saved->view.building_ids, x, y);
}

static void walker_detach_tile(void *data, int32_t walker)
{
    pharaoh_walker_detach_from_tile(&((PharaohWindowsSimulation *)data)->tile_chain, walker);
}

static void walker_detach_slot(void *data, int32_t walker)
{
    PharaohWindowsSimulation *s = data;
    pharaoh_walker_detach_slot_link(s->saved->view.walkers, s->ferry.slot_walkers, walker);
}

static int32_t walker_find_ferry(void *data, int32_t walker, int32_t building)
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_walker_route_find_ferry_on_path(s->saved->view.walkers,
        s->saved->view.buildings, s->saved->view.building_ids, s->route_direction.route_bytes,
        walker_steps, walker, building);
}

static int32_t walker_queue_full(void *data, uint8_t queue)
{
    return pharaoh_ring_queue_is_full(
        &((PharaohWindowsSimulation *)data)->ferry.queues[queue].queue);
}

static void walker_queue_push(void *data, uint8_t queue, int32_t *walker)
{
    (void)pharaoh_ring_queue_push(
        &((PharaohWindowsSimulation *)data)->ferry.queues[queue].queue, walker);
}

static void walker_move_next(void *data, int32_t walker)
{
    pharaoh_walker_move_to_next_tile(&((PharaohWindowsSimulation *)data)->walker_motion, walker);
}

static void walker_melee(void *data, int32_t walker) /* 0x004B17D0 */
{
    PharaohWindowsSimulation *s = data;
    walker_sound_refresh(s);
    pharaoh_walker_melee_tick(&s->roam_melee, walker);
}

static void migrant_house_type(void *data, int32_t house, int16_t type)
{
    evolve_change(data, house, type);
}

static void migrant_population(void *data, int32_t player, int32_t people)
{
    pharaoh_city_population_change(&((PharaohWindowsSimulation *)data)->migration, player, people);
}

static void migrant_displaced(void *data, int32_t player, int32_t people)
{
    const PharaohPlayerCensusLive census = sentiment_census(data);
    pharaoh_population_add_displaced_to_census(&census, player, people);
}

static void immigrant_action(void *data)
{
    pharaoh_walker_immigrant_action(&((PharaohWindowsSimulation *)data)->migrants);
}

static void emigrant_action(void *data)
{
    pharaoh_walker_emigrant_action(&((PharaohWindowsSimulation *)data)->migrants);
}

static void homeless_action(void *data)
{
    pharaoh_walker_homeless_action(&((PharaohWindowsSimulation *)data)->migrants);
}

/* ---- service walkers ---- */

static int32_t roam_prepare(void *data, int32_t walker, int32_t flag)
{
    (void)flag;
    return pharaoh_walker_dispatch_service_live(
        &((PharaohWindowsSimulation *)data)->walker_service, walker);
}

static void roam_update(void *data, int32_t walker, int32_t steps)
{
    pharaoh_walker_service_roam_live(&((PharaohWindowsSimulation *)data)->roam, walker, steps);
}

static void roam_move(void *data, int32_t walker, uint32_t speed)
{
    pharaoh_walker_speed_schedule_live(&((PharaohWindowsSimulation *)data)->walker_speed, walker,
        speed);
}

static void service_roam(void *data)
{
    PharaohWindowsSimulation *s = data;
    if (s->saved->view.walkers[*s->walker_cycle.current_walker].action_state == WalkerActionFighting) {
        walker_melee(s, *s->walker_cycle.current_walker);
        return;
    }
    pharaoh_walker_update_service_roaming(&s->roaming);
}

static void service_action(void *data)
{
    pharaoh_walker_service_action(&((PharaohWindowsSimulation *)data)->services);
}

static void water_carrier_roam(void *data, int32_t primary_owner) /* 0x00493610 */
{
    (void)primary_owner;
    pharaoh_walker_update_service_roaming(&((PharaohWindowsSimulation *)data)->roaming);
}

static void water_carrier_action(void *data) /* type 87, 0x004ABD50 */
{
    PharaohWindowsSimulation *s = data;
    const PharaohServiceActionContext *c = &s->services;
    (void)pharaoh_walker_update_water_carrier(c->walkers, c->buildings, c->current_walker,
        *c->view_orientation, c->image_groups[98][0], c->image_groups[99][0],
        s->service_roamer.corpse_offsets, c->image_direction, water_carrier_roam, s);
}

static void schoolchild_action(void *data)
{
    PharaohWindowsSimulation *s = data;
    (void)pharaoh_schoolchild_update(s->saved->view.walkers, *s->walker_cycle.current_walker,
        (int32_t)s->host->sprite_tags[588].image_index); /* 0x00F56E14 */
}

static void worker_action(void *data)
{
    PharaohWindowsSimulation *s = data;
    (void)pharaoh_worker_update(s->saved->view.walkers, s->saved->view.buildings,
        *s->walker_cycle.current_walker);
}

static void seagulls_action(void *data)
{
    PharaohWindowsSimulation *s = data;
    pharaoh_figure_seagulls_action(s->saved->view.walkers, *s->walker_cycle.current_walker);
}

/* ---- herd animals ---- */

/* Native 0x005CDB78, 0x005E4DF0, 0x005E4DD0 and the 48-byte animal terrain rows
   0x005E4C24 (three climates) and 0x005E4CB4 (climate * 2 + predator), all read
   from the pinned EXE. The amphibious flag is BYTE +0x18 of each row. */
static const int32_t animal_spots[16][2] = {{0, 0}, {2, 1}, {-1, -1}, {1, 1}, {1, 0}, {-1, 1},
    {3, 1}, {-2, -1}, {0, 2}, {-4, 0}, {-1, 3}, {0, 3}, {1, 4}, {4, 0}, {2, 3}, {-3, 2}};
/* One 48-byte animal terrain row of the tables below. */
typedef struct HostAnimalTerrainRow {
    uint32_t native_00[6];
    uint32_t amphibious;      /* +0x18, read as a BYTE */
    uint32_t native_1c;
    uint32_t target_distance; /* +0x20, the hunt search distance */
    uint32_t native_24[3];
} HostAnimalTerrainRow;
_Static_assert(sizeof(HostAnimalTerrainRow) == 0x30 &&
    offsetof(HostAnimalTerrainRow, amphibious) == 0x18 &&
    offsetof(HostAnimalTerrainRow, target_distance) == 0x20, "animal terrain row");
static const uint32_t herd_approach_kinds[3] = {70, 68, 69};
static const uint32_t herd_predator_kinds[4] = {73, 82, 83, 84};
static const uint32_t prey_terrain[36] = {262144, 7, 0, 4, 8, 5, 0, 0, 0, 0, 9, 70,
    0, 7, 0, 4, 8, 10, 0, 0, 0, 0, 9, 69, 0, 7, 0, 4, 8, 8, 0, 0, 0, 0, 9, 84};
static const uint32_t predator_terrain[72] = {262148, 3, 0, 16, 0, 0, 1, 90, 4, 10, 9, 102,
    0, 6, 0, 16, 30, 2, 0, 30, 6, 0, 9, 82, 262148, 1, 0, 32, 0, 0, 1, 50, 2, 0, 9, 103,
    0, 4, 1, 12, 18, 10, 0, 18, 14, 0, 9, 83, 33554432, 7, 1, 8, 16, 10, 0, 16, 10, 0, 9, 104,
    0, 2, 0, 20, 20, 7, 0, 20, 6, 0, 9, 73};

static void herd_react(void *data, int32_t walker)
{
    (void)pharaoh_walker_herd_action_live(&((PharaohWindowsSimulation *)data)->herd_react, walker);
}

static uint32_t herd_milliseconds(void *data)
{
    /* The host samples timeGetTime once per frame. */
    return *(const uint32_t *)(const void *)
        &((PharaohWindowsSimulation *)data)->host->game_input->mouse.current_time;
}

static uint8_t herd_meeting_tile(void *data, int32_t x, int32_t y, int32_t to_x, int32_t to_y,
    int16_t *out_x, int16_t *out_y)
{
    int32_t found_x = 0, found_y = 0;
    const uint8_t found = pharaoh_map_animal_neighbor_live(
        &((PharaohWindowsSimulation *)data)->animal_neighbor, x, y, to_x, to_y, &found_x, &found_y);
    *out_x = (int16_t)found_x;
    *out_y = (int16_t)found_y;
    return found;
}

static void animal_divide_fault(void) { flood_divide_fault(NULL); }

static void herd_die_sound(void *data, int32_t walker) /* 0x004B5050 */
{
    PharaohWindowsSimulation *s = data;
    walker_sound_refresh(s);
    pharaoh_walker_kind_sound(&s->walker_contact, walker);
}

static void ostrich_action(void *data)
{
    pharaoh_walker_ostrich_action(&((PharaohWindowsSimulation *)data)->herd);
}

static void antelope_action(void *data)
{
    pharaoh_walker_antelope_action(&((PharaohWindowsSimulation *)data)->herd);
}

static int32_t bird_spot(void *data, int32_t x, int32_t y, int32_t start, int32_t from_x,
    int32_t from_y, int32_t flag) /* 0x004EAB10 */
{
    return pharaoh_animal_find_candidate(&((PharaohWindowsSimulation *)data)->animal_candidate,
        x, y, start, from_x, from_y, (int8_t)flag);
}

static void bird_action(void *data)
{
    pharaoh_walker_bird_action_live(&((PharaohWindowsSimulation *)data)->bird);
}

static void bind_predators(PharaohWindowsSimulation *s, const int32_t (*groups)[2],
    const uint8_t *formations, const PharaohMapSurfaceContext *surface);
static void bind_player_soldiers(PharaohWindowsSimulation *s, const int32_t (*groups)[2],
    uint8_t *formations, const PharaohMapSurfaceContext *surface,
    const PharaohSavedGameGeometry *geometry, const uint8_t *alternate_images);

static void locust_action(void *data)
{
    pharaoh_walker_locust_action_live(&((PharaohWindowsSimulation *)data)->locust);
}

/* Native 0x00705EC8: service reduction, DWORD +0x24 of each building model. */
static const int32_t *model_service(const PharaohWindowsSimulation *s, int32_t type)
{
    return (const int32_t *)(const void *)
        &s->host->building_models[type].service_reduction;
}

/* 0x004B7C80. The totals D05630..D0563C are four separate saved DWORD chunks. */
static PharaohFormationCountContext formation_counts(PharaohWindowsSimulation *s,
    uint8_t *manager)
{
    return (PharaohFormationCountContext){
        .formations = native(s, PHARAOH_SCENE_NATIVE_FORMATIONS, 50u * 144u),
        .walkers = s->saved->view.walkers,
        .models = (const PharaohFormationUnitModel *)(const void *)
            ((const uint8_t *)s->host->figure_models + 4), /* 0x007090CC + 4 */
        .totals = {native(s, PHARAOH_SCENE_NATIVE_FORMATION_TOTAL_0, 4),
            native(s, PHARAOH_SCENE_NATIVE_FORMATION_TOTAL_1, 4),
            native(s, PHARAOH_SCENE_NATIVE_FORMATION_TOTAL_2, 4),
            native(s, PHARAOH_SCENE_NATIVE_FORMATION_TOTAL_3, 4)},
        .event_ids = s->g.formation_event_ids, .event_flags = s->g.formation_event_flags,
        .player_counters = (uint8_t *)(void *)PLAYER_FIELD(s, military_counts),
        .events = manager != NULL ? (PharaohScenarioEvent *)(void *)(manager + 4) : NULL,
        .event_count = (const int32_t *)(const void *)manager};
}

/* Native 0x005CD6F8: 17 formation layouts of 16 spots, DWORD x and y. */
static const int32_t soldier_layouts[17 * 16][2] = {
    {0,0},{1,0},{0,1},{1,1},{-1,0},{-1,1},{0,-1},{1,-1},{-1,-1},{2,-1},{2,0},{2,1},{0,2},{1,2},{-1,2},{2,2},
    {0,0},{0,1},{-1,0},{1,0},{-1,1},{1,1},{-2,0},{-2,1},{2,0},{2,1},{-3,0},{-3,1},{3,0},{3,1},{-4,0},{-4,1},
    {0,0},{0,-1},{0,1},{1,0},{1,-1},{1,1},{0,-2},{1,-2},{0,2},{1,2},{0,-3},{1,-3},{0,3},{1,3},{0,-4},{1,-4},
    {0,0},{2,0},{-2,0},{1,1},{-1,1},{3,1},{-3,1},{4,0},{-4,0},{5,1},{6,0},{-5,1},{-6,0},{7,1},{8,0},{-7,1},
    {0,0},{0,-2},{0,2},{1,-1},{1,1},{1,-3},{1,3},{0,-4},{0,4},{1,-5},{0,-6},{1,5},{0,6},{1,-7},{0,-8},{1,7},
    {0,0},{0,-1},{1,0},{0,1},{-1,0},{1,-1},{1,1},{-1,1},{-1,-1},{1,-1},{1,1},{-1,1},{-1,-1},{1,0},{-1,0},{0,0},
    {0,0},{1,0},{0,1},{1,1},{2,0},{2,1},{1,2},{0,2},{2,2},{3,0},{3,1},{3,2},{1,3},{2,3},{0,3},{3,3},
    {0,0},{1,0},{0,1},{1,1},{2,0},{2,1},{1,2},{0,2},{2,2},{3,0},{3,1},{3,2},{1,3},{2,3},{0,3},{3,3},
    {0,0},{1,-1},{0,1},{0,0},{1,0},{-1,1},{2,1},{-1,-1},{1,-1},{0,1},{1,0},{0,2},{1,1},{-1,1},{1,-2},{-1,1},
    {0,0},{2,1},{-1,-1},{1,1},{1,0},{-1,1},{3,1},{-2,-1},{0,2},{-4,0},{-1,3},{0,3},{1,4},{4,0},{2,3},{-3,2},
    {0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},
    {0,0},{2,0},{0,2},{2,2},{-2,0},{-2,2},{0,-2},{2,-2},{-2,-2},{4,-2},{4,0},{4,2},{0,4},{2,4},{-2,4},{4,4},
    {0,0},{1,0},{0,1},{1,1},{2,0},{2,1},{1,2},{0,2},{2,2},{3,0},{3,1},{3,2},{1,3},{2,3},{0,3},{3,3},
    {0,0},{0,2},{-1,0},{1,0},{-1,2},{1,2},{-2,0},{-2,2},{2,0},{2,2},{-3,0},{-3,2},{3,0},{3,2},{-4,0},{-4,2},
    {0,0},{0,-1},{0,1},{2,0},{2,-1},{2,1},{0,-2},{2,-2},{0,2},{2,2},{0,-3},{2,-3},{0,3},{2,3},{0,-4},{2,-4},
    {0,0},{1,0},{0,1},{1,1},{2,0},{2,1},{1,2},{0,2},{2,2},{3,0},{3,1},{3,2},{1,3},{2,3},{0,3},{3,3},
    {0,0},{1,0},{0,1},{1,1},{2,0},{2,1},{1,2},{0,2},{2,2},{3,0},{3,1},{3,2},{1,3},{2,3},{0,3},{3,3},
};
/* Native 0x005D048C and 0x005D058C, read from the pinned EXE. */
static const uint8_t walker_corpse_offsets[64] = {
    0, 1, 2, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const uint8_t walker_missile_offsets[128] = {0, 1, 2, 3, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5};
/* Native 0x00605490 holds 9876; only the error path of the CRT asin reads it. */
static const uint32_t walker_math_hook = 9876;

static void soldier_tick_action(void *data)
{
    pharaoh_soldier_tick_live(&((PharaohWindowsSimulation *)data)->soldier);
}

static int32_t soldier_find_target(void *data, int32_t walker, int32_t distance)
{
    return pharaoh_walker_select_projectile_target(&((PharaohWindowsSimulation *)data)->ranged_target,
        walker, distance);
}

static uint8_t soldier_target_direction(void *data, int32_t x, int32_t y, int32_t to_x, int32_t to_y)
{
    (void)data;
    return pharaoh_unit_target_direction(x, y, to_x, to_y).direction;
}

static void soldier_remove(void *data, int32_t walker)
{
    pharaoh_walker_set_state_dead(((PharaohWindowsSimulation *)data)->saved->view.walkers, walker);
}

/* 0x0053B4A0 reads the sidebar state, the city view and the walker catalog 0x00F54120;
   the gate stays closed until the catalog is loaded. */
static void walker_sound_refresh(PharaohWindowsSimulation *s)
{
    const PharaohCityViewContext *view = pharaoh_mission_scene_view(s->scene);
    const int32_t *samples = pharaoh_windows_game_input_walker_sounds(s->host->game_input);
    const int32_t *collapsed = pharaoh_windows_city_ui_collapsed_cell(s->host);
    PharaohWindowsStartupHost *h = s->host;

    pharaoh_sidebar_init_positions((uint32_t)h->graphics.render_width, &s->g.sidebar_edges);
    if (samples == NULL || view == NULL) {
        s->walker_sound = (PharaohWalkerSoundContext){.walkers = s->saved->view.walkers,
            .enabled = (const int32_t *)(const void *)&s->g.walker_sound_enabled};
        return;
    }
    s->walker_sound = (PharaohWalkerSoundContext){.walkers = s->saved->view.walkers,
        .city_view = view->state, .projection = view->projection, .map_bounds = view->map_bounds,
        .enabled = &h->sound.ready, .effects_enabled = &h->settings.sound_effects_enabled,
        .fullscreen = collapsed != NULL ? collapsed : &s->g.sidebar_expanded,
        .fullscreen_width = (const int32_t *)(const void *)&s->g.sidebar_edges.selector_one_right_edge,
        .window_width = (const int32_t *)(const void *)&s->g.sidebar_edges.selector_other_right_edge,
        .screen_height = &h->graphics.render_height, .volume = &h->settings.sound_effects_volume,
        .sample_ids = samples, .request = &s->g.walker_sound_request,
        .device = &h->sound.state, .operations = &h->sound.device_operations};
}

static void soldier_sound(void *data, int32_t walker, int32_t sound, int32_t variant)
{
    walker_sound_refresh(data);
    pharaoh_walker_sound_play(&((PharaohWindowsSimulation *)data)->walker_sound, walker, sound,
        variant);
}

#define SOLDIER_ACTION(name, function, context) \
    static void name(void *data) { function(&((PharaohWindowsSimulation *)data)->context); }
SOLDIER_ACTION(enemy_archer_action, pharaoh_walker_enemy_archer_action_live, enemy_soldier)
SOLDIER_ACTION(enemy_infantry_action, pharaoh_walker_enemy_infantry_action_live, enemy_soldier)
SOLDIER_ACTION(enemy_chariot_action, pharaoh_walker_enemy_chariot_action_live, enemy_soldier)
SOLDIER_ACTION(enemy46_action, pharaoh_walker_enemy46_action_live, enemy_soldier)
SOLDIER_ACTION(enemy47_action, pharaoh_walker_enemy47_action_live, enemy_soldier)
SOLDIER_ACTION(enemy48_action, pharaoh_walker_enemy48_action_live, enemy_soldier)
SOLDIER_ACTION(enemy49_action, pharaoh_walker_enemy49_action_live, enemy_soldier)
SOLDIER_ACTION(enemy50_action, pharaoh_walker_enemy50_action_live, enemy_soldier)
SOLDIER_ACTION(enemy51_action, pharaoh_walker_enemy51_action_live, enemy_soldier)
SOLDIER_ACTION(enemy52_action, pharaoh_walker_enemy52_action_live, enemy_soldier)
SOLDIER_ACTION(enemy53_action, pharaoh_walker_enemy53_action_live, enemy_soldier)
SOLDIER_ACTION(kingdom_infantry_action, pharaoh_walker_kingdom_infantry_action_live, enemy_soldier)
SOLDIER_ACTION(kingdom_archer_action, pharaoh_walker_kingdom_archer_action_live, enemy_soldier)
SOLDIER_ACTION(kingdom_chariot_action, pharaoh_walker_kingdom_chariot_action_live, enemy_soldier)
SOLDIER_ACTION(bedouin_action, pharaoh_walker_bedouin_action_live, bedouin)
SOLDIER_ACTION(formation_sentry_action, pharaoh_walker_formation_sentry_action_live, formation_sentry)
SOLDIER_ACTION(map_flag_action, pharaoh_walker_map_flag_action_live, map_flag)
SOLDIER_ACTION(water_drift_action, pharaoh_walker_water_drift_action_live, water_drift)
SOLDIER_ACTION(river_boat_action, pharaoh_walker_river_boat_action_live, river_boat)

static const int32_t river_boat_sail_frames[12] = {0, 1, 2, 3, 4, 4, 4, 3, 2, 1, 0, 0}; /* 0x005DC7EC */
static const int32_t river_boat_row_frames[24] = {0, 1, 1, 2, 2, 3, 3, 4, 4, 4, 3, 2,
    1, 0, 0, 1, 1, 2, 2, 1, 1, 0, 0, 0}; /* 0x005DC81C */
static const int32_t river_boat_raft_frames[24] = {0, 0, 1, 1, 2, 2, 3, 3, 4, 4, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}; /* 0x005DC87C */

static int32_t river_boat_random(void *data) /* 0x00562348 */
{
    return (int32_t)pharaoh_crt_random_next(((PharaohWindowsSimulation *)data)->random);
}

static int32_t drift_free_water(void *data, int32_t walker) /* 0x00480E90 */
{
    return pharaoh_water_find_unoccupied_cross(&((PharaohWindowsSimulation *)data)->drift_water, walker);
}

/* Types 43-56 and 99 of table 0x005DC28C share the soldier tick 0x004991A0. */
/* ---- gatherers: lumberjack 75 (0x004A3070), reed gatherer 90 (0x004AC9F0) ---- */

static void gatherer_wait(void *data, int32_t walker) /* 0x004B1D50 */
{
    pharaoh_walker_wait_tick(((PharaohWindowsSimulation *)data)->saved->view.walkers, walker);
}

static int32_t gatherer_find(void *data, int32_t x, int32_t y, int32_t reserved,
    int32_t mask) /* 0x004867E0 */
{
    return (int32_t)pharaoh_map_find_terrain_target(
        &((PharaohWindowsSimulation *)data)->terrain_targets, x, y, (uint32_t)reserved,
        (uint32_t)mask);
}

static void gatherer_move(void *data, int32_t walker, int32_t speed) /* 0x004A5DA0 */
{
    pharaoh_walker_speed_schedule_live(&((PharaohWindowsSimulation *)data)->walker_speed, walker,
        (uint32_t)speed);
}

static uint8_t gatherer_resting(void *data, int32_t walker) /* 0x004A35E0 */
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_walker_is_queued_for_ferry(s->saved->view.walkers,
        s->walker_create.ferry_queues, walker) ? 1u : 0u;
}

static void lumberjack_action(void *data)
{
    pharaoh_walker_lumberjack_action_live(&((PharaohWindowsSimulation *)data)->lumberjack);
}

static void reed_gatherer_action(void *data)
{
    pharaoh_walker_reed_gatherer_action_live(&((PharaohWindowsSimulation *)data)->reed_gatherer);
}

/* ---- route to the closest target 0x004B28F0 ---- */

#define CLOSEST_FIND(name, function, context) \
    static int32_t name(void *data, int32_t x, int32_t y, const int32_t *targets, int32_t count) \
    { return function(&((PharaohWindowsSimulation *)data)->context, x, y, targets, count); }
CLOSEST_FIND(closest_road, pharaoh_map_route_find_road, land_routing)              /* 0x00519E30 */
CLOSEST_FIND(closest_secondary, pharaoh_map_find_secondary_road_target, secondary_road) /* 0x0051A220 */
CLOSEST_FIND(closest_fallback3, pharaoh_map_route_find_land_fallback, land_routing) /* 0x005190A0 */
CLOSEST_FIND(closest_fallback2, pharaoh_map_route_find_citizen_fallback, land_routing) /* 0x0051B220 */
CLOSEST_FIND(closest_mode9, pharaoh_map_find_land_extended_target, land_routing)   /* 0x00518DD0 */
CLOSEST_FIND(closest_mode10, pharaoh_map_find_land_cost_six_target, land_routing)  /* 0x0051D6D0 */
#undef CLOSEST_FIND

static int32_t closest_weighted(void *data, int32_t x, int32_t y, const int32_t *targets,
    int32_t count, int32_t building, int32_t steps) /* 0x0051A9D0 */
{
    return pharaoh_map_find_weighted_target_live(&((PharaohWindowsSimulation *)data)->land_routing,
        x, y, targets, count, building, steps);
}

static void closest_water_distances(void *data, int32_t x, int32_t y) /* 0x0051D160 */
{
    (void)path_water_eight(data, x, y);
}

static int32_t closest_special_ship(void *data, int32_t slot, int32_t x, int32_t y,
    int32_t to_x, int32_t to_y, uint32_t payload) /* 0x0051D980 */
{
    return path_directional(data, slot, x, y, to_x, to_y, (int32_t)payload);
}

static int32_t search_no_fighting(void *data, int32_t tile) /* 0x0051AFF0 */
{
    return (int32_t)pharaoh_map_no_fighting_friendly(&((PharaohWindowsSimulation *)data)->fighting,
        tile);
}

/* ---- thief 23 (0x00492770) ---- */

static void collapse_money_values(void *data);

static int32_t thief_target(void *data, int32_t walker) /* 0x00492650 */
{
    return pharaoh_criminal_find_target(&((PharaohWindowsSimulation *)data)->criminal_target,
        walker);
}

static void thief_action(void *data)
{
    pharaoh_walker_thief_action_live(&((PharaohWindowsSimulation *)data)->thief);
}

static void robber_kingdom(void *data, int32_t amount) /* 0x004E96C0 */
{
    pharaoh_city_ratings_change_kingdom(PLAYER_FIELD((PharaohWindowsSimulation *)data, kingdom_rating), amount);
}

static int32_t robber_target(void *data, int32_t walker) /* 0x00492D20 */
{
    return pharaoh_walker_robber_target_live(&((PharaohWindowsSimulation *)data)->robber_target,
        walker);
}

static void robber_consume(void *data) /* 0x00492FC0 */
{
    PharaohWindowsSimulation *s = data;
    PharaohWindowsTombImages tombs[4];
    for (int32_t k = 0; k < 4; ++k)
        if (s->tomb_images == NULL || !s->tomb_images(s->tomb_images_data, k, &tombs[k])) {
            pharaoh_windows_diagnostic_log("LostTomb: tomb robber consume skipped (tomb images unbound)\n");
            return;
        }
    const PharaohMonumentResourceConsumeContext c = {
        .amounts = native(s, PHARAOH_SCENE_NATIVE_MONUMENT_DELIVERED, 36u * 4u),
        .required = native(s, PHARAOH_SCENE_NATIVE_MONUMENT_REQUIRED, 36u * 4u),
        .prices = s->trade_prices, .buildings = s->saved->view.buildings,
        .highest_building_id = s->lifecycle.highest_building_id,
        .tomb_e5 = &tombs[0].images, .tomb_ea = &tombs[1].images,
        .tomb_eb = &tombs[2].images, .tomb_ec = &tombs[3].images};
    if (c.amounts == NULL || c.required == NULL || c.prices == NULL ||
            c.highest_building_id == NULL) return;
    pharaoh_monument_consume_most_valuable_resource(&c);
}

static void robber_mausoleum_entry(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x004E0CC0 */
{
    pharaoh_mausoleum_entry_tile(((PharaohWindowsSimulation *)data)->saved->view.buildings, id, x, y);
}

static void robber_pyramid_entry(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x004F6420 */
{
    pharaoh_pyramid_entry_road_coordinates(&((PharaohWindowsSimulation *)data)->robber_pyramid,
        id, x, y);
}

static void robber_small_tomb_entry(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00545A30 */
{
    (void)pharaoh_small_royal_tomb_get_access_tile(((PharaohWindowsSimulation *)data)->saved->view.buildings,
        id, x, y);
}

static void robber_medium_tomb_entry(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00558F00 */
{
    (void)pharaoh_medium_royal_tomb_get_access_tile(((PharaohWindowsSimulation *)data)->saved->view.buildings,
        id, x, y);
}

static void robber_large_tomb_entry(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00556230 */
{
    (void)pharaoh_large_royal_tomb_get_access_tile(((PharaohWindowsSimulation *)data)->saved->view.buildings,
        id, x, y);
}

static void robber_grand_tomb_entry(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x0054F8A0 */
{
    (void)pharaoh_grand_royal_tomb_get_access_tile(((PharaohWindowsSimulation *)data)->saved->view.buildings,
        id, x, y);
}

static void tomb_robber_action(void *data)
{
    pharaoh_walker_tomb_robber_action_live(&((PharaohWindowsSimulation *)data)->tomb_robber);
}

void pharaoh_windows_simulation_set_tomb_images(PharaohWindowsSimulation *simulation,
    PharaohWindowsTombImageBinder binder, void *data)
{
    if (simulation == NULL) return;
    simulation->tomb_images = binder;
    simulation->tomb_images_data = data;
}

static void bind_tomb_robber(PharaohWindowsSimulation *s, const int32_t (*groups)[2],
    const PharaohMapSurfaceContext *surface, const PharaohSavedGameGeometry *geometry)
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    const int32_t *style = pharaoh_mission_scene_pyramid_style(s->scene); /* 0x005E4EF4 */
    const int32_t *delivered = native(s, PHARAOH_SCENE_NATIVE_MONUMENT_DELIVERED, 36u * 4u);
    if (style == NULL || delivered == NULL || s->lifecycle.highest_building_id == NULL) return;
    s->robber_pyramid = (PharaohSpecialEntryMap){.buildings = v->buildings,
        .mastaba_entries = (const PharaohMastabaEntranceRow *)(const void *)
            &pharaoh_pyramid_entrance_words[PHARAOH_MASTABA_ENTRANCE_FIRST_WORD], /* 0x005F5498 */
        .pyramid_entries = (const PharaohPyramidEntranceRow *)(const void *)
            pharaoh_pyramid_entrance_words, /* 0x005F3878 */
        .layout_directions = (const PharaohPyramidEntranceDirection *)(const void *)
            &pharaoh_pyramid_image_initial_data.regular[0][0], /* 0x005E4EF8 */
        .pyramid_style = style, .origin = &geometry->grid_start};
    s->robber_target = (PharaohRobberTargetContext){.buildings = v->buildings,
        .highest = (const int32_t *)(const void *)s->lifecycle.highest_building_id,
        .warning_entry = &s->host->settings.mission_id, .resource_amounts = delivered,
        .count = &s->g.candidate_count, .tiles = s->g.candidate_tiles,
        .building_targets = s->g.candidate_buildings, .grid_origin = &geometry->grid_start,
        .text = &s->host->text_selection, .pyramid = &s->robber_pyramid,
        .route = &s->closest_route};
    s->tomb_robber = (PharaohTombRobberLive){.user_data = s, .corpse_tick = gatherer_wait,
        .melee = walker_melee, .find_target = robber_target, .move_ticks = gatherer_move,
        .change_kingdom = robber_kingdom, .post_warning = sentiment_post_warning,
        .consume_resource = robber_consume, .mausoleum_entry = robber_mausoleum_entry,
        .pyramid_entry = robber_pyramid_entry, .small_tomb_entry = robber_small_tomb_entry,
        .medium_tomb_entry = robber_medium_tomb_entry, .large_tomb_entry = robber_large_tomb_entry,
        .grand_tomb_entry = robber_grand_tomb_entry,
        .current_walker = s->walker_cycle.current_walker, .orientation = surface->orientation,
        .difficulty = (const uint32_t *)(const void *)&s->host->settings.difficulty,
        .current_player = (const uint32_t *)(const void *)s->tick.current_player,
        .players = (uint8_t *)(void *)v->players,
        .walk_image = &groups[687][0], .death_image = &groups[688][0], /* 0x00F5712C, 0x00F57134 */
        .corpse_offsets = walker_corpse_offsets,
        .walker_type_stats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figure_models + 4), /* 0x007090D0 */
        .random = s->host->game_random_generator, .buildings = v->buildings,
        .walkers = v->walkers};
    walker_actions[24] = tomb_robber_action;
}

static void bind_tomb_works(PharaohWindowsSimulation *s, const int32_t (*groups)[2],
    const PharaohMapSurfaceContext *surface);

static void bind_criminals(PharaohWindowsSimulation *s, const int32_t (*groups)[2])
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    const PharaohSavedGameGeometry *geometry = pharaoh_mission_scene_geometry(s->scene);
    PharaohRoutingSearchState *search = pharaoh_mission_scene_route_search(s->scene);
    const int16_t *river = native(s, PHARAOH_SCENE_NATIVE_RIVER_ENTRY, 4);
    if (search == NULL || river == NULL) return;
    search->grid_start = geometry->grid_start;
    search->no_fighting_friendly = search_no_fighting;
    search->user_data = s;
    s->closest_route = (PharaohClosestRouteContext){.walkers = v->walkers,
        .route_owners = s->ferry.slot_walkers, .grid_origin = &geometry->grid_start,
        .suppress_flood = (const int32_t *)(const void *)&s->host->editor_flag_605a3c,
        .river_x = river, .river_y = river + 1, .citizen = search, .water = &s->water_routing,
        .user_data = s, .find_road = closest_road, .find_mode4 = closest_secondary,
        .find_fallback3 = closest_fallback3, .find_fallback2 = closest_fallback2,
        .find_mode9 = closest_mode9, .find_mode10 = closest_mode10,
        .find_mode2 = closest_weighted, .build_land = path_land,
        .build_water_distances = closest_water_distances, .build_water = path_water,
        .build_special_ship = closest_special_ship};
    s->criminal_target = (PharaohCriminalTargetLive){.players = (const uint8_t *)v->players,
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .buildings = v->buildings, .count = &s->g.candidate_count, .tiles = s->g.candidate_tiles,
        .building_ids = s->g.candidate_buildings, .grid_origin = &geometry->grid_start,
        .route = &s->closest_route};
    s->thief = (PharaohThiefLive){.user_data = s, .corpse_tick = gatherer_wait,
        .melee = walker_melee, .find_target = thief_target, .move_ticks = gatherer_move,
        .refresh_money_values = collapse_money_values, .post_warning = sentiment_post_warning,
        .current_walker = s->walker_cycle.current_walker, .orientation = surface->orientation,
        .difficulty = (const uint32_t *)(const void *)&s->host->settings.difficulty,
        .current_player = (const uint32_t *)(const void *)s->tick.current_player,
        .players = (uint8_t *)(void *)v->players,
        .money_popup = (int32_t *)(void *)&s->g.event_popup,
        .walk_image = &groups[71][0], .death_image = &groups[72][0],
        .corpse_offsets = walker_corpse_offsets,
        .walker_type_stats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figure_models + 4), /* 0x007090D0 */
        .random = s->host->game_random_generator, .buildings = v->buildings,
        .walkers = v->walkers};
    walker_actions[23] = thief_action;
    bind_tomb_robber(s, groups, surface, geometry);
    bind_tomb_works(s, groups, surface);
}

/* ---- hunter 73 (0x004A2430), hunter spear 74 (0x004A2E90), carrier 66
   (0x0049B400), spear 71 (0x004A1EF0) ---- */

static int32_t hunter_prey(void *data, int32_t x, int32_t y, int32_t length) /* 0x004A2320 */
{
    return pharaoh_herd_find_reachable_target(&((PharaohWindowsSimulation *)data)->hunter_prey,
        x, y, length);
}

static int32_t hunter_direction(void *data, int32_t x, int32_t y, int32_t to_x, int32_t to_y)
{
    return (int32_t)soldier_target_direction(data, x, y, to_x, to_y); /* 0x0051CD80 */
}

static int32_t hunter_projectile(void *data, int32_t owner, int32_t x, int32_t y,
    int32_t to_x, int32_t to_y, int32_t kind) /* 0x004B45C0 */
{
    PharaohWindowsSimulation *s = data;
    walker_sound_refresh(s);
    return pharaoh_walker_projectile_create(&s->projectiles, owner, x, y, to_x, to_y, kind);
}

static int32_t hunter_ferry(void *data, int32_t walker) /* 0x004A35E0 */
{
    return (int32_t)gatherer_resting(data, walker);
}

static int32_t spear_advance(void *data, int32_t walker, int32_t steps) /* 0x004B3FF0 */
{
    return pharaoh_walker_cross_country_advance(&((PharaohWindowsSimulation *)data)->walker_motion,
        walker, steps);
}

static int32_t spear_hit(void *data, int32_t walker) /* 0x004B5770 */
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_walker_find_projectile_victim_on_tile(s->saved->view.walkers,
        s->saved->view.walker_ids, walker);
}

static int32_t spear_facing(void *data, int32_t first, int32_t second) /* 0x004B1D10 */
{
    (void)data;
    return pharaoh_direction_is_same_or_adjacent(first, second);
}

static void spear_killed(void *data, int32_t formation) /* 0x004B7AB0 */
{
    PharaohWindowsSimulation *s = data;
    walker_sound_refresh(s);
    pharaoh_formation_contact_loss(&s->walker_contact, formation);
}

static void spear_sound(void *data, int32_t walker) /* 0x0047D350 returns at once */
{
    (void)data;
    (void)walker;
}

static void hunter_action(void *data)
{
    walker_sound_refresh(data);
    pharaoh_walker_hunter_action_live(&((PharaohWindowsSimulation *)data)->hunter);
}

static int32_t arrow_victim(void *data, int32_t walker) /* 0x004B56D0 */
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_walker_find_combat_target_on_tile(s->saved->view.walkers,
        s->saved->view.walker_ids, walker);
}

static void arrow_action(void *data)
{
    pharaoh_walker_arrow_action_live(&((PharaohWindowsSimulation *)data)->arrow);
}

static uint8_t javelin_dangerous_animal(void *data, int32_t type) /* 0x004EA9C0 */
{
    (void)data;
    return WalkerTypeIsDangerousAnimal(type);
}

static uint8_t javelin_herd_animal(void *data, int32_t type) /* 0x004EA9A0 */
{
    (void)data;
    return WalkerTypeIsHerdAnimal(type);
}

static void javelin_action(void *data)
{
    pharaoh_walker_javelin_action_live(&((PharaohWindowsSimulation *)data)->javelin);
}

static int32_t ballista_target(void *data, int32_t walker, int32_t distance) /* 0x00499B50 */
{
    return pharaoh_walker_combat_target_live(&((PharaohWindowsSimulation *)data)->combat_target,
        walker, distance);
}

static void ballista_action(void *data)
{
    pharaoh_walker_ballista_action_live(&((PharaohWindowsSimulation *)data)->ballista);
}

static void enemy_arrow_action(void *data)
{
    pharaoh_walker_enemy_arrow_action_live(&((PharaohWindowsSimulation *)data)->arrow);
}

static void spear_action(void *data)
{
    walker_sound_refresh(data);
    pharaoh_walker_spear_action_live(&((PharaohWindowsSimulation *)data)->spear);
}

static void hunter_spear_action(void *data)
{
    pharaoh_walker_hunter_spear_tick(&((PharaohWindowsSimulation *)data)->chain_callbacks);
}

static void carrier_action(void *data)
{
    pharaoh_walker_carrier_tick(&((PharaohWindowsSimulation *)data)->chain_callbacks);
}

static void fishing_spot_action(void *data) /* type 95 */
{
    pharaoh_walker_fishing_spot_action_live(&((PharaohWindowsSimulation *)data)->fishing_spot);
}

static void explosion_action(void *data) /* type 6 */
{
    pharaoh_walker_explosion_action_live(&((PharaohWindowsSimulation *)data)->explosion);
}

static void noble_roam(void *data) /* 0x00493610 */
{
    pharaoh_walker_update_service_roaming(&((PharaohWindowsSimulation *)data)->roaming);
}

static void noble_action(void *data) /* type 40 */
{
    pharaoh_walker_noble_action_live(&((PharaohWindowsSimulation *)data)->noble);
}

static int32_t sentry_free_tile(void *data, int32_t x, int32_t y, int32_t size) /* 0x004807D0 */
{
    return pharaoh_map_find_permitted_neighbor(&((PharaohWindowsSimulation *)data)->sentry_tiles,
        x, y, size);
}

static int32_t market_food_stock(void *data, int32_t building) /* 0x004578B0 */
{
    PharaohWindowsSimulation *s = data;
    const int32_t *count = pharaoh_mission_scene_food_count(s->scene); /* 0x00F53DD8 */
    const int32_t *foods = pharaoh_mission_scene_food_ids(s->scene); /* 0x00F53DDC */
    return count != NULL && foods != NULL ? pharaoh_building_market_max_food_stock(
        s->saved->view.buildings, building, foods, *count) : 0;
}

static int32_t market_goods_stock(void *data, int32_t building) /* 0x004579D0 */
{
    return pharaoh_building_market_max_goods_stock(
        ((PharaohWindowsSimulation *)data)->saved->view.buildings, building);
}

static void market_trader_action(void *data) /* type 26 */
{
    pharaoh_walker_market_trader_action_live(&((PharaohWindowsSimulation *)data)->market_trader);
}

static void priest_action(void *data) /* type 27 */
{
    pharaoh_walker_priest_action_live(&((PharaohWindowsSimulation *)data)->priest);
}

static int32_t donkey_caravan(void *data, int32_t walker) /* 0x00492360 */
{
    return pharaoh_caravan_leader_of_donkey(((PharaohWindowsSimulation *)data)->saved->view.walkers,
        walker);
}

static void donkey_follow(void *data, int32_t walker, int32_t leader, int32_t steps) /* 0x004B22E0 */
{
    pharaoh_walker_follow_chain_steps(&((PharaohWindowsSimulation *)data)->walker_motion, walker,
        leader, steps);
}

static void caravan_donkey_action(void *data) /* type 21 */
{
    pharaoh_walker_caravan_donkey_action_live(&((PharaohWindowsSimulation *)data)->caravan_donkey);
}

static void standard_bearer_action(void *data) /* type 14 */
{
    pharaoh_walker_standard_bearer_action_live(&((PharaohWindowsSimulation *)data)->standard_bearer);
}

static void teacher_action(void *data) /* type 29 */
{
    pharaoh_walker_teacher_action_live(&((PharaohWindowsSimulation *)data)->service_roamer);
}

static void librarian_action(void *data) /* type 30 */
{
    pharaoh_walker_librarian_action_live(&((PharaohWindowsSimulation *)data)->service_roamer);
}

static void dentist_action(void *data) /* type 31 */
{
    pharaoh_walker_dentist_action_live(&((PharaohWindowsSimulation *)data)->service_roamer);
}

static void physician_action(void *data) /* type 32 */
{
    pharaoh_walker_physician_action_live(&((PharaohWindowsSimulation *)data)->service_roamer);
}

static void apothecary_action(void *data) /* type 33 */
{
    pharaoh_walker_apothecary_action_live(&((PharaohWindowsSimulation *)data)->service_roamer);
}

static void embalmer_action(void *data) /* type 34 */
{
    pharaoh_walker_embalmer_action_live(&((PharaohWindowsSimulation *)data)->service_roamer);
}

static void missionary_action(void *data) /* type 64 */
{
    pharaoh_walker_missionary_action_live(&((PharaohWindowsSimulation *)data)->service_roamer);
}

static void static_image_action(void *data) /* type 63 */
{
    pharaoh_walker_static_image_action_live(&((PharaohWindowsSimulation *)data)->static_image);
}

static void tower_sentry_action(void *data) /* type 41 */
{
    pharaoh_walker_tower_sentry_action_live(&((PharaohWindowsSimulation *)data)->tower_sentry);
}

static void bind_naval(PharaohWindowsSimulation *s, const int32_t (*groups)[2]);
static void bind_misc(PharaohWindowsSimulation *s, const int32_t (*groups)[2]);
static void bind_law(PharaohWindowsSimulation *s, const int32_t (*groups)[2]);
static void bind_sleds(PharaohWindowsSimulation *s, const int32_t (*groups)[2]);
static void bind_guild_builders(PharaohWindowsSimulation *s, const int32_t (*groups)[2]);
static void bind_ferry(PharaohWindowsSimulation *s, const int32_t (*groups)[2]);
static void bind_cart(PharaohWindowsSimulation *s, const int32_t (*groups)[2]);
static void bind_cross_roamers(PharaohWindowsSimulation *s, const int32_t (*groups)[2]);
static void bind_fireman(PharaohWindowsSimulation *s, const int32_t (*groups)[2]);

static void bind_hunters(PharaohWindowsSimulation *s, const int32_t (*groups)[2])
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    const PharaohSavedGameGeometry *geometry = pharaoh_mission_scene_geometry(s->scene);
    const uint8_t *climate = native(s, PHARAOH_SCENE_NATIVE_SAVED_DIFFICULTY, 1); /* 0x00784CB0 */
    PharaohNativeLegionRecord *formations = native(s, PHARAOH_SCENE_NATIVE_FORMATIONS, 50u * 144u);
    const int32_t *stats = (const int32_t *)(const void *)
        ((const uint8_t *)s->host->figure_models + 4); /* 0x007090D0 */
    if (climate == NULL || formations == NULL || s->walker_create.ferry_queues == NULL) return;
    s->hunter_prey = (PharaohHerdTargetContext){.walkers = v->walkers,
        .current_walker = s->walker_cycle.current_walker, .map_origin = &geometry->grid_start,
        .slot_walkers = s->ferry.slot_walkers, .routing = &s->land_routing};
    s->hunter = (PharaohHunterLive){.user_data = s, .melee = walker_melee,
        .corpse_tick = gatherer_wait, .find_prey = hunter_prey, .remove_route = walker_detach_slot,
        .move_ticks = gatherer_move, .target_direction = hunter_direction,
        .play_sound = soldier_sound, .create_projectile = hunter_projectile,
        .queued_for_ferry = hunter_ferry, .current_walker = s->walker_cycle.current_walker,
        .orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .palette = climate, .distance_x = &s->g.distance_x, .distance_y = &s->g.distance_y,
        .image_groups = &groups[0][0], .corpse_offsets = walker_corpse_offsets,
        .walker_type_stats = stats, .buildings = v->buildings, .walkers = v->walkers};
    s->spear = (PharaohSpearLive){.user_data = s, .move_cross_country = spear_advance,
        .hit_target = spear_hit, .facing_away = spear_facing, .die = herd_die_sound,
        .killed = spear_killed, .play_sound = spear_sound,
        .current_walker = s->walker_cycle.current_walker,
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .walker_type_stats = stats,
        .enemy_spear_image = &groups[621][0], .enemy_spear_shadow = &groups[620][0],
        .spear_image = &groups[39][0], .spear_shadow = &groups[40][0],
        .formations = formations, .walkers = v->walkers};
    s->arrow = (PharaohArrowLive){.user_data = s, .move_cross_country = spear_advance,
        .find_invader = arrow_victim, .find_player_walker = spear_hit,
        .facing_away = spear_facing, .die = herd_die_sound,
        .contact_loss = spear_killed, .play_sound = spear_sound,
        .current_walker = s->walker_cycle.current_walker,
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .walker_type_stats = stats, .image_groups = groups,
        .formations = formations, .walkers = v->walkers};
    s->javelin = (PharaohJavelinLive){.user_data = s, .move_cross_country = spear_advance,
        .find_invader = arrow_victim, .die = herd_die_sound, .contact_loss = spear_killed,
        .is_dangerous_animal = javelin_dangerous_animal, .is_herd_animal = javelin_herd_animal,
        .play_sound = spear_sound, .current_walker = s->walker_cycle.current_walker,
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .walker_type_stats = stats, .image_groups = groups,
        .formations = formations, .walkers = v->walkers};
    walker_actions[59] = enemy_arrow_action;
    walker_actions[60] = javelin_action;
    walker_actions[61] = arrow_action;
    s->chain_callbacks = (PharaohWalkerChainCallbackContext){.motion = &s->walker_motion,
        .buildings = v->buildings, .current_walker_id = s->walker_cycle.current_walker,
        .orientation = (const volatile uint32_t *)(const void *)surface->orientation,
        .relative_direction = &s->g.walker_direction, .rotate_spear = climate,
        .spear_sprite = (const volatile uint32_t *)(const void *)&groups[50][0],
        .spear_rotated_sprite = (const volatile uint32_t *)(const void *)&groups[39][0],
        .spear_rotated_cart = (const volatile uint32_t *)(const void *)&groups[40][0],
        .carrier_sprite = (const volatile uint32_t *)(const void *)&groups[48][0],
        .corpse_frames = walker_corpse_offsets};
    walker_actions[66] = carrier_action;
    walker_actions[71] = spear_action;
    walker_actions[73] = hunter_action;
    walker_actions[74] = hunter_spear_action;
    s->fishing_spot = (PharaohFishingSpotLive){.current_walker = s->walker_cycle.current_walker,
        .spot_image = &groups[585][0], .random = s->host->game_random_generator,
        .crt_random = s->random, .walkers = v->walkers};
    walker_actions[95] = fishing_spot_action;
    s->explosion = (PharaohExplosionLive){.user_data = s, .move_cross_country = spear_advance,
        .current_walker = s->walker_cycle.current_walker, .image_groups = &groups[0][0],
        .walkers = v->walkers};
    walker_actions[6] = explosion_action;
    s->noble = (PharaohNobleLive){.user_data = s, .roam = noble_roam,
        .current_walker = s->walker_cycle.current_walker, .orientation = surface->orientation,
        .image_direction = &s->g.walker_direction, .walk_image = &groups[238][0],
        .corpse_image = &groups[239][0], .corpse_offsets = walker_corpse_offsets,
        .buildings = v->buildings, .walkers = v->walkers};
    walker_actions[40] = noble_action;
    s->map_flag = (PharaohMapFlagLive){.user_data = s, .detach_from_tile = walker_detach_tile,
        .attach_to_tile = tick_attach, .current_walker = s->walker_cycle.current_walker,
        .grid_origin = (const int32_t *)(const void *)&geometry->grid_start,
        .scenario = (const uint8_t *)(const void *)scenario_record(s), .image_groups = groups, .walkers = v->walkers};
    walker_actions[36] = map_flag_action;
    s->river_boat = (PharaohRiverBoatLive){.user_data = s, .detach_from_tile = walker_detach_tile,
        .move = gatherer_move, .random = river_boat_random,
        .current_walker = s->walker_cycle.current_walker,
        .current_player = (const uint32_t *)(const void *)s->tick.current_player,
        .players = (uint8_t *)(void *)v->players, .editor_active = &s->host->editor_flag_605a3c,
        .scenario = (const uint8_t *)(const void *)scenario_record(s),
        .walker_type_stats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figure_models + 4), /* 0x007090D0 */
        .grid_origin = (const int32_t *)(const void *)&geometry->grid_start,
        .image_groups = groups, .sail_frames = river_boat_sail_frames,
        .row_frames = river_boat_row_frames, .raft_frames = river_boat_raft_frames,
        .walkers = v->walkers};
    walker_actions[37] = river_boat_action;
    s->drift_water = (PharaohWaterTargetContext){.walkers = v->walkers,
        .walker_heads = v->walker_ids, .terrain = v->terrain,
        .width = &s->g.map_width, .height = &s->g.map_height,
        .origin = (const uint32_t *)(const void *)&geometry->grid_start,
        .result_x = (uint32_t *)(void *)result_cell_x(s),
        .result_y = (uint32_t *)(void *)result_cell_y(s)};
    s->water_drift = (PharaohWaterDriftLive){.user_data = s, .detach_from_tile = walker_detach_tile,
        .attach_to_tile = tick_attach, .find_free_water = drift_free_water,
        .current_walker = s->walker_cycle.current_walker,
        .result_x = result_cell_x(s), .result_y = result_cell_y(s),
        .grid_origin = (const int32_t *)(const void *)&geometry->grid_start,
        .image_groups = groups, .walkers = v->walkers};
    walker_actions[67] = water_drift_action;
    {
        const PharaohRoadAccessContext *road = pharaoh_mission_scene_road_access(s->scene);
        if (road == NULL) return;
        s->sentry_tiles = (PharaohWaterTargetContext){.terrain = v->terrain,
            .origin = (const uint32_t *)(const void *)&geometry->grid_start,
            .perimeter_offsets = (const int32_t (*)[24])(const void *)road->ring_offsets,
            .coordinate_offsets = (const int32_t (*)[24][2])(const void *)road->ring_xy,
            .result_x = (uint32_t *)(void *)result_cell_x(s),
            .result_y = (uint32_t *)(void *)result_cell_y(s)};
    }
    s->tower_sentry = (PharaohTowerSentryLive){.user_data = s, .set_dead = soldier_remove,
        .melee = walker_melee, .wait = gatherer_wait, .move = gatherer_move,
        .detach = walker_detach_slot, .find_free_tile = sentry_free_tile,
        .current_walker = s->walker_cycle.current_walker,
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .sentry_image = &groups[257][0], .corpse_offsets = walker_corpse_offsets,
        .terrain = (const uint32_t *)(const void *)v->terrain,
        .free_tile_x = result_cell_x(s), .free_tile_y = result_cell_y(s),
        .alert_point = &((const PharaohArmyFormation *)(const void *)formations)->destination_x, /* 0x00BCBA02 */
        .players = (uint8_t *)(void *)v->players,
        .properties = (const PharaohWalkerTypeProperties *)(const void *)s->host->figure_models,
        .buildings = v->buildings, .walkers = v->walkers};
    walker_actions[41] = tower_sentry_action;
    s->market_trader = (PharaohMarketTraderLive){.user_data = s,
        .food_stock = market_food_stock, .goods_stock = market_goods_stock, .roam = noble_roam,
        .current_walker = s->walker_cycle.current_walker, .orientation = surface->orientation,
        .image_direction = &s->g.walker_direction, .walk_image = &groups[57][0],
        .corpse_image = &groups[58][0], .corpse_offsets = walker_corpse_offsets,
        .buildings = v->buildings, .walkers = v->walkers};
    walker_actions[26] = market_trader_action;
    s->priest = (PharaohPriestLive){.user_data = s, .roam = noble_roam,
        .god_index = production_god_group, .current_walker = s->walker_cycle.current_walker,
        .orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .image_groups = &groups[0][0], .corpse_offsets = walker_corpse_offsets,
        .buildings = v->buildings, .walkers = v->walkers};
    walker_actions[27] = priest_action;
    s->caravan_donkey = (PharaohCaravanDonkeyLive){.user_data = s,
        .caravan_leader = donkey_caravan, .follow = donkey_follow,
        .current_walker = s->walker_cycle.current_walker, .orientation = surface->orientation,
        .image_direction = &s->g.walker_direction, .walk_image = &groups[91][0],
        .corpse_image = &groups[92][0], .corpse_offsets = walker_corpse_offsets,
        .walkers = v->walkers};
    walker_actions[21] = caravan_donkey_action;
    s->standard_bearer = (PharaohStandardBearerLive){.user_data = s,
        .detach_tile = walker_detach_tile, .attach_tile = tick_attach,
        .current_walker = s->walker_cycle.current_walker, .grid_start = &geometry->grid_start,
        .flag_image = &groups[323][0], .pole_image = &groups[395][0],
        .formations = formations, .walkers = v->walkers};
    walker_actions[14] = standard_bearer_action;
    s->service_roamer = (PharaohServiceRoamerLive){.user_data = s, .roam = noble_roam,
        .current_walker = s->walker_cycle.current_walker, .orientation = surface->orientation,
        .image_direction = &s->g.walker_direction, .image_groups = &groups[0][0],
        .corpse_offsets = walker_corpse_offsets, .buildings = v->buildings,
        .walkers = v->walkers};
    walker_actions[29] = teacher_action;
    walker_actions[30] = librarian_action;
    walker_actions[31] = dentist_action;
    walker_actions[32] = physician_action;
    walker_actions[33] = apothecary_action;
    walker_actions[34] = embalmer_action;
    walker_actions[64] = missionary_action;
    s->static_image = (PharaohStaticImageLive){.current_walker = s->walker_cycle.current_walker,
        .image = &groups[62][0], .walkers = v->walkers};
    walker_actions[63] = static_image_action;
}

static void bind_gatherers(PharaohWindowsSimulation *s, const int32_t (*groups)[2])
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    const PharaohSavedGameGeometry *geometry = pharaoh_mission_scene_geometry(s->scene);
    const int32_t *stats = (const int32_t *)(const void *)
        ((const uint8_t *)s->host->figure_models + 4); /* 0x007090D0 */
    const int32_t *blocked = native(s, PHARAOH_SCENE_NATIVE_SWEEP_COUNTDOWN, 4); /* 0x0078D7B0 */
    if (s->walker_create.ferry_queues == NULL || blocked == NULL) return;
    s->terrain_targets = (PharaohTerrainTargetSearch){
        .available_40000 = &s->g.vegetation_found[2], .available_other = &s->g.vegetation_found[0],
        .row_left = surface->row_x_start, .row_right = surface->row_x_end,
        .row_start = (const uint32_t *)(const void *)surface->row_start_offset,
        .origin = &geometry->grid_start, .map_width = &s->g.map_width,
        .map_height = &s->g.map_height, .terrain = v->terrain, .walker_ids = v->walker_ids,
        .walkers = v->walkers, .native_tile_bytes = v->variation_tag,
        .candidates = s->g.candidate_tiles, .result_x = result_cell_x(s),
        .result_y = result_cell_y(s), .routing = &s->land_routing};
    s->lumberjack = (PharaohLumberjackLive){.user_data = s, .corpse_tick = gatherer_wait,
        .melee = walker_melee, .find_tree = gatherer_find, .move_ticks = gatherer_move,
        .update_tree_image = vegetation_image, .remove_route = walker_detach_slot,
        .keep_resting = gatherer_resting, .current_walker = s->walker_cycle.current_walker,
        .result_x = result_cell_x(s), .result_y = result_cell_y(s),
        .grid_base = &geometry->grid_start, .tree_growth = v->variation_tag,
        .walker_grid = v->walker_ids, .orientation = surface->orientation,
        .image_direction = &s->g.walker_direction,
        .walk_image = &groups[112][0], .death_image = &groups[113][0],
        .work_image = &groups[114][0], .carry_image = &groups[115][0],
        .corpse_offsets = walker_corpse_offsets, .walker_type_stats = stats,
        .buildings = v->buildings, .walkers = v->walkers};
    s->reed_gatherer = (PharaohReedGathererLive){.user_data = s, .corpse_tick = gatherer_wait,
        .melee = walker_melee, .find_reeds = gatherer_find, .detach_tile = walker_detach_tile,
        .move_ticks = gatherer_move, .update_reed_image = vegetation_image,
        .remove_route = walker_detach_slot, .keep_resting = gatherer_resting,
        .current_walker = s->walker_cycle.current_walker, .gathering_blocked = blocked,
        .result_x = result_cell_x(s), .result_y = result_cell_y(s),
        .grid_base = &geometry->grid_start, .reed_growth = v->variation_tag,
        .walker_grid = v->walker_ids, .orientation = surface->orientation,
        .image_direction = &s->g.walker_direction,
        .walk_image = &groups[76][0], .death_image = &groups[77][0],
        .work_image = &groups[78][0], .carry_image = &groups[79][0],
        .walker_type_stats = stats, .buildings = v->buildings, .walkers = v->walkers};
    walker_actions[75] = lumberjack_action;
    walker_actions[90] = reed_gatherer_action;
}

static int32_t wall_check_target(void *data, int32_t walker) /* 0x00497CF0 */
{
    return pharaoh_walker_check_target_live(&((PharaohWindowsSimulation *)data)->wall_target, walker);
}

static int32_t wall_roam_tile(void *data, int32_t walker) /* 0x00497A30 */
{
    return pharaoh_walker_find_roam_tile(&((PharaohWindowsSimulation *)data)->naval_navigation, walker);
}

static void wall_advance_ticks(void *data, int32_t walker, int32_t ticks) /* 0x004B28A0 */
{
    pharaoh_tower_sentry_movement_ticks((PharaohWalkerMovementRecord *)(void *)
        ((PharaohWindowsSimulation *)data)->saved->view.walkers, walker, ticks);
}

static void wall_sentry_action(void *data)
{
    pharaoh_walker_wall_sentry_action_live(&((PharaohWindowsSimulation *)data)->wall_sentry);
}

/* Native 0x005D050C, read from the pinned EXE. */
static const uint8_t walker_shot_offsets[128] = {0, 1, 2, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4};

static void bind_soldiers(PharaohWindowsSimulation *s, const int32_t (*groups)[2])
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    const PharaohSavedGameGeometry *geometry = pharaoh_mission_scene_geometry(s->scene);
    PharaohNativeLegionRecord *formations = native(s, PHARAOH_SCENE_NATIVE_FORMATIONS, 50u * 144u);
    uint8_t *manager = native(s, PHARAOH_SCENE_NATIVE_EVENT_MANAGER, 4);
    const uint8_t *open_play = SCENARIO_CELL(s, open_play);
    const int32_t *current = (const int32_t *)(const void *)s->tick.current_player;

    if (formations == NULL || manager == NULL || open_play == NULL || s->walker_create.walkers == NULL)
        return;
    s->soldier_formations = formation_counts(s, manager);
    walker_sound_refresh(s);
    s->walker_math = (PharaohCrtMathEnvironment){&s->g.math_bypass, &walker_math_hook,
        &s->g.math_errno};
    s->projectiles = (PharaohProjectileCreateContext){&s->walker_create, &s->walker_sound,
        &s->walker_math, current};
    s->projectile_path = (PharaohProjectilePathContext){v->walkers, v->terrain,
        pharaoh_mission_scene_routing(s->scene)->footprints, &geometry->grid_start};
    s->ranged_target = (PharaohProjectileTargetLive){.walkers = v->walkers,
        .players = (const PharaohArmyPlayer *)(const void *)v->players, .current_player = current,
        .distance_limit = &s->g.ranged_limit, .distance_dx = &s->g.distance_x,
        .distance_dy = &s->g.distance_y, .result_x = result_cell_x(s),
        .result_y = result_cell_y(s), .path = &s->projectile_path};
    s->combat_target = (PharaohCombatTargetContext){.walkers = v->walkers,
        .formations = (const PharaohArmyFormation *)(const void *)formations,
        .projectile = &s->projectile_path, .distance_limit = &s->g.ranged_limit,
        .distance_dx = &s->g.distance_x, .distance_dy = &s->g.distance_y,
        .result_x = result_cell_x(s), .result_y = result_cell_y(s)};
    s->ballista = (PharaohBallistaLive){.user_data = s, .detach_from_tile = walker_detach_tile,
        .attach_to_tile = tick_attach, .find_target = ballista_target,
        .target_direction = hunter_direction, .create_projectile = hunter_projectile,
        .play_sound = spear_sound, .current_walker = s->walker_cycle.current_walker,
        .orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .grid_origin = (const int32_t *)(const void *)&geometry->grid_start,
        .result_x = result_cell_x(s), .result_y = result_cell_y(s),
        .walker_type_stats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figure_models + 4), /* 0x007090D0 */
        .image_groups = groups, .buildings = v->buildings, .walkers = v->walkers};
    walker_actions[62] = ballista_action;
    s->wall_target = (PharaohWalkerTargetLive){.walkers = v->walkers,
        .properties = (const PharaohWalkerTypeProperties *)(const void *)s->host->figure_models,
        .enabled = (const int32_t *)(const void *)s->soldier_formations.totals[3], /* 0x00D0563C */
        .distance = &s->g.ranged_limit, .user = s, .find_target = ballista_target};
    s->wall_sentry = (PharaohWallSentryLive){.user_data = s, .check_target = wall_check_target,
        .play_sound = soldier_sound, .melee = walker_melee, .corpse_tick = gatherer_wait,
        .find_roam_tile = wall_roam_tile, .move = gatherer_move,
        .detach_from_tile = walker_detach_tile, .attach_to_tile = tick_attach,
        .detach_slot = walker_detach_slot, .advance_ticks = wall_advance_ticks,
        .find_target = ballista_target, .target_direction = hunter_direction,
        .create_projectile = hunter_projectile, .queued_for_ferry = hunter_ferry,
        .current_walker = s->walker_cycle.current_walker,
        .result_x = result_cell_x(s), .result_y = result_cell_y(s),
        .grid_origin = (const int32_t *)(const void *)&geometry->grid_start,
        .terrain = v->terrain, .orientation = surface->orientation,
        .image_direction = &s->g.walker_direction,
        .walker_type_stats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figure_models + 4), /* 0x007090D0 */
        .corpse_offsets = walker_corpse_offsets, .shot_offsets = walker_shot_offsets,
        .image_groups = groups, .buildings = v->buildings, .walkers = v->walkers};
    s->soldier = (PharaohSoldierTickContext){.walkers = v->walkers,
        .current_walker = s->walker_cycle.current_walker, .current_player = current,
        .players = (PharaohSoldierTickPlayer *)(void *)v->players, .formations = formations,
        .properties = (const PharaohSoldierTickProperty *)(const void *)
            &s->host->figure_models[0].missile_range, /* 0x007090E4 */
        .layout = (const PharaohSoldierLayoutSpot *)(const void *)soldier_layouts,
        .target_x = result_cell_x(s), .target_y = result_cell_y(s),
        .slot_walkers = s->ferry.slot_walkers, .melee = &s->roam_melee,
        .tile_chain = &s->tile_chain, .projectiles = &s->projectiles,
        .best_distance = (uint32_t *)(void *)&s->g.ranged_limit,
        .distance_dx = (uint32_t *)(void *)&s->g.distance_x,
        .distance_dy = (uint32_t *)(void *)&s->g.distance_y, .user = s,
        .find_ranged_target = soldier_find_target, .move = roam_move,
        .target_direction = soldier_target_direction};
    s->enemy_soldier = (PharaohEnemySoldierLive){.user_data = s, .remove_walker = soldier_remove,
        .soldier_tick = soldier_tick_action, .play_sound = soldier_sound,
        .current_walker = s->walker_cycle.current_walker, .terrain = v->terrain,
        .orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .open_play = open_play, .image_groups = groups,
        .corpse_offsets = walker_corpse_offsets, .missile_offsets = walker_missile_offsets,
        .formations = formations, .walkers = v->walkers};
    s->bedouin = (PharaohBedouinLive){.user_data = s, .remove_walker = soldier_remove,
        .soldier_tick = soldier_tick_action, .play_sound = soldier_sound,
        .current_walker = s->walker_cycle.current_walker, .terrain = v->terrain,
        .orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .walk_image = &groups[590][0], .death_image = &groups[591][0],
        .fight_image = &groups[592][0], .corpse_offsets = walker_corpse_offsets,
        .formations = formations, .walkers = v->walkers};
    s->formation_sentry = (PharaohFormationSentryLive){.user_data = s, .set_dead = soldier_remove,
        .soldier_tick = soldier_tick_action, .current_walker = s->walker_cycle.current_walker,
        .terrain = v->terrain, .current_player = (const uint32_t *)(const void *)s->tick.current_player,
        .players = (uint8_t *)(void *)v->players, .orientation = surface->orientation,
        .image_direction = &s->g.walker_direction, .image_groups = groups,
        .corpse_offsets = walker_corpse_offsets, .walkers = v->walkers};
    walker_actions[57] = formation_sentry_action;
    bind_player_soldiers(s, groups, (uint8_t *)(void *)formations, surface, geometry, open_play);
    walker_actions[43] = enemy_archer_action;
    walker_actions[44] = enemy_infantry_action;
    walker_actions[45] = enemy_chariot_action;
    walker_actions[46] = enemy46_action;
    walker_actions[47] = enemy47_action;
    walker_actions[48] = enemy48_action;
    walker_actions[49] = enemy49_action;
    walker_actions[50] = enemy50_action;
    walker_actions[51] = enemy51_action;
    walker_actions[52] = enemy52_action;
    walker_actions[53] = enemy53_action;
    walker_actions[54] = kingdom_infantry_action;
    walker_actions[55] = kingdom_archer_action;
    walker_actions[56] = kingdom_chariot_action;
    walker_actions[99] = bedouin_action;
}

static void bind_services(PharaohWindowsSimulation *s)
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    const PharaohSavedGameGeometry *geometry = pharaoh_mission_scene_geometry(s->scene);
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    const int32_t (*groups)[2] = s->migrants.image_groups;

    s->house_service = (PharaohHouseServiceContext){
        .buildings = (PharaohNativeHouseServiceRecord *)(void *)v->buildings,
        .building_grid = v->building_ids,
        .models = (const PharaohHouseServiceModel *)(const void *)
            &s->host->house_models[0].crime_base, /* 0x0070CE0C */
        .map_width = &s->g.map_width, .map_height = &s->g.map_height,
        .grid_base = (const uint32_t *)(const void *)&geometry->grid_start,
        .row = &s->g.service_row, .column = &s->g.service_column, .cursor = &s->g.service_cursor,
        .water_service_blocked = native(s, PHARAOH_SCENE_NATIVE_SWEEP_COUNTDOWN, 4),
        .maximum_crime = &s->g.maximum_crime, .maximum_tax_metric = &s->g.maximum_tax,
        .market_context = &s->economy};
    s->walker_service.players = (const PharaohFoodSupplyPlayer *)(const void *)v->players;
    s->walker_service.house = &s->house_service;
    s->walker_service.physician_amount = model_service(s, 206);  /* 0x00707EF8 */
    s->walker_service.apothecary_amount = model_service(s, 46);  /* 0x007065F8 */
    s->walker_service.temple_crime_1 = model_service(s, 66);     /* 0x00706918 */
    s->walker_service.temple_crime_3 = model_service(s, 68);     /* 0x00706968 */
    s->walker_service.crime_58 = model_service(s, 55);           /* 0x00706760 */
    s->walker_service.crime_59 = model_service(s, 184);          /* 0x00707B88 */
    s->walker_service.tax_metric = &s->g.maximum_tax;
    s->walker_service.crime_metric = (const uint8_t *)(const void *)&s->g.maximum_crime;
    /* Architect 0x00482C10 and firefighter 0x00483000 service reductions. */
    s->walker_wall = (PharaohWallServiceLive){.width = &s->g.map_width,
        .height = &s->g.map_height, .origin = &geometry->grid_start, .terrain = v->terrain,
        .building_ids = v->building_ids, .wall_values = (int16_t *)(void *)v->heat_grid,
        .buildings = v->buildings, .models = s->host->building_models,
        .maximum = &s->g.maximum_wall, .tile = (int32_t *)(void *)surface->current_tile,
        .x = result_cell_x(s), .y = result_cell_y(s)};
    s->walker_nearby = (PharaohNearbyServiceContext){.buildings = v->buildings,
        .models = s->host->building_models, .building_grid = v->building_ids,
        .width = &s->g.map_width, .height = &s->g.map_height, .origin = &geometry->grid_start,
        .result_x = result_cell_x(s), .result_y = result_cell_y(s),
        .cursor = (int32_t *)(void *)surface->current_tile, .maximum = &s->g.maximum_nearby};
    s->walker_service.wall = &s->walker_wall;
    s->walker_service.nearby = &s->walker_nearby;
    s->walker_service.wall_max = &s->g.maximum_wall;
    /* Plague, malaria and disease spread 0x004302B0 family. */
    s->disease = (PharaohDiseaseUpdateContext){.buildings = v->buildings,
        .building_grid = v->building_ids,
        .highest_building_id = native(s, PHARAOH_SCENE_NATIVE_HIGHEST_BUILDING, 4),
        .map_width = &s->g.map_width, .map_height = &s->g.map_height,
        .map_origin = &geometry->grid_start,
        .current_month = (const uint8_t *)(const void *)s->day.month,
        .scan_x = result_cell_x(s), .scan_y = result_cell_y(s),
        .scan_tile = (int32_t *)(void *)surface->current_tile,
        .plague_house = &s->g.plague_house, .malaria_house = &s->g.malaria_house,
        .disease_house = &s->g.disease_house, .plague_pending = &s->g.plague_active,
        .malaria_pending = &s->g.malaria_pending, .disease_pending = &s->g.disease_pending,
        .message_popup = (int32_t *)(void *)&s->g.event_popup, .infect_house = disease_infect,
        .city_health = &v->players->health_rating,
        .current_player = s->tick.current_player, .publish_message = disease_publish, .user_data = s};
    s->walker_service.disease = &s->disease;
    s->walker_service.musician_with_mode = musician_service;
    s->walker_service.dancer_with_mode = dancer_service;
    s->roam_melee = (PharaohWalkerMeleeContext){&s->walker_contact, s->ferry.slot_walkers};
    s->roam_choices = (PharaohServiceChoicesContext){v->walkers, v->buildings, v->terrain,
        v->building_ids, s->g.roam_choices, v->service_visits, walker_service_channels};
    s->road_turn = (PharaohWalkerRoadTurnContext){v->walkers, &geometry->grid_start, v->terrain,
        walker_steps};
    s->roam = (PharaohServiceRoamContext){.walkers = v->walkers,
        .movement = walker_movement(v->walkers),
        .current_walker = s->walker_cycle.current_walker,
        .movement_scratch = (uint32_t *)(void *)&s->g.walker_move_mode,
        .properties = s->walker_contact.properties, .tile_random = v->random, .choices = &s->roam_choices,
        .speed = &s->walker_speed, .road_turn = &s->road_turn, .motion = &s->walker_motion,
        .user_data = s, .prepare_eax = roam_prepare};
    s->roam_ops = (PharaohServiceRoamingOperations){s, roam_update, roam_move};
    s->roaming = (PharaohServiceRoamingContext){.walkers = v->walkers, .buildings = v->buildings,
        .properties = s->walker_contact.properties,
        .current_walker_id = s->walker_cycle.current_walker,
        .road_access = pharaoh_mission_scene_access_map(s->scene), .melee = &s->roam_melee,
        .slot_walkers = s->ferry.slot_walkers, .operations = &s->roam_ops};
    s->services = (PharaohServiceActionContext){.walkers = v->walkers, .buildings = v->buildings,
        .current_walker = s->walker_cycle.current_walker, .view_orientation = surface->orientation,
        .image_direction = &s->g.walker_direction, .image_groups = groups, .user = s,
        .roam = service_roam};
    {
        const uint8_t *climate = native(s, PHARAOH_SCENE_NATIVE_SAVED_DIFFICULTY, 1); /* 0x00784CB0 */
        const int16_t *predator = native(s, PHARAOH_SCENE_NATIVE_PREDATOR_KIND, 2);
        const uint8_t *formations = native(s, PHARAOH_SCENE_NATIVE_FORMATIONS, 50u * 144u);

        if (climate != NULL && predator != NULL && formations != NULL) {
            s->animal_terrain = (PharaohEditorTerrainKindContext){.mode_allowed = prey_terrain,
                .default_allowed = predator_terrain, .scene = climate,
                .alternate_index = predator, .rule_mode = &s->host->editor_flag_605a3c};
            s->land_routing.terrain_kind = &s->animal_terrain;
            s->animal_candidate = (PharaohAnimalCandidateContext){&s->land_routing, animal_spots,
                v->walker_ids, climate, predator,
                (const uint8_t *)(const void *)&((const HostAnimalTerrainRow *)(const void *)prey_terrain)->amphibious,
                (const uint8_t *)(const void *)&((const HostAnimalTerrainRow *)(const void *)predator_terrain)->amphibious};
            s->animal_neighbor = (PharaohAnimalNeighborLive){&s->land_routing, animal_divide_fault};
            s->animal_search = (PharaohMapRingActorSearch){v->terrain, v->walker_ids, v->walkers,
                &s->g.search_tile, geometry->grid_start, geometry->width, geometry->height};
            s->herd_react = (PharaohHerdActionLive){.walkers = v->walkers,
                .slot_walkers = s->ferry.slot_walkers, .search = &s->animal_search,
                .approach_kinds = herd_approach_kinds, .herd_kinds = herd_predator_kinds,
                .search_result_y = &s->g.animal_result_y, .random = s->host->game_random_generator,
                .crt_random = s->random, .user = s, .milliseconds = herd_milliseconds,
                .find_meeting_tile = herd_meeting_tile};
            s->herd = (PharaohHerdAnimalContext){.walkers = v->walkers, .buildings = v->buildings,
                .current_walker = s->walker_cycle.current_walker,
                .properties = s->walker_contact.properties,
                .players = (uint8_t *)(void *)v->players, .current_player = s->tick.current_player,
                .formations = formations, .view_orientation = surface->orientation,
                .image_direction = &s->g.walker_direction, .image_groups = groups,
                .random = s->host->game_random_generator, .slot_walkers = s->ferry.slot_walkers,
                .speed = &s->walker_speed, .candidate = &s->animal_candidate, .user = s,
                .melee = walker_melee, .react = herd_react, .die_sound = herd_die_sound};
            s->bird = (PharaohBirdLive){.user_data = s, .corpse_tick = gatherer_wait,
                .melee = walker_melee, .move = gatherer_move, .detach_slot = walker_detach_slot,
                .react = herd_react, .die = herd_die_sound, .find_spot = bird_spot,
                .current_walker = s->walker_cycle.current_walker,
                .current_player = (const uint32_t *)(const void *)s->tick.current_player,
                .players = (uint8_t *)(void *)v->players, .orientation = surface->orientation,
                .image_direction = &s->g.walker_direction,
                .walker_type_stats = (const int32_t *)(const void *)
                    ((const uint8_t *)s->host->figure_models + 4), /* 0x007090D0 */
                .image_groups = groups, .spot_offsets = s->animal_candidate.offsets,
                .random = s->host->game_random_generator, .formations = formations,
                .buildings = v->buildings, .walkers = v->walkers};
            walker_actions[68] = bird_action;
            s->locust = (PharaohLocustLive){.user_data = s, .corpse_tick = gatherer_wait,
                .route_start = walker_route_start, .move = gatherer_move,
                .detach_slot = walker_detach_slot, .current_walker = s->walker_cycle.current_walker,
                .locust_countdown = native(s, PHARAOH_SCENE_NATIVE_LOCUST_COUNTDOWN, 4),
                .map_width = &s->g.map_width,
                .walker_type_stats = (const int32_t *)(const void *)
                    ((const uint8_t *)s->host->figure_models + 4), /* 0x007090D0 */
                .image_groups = groups, .random = s->host->game_random_generator,
                .buildings = v->buildings, .walkers = v->walkers};
            if (s->locust.locust_countdown != NULL) walker_actions[107] = locust_action;
            walker_actions[69] = ostrich_action;
            walker_actions[70] = antelope_action;
            bind_predators(s, groups, formations, surface);
        }
    }
    bind_soldiers(s, groups);
    bind_gatherers(s, groups);
    bind_criminals(s, groups);
    bind_hunters(s, groups);
    bind_naval(s, groups);
    bind_misc(s, groups);
    bind_law(s, groups);
    bind_sleds(s, groups);
    bind_guild_builders(s, groups);
    bind_ferry(s, groups);
    bind_cart(s, groups);
    bind_cross_roamers(s, groups);
    bind_fireman(s, groups);
    walker_actions[5] = service_action;
    walker_actions[87] = water_carrier_action;
    walker_actions[28] = schoolchild_action;
    walker_actions[35] = worker_action;
    walker_actions[65] = seagulls_action;
}

/* Fort placement (0x0047xxxx construction add-to-map) creates a legion and
   its saved soldiers; the construction owner passes its own user data. */
static PharaohWindowsSimulation *construction_owner;

static int32_t construction_legion_create(void *data, int32_t building) /* 0x004B6E10 */
{
    PharaohWindowsSimulation *s = construction_owner;
    const uint32_t *started = native(s, PHARAOH_SCENE_NATIVE_LEGION_STARTS, 36u); /* three saved legions, stride 12 */
    PharaohFormationCreateLive c = {
        .formations = native(s, PHARAOH_SCENE_NATIVE_FORMATIONS, 50u * 144u),
        .walkers = s->saved->view.walkers, .buildings = s->saved->view.buildings,
        .create = &s->walker_create,
        .legion_count = native(s, PHARAOH_SCENE_NATIVE_LEGION_COUNT, 4),
        .last_legion_id = native(s, PHARAOH_SCENE_NATIVE_LAST_LEGION_ID, 4),
        .kind13_count = PLAYER_FIELD(s, kind13_formations),
        .highest_formation_id = native(s, PHARAOH_SCENE_NATIVE_HIGHEST_FORMATION_ID, 4),
        .reserved_legion_id_0 = started, .reserved_legion_id_1 = started + 3,
        .reserved_legion_id_2 = started + 6,
        .current_player = (const int32_t *)(const void *)s->tick.current_player};
    (void)data;
    return pharaoh_formation_create_legion_live(&c, building);
}

static void construction_legion_soldiers(void *data, int32_t count, int32_t formation,
    int32_t x, int32_t y) /* 0x00472790 */
{
    PharaohWindowsSimulation *s = construction_owner;
    PharaohFormationSpawnContext c = {
        .formations = native(s, PHARAOH_SCENE_NATIVE_FORMATIONS, 50u * 144u),
        .buildings = s->saved->view.buildings, .walkers = s->saved->view.walkers,
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .players = (const uint8_t *)(const void *)s->saved->view.players,
        .route = &s->legion_route, .create = &s->walker_create, .counts = &s->soldier_formations};
    (void)data;
    pharaoh_formation_spawn_members(&c, count, formation, x, y);
}

static void construction_clear_rect(void *data, int32_t building, int32_t x, int32_t y,
    int32_t width, int32_t height) /* 0x0047C2B0 */
{
    (void)data;
    pharaoh_map_clear_building_rect(&construction_owner->lifecycle, building, x, y, width, height);
}

static void bind_walkers(PharaohWindowsSimulation *s)
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    PharaohSceneRouting *routing = pharaoh_mission_scene_routing(s->scene);
    const PharaohSavedGameGeometry *geometry = pharaoh_mission_scene_geometry(s->scene);
    PharaohRoutingSearchState *search = pharaoh_mission_scene_route_search(s->scene);
    uint8_t *route_bytes = native(s, PHARAOH_SCENE_NATIVE_ROUTE_BYTES, 500000);
    int16_t *river = native(s, PHARAOH_SCENE_NATIVE_RIVER_ENTRY, 4);

    /* Melee damage (state 19) also needs sound, random and formations; migrants
       never carry that state. */
    s->walker_contact = (PharaohWalkerContactContext){.walkers = v->walkers,
        .properties = (const PharaohWalkerTypeProperties *)(const void *)s->host->figure_models,
        .buildings = v->buildings,
        .players = (PharaohWalkerContactPlayerRecord *)(void *)
            &v->players->walker_contact_counter, /* 0x00EA5C88 */
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .formations = native(s, PHARAOH_SCENE_NATIVE_FORMATIONS, 50u * 144u),
        .formation_counts = &s->soldier_formations, .sound = &s->walker_sound,
        .random = s->random, .grid_heads = v->walker_ids, .adjacent_grid_offsets = walker_steps};
    s->walker_motion = (PharaohWalkerMotionContext){.tile_chain = &s->tile_chain,
        .terrain = v->terrain, .bridge_sprites = v->building_damage_grid, /* 0x00ADC36C */
        .tile_grid_base_offset = &geometry->grid_start, .contact = &s->walker_contact};
    s->secondary_road = (PharaohSecondaryRoadContext){&s->land_routing,
        (const int8_t *)(const void *)routing->walls}; /* 0x00EBAB20 */
    s->route_paths = (PharaohRoutePathBindings){.distance = search->distance,
        .origin = &geometry->grid_start, .source = &s->g.route_source, .neighbors = walker_steps,
        .reverse_path = s->g.reverse_path, .routes = (uint8_t (*)[500])(void *)route_bytes,
        .terrain = v->terrain,
        .random_state = &s->host->game_random_generator.values->random_1_7_bit,
        .tile_random = v->random};
    s->route_backtrack = (PharaohRouteBacktrackContext){.distance = search->distance,
        .source = &s->g.route_source, .origin = &geometry->grid_start,
        .direction_steps = walker_steps, .scratch = s->g.reverse_path,
        .routes = (uint8_t (*)[500])(void *)route_bytes};
    s->route_destination = (PharaohRouteDestinationLive){.walkers = v->walkers,
        .route_owners = s->ferry.slot_walkers,
        .suppress_flood = (const int32_t *)(const void *)&s->host->editor_flag_605a3c,
        .flood_x = river, .flood_y = river != NULL ? river + 1 : NULL,
        .animal = &s->land_routing, .water = &s->water_routing, .user = s,
        .citizen = reach_citizen, .secondary_road = reach_secondary, .land_road = reach_road,
        .land_exclude_three = reach_exclude_three, .land_road_or_five = reach_road_or_five,
        .land_extended = reach_extended, .land_extended_exclude_three = reach_extended_three,
        .land_open_terrain = reach_open, .unrestricted = reach_any, .land_cost_six = reach_cost_six,
        .water_eight = path_water_eight, .land_path = path_land, .water_path = path_water,
        .directional_path = path_directional, .legion = &s->legion_route};
    s->legion_route = (PharaohNativeOrderRouteContext){search, &s->fighting};
    s->route_direction = (PharaohWalkerRouteDirectionContext){v->walkers, s->ferry.slot_walkers,
        route_bytes};
    s->terrain_check = (PharaohTerrainCheckLive){.walkers = v->walkers, .buildings = v->buildings,
        .direction_offsets = walker_steps, .building_ids = v->building_ids, .terrain = v->terrain,
        .boat_routes = (const int8_t *)(const void *)routing->water,
        .military_routes = (const int8_t *)(const void *)routing->noncitizen,
        .restricted_routes = (const int8_t *)(const void *)routing->walls,
        .land_routes = (const int8_t *)(const void *)routing->citizen,
        .tick = (const uint8_t *)(const void *)s->tick.tick, .map_origin = &geometry->grid_start,
        .mode = &s->g.walker_move_mode, .user = s, .heat = walker_heat, .nearest = walker_nearest,
        .detach_tile = walker_detach_tile, .attach_tile = tick_attach,
        .detach_slot = walker_detach_slot, .find_ferry = walker_find_ferry,
        .queue_full = walker_queue_full, .queue_push = walker_queue_push,
        .route_step = walker_route_step, .move_next = walker_move_next};
    /* Migrants take the default branch of 0x004BAA10: only the visit channel. */
    s->walker_service = (PharaohWalkerServiceDispatch){.walkers = v->walkers,
        .buildings = v->buildings, .service_channels = walker_service_channels,
        .service_grid = v->service_visits,
        .current_player = (const int32_t *)(const void *)s->tick.current_player};
    s->route_tick = (PharaohWalkerRouteTickLive){.walkers = v->walkers,
        .movement = walker_movement(v->walkers),
        .movement_scratch = (uint32_t *)(void *)&s->g.walker_move_mode,
        .motion = &s->walker_motion, .user = s, .prepare = walker_prepare,
        .route_start = walker_route_start, .route_step = walker_route_step,
        .route_direction = walker_route_check};
    s->walker_speed = (PharaohSpeedScheduleContext){v->walkers, s, walker_advance};
    s->migrants = (PharaohMigrantActionContext){.walkers = v->walkers,
        .current_walker = s->walker_cycle.current_walker, .buildings = v->buildings,
        .highest_building = s->lifecycle.highest_building_id,
        .distance_x = &s->g.distance_x, .distance_y = &s->g.distance_y, .terrain = v->terrain,
        .water_tile_byte = v->building_damage_grid, .properties = s->walker_contact.properties,
        .house_models = s->host->house_models,
        .players = (const uint8_t *)(const void *)v->players,
        .current_player = s->tick.current_player, .view_orientation = surface->orientation,
        .image_direction = &s->g.walker_direction, .cart_direction = &s->g.walker_cart_direction,
        .sweep_countdown = surface->sweep_countdown, .sweep_start = surface->sweep_start,
        .houses_frozen = s->image_refresh.houses_frozen,
        .image_groups = (const int32_t (*)[2])(const void *)&s->host->sprite_tags[0].image_index,
        .road = pharaoh_mission_scene_access_map(s->scene),
        .slot_walkers = s->ferry.slot_walkers, .motion = &s->walker_motion,
        .speed = &s->walker_speed, .user = s, .melee = walker_melee,
        .house_type = migrant_house_type, .population_change = migrant_population,
        .add_displaced = migrant_displaced};
    s->walkers_ok = route_bytes != NULL && s->ferry.slot_walkers != NULL && s->ferry.queues != NULL
        && s->land_routing.search_count != NULL;
    if (s->walkers_ok) {
        walker_actions[1] = immigrant_action;
        walker_actions[2] = emigrant_action;
        walker_actions[3] = homeless_action;
        bind_services(s);
    }
    {
        PharaohConstructionLoadOperations *ops = pharaoh_mission_scene_construction_operations(s->scene);
        const uint32_t *started = native(s, PHARAOH_SCENE_NATIVE_LEGION_STARTS, 36u);
        if (ops != NULL && started != NULL &&
                native(s, PHARAOH_SCENE_NATIVE_FORMATIONS, 50u * 144u) != NULL &&
                native(s, PHARAOH_SCENE_NATIVE_HIGHEST_FORMATION_ID, 4) != NULL) {
            construction_owner = s;
            ops->legion_create = construction_legion_create;
            ops->legion_add_soldiers = construction_legion_soldiers;
            ops->clear_building_rectangle = construction_clear_rect;
        }
    }
}

static void bind_native_tick(PharaohWindowsSimulation *s)
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    PharaohSceneRouting *routing = pharaoh_mission_scene_routing(s->scene);
    const PharaohMapBuildingUndo *undo = pharaoh_mission_scene_undo(s->scene);
    const PharaohSavedGameGeometry *geometry = pharaoh_mission_scene_geometry(s->scene);
    PharaohFloodWorld *world = pharaoh_mission_scene_flood_world(s->scene);
    uint8_t *manager = native(s, PHARAOH_SCENE_NATIVE_EVENT_MANAGER, 0x48b6);
    const int32_t *current = (const int32_t *)(const void *)s->tick.current_player;
    uint8_t *players = (uint8_t *)(void *)v->players;

    s->g.recede_tick = s->g.last_recede_tick = -1;
    pharaoh_flood_simulation_initialize_scale(&s->g.flood_year_scale);
    s->flood_search = (PharaohMapWaterSearch){
        .water = (const int8_t *)(const void *)routing->water, .walker_ids = v->walker_ids,
        .origin = geometry->grid_start, .minimum_x = surface->geometry->diamond_x_min,
        .minimum_y = surface->geometry->diamond_y_min,
        .maximum_x = surface->geometry->diamond_x_max,
        .maximum_y = surface->geometry->diamond_y_max};
    s->flood_end = (PharaohFloodEndContext){.world = world, .walkers = v->walkers,
        .flood_depth = (const int8_t *)(const void *)routing->water, .water = &s->flood_search,
        .tile_chain = &s->tile_chain};
    s->flood_tile = (PharaohFloodTileLiveContext){
        .terrain = v->terrain, .fertility = v->meadow_value, .footprint = v->properties,
        .native_tile_byte = v->building_damage_grid, .building_ids = v->building_ids,
        .buildings = v->buildings, .chain = &s->tile_chain,
        .players = (PharaohFloodTilePlayer *)(void *)v->players, .current_player = current,
        .map_origin = &geometry->grid_start, .adjacent_tile = &s->g.adjacent_tile,
        .adjacent_flags = s->g.adjacent_flags, .routing = routing, .surface = surface,
        .occupancy = pharaoh_mission_scene_occupancy(s->scene), .numeric_user = s,
        .fertility_x87 = flood_fertility};
    s->flood_process = (PharaohFloodProcessOperations){.user_data = s, .scale = &flood_list_scale,
        .divisor = &flood_list_divisor, .scaled_count = flood_scaled_count,
        .process_tile = flood_process_tile};
    s->flood_numeric = (PharaohFloodSeasonNumeric){s, flood_from_int, flood_from_double,
        flood_multiply, flood_divide, flood_subtract, flood_compare, flood_truncate};
    s->flood_begin = (PharaohFloodSeasonContext){.world = world,
        .settings = &world->settings,
        .players = (const PharaohFloodPlayer *)(const void *)v->players,
        .current_player = s->tick.current_player, .buildings = v->buildings,
        .random = &s->host->game_random_generator, .crt_random = s->random};
    s->flood_season = (PharaohFloodSeasonLive){.world = world,
        .scenario_start_year = native(s, PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR, 2),
        .year = (const int32_t *)(const void *)s->day.year,
        .month = (const int32_t *)(const void *)s->day.month,
        .day = (const int32_t *)(const void *)s->day.day, .tick = s->tick.tick,
        .year_scale = &s->g.flood_year_scale,
        .recalculate = pharaoh_mission_scene_initialize(s->scene)->health_recompute_distances,
        .recede_tick = &s->g.recede_tick, .last_recede_tick = &s->g.last_recede_tick,
        .processed = (int32_t *)(void *)pharaoh_mission_scene_undo(s->scene)->available, .numeric = &s->flood_numeric, .user = s,
        .farm_warning = flood_farm_warning, .begin_flood = flood_begin,
        .end_flood = &s->flood_end, .clear_list = flood_clear_list,
        .process_list = flood_process_list, .divide_fault = flood_divide_fault};
    s->undo_timer = (PharaohUndoTickLive){.active = (int32_t *)(void *)undo->available,
        .enabled = &s->g.undo_ready, .ticks = s->lifecycle.undo_ticks,
        .kind = s->lifecycle.building_tool, .count = (const int32_t *)(const void *)undo->count,
        .earthquake = manager != NULL ? &((PharaohScenarioEventObject *)(void *)manager)->earthquake_due :
            &s->g.zero_byte,
        .redraw = &s->host->graphics.redraw_requested, .snapshot = undo->backup, .ids = undo->ids,
        .buildings = v->buildings};
    for (int32_t i = 0; i < 256; ++i) {
        walker_actions[i] = i == 0 || i == 72 || i == 94 ? walker_action_none : walker_action_unbound;
    }
    s->walker_cycle = (PharaohWalkerUpdateCycleLive){.players = players, .current_player = current,
        .walkers = v->walkers,
        .current_walker = native_or(s, PHARAOH_SCENE_NATIVE_CURRENT_WALKER, 4,
            &s->g.current_walker_id),
        .active_count = &s->g.active_walkers,
        .profile = pharaoh_mission_scene_walker_profile(s->scene), .lifecycle = &s->lifecycle,
        .user = s, .actions = walker_actions};
    s->outcome = (PharaohMissionOutcomeLive){.players = players, .current_player = current,
        .disabled = SCENARIO_CELL(s, kingdom_fixed), .population_failure = &s->g.population_failure,
        .outcome = &s->g.outcome, .rating_enabled = SCENARIO_CELL(s, rating_goal_enabled),
        .rating_threshold = SCENARIO_CELL(s, rating_goals),
        .population_enabled = SCENARIO_CELL(s, population_goal_enabled),
        .population_threshold = SCENARIO_CELL(s, population_goal),
        .building_count = SCENARIO_CELL(s, house_goal), .building_kind = SCENARIO_CELL(s, house_level),
        .survival_mode = SCENARIO_CELL(s, survival_mode), .deadline_mode = SCENARIO_CELL(s, deadline_mode),
        .deadline_year = native(s, PHARAOH_SCENE_NATIVE_DEADLINE_YEAR, 4),
        .year = (const int32_t *)(const void *)s->day.year,
        .mission_id = &s->host->settings.mission_id,
        .advisor_override = &s->host->settings.is_custom_scenario,
        .tutorial_mission = &outcome_tutorial_mission,
        .tutorial_required = s->tutorial.flags + 10, .tutorial_completed = s->tutorial.flags + 11,
        .suppress_outcome = (const int32_t *)(const void *)&s->host->editor_flag_605a3c,
        .force_win = &s->g.force_win, .game_speed_flag = &s->g.autosave_done,
        .window_id = &s->host->current_window_id, .redraw = &s->host->graphics.redraw_requested,
        .construction_tool = &s->g.outcome_tool, .popup = (int32_t *)(void *)&s->g.event_popup,
        .video_flag_a = &s->g.outcome_flags[0], .video_flag_b = &s->g.outcome_flags[1],
        .video_flag_c = &s->g.outcome_flags[2], .video_mode = &s->g.outcome_video,
        .victory_alternate = &s->g.victory_alternate,
        .screen_width = &s->host->graphics.screen_width,
        .screen_height = &s->host->graphics.screen_height,
        .buildings = v->buildings, .tutorial = &s->tutorial, .messages = &s->messages.publish,
        .user = s, .resources_complete = outcome_resources, .check_slot = outcome_slot,
        .lose_prepare = outcome_lose_prepare, .timed_transition = outcome_transition,
        .clear_video = outcome_clear_video, .start_video = outcome_video};
    s->native_ops = (PharaohSimulationTickOperations){.user_data = s,
        .reduce_undo_time = native_undo, .dispatch_city_simulation = native_city,
        .update_floods = native_floods, .update_walkers = native_walkers,
        .animate_monuments = native_monuments, .process_earthquakes = native_earthquakes,
        .check_city_victory = native_outcome};
    s->native_tick = (PharaohSimulationTickContext){
        .random_generator = &s->host->game_random_generator,
        .animation_counters = &s->g.animation,
        .suppress_flood_event = (const int32_t *)(const void *)&s->host->editor_flag_605a3c,
        .flood_state = &world->state,
        .osiris_flood_destroys_farms = PLAYER_FIELD(s, osiris_flood_destroys_farms),
        .city_player_one_countdown = &v->players[1].flood_city_countdown, /* 0x00EA89DC */
        .operations = &s->native_ops};
}

static void bind(PharaohWindowsSimulation *s)
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    const PharaohSavedGameGeometry *geometry = pharaoh_mission_scene_geometry(s->scene);
    const PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    uint8_t *players = (uint8_t *)(void *)v->players;
    const uint32_t *current_player = (const uint32_t *)(const void *)v->current_player;

    s->g.map_width = geometry->width;
    s->g.map_height = geometry->height;
    s->lifecycle.buildings=(PharaohLifecycleBuilding *)(void *)v->buildings;
    s->lifecycle.highest_building_id=native(s,PHARAOH_SCENE_NATIVE_HIGHEST_BUILDING,4);
    s->lifecycle.cities=(PharaohLifecycleCity *)(void *)v->players;
    s->lifecycle.current_player=current_player;
    s->lifecycle.road_access=pharaoh_mission_scene_road_access(s->scene);
    pharaoh_mission_scene_bind_map_leaf(s->scene, &s->map_leaf);
    /* The rotation 0x00409EB0 writes the bridge turn the bridge pass 0x0047FB70
       reads; neither is saved. */
    s->map_leaf.bridge_turn = &s->g.bridge_turn;
    s->map_leaf.cursor = &s->g.service_cursor;
    s->lifecycle.terrain=surface->map;
    s->lifecycle.map_leaf=&s->map_leaf;
    s->lifecycle.well_list=native(s,PHARAOH_SCENE_NATIVE_WELL_LIST,2);
    s->lifecycle.well_count=native_or(s,PHARAOH_SCENE_NATIVE_WELL_COUNT,4,&s->g.well_count);
    s->lifecycle.well_index=native_or(s,PHARAOH_SCENE_NATIVE_WELL_INDEX,4,&s->g.well_index);
    s->desirability_rings=(PharaohDesirabilityRingContext){
        .rings=surface->rings,.distance_grid_offsets=surface->distance_offsets,
        .desirability=native(s,PHARAOH_SCENE_NATIVE_DESIRABILITY_GRID,1),.mark_cursor=&s->g.desirability_mark,
        .grid_start=&geometry->grid_start,.map_width=&s->g.map_width,.map_height=&s->g.map_height};
    s->desirability=(PharaohDesirabilityRebuildContext){
        .rings=&s->desirability_rings,.buildings=(const uint8_t *)(const void *)v->buildings,
        .highest_building=s->lifecycle.highest_building_id,
        .models=(const uint8_t *)(const void *)s->host->building_models,
        .terrain=v->terrain,.footprint=native(s,PHARAOH_SCENE_NATIVE_BUILDING_FOOTPRINTS,1),
        .grid_row_skip=&geometry->grid_border};
    {
        const PharaohBuildingImageProperty *properties =
            pharaoh_mission_scene_building_properties(s->scene);
        PharaohScenarioPlayerRuntime *city=&v->players[*current_player];
        for (int32_t type = 0; type < PHARAOH_BUILDING_MODEL_RECORD_COUNT; ++type) {
            /* Native 0x005D06EC: DWORD +0x10 of each 0x005D06DC row. */
            memcpy(&s->labor_types[type].category, properties[type].native_0c + 4, 4);
            s->labor_models[type].workers = s->host->building_models[type].laborers;
        }
        s->labor=(PharaohCityLaborContext){
            .categories=city->labor_categories,
            .available=&city->labor_available,
            .employed=&city->labor_employed,
            .free_workers=&city->labor_free_workers,
            .unemployment_rate=&city->unemployment_rate,
            .unfilled=&city->labor_unfilled,
            .weights=labor_weights,.type_categories=s->labor_types,.models=s->labor_models,
            .buildings=v->buildings,.highest_building_id=s->lifecycle.highest_building_id,
            .resource_flags=city->resource_permissions,
            .industry=pharaoh_mission_scene_farm_query(s->scene)};
    }
    for (int32_t id = 1; id < PHARAOH_WALKER_RECORD_COUNT; ++id) {
        if (v->walkers[id].state != 0) s->g.highest_walker = id;
    }
    /* Walker creation and the fire spread borrow these, so they are bound first. */
    s->fire_spread_direction=native_or(s,PHARAOH_SCENE_NATIVE_FIRE_DIRECTION,4,&s->g.fire_spread_direction);
    s->random=pharaoh_mission_scene_random(s->scene);
    s->tile_chain=(PharaohWalkerTileChainContext){v->walkers,v->walker_ids};
    s->walker_create=(PharaohWalkerCreateContext){
        .walkers=v->walkers,
        .ferry_queues=(const PharaohFerryQueueRecord *)native(s,PHARAOH_SCENE_NATIVE_FERRY_QUEUES,
            50u*(uint32_t)sizeof(PharaohFerryQueueRecord)),
        .group_children=(const PharaohGroupChildrenRecord *)native(s,PHARAOH_SCENE_NATIVE_GROUP_CHILDREN,
            50u*(uint32_t)sizeof(PharaohGroupChildrenRecord)),
        .formations=(const PharaohFormationTotalsRecord *)native(s,PHARAOH_SCENE_NATIVE_FORMATIONS,
            50u*(uint32_t)sizeof(PharaohFormationTotalsRecord)),
        .name_counters=&s->name_counters,
        .random=s->random,.tile_chain=&s->tile_chain,
        .trader_records=native(s,PHARAOH_SCENE_NATIVE_TRADERS,(uint32_t)sizeof(PharaohTraderRecord)),
        .next_trader_record=native(s,PHARAOH_SCENE_NATIVE_TRADER_NEXT,4),
        .created_sequence=native(s,PHARAOH_SCENE_NATIVE_WALKER_SEQUENCE,4),
        .highest_walker_id=&s->g.highest_walker,
        .tile_grid_base_offset=geometry->grid_start};
    s->names_ok = 1;
    for (uint32_t i = 0; i < PHARAOH_WALKER_NAME_COUNTER_COUNT; ++i) {
        s->name_slots[i] = pharaoh_saved_scene_native_symbol_element(s->saved,
            PHARAOH_SCENE_NATIVE_WALKER_NAME_COUNTERS,i,4,4);
        if (s->name_slots[i] == NULL) s->names_ok = 0;
    }
    pharaoh_mission_scene_bind_info_industry_world(s->scene, &s->industry_info, &s->food,
        &s->house_water);
    s->farm_growth=(PharaohFarmGrowthContext){.buildings=v->buildings,
        .max_progress=pharaoh_mission_scene_program(s->scene)->farm_progress_max,
        .food=&s->food,.draw=NULL};
    s->production=(PharaohIndustryProductionContext){
        .buildings=(uint8_t *)(void *)v->buildings,.highest_building=s->lifecycle.highest_building_id,
        .model_workers=(const uint8_t *)(const void *)&s->host->building_models[0].laborers,
        .players=players,.current_player=current_player};
    s->production_ops=(PharaohIndustryProductionOperations){.user_data=s,
        .prepare_farms=production_prepare_farms,.is_floodplain_farm=production_floodplain_farm,
        .resource_blocked=production_resource_blocked,.production_paused=production_paused,
        .god_group=production_god_group,.temple_upgrade_present=production_temple_upgrade,
        .is_farm=production_is_farm};
    {
        const PharaohRoadAccessMap *access = pharaoh_mission_scene_access_map(s->scene);
        s->criminals=(PharaohCriminalContext){
            .buildings=(uint8_t *)(void *)v->buildings,.walkers=(uint8_t *)(void *)v->walkers,
            .highest_building=s->lifecycle.highest_building_id,
            /* 0x0070CDF8: the pottery need of house model 0. */
            .house_models=(const uint8_t *)(const void *)&s->host->house_models[0].pottery,
            .players=players,.current_player=current_player,
            .tick=native_or(s,PHARAOH_SCENE_NATIVE_CRIMINAL_TICK,4,&s->g.criminal_tick),
            /* 0x00E20768 is the selected text pointer; 0x00E38EA8 the mission id. */
            .scenario=(const uint8_t *const *)(const void *)&s->host->text_selection.current,
            .robber_warning=&s->host->settings.mission_id,
            .resources=native(s,PHARAOH_SCENE_NATIVE_RESOURCE_FLAGS,35u*4u),
            .road_x=access->result_x,.road_y=access->result_y,
            .user=s,.select_text=criminal_select_text,.road_within=criminal_road_within,
            .create_walker=create_walker};
    }
    s->elevation=s->saved->view.elevation_grid;
    {
        PharaohMapSurfaceContext *surface_live = pharaoh_mission_scene_surface(s->scene);
        const PharaohMapBuildingUndo *undo = pharaoh_mission_scene_undo(s->scene);
        s->tiles=(PharaohMapBuildingTilesContext){surface_live,
            (const PharaohSunTemplePartDefinition *)(const void *)
                &pharaoh_sun_temple_parts[0].size, /* 0x00601DE0 */
            &s->g.tile_rows,
            &s->g.tile_columns,s->saved->view.building_type_grid,
            s->saved->view.building_damage_grid,
            s->saved->view.heat_grid};
        s->health=(PharaohHouseHealthContext){.buildings=v->buildings,
            .house_models=s->host->house_models,
            .players=(const PharaohScenarioPlayerRuntime *)(const void *)v->players,
            .current_player=current_player,.difficulty=native(s,PHARAOH_SCENE_NATIVE_SAVED_DIFFICULTY,1),
            .random=s->host->game_random_generator,
            .search={v->terrain,v->walker_ids,v->walkers,&s->g.search_tile,
                geometry->grid_start,geometry->width,geometry->height}};
        s->allocation=(PharaohBuildingAllocationContext){.surface=surface_live,
            .players=(const PharaohScenarioPlayerRuntime *)(const void *)v->players,
            .house_models=s->host->house_models,.definitions=pharaoh_building_allocation_definitions,
            .water_patterns=pharaoh_mission_scene_access_map(s->scene)->perimeter_offsets, /* 0x005CC9E0 */
            .current_player=current_player,.rotation=(const uint32_t *)(const void *)&s->g.build_rotation,
            .next_serial=native(s,PHARAOH_SCENE_NATIVE_NEXT_BUILDING_SERIAL,4),.highest_id=native(s,PHARAOH_SCENE_NATIVE_HIGHEST_BUILDING,4),
            .ferry_state=&s->g.ferry_state,.first_ferry=&s->g.first_ferry,
            .undo={&s->g.undo_ready,(const int32_t *)(const void *)undo->available, /* 0x00BC968C/94 */
                (const int32_t *)(const void *)undo->count,undo->ids},
            .repair_queue=native_or(s,PHARAOH_SCENE_NATIVE_REPAIR_QUEUE,(uint32_t)sizeof s->g.repair_queue,s->g.repair_queue),
            .output_debug=debug_output,.debug_user_data=s,.health=&s->health,
            .warnings=&s->messages.warnings,.occupancy=pharaoh_mission_scene_occupancy(s->scene)};
        s->merge=(PharaohHouseMergeContext){.buildings=(uint8_t *)(void *)v->buildings,
            .terrain=v->terrain,.building_ids=v->building_ids,.tile_variant=v->random,
            .grid_start=&geometry->grid_start,.expansion_x=&s->g.expansion_x,
            .expansion_y=&s->g.expansion_y,.expansion_delta=expansion_deltas,
            .tile_offsets=expansion_tiles,.stock_totals=(const int32_t *)(const void *)s->g.stock_totals,
            .image_groups=(const int32_t *)(const void *)&s->host->sprite_tags[0].image_index, /* 0x00F55BB4 */
            .level_group=(const int32_t *)(const void *)pharaoh_house_image_initial_data.image_groups,
            .level_offset=(const int32_t *)(const void *)pharaoh_house_image_initial_data.merged_variants,
            .current_player=current_player,.user=s,.collect_stock=merge_collect,
            .clear_tiles=merge_clear,.place_square=merge_place,.allocate=merge_allocate,
            .refresh_gardens=refresh_gardens,.routing_update_citizen_rect=merge_citizen_rect,
            .routing_update_noncitizen_rect=merge_noncitizen_rect};
        s->image_refresh=(PharaohHouseImageRefreshContext){
            native_or(s,PHARAOH_SCENE_NATIVE_HOUSES_FROZEN,4,&s->g.houses_frozen),
            native_or(s,PHARAOH_SCENE_NATIVE_HOUSE_CURSOR,4,&s->g.house_cursor),v->buildings,surface_live,
            &pharaoh_house_image_initial_data};
        s->economy=(PharaohHouseEconomyContext){
            (PharaohHouseEconomyRecord *)(void *)v->buildings,s->host->house_models,
            v->players,current_player,
            pharaoh_mission_scene_food_count(s->scene),pharaoh_mission_scene_food_ids(s->scene),
            native_or(s,PHARAOH_SCENE_NATIVE_NEGATIVE_INFLUENCE,4,&s->g.negative_influence)};
        s->consumption=(PharaohHouseConsumptionContext){
            (PharaohHouseEconomyRecord *)(void *)v->buildings,s->host->house_models,native(s,PHARAOH_SCENE_NATIVE_DAY,4)};
        s->lifecycle.house_cursor=native_or(s,PHARAOH_SCENE_NATIVE_HOUSE_CURSOR,4,&s->g.house_cursor);
        s->lifecycle.house_tick_scratch=native_or(s,PHARAOH_SCENE_NATIVE_HOUSE_TICK_SCRATCH,4,&s->g.house_status);
        s->lifecycle.routing_dirty=native_or(s,PHARAOH_SCENE_NATIVE_ROUTING_DIRTY,4,&s->g.routing_dirty);
        s->lifecycle.game_day=native(s,PHARAOH_SCENE_NATIVE_DAY,4); /* s->day is bound below */
        s->lifecycle.evolve_by_type=pharaoh_house_evolve_by_type;
        s->lifecycle.evolve_user_data=&s->evolve;
        s->lifecycle.expansion=(PharaohHouseExpansionRecord *)(void *)v->buildings;
        s->lifecycle.grids.building_ids=v->building_ids;
        s->lifecycle.grids.grid_start=&geometry->grid_start;
        s->lifecycle.grid_width=geometry->width;
        s->lifecycle.grid_height=geometry->height;
        s->lifecycle.grid_border=geometry->grid_border;
        s->lifecycle.repair_attempts=native(s,PHARAOH_SCENE_NATIVE_REPAIR_ATTEMPTS,4);
        s->lifecycle.repair_failures=native(s,PHARAOH_SCENE_NATIVE_REPAIR_FAILURES,4);
        s->lifecycle.consumption=&s->consumption;
        s->lifecycle.routing=pharaoh_mission_scene_routing(s->scene);
        {
            PharaohLifecycleContext *l = &s->lifecycle;
            PharaohLifecycleGrids *grid = &l->grids;
            PharaohConstructionLoadContext *load = pharaoh_mission_scene_construction(s->scene);
            PharaohScenarioPlayerRuntime *bank = &v->players[*current_player];
            if (load->building_tiles == NULL) load->building_tiles = &s->tiles;
            s->ferry=(PharaohFerryContext){v->buildings,v->walkers,native(s,PHARAOH_SCENE_NATIVE_SLOT_WALKERS,2),
                native(s,PHARAOH_SCENE_NATIVE_FERRY_QUEUES,50u*(uint32_t)sizeof(PharaohFerryQueueRecord)),NULL};
            {
                PharaohSceneRouting *routing=pharaoh_mission_scene_routing(s->scene);
                PharaohRoutingSearchState *search=pharaoh_mission_scene_route_search(s->scene);
                const PharaohRoadAccessContext *road=pharaoh_mission_scene_road_access(s->scene);
                uint8_t *route_bytes=native(s,PHARAOH_SCENE_NATIVE_ROUTE_BYTES,500000);
                if(road!=NULL&&search!=NULL&&route_bytes!=NULL) {
                    s->ferry_map=(PharaohFerryMapContext){
                        .origin=(const uint32_t *)(const void *)&geometry->grid_start,
                        .orientation=(const uint32_t *)(const void *)v->city_orientation,
                        .terrain=v->terrain,.water_cost=routing->water,.tile_random=v->random,
                        .land_routing=routing->citizen,
                        .shore_patterns=pharaoh_construction_footprint_tables.water_size2,
                        .corner_offsets=(const int32_t *)(const void *)
                            pharaoh_construction_footprint_tables.offsets_size2,
                        .ring_offsets=road->ring_offsets,
                        .ring_xy=(const int32_t (*)[2])(const void *)road->ring_xy,
                        .direction_offsets=pharaoh_lifecycle_neighbour_offsets,
                        .current_tile=surface_live->current_tile,
                        .adjacent_flags=surface_live->adjacent,
                        .result_x=surface_live->area_x,.result_y=surface_live->area_y,
                        .distances=(uint32_t *)(void *)search->distance,
                        .queue=(uint32_t *)(void *)search->queue_items,
                        .active_tile=(uint32_t *)(void *)&s->g.route_source,
                        .queue_head=(uint32_t *)(void *)&s->g.route_head,
                        .queue_tail=(uint32_t *)(void *)&s->g.route_tail,
                        .random_second_7=&s->host->game_random_generator.values->random_1_7_bit,
                        .temporary_path=s->g.reverse_path,.route_slots=route_bytes};
                    s->ferry.map=&s->ferry_map;
                }
                /* Route rebuilds 0x00517370 update and release ferry landings 0x004A36B0. */
                pharaoh_ferry_bind_scene_routing(routing,&s->ferry);
            }
            s->roads=(PharaohRouteTilePlacementContext){surface_live,
                &surface_live->geometry->diamond_x_min,  /* 0x00BCA2E8/EC */
                &surface_live->geometry->diamond_y_min,&s->g.roads_placed};
            /* Only the gatehouse parts and routing members are read by the
               venue/gatehouse removal children (0x004BFEE0 family). */
            s->undo_commit.gatehouse_parts=pharaoh_temple_image_tables.gate_parts; /* 0x005DF818 */
            s->undo_commit.routing=pharaoh_mission_scene_routing(s->scene);
            s->undo_live.load=load;
            s->undo_live.commit=&s->undo_commit;
            s->undo_live.roads=&s->roads;
            s->undo_live.paved_refresh_pending=native_or(s,PHARAOH_SCENE_NATIVE_PAVED_REFRESH,4,&s->g.paved_refresh_pending);
            s->undo_live.redraw=&s->host->graphics.redraw_requested;
            /* Player records 0x00EA1870: only the saved ones have cells. */
            for (uint32_t i = 0; i < 8u; ++i) {
                PharaohScenarioPlayerRuntime *const p = s->saved->view.players != NULL &&
                    i < PHARAOH_SAVED_PLAYER_RECORDS ? &s->saved->view.players[i] : NULL;
                s->undo_extras[i] = p == NULL ? (PharaohCityUndoPlayerExtras){0} :
                    (PharaohCityUndoPlayerExtras){
                    .festival_x = &p->festival_square_x,
                    .festival_y = &p->festival_square_y,
                    .recruiter_placed = &p->recruiter_placed,
                    .sphinx_stage_before_delete = &p->sphinx_stage_before_delete,
                    .temple_complex_upgrades = &p->temple_complex_upgrades,
                    .temple_god_bonus = &p->temple_god_bonus};
            }
            s->undo_live.player_extras=s->undo_extras;
            s->undo_live.support=pharaoh_mission_scene_construction_support(s->scene);
            l->walkers=(PharaohLifecycleWalker *)(void *)v->walkers;
            l->current_walker_id=native_or(s,PHARAOH_SCENE_NATIVE_CURRENT_WALKER,4,&s->g.current_walker_id); /* not saved */
            l->formations=native(s,PHARAOH_SCENE_NATIVE_FORMATIONS,
                50u*(uint32_t)sizeof(PharaohFormationTotalsRecord));
            l->legion_count=native(s,PHARAOH_SCENE_NATIVE_LEGION_COUNT,4);
            l->last_legion_id=native(s,PHARAOH_SCENE_NATIVE_LAST_LEGION_ID,4);
            l->kind13_count=(int32_t *)(void *)&bank->kind13_formations; /* 0x00EA5F08 */
            l->dock_queues=native(s,PHARAOH_SCENE_NATIVE_DOCK_QUEUES,4);
            l->routes=native(s,PHARAOH_SCENE_NATIVE_ROUTE_STATE,
                (uint32_t)sizeof(PharaohLifecycleRoute));
            l->boat_slots=native(s,PHARAOH_SCENE_NATIVE_GROUP_CHILDREN,4);
            l->storage_slots=native(s,PHARAOH_SCENE_NATIVE_STORAGE_SLOTS,4);
            l->ferry_slots=native(s,PHARAOH_SCENE_NATIVE_FERRY_QUEUES,4);
            l->industry=pharaoh_mission_scene_farm_query(s->scene);
            l->slot_walkers=native(s,PHARAOH_SCENE_NATIVE_SLOT_WALKERS,2);
            l->tile_chain=&s->tile_chain;
            l->repair_queue=s->allocation.repair_queue;
            l->monument_assets=pharaoh_mission_scene_monument_assets(s->scene);
            l->surface=surface_live;
            l->ferry=&s->ferry;
            l->undo=&s->undo_live;
            l->tiles=&s->tiles;
            bind_monument_tiles(s);
            grid->terrain=v->terrain; grid->footprint=v->properties; grid->edge=v->edges;
            grid->images=v->images; grid->building_types=v->building_type_grid;
            grid->grid_a9cc1c=(int16_t *)(void *)s->saved->view.heat_grid;
            grid->grid_adc36c=v->building_damage_grid;
            grid->grid_ae8e7c=v->canal_water; grid->random=v->random;
            grid->land_image_base=&s->host->sprite_tags[500].image_index; /* 0x00F56B54 */
            grid->corner_offsets=pharaoh_lifecycle_corner_offsets;
            grid->mask=pharaoh_lifecycle_monument_mask;
            l->random_pool=s->host->game_random_generator.pool;          /* 0x00D3B1C8 */
            l->random_pool_index=s->host->game_random_generator.pool_index; /* 0x00D3B1C4 */
            l->dock_count=native_or(s,PHARAOH_SCENE_NATIVE_DOCK_COUNT,4,&s->g.dock_count);
            l->obelisk_state=native_or(s,PHARAOH_SCENE_NATIVE_OBELISK_STATE,4,&s->g.obelisk_state);
            l->building_tool=native_or(s,PHARAOH_SCENE_NATIVE_BUILDING_TOOL,4,&s->g.building_tool);
            l->building_tool_pending=(int32_t *)(void *)pharaoh_mission_scene_undo(s->scene)->available; /* 0x00BC9694 */
            l->flood_revalidation=native_or(s,PHARAOH_SCENE_NATIVE_FLOOD_REVALIDATION,1,&s->g.flood_revalidation);
            l->placement_cursor=native_or(s,PHARAOH_SCENE_NATIVE_PLACEMENT_CURSOR,4,&s->g.placement_cursor);
            l->undo_cursor=native_or(s,PHARAOH_SCENE_NATIVE_UNDO_CURSOR,4,&s->g.undo_cursor);
            l->undo_ticks=native_or(s,PHARAOH_SCENE_NATIVE_UNDO_TICKS,4,&s->g.undo_ticks);
            l->undo_ready=&s->g.undo_ready;
            l->redraw_requested=&s->host->graphics.redraw_requested;
            l->allocation=&s->allocation;
            l->random=&s->host->game_random_generator;
            l->models=s->host->building_models;
            l->sound=&s->messages.sound;
            l->sound_operations=&s->messages.sound_operations;
            l->tutorial=&s->tutorial;
            l->messages=&s->messages.publish;
            l->walker_create=&s->walker_create;
            l->view_orientation=surface_live->orientation;
            l->complex_parts=pharaoh_lifecycle_complex_parts;
            l->part_rects=pharaoh_lifecycle_part_rects;
            l->square_offsets=pharaoh_lifecycle_square_offsets;
            l->tile_rows=(const PharaohLifecycleTileRow *)(const void *)surface_live->footprints;
            l->map_width=&s->g.map_width; l->map_height=&s->g.map_height;
            l->tiles_out_of_range=native_or(s,PHARAOH_SCENE_NATIVE_TILES_OUT_OF_RANGE,4,&s->g.tiles_out_of_range);
            l->rubble_image_base=&s->host->sprite_tags[533].image_index;      /* 0x00F56C5C */
            l->house_rubble_image_base=&s->host->sprite_tags[532].image_index; /* 0x00F56C54 */
            l->cleared_image_base=&s->host->sprite_tags[531].image_index;     /* 0x00F56C4C */
            l->neighbour_offsets=pharaoh_lifecycle_neighbour_offsets;
            l->spread_direction=(const int32_t *)(const void *)s->fire_spread_direction;
            l->burning_list=native(s,PHARAOH_SCENE_NATIVE_BURNING_LIST,2);
            l->burning_count=native_or(s,PHARAOH_SCENE_NATIVE_BURNING_COUNT,4,&s->g.burning_count);
            l->burning_total=native(s,PHARAOH_SCENE_NATIVE_BURNING_TOTAL,4);
            l->burning_scratch=native(s,PHARAOH_SCENE_NATIVE_BURNING_SCRATCH,4);
            l->dust_center=pharaoh_lifecycle_dust_center;
            l->dust_pixel=pharaoh_lifecycle_dust_pixel;
            l->dust_offsets=pharaoh_lifecycle_dust_offsets;
            l->dust_flags=pharaoh_lifecycle_dust_flags;
            l->houses_frozen=s->image_refresh.houses_frozen; /* 0x00978D70 */
            l->difficulty=native(s,PHARAOH_SCENE_NATIVE_SAVED_DIFFICULTY,1);
            l->game_tick=(const int32_t *)(const void *)&s->host->game_input->mouse.current_time;
            l->last_fire_message_tick=native_or(s,PHARAOH_SCENE_NATIVE_LAST_FIRE_TICK,4,&s->g.last_fire_tick);
            l->last_collapse_message_tick=native_or(s,PHARAOH_SCENE_NATIVE_LAST_COLLAPSE_TICK,4,&s->g.last_collapse_tick);
            l->message_flag=native_or(s,PHARAOH_SCENE_NATIVE_FIRE_MESSAGE_FLAG,4,&s->g.fire_message_flag);
            l->fire_message_cooldown=&s->g.event_counters[1];     /* 0x00E95128 */
            l->collapse_message_cooldown=&s->g.event_counters[2]; /* 0x00E9512C */
            l->fire_count=native_or(s,PHARAOH_SCENE_NATIVE_FIRE_COUNT,4,&s->g.fire_count);
            l->collapse_count=native_or(s,PHARAOH_SCENE_NATIVE_COLLAPSE_COUNT,4,&s->g.collapse_count);
        }
        s->evolve=(PharaohHouseEvolveContext){.buildings=(uint8_t *)(void *)v->buildings,
            .house_id=s->image_refresh.house_id,
            .status=native_or(s,PHARAOH_SCENE_NATIVE_HOUSE_TICK_SCRATCH,4,&s->g.house_status),
            .routing_dirty=native_or(s,PHARAOH_SCENE_NATIVE_ROUTING_DIRTY,4,&s->g.routing_dirty),.user=s,
            .try_merge=evolve_merge,.refresh_image=evolve_refresh,
            .check_desirability=evolve_desirability,.check_requirements=evolve_requirements,
            .change_type=evolve_change,.can_expand=evolve_can_expand,
            .split_neighbours=evolve_split_neighbours,.collect_stock=merge_collect,
            .expand_2x2=evolve_expand_2x2,.expand_3x3=evolve_expand_3x3,
            .expand_4x4=evolve_expand_4x4,.split_2x2=evolve_split_2x2,
            .shrink_3x3=evolve_shrink_3x3,.shrink_4x4=evolve_shrink_4x4,
            .refresh_gardens=refresh_gardens};
    }
    {
        PharaohBuildMenuContext *menu = pharaoh_mission_scene_build_menu_live(s->scene);
        PharaohScenarioPlayerRuntime *player_one=&v->players[1];
        PharaohScenarioPlayerRuntime *selected=&v->players[*current_player];
        s->menu_counts=(PharaohTutorialMenuCountsContext){menu,
            native_or(s,PHARAOH_SCENE_NATIVE_MENU_COUNTS,48,s->g.menu_item_counts)};
        s->tutorial=(PharaohTutorialCompletionContext){
            .flags=native(s,PHARAOH_SCENE_NATIVE_TUTORIAL_FLAGS,26),.menu_flags=native(s,PHARAOH_SCENE_NATIVE_MENU_FLAGS,1),
            .mission_id=&s->host->settings.mission_id,
            .advisor_override=&s->host->settings.is_custom_scenario, /* 0x00E38EBC */
            .rules=pharaoh_mission_scene_program(s->scene)->menu_tables->tutorial_rules,
            .counts=&s->menu_counts,.messages=&s->messages.publish};
        s->tutorial_messages=(PharaohTutorialMissionMessagesContext){
            .completion=&s->tutorial,
            .allowed_legions=native(s,PHARAOH_SCENE_NATIVE_ALLOWED_LEGIONS,6)};
        s->food_requested_city=(PharaohTempleWageBonusContext){v->buildings,
            (const uint16_t *)(const void *)&player_one->temple_complex_enabled,
            &player_one->temple_complex_building_id};
        s->food_selected_city=(PharaohTempleWageBonusContext){v->buildings,
            (const uint16_t *)(const void *)&selected->temple_complex_enabled,
            &selected->temple_complex_building_id};
        s->food_rate=(PharaohFoodRateContext){&s->food_requested_city,&s->food_selected_city};
        s->food_player_one=(PharaohCityFoodContext){
            .buildings=v->buildings,.models=s->host->building_models,
            .building_count=s->lifecycle.highest_building_id,
            .population=&player_one->population,
            .editor_active=native_or(s,PHARAOH_SCENE_NATIVE_FOOD_EDITOR,4,&s->g.food_editor_active),
            .stocks=(uint32_t *)(void *)player_one->granary_food_totals,.total_stored=(uint32_t *)(void *)&player_one->food_stored_total,.available_types=(uint32_t *)(void *)&player_one->food_types_available,
            .months=(uint32_t *)(void *)&player_one->food_months,.staffed_granaries=(uint32_t *)(void *)&player_one->staffed_granaries,.under_100=(uint32_t *)(void *)&player_one->houses_food_under_100,
            .under_50=(uint32_t *)(void *)&player_one->houses_food_under_50,.under_50_with_food=(uint32_t *)(void *)&player_one->houses_food_under_50_with_food,
            .monthly_need=&player_one->food_monthly_need,
            .road=s->lifecycle.road_access,.rate=&s->food_rate,.tutorial=&s->tutorial};
        s->warehouse=(PharaohWarehouseTradeContext){.buildings=v->buildings,
            .highest_building_id=s->lifecycle.highest_building_id,
            .cities=(PharaohWarehouseCity *)(void *)players,.current_player=current_player,
            .road_access=s->lifecycle.road_access,.tutorial=&s->tutorial};
        s->food_update=(PharaohCityFoodUpdateContext){native(s,PHARAOH_SCENE_NATIVE_FOOD_UPDATE_EDITOR,1),
            &s->food_player_one,v->buildings,s->lifecycle.highest_building_id,
            s->food_player_one.editor_active};
    }
    s->unemployment=(PharaohUnemploymentContext){
        .cities=(PharaohUnemploymentCity *)(void *)v->players,.current_player=current_player,
        .labor=&s->labor,.scenario_start_year=native(s,PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR,2),
        .current_year=native(s,PHARAOH_SCENE_NATIVE_CURRENT_YEAR,4),
        .workers_message_delay=&s->g.event_counters[8], /* 0x00E95144 */
        .messages=&s->messages.publish};
    s->migration.buildings=(PharaohMigrationHouse *)(void *)v->buildings;
    s->migration.highest_building_id=s->lifecycle.highest_building_id;
    s->migration.cities=(PharaohMigrationCity *)(void *)v->players;
    s->migration.current_player=current_player;
    s->migration.house_models=s->host->house_models;
    s->migration.house_ids=s->house_ids;
    s->migration.house_count=&s->house_count;
    s->migration.house_index=&s->house_index;
    s->migration.walker_create=&s->walker_create;
    s->migration.allocation=&s->allocation;
    s->migration.tiles=&s->tiles;
    s->migration.random_pool=s->host->game_random_generator.pool;
    s->migration.random_pool_index=s->host->game_random_generator.pool_index;
    s->migration.birth_rates=pharaoh_population_birth_rates;
    s->migration.death_rates=pharaoh_population_death_rates;
    s->migration.population_milestones=native(s,
        PHARAOH_SCENE_NATIVE_POPULATION_MILESTONES,9);
    s->migration.messages=&s->messages.publish;
    s->migration.warnings=&s->migration_warnings;
    s->migration_warnings=(PharaohHousingWarningContext){
        .editor_active=native_or(s,PHARAOH_SCENE_NATIVE_FOOD_EDITOR,4,
            &s->g.food_editor_active),
        .scenario_mode=native(s,PHARAOH_SCENE_NATIVE_SCENARIO_MODE,4),
        .current_player=current_player,.mission_id=&s->host->settings.mission_id,
        .cities=(const PharaohHousingWarningCity *)(const void *)v->players,
        .warnings=&s->messages.warnings};
    s->displaced=(PharaohDisplacedPopulationContext){
        .walker_create=&s->walker_create,
        .cities=(PharaohDisplacedPopulationCity *)(void *)v->players,
        .random_pool=s->host->game_random_generator.pool,
        .random_pool_index=s->host->game_random_generator.pool_index,
        .map_origin=&geometry->grid_start};
    s->migration.displaced=&s->displaced;
    s->service_decay=(PharaohServiceVisitDecayState){
        .grid=v->service_visits,.counter=&s->g.service_decay_counter,
        .row_count=geometry->height,.row_offsets=surface->row_start_offset,
        .row_start=surface->row_x_start,.row_end=surface->row_x_end};
    s->yearly_imports_total=native(s,PHARAOH_SCENE_NATIVE_YEAR_IMPORTS,4);
    s->yearly_exports_total=native(s,PHARAOH_SCENE_NATIVE_YEAR_EXPORTS,4);
    {
        PharaohRoutingSearchState *search = pharaoh_mission_scene_route_search(s->scene);
        PharaohSceneRouting *routing = pharaoh_mission_scene_routing(s->scene);
        const int16_t *river = native(s,PHARAOH_SCENE_NATIVE_RIVER_ENTRY,4);
        const int32_t *rates = native(s,PHARAOH_SCENE_NATIVE_VEGETATION_RATES,16);
        s->water_routing=(PharaohWaterRoutingContext){
            .routing_tiles=routing->water,.distance=(uint32_t *)(void *)search->distance,
            .deferred_visits=s->g.deferred_visits,.queue=(uint32_t *)(void *)search->queue_items,
            .start=(uint32_t *)(void *)&s->g.route_source,
            .queue_head=(uint32_t *)(void *)&s->g.route_head,
            .queue_tail=(uint32_t *)(void *)&s->g.route_tail,.origin=&geometry->grid_start};
        s->dock_access=(PharaohDockAccessContext){
            .water=&s->water_routing,.access=pharaoh_mission_scene_access_map(s->scene),
            .river_entry_x=river,.river_entry_y=river!=NULL?river+1:NULL,
            .buildings=v->buildings,.highest_building_id=s->lifecycle.highest_building_id};
        /* Only the walker list and tile heads are read by 0x0051AFF0. */
        s->fighting=(PharaohWaterTargetContext){.walkers=v->walkers,.buildings=v->buildings,
            .walker_heads=v->walker_ids,.terrain=v->terrain};
        s->land_routing=(PharaohAnimalRoutingContext){
            .distance=search->distance,.queue=search->queue_items,
            .source=&s->g.route_source,.queue_tail=&s->g.route_tail,.queue_head=&s->g.route_head,
            .search_count=native(s,PHARAOH_SCENE_NATIVE_ROUTE_SEARCH_COUNT,4),
            .weighted_count=&s->g.weighted_route_count,
            .land_routes=(const int8_t *)(const void *)routing->citizen,        /* 0x00EE0C50 */
            .citizen_routes=(const int8_t *)(const void *)routing->noncitizen,  /* 0x00EC7630 */
            .building_grid=v->building_ids,.grid_origin=&geometry->grid_start,
            .fighting=&s->fighting,.map_width=&s->g.map_width,.map_height=&s->g.map_height,
            .cursor=&s->g.desirability_mark,                                  /* 0x00BC9768 */
            .blocked=native(s, PHARAOH_SCENE_NATIVE_DESIRABILITY_GRID, 228u*228u),                           /* 0x00AC2D4C */
            .terrain=v->terrain};
        s->canals=(PharaohFloodCanalContext){
            .world=pharaoh_mission_scene_flood_world(s->scene),.buildings=v->buildings,
            .terrain=v->terrain,.tile_images=v->images,.building_ids=v->building_ids,
            .footprint_flags=v->properties,.visited=v->canal_water,
            .canal_image_base=(const int32_t *)(const void *)&s->host->sprite_tags[506].image_index, /* 0x00F56B84 */
            .queue=s->g.canal_queue,.queue_head=&s->g.canal_head,.queue_tail=&s->g.canal_tail,
            .mark_cursor=&s->g.desirability_mark,.neighbor_offsets=canal_neighbors,
            .surface=pharaoh_mission_scene_surface(s->scene),
            .footprint_map=&s->lift_footprint,.water_lift=&s->lift_image};
        s->lift_placement=(PharaohConstructionFootprintContext){
            .surface=pharaoh_mission_scene_surface(s->scene),
            .rows=&s->g.tile_rows,.columns=&s->g.tile_columns,
            .raw_orientation=&s->g.lift_raw_orientation,
            .adjusted_orientation=&s->g.lift_orientation,
            .tables=&pharaoh_construction_footprint_tables};
        s->lifts=(PharaohWaterLiftContext){
            .terrain=v->terrain,.buildings=(uint8_t *)(void *)v->buildings,
            .highest_building=s->lifecycle.highest_building_id,
            .work_list=native(s,PHARAOH_SCENE_NATIVE_WATER_LIFT_LIST,8000),
            .work_count=&s->g.lift_count,.work_cursor=&s->g.lift_cursor,
            .lifts_disabled=native(s,PHARAOH_SCENE_NATIVE_SWEEP_COUNTDOWN,4),
            .lift_orientation=&s->g.lift_orientation,
            .front_offsets=lift_offsets,.back_offsets=lift_offsets+4,
            .desirability=native(s,PHARAOH_SCENE_NATIVE_DESIRABILITY_GRID,1),
            .well_image=(const int32_t *)(const void *)&s->host->sprite_tags[292].image_index,      /* 0x00F564D4 */
            .fountain_image=(const int32_t *)(const void *)&s->host->sprite_tags[338].image_index}; /* 0x00F56644 */
        s->lift_ops=(PharaohWaterLiftOperations){.user_data=s,
            .reset_water_tiles=lift_reset_tiles,.lift_has_source=lift_has_source,
            .lift_state_changed=lift_changed,.refresh_floods=lift_fill_canals,
            .water_orientation=lift_determine_orientation,.irrigate_from=lift_irrigate,
            .mark_terrain=lift_mark_terrain,.set_building_image=lift_place_image};
        s->vegetation=(PharaohVegetationGrowthLive){
            .players=players,.current_player=(const int32_t *)(const void *)current_player,
            .row_count=&s->g.map_height,.row_tile=surface->row_start_offset,
            .row_begin=surface->row_x_start,.row_end=surface->row_x_end,
            .terrain=v->terrain,.growth=v->variation_tag /* 0x00A43EAC */,.candidate_tiles=s->g.candidate_tiles,
            .water_found=&s->g.vegetation_found[0],.water_present=&s->g.vegetation_found[1],
            .land_found=&s->g.vegetation_found[2],.land_present=&s->g.vegetation_found[3],
            .land_base=rates,.water_base=rates!=NULL?rates+1:NULL,
            .land_extra=rates!=NULL?rates+2:NULL,.water_extra=rates!=NULL?rates+3:NULL,
            .buildings=v->buildings,.highest_building=s->lifecycle.highest_building_id,
            .rng=s->host->game_random_generator,.user=s,
            .set_image=vegetation_image,.route=vegetation_route};
    }
    s->interest_rate=native(s,PHARAOH_SCENE_NATIVE_INTEREST_RATE,4);
    s->day = (PharaohDayTickContext){
        .day = native(s, PHARAOH_SCENE_NATIVE_DAY, 4), .total_days = native(s, PHARAOH_SCENE_NATIVE_TOTAL_DAYS, 4),
        .month = native(s, PHARAOH_SCENE_NATIVE_CURRENT_MONTH, 4), .year = native(s, PHARAOH_SCENE_NATIVE_CURRENT_YEAR, 4),
        .players = players, .current_player = current_player,
        .map_width = &s->g.map_width, .map_height = &s->g.map_height,
        .autosave_done = &s->g.autosave_done, .yearly_counter = (int32_t *)(void *)pharaoh_mission_scene_undo(s->scene)->available,
        .autosave_enabled = &s->host->settings.monthly_autosave, .autosave_file = "last.sav",
        .tutorial_a = native(s, PHARAOH_SCENE_NATIVE_TUTORIAL_FLAGS, 1), .tutorial_b = native(s, PHARAOH_SCENE_NATIVE_TUTORIAL_SECOND, 1),
        .tutorial_c = native(s, PHARAOH_SCENE_NATIVE_TUTORIAL_THIRD, 1), .event_popup = &s->g.event_popup};
    s->day_ops = (PharaohDayTickOperations){
        .user_data = s, .step = day_step, .refresh_water = day_refresh_water,
        .update_ratings = day_ratings, .autosave = day_autosave, .post = day_post,
        .tutorial_flag = day_tutorial};
    s->tick = (PharaohTickPhaseContext){
        .tick = native(s, PHARAOH_SCENE_NATIVE_TICK_COUNTER, 4), .players = players, .current_player = current_player,
        .phase_flag = &s->g.phase_flag,
        .sound_countdowns = {native(s, PHARAOH_SCENE_NATIVE_LOCUST_COUNTDOWN, 4), native(s, PHARAOH_SCENE_NATIVE_SOUND_COUNTDOWN_SECOND, 4),
            native(s, PHARAOH_SCENE_NATIVE_SOUND_COUNTDOWN_THIRD, 4)},
        .last_warning = &s->host->current_window_id, .sound_playing = &s->g.sound_playing,
        .sweep_countdown = native(s, PHARAOH_SCENE_NATIVE_SWEEP_COUNTDOWN, 4), .sweep_total = native(s, PHARAOH_SCENE_NATIVE_SWEEP_TOTAL, 4),
        .map_width = &s->g.map_width, .map_height = &s->g.map_height,
        .walkers = (const uint8_t *)(const void *)v->walkers, .redraw = &s->host->graphics.redraw_requested,
        .pyramid_countdown = native(s, PHARAOH_SCENE_NATIVE_PYRAMID_COUNTDOWN, 4),
        .pyramid_active = (uint8_t *)&s->saved->pyramid_speedup_active};
    s->tick_ops = (PharaohTickPhaseOperations){
        .user_data = s, .step = tick_step, .gods_mood = tick_gods, .armies = tick_armies,
        .building_group = tick_group, .close_sound = tick_close_sound,
        .refresh_water = day_refresh_water, .refresh_marshland = tick_marsh,
        .attach_walker = tick_attach};
}

/* Lifecycle, fire and house-evolve pointers. Checked per tick so a missing
   native owner leaves only its own steps unbound. */
static int lifecycle_bound_ok(const PharaohWindowsSimulation *s)
{
    return s->lifecycle.buildings && s->lifecycle.highest_building_id && s->lifecycle.cities && s->lifecycle.current_player && s->lifecycle.road_access && s->lifecycle.repair_attempts && s->lifecycle.repair_failures && s->lifecycle.current_walker_id && s->lifecycle.formations && s->lifecycle.legion_count && s->lifecycle.last_legion_id && s->lifecycle.dock_queues && s->lifecycle.routes && s->lifecycle.boat_slots && s->lifecycle.storage_slots && s->lifecycle.ferry_slots && s->lifecycle.slot_walkers && s->ferry.queues && s->lifecycle.grids.grid_ae8e7c && s->lifecycle.dock_count && s->lifecycle.obelisk_state && s->lifecycle.burning_list && s->lifecycle.burning_count && s->lifecycle.burning_total && s->lifecycle.burning_scratch && s->lifecycle.terrain && s->lifecycle.well_list;
}

static int house_bound_ok(const PharaohWindowsSimulation *s)
{
    return s->lifecycle.repair_attempts && s->lifecycle.repair_failures && s->lifecycle.house_cursor
        && s->lifecycle.house_tick_scratch && s->lifecycle.routing_dirty && s->lifecycle.game_day
        && s->lifecycle.evolve_by_type && s->lifecycle.expansion && s->lifecycle.consumption
        && s->lifecycle.grids.building_ids && s->lifecycle.grids.grid_start && s->lifecycle.routing;
}

static int bound_ok(const PharaohWindowsSimulation *s)
{
    const PharaohDayTickContext *d = &s->day;
    const PharaohTickPhaseContext *t = &s->tick;
    return d->day && d->total_days && d->month && d->year && d->players && d->current_player && d->tutorial_a && d->tutorial_b && d->tutorial_c && t->tick && t->sound_countdowns[0] && t->sound_countdowns[1] && t->sound_countdowns[2] && t->sweep_countdown && t->sweep_total && t->walkers && t->pyramid_countdown && s->migration.buildings && s->migration.highest_building_id && s->migration.cities && s->migration.current_player && s->migration.house_models && s->migration.house_ids && s->migration.house_count && s->migration.house_index && s->service_decay.grid && s->service_decay.counter && s->service_decay.row_offsets && s->service_decay.row_start && s->service_decay.row_end && s->yearly_imports_total && s->yearly_exports_total && s->interest_rate && s->walker_create.ferry_queues && s->walker_create.group_children && s->walker_create.formations && s->names_ok && s->criminals.resources && s->elevation && s->tiles.native_a9010c && s->tiles.native_adc36c && s->tiles.native_a9cc1c && s->health.difficulty && s->allocation.next_serial && s->allocation.highest_id && s->merge.tile_variant && s->tutorial.flags && s->tutorial.menu_flags && s->food_update.enabled && s->walker_create.trader_records && s->walker_create.next_trader_record && s->walker_create.created_sequence && s->unemployment.scenario_start_year && s->unemployment.current_year && s->desirability_rings.desirability && s->desirability.footprint && s->desirability_rings.rings && s->desirability_rings.distance_grid_offsets && s->random && s->fire_spread_direction;
}

PharaohWindowsSimulation *pharaoh_windows_simulation_create(PharaohWindowsStartupHost *host,
    PharaohMissionScene *scene)
{
    PharaohWindowsSimulation *s;

    if (host == NULL || scene == NULL || pharaoh_mission_scene_storage(scene) == NULL) {
        return NULL;
    }
    s = calloc(1, sizeof *s);
    if (s == NULL) {
        return NULL;
    }
    s->host = host;
    s->scene = scene;
    s->saved = pharaoh_mission_scene_storage(scene);
    s->g.current_event_index = -1;
    bind(s);
    if (!bound_ok(s)) {
        free(s);
        return NULL;
    }
    bind_native_tick(s);
    bind_walkers(s);
    pharaoh_windows_simulation_bind_mission_records(s);
    return s;
}

/* ---- monuments kept from an earlier mission (0x00418BF0) ------------- */

static int32_t record_create_building(void *data, int32_t player, int32_t type, int32_t x,
    int32_t y, int32_t a, int32_t b) /* 0x0046A400 */
{
    PharaohWindowsSimulation *s = data;
    if (s->allocation.surface == NULL) {
        pharaoh_windows_diagnostic_log("LostTomb: kept monument has no building allocation\n");
        return 0;
    }
    return pharaoh_building_allocate(&s->allocation, (uint32_t)player, (uint32_t)type, x, y, a, b);
}

static void record_place_building(void *data, int32_t player, int32_t type, int32_t building,
    int32_t x, int32_t y, int32_t a, int32_t b, int32_t c) /* 0x00470990 */
{
    PharaohWindowsSimulation *s = data;
    PharaohConstructionLoadContext *load = pharaoh_mission_scene_construction(s->scene);
    if (load == NULL || building <= 0) return;
    pharaoh_building_construction_add_to_map(load, (uint32_t)player, type, building, x, y,
        a, (uint32_t)b, (uint32_t)c);
}

static void record_complete_mausoleum(void *data, int32_t building) /* 0x004DF2C0 */
{
    PharaohWindowsSimulation *s = data;
    const PharaohMausoleumUndoPartsBindings parts = {
        .buildings = (PharaohBuildingTypeRecord *)(void *)s->saved->view.buildings,
        .part_definitions = (const uint8_t *)(const void *)s->monument_laborer.mausoleum_parts,
        .images = s->monument_images != NULL ? &s->monument_images->mausoleum : NULL};
    if (building <= 0 || parts.part_definitions == NULL || parts.images == NULL) return;
    pharaoh_city_undo_reset_mausoleum_parts(&parts, building);
}

/* The receivers are the simulation's monument job objects, as the native
   thiscall objects 0x006FD5D8, 0x006DE548 and the royal tombs. */
static PharaohWindowsSimulation *record_owner(void *object)
{
    return object != NULL ? ((PharaohMonumentJobObject *)object)->self : NULL;
}

static void record_complete_library(void *object, int32_t building) /* 0x0040D7F0 */
{
    PharaohWindowsSimulation *s = record_owner(object);
    if (s != NULL && building > 0 && s->monument_stage.buildings != NULL)
        pharaoh_library_set_completed(&s->monument_stage, object, building);
}

static void record_complete_lighthouse(void *object, int32_t building) /* 0x004E65A0 */
{
    PharaohWindowsSimulation *s = record_owner(object);
    if (s != NULL && building > 0 && s->monument_stage.buildings != NULL)
        pharaoh_lighthouse_complete_instant(&s->monument_stage, object, building);
}

static void record_complete_royal_tomb(void *object, int32_t building) /* 0x00547AD0 */
{
    PharaohWindowsSimulation *s = record_owner(object);
    if (s != NULL && building > 0 && s->monument_stage.buildings != NULL)
        pharaoh_royal_tomb_set_completed(&s->monument_stage, object, building);
}

static void bind_kingdom_access(PharaohWindowsSimulation *s);

void pharaoh_windows_simulation_bind_mission_records(PharaohWindowsSimulation *s)
{
    bind_kingdom_access(s);
    PharaohMissionRecordApplyState *state = pharaoh_mission_scene_record_apply(s->scene);
    PharaohMissionRecordApplyOperations *ops = pharaoh_mission_scene_record_operations(s->scene);
    if (state == NULL || ops == NULL) return;
    state->current_player = (const int32_t *)(const void *)s->tick.current_player;
    state->library = &s->complex_jobs[2];
    state->lighthouse = &s->complex_jobs[1];
    state->small_royal_tomb = &s->tomb_jobs[0];
    state->medium_royal_tomb = &s->tomb_jobs[1];
    state->large_royal_tomb = &s->tomb_jobs[2];
    ops->create_building = record_create_building;
    ops->place_building = record_place_building;
    ops->complete_mausoleum = record_complete_mausoleum;
    ops->complete_library = record_complete_library;
    ops->complete_lighthouse = record_complete_lighthouse;
    ops->complete_royal_tomb = record_complete_royal_tomb;
    ops->city_user_data = s;
}

void pharaoh_windows_simulation_bind_farm_draw(PharaohWindowsSimulation *s,
    const PharaohFarmTileDrawContext *draw)
{
    if (s != NULL) s->farm_growth.draw = draw;
    if (s != NULL) s->undo_live.farms = draw;
}

int32_t pharaoh_windows_simulation_bind_messages(PharaohWindowsSimulation *s,
    PharaohFileMediaRootContext *media, const PharaohFileDirectoryResetContext *directory,
    PharaohRichTextState *rich_text)
{
    PharaohWindowsCityMessageClock clock;

    if (s == NULL) return 0;
    clock = (PharaohWindowsCityMessageClock){s->day.year,
        (const uint32_t *)(const void *)s->day.month, &s->host->graphics.redraw_requested};
    s->messages_bound = pharaoh_windows_city_messages_bind(&s->messages, s->host, s->scene,
        &clock, media, directory, rich_text) != 0;
    return s->messages_bound;
}

void pharaoh_windows_simulation_destroy(PharaohWindowsSimulation *simulation)
{
    free(simulation);
}

void pharaoh_windows_simulation_tick(PharaohWindowsSimulation *simulation)
{
    if (simulation != NULL) {
        pharaoh_simulation_tick_run(&simulation->native_tick);
    }
}

uint64_t pharaoh_windows_simulation_unbound_tick_steps(const PharaohWindowsSimulation *simulation)
{
    return simulation != NULL ? simulation->unbound_tick : 0;
}

uint64_t pharaoh_windows_simulation_unbound_day_steps(const PharaohWindowsSimulation *simulation)
{
    return simulation != NULL ? simulation->unbound_day : 0;
}

uint32_t pharaoh_windows_simulation_unbound_callbacks(const PharaohWindowsSimulation *simulation)
{
    return simulation != NULL ? simulation->unbound_callbacks : 0;
}

void pharaoh_windows_simulation_date(const PharaohWindowsSimulation *simulation, int32_t out[4])
{
    out[0] = simulation != NULL ? *simulation->tick.tick : 0;
    out[1] = simulation != NULL ? *simulation->day.day : 0;
    out[2] = simulation != NULL ? *simulation->day.month : 0;
    out[3] = simulation != NULL ? *simulation->day.year : 0;
}

static int32_t ambient_pixel_to_grid(void *data, int32_t x, int32_t y, int32_t unused)
{
    PharaohWindowsSimulation *const s = data;
    const PharaohCityViewContext *view = pharaoh_mission_scene_view(s->scene);
    (void)unused; /* 0x00430960 never reads its third argument */
    return pharaoh_city_view_pixels_to_grid_offset(view->state, view->projection,
        s->ambient_hit, x, y);
}

static int32_t ambient_pan(void *data, int32_t width, int32_t x)
{
    (void)data;
    return pharaoh_walker_sound_pan_position(width, x);
}

/* Frame 0x004D6B60 at 0x004D6F73: on the city window, when rand() * 50 / 32768
   is 1, it plays one random tile sound 0x0053ACF0. 0x00430960 writes the
   shared mouse hit, and the sound shares the request 0x00E92DA8 and the
   sidebar cells with the walker sounds. */
void pharaoh_windows_simulation_ambient_frame(PharaohWindowsSimulation *s,
    PharaohCityPixelHit *mouse_hit)
{
    const int32_t *building_rows = NULL;
    const int32_t *terrain_rows;
    PharaohWindowsStartupHost *h;
    if (s == NULL || s->random == NULL || mouse_hit == NULL) return;
    if ((int32_t)(pharaoh_crt_random_next(s->random) * 50u) / 32768 != 1) return;
    h = s->host;
    terrain_rows = pharaoh_windows_game_input_ambient_sounds(h->game_input, &building_rows);
    walker_sound_refresh(s);
    if (terrain_rows == NULL || s->walker_sound.city_view == NULL) return;
    s->ambient_hit = mouse_hit;
    s->ambient = (PharaohAmbientTileLive){.enabled = &h->sound.ready,
        .fullscreen = (const int32_t *)s->walker_sound.fullscreen,
        .fullscreen_width = (const int32_t *)s->walker_sound.fullscreen_width,
        .window_width = (const int32_t *)s->walker_sound.window_width,
        .height = &h->graphics.render_height, .volume = &h->settings.sound_city_volume,
        .ambient_enabled = &h->settings.sound_city_enabled,
        .building_ids = s->saved->view.building_ids, .terrain = s->saved->view.terrain,
        .buildings = s->saved->view.buildings,
        .terrain_samples = (const PharaohAmbientTerrainSampleRow *)(const void *)terrain_rows,
        .building_samples = (const PharaohAmbientBuildingSampleRow *)(const void *)building_rows,
        /* 0x00F54990, 0x00F549E0 and 0x00F549F4 are building rows 40, 44 and 45. */
        .temple_samples = {
            (const PharaohAmbientBuildingSampleRow *)(const void *)(building_rows + 40 * 5),
            (const PharaohAmbientBuildingSampleRow *)(const void *)(building_rows + 44 * 5),
            (const PharaohAmbientBuildingSampleRow *)(const void *)(building_rows + 45 * 5)},
        .random = s->random, .request = &s->g.walker_sound_request,
        .device = &h->sound.state, .operations = &h->sound.device_operations,
        .user = s, .pixel_to_grid = ambient_pixel_to_grid, .pan_x87 = ambient_pan};
    pharaoh_ambient_tile_play_live(&s->ambient);
}

PharaohFerryMapContext *pharaoh_windows_simulation_ferry_map(PharaohWindowsSimulation *simulation)
{
    return simulation != NULL ? simulation->ferry.map : NULL;
}

const PharaohTutorialCompletionContext *pharaoh_windows_simulation_tutorial_completion(
    const PharaohWindowsSimulation *simulation)
{
    return simulation != NULL && simulation->tutorial.flags != NULL ? &simulation->tutorial : NULL;
}

const PharaohTutorialMissionMessagesContext *pharaoh_windows_simulation_tutorial_messages(
    const PharaohWindowsSimulation *simulation)
{
    return simulation != NULL && simulation->messages_bound &&
        simulation->tutorial_messages.completion != NULL &&
        simulation->tutorial_messages.allowed_legions != NULL ?
        &simulation->tutorial_messages : NULL;
}

const PharaohCityMessageQueueContext *pharaoh_windows_simulation_message_queue(
    const PharaohWindowsSimulation *simulation)
{
    return simulation != NULL && simulation->messages_bound ? &simulation->messages.queue : NULL;
}

const PharaohWalkerSoundContext *pharaoh_windows_simulation_walker_sound(
    const PharaohWindowsSimulation *simulation)
{
    return simulation != NULL ? &simulation->walker_sound : NULL;
}

const int32_t *pharaoh_windows_simulation_current_year(
    const PharaohWindowsSimulation *simulation)
{
    return simulation != NULL ? simulation->day.year : NULL;
}

int32_t *pharaoh_windows_simulation_minimap_dirty(PharaohWindowsSimulation *simulation)
{
    return simulation != NULL ? &simulation->g.phase_flag : NULL;
}

/* 0x00409EB0 rotates the city view left or right by the rotate button half;
   the rebuild 0x0047D6E0 then refreshes the map, routing, rotated images and
   the sentries on wall tiles. Every cell is the shared live one: the saved
   city orientation 0x00E94E04, the view orientation 0x00BCA2E0, the bridge
   turn 0x00BC96C8, the undo flag 0x00BC9694 and the scan cells 0x00BC9768,
   0x00D3B4E4/0x00D3B4E0 the sentry repair 0x00497B90 also uses. */
PharaohCityRotationContext *pharaoh_windows_simulation_city_rotation(
    PharaohWindowsSimulation *s)
{
    if (s == NULL || s->scene == NULL || s->saved == NULL || s->map_leaf.bridge_turn == NULL ||
        s->saved->view.city_orientation == NULL || s->ferry.slot_walkers == NULL ||
        s->lifecycle.current_walker_id == NULL) return NULL;
    PharaohCityWarningContext *const warning = pharaoh_windows_simulation_city_warnings(s);
    if (warning == NULL) return NULL;
    const PharaohSavedGameGeometry *g = pharaoh_mission_scene_geometry(s->scene);
    s->rotation_walkers = (PharaohCityRotationWalkerContext){.tile_chain = &s->tile_chain,
        .buildings = s->saved->view.buildings, .slot_walkers = s->ferry.slot_walkers,
        .marked_tiles = pharaoh_mission_scene_routing(s->scene)->walls, /* 0x00EBAB20 */
        .origin = &g->grid_start, .width = &g->width, .height = &g->height,
        .current_walker = (const volatile uint32_t *)(const void *)s->lifecycle.current_walker_id,
        .search_tile = (int32_t *)(void *)&s->g.service_cursor,
        .result_x = (int32_t *)(void *)&s->g.service_column,
        .result_y = (int32_t *)(void *)&s->g.service_row};
    s->rotation = (PharaohCityRotationContext){.view = pharaoh_mission_scene_city_view(s->scene),
        .city_orientation = s->saved->view.city_orientation,
        .map_orientation = pharaoh_mission_scene_map_orientation(s->scene),
        .button_parameter = (const volatile uint32_t *)(const void *)&s->host->button_parameter,
        .bridge_turn = (uint32_t *)(uintptr_t)s->map_leaf.bridge_turn,
        .undo_available = (uint32_t *)(void *)pharaoh_mission_scene_undo(s->scene)->available,
        .redraw_requested = &s->host->graphics.redraw_requested,
        .result_x = (int32_t *)(void *)&s->g.service_column,
        .result_y = (int32_t *)(void *)&s->g.service_row,
        .surface = pharaoh_mission_scene_surface(s->scene), .map_leaf = &s->map_leaf,
        .rotated_buildings = pharaoh_mission_scene_rotated_buildings(s->scene),
        .routing = pharaoh_mission_scene_routing(s->scene),
        .walker_repair = &s->rotation_walkers, .warning = warning};
    return &s->rotation;
}

PharaohCityWarningContext *pharaoh_windows_simulation_city_warnings(
    PharaohWindowsSimulation *simulation)
{
    PharaohWindowsCityMessages *const messages =
        pharaoh_windows_simulation_city_messages(simulation);
    return messages != NULL ? &messages->warnings : NULL;
}

int32_t pharaoh_windows_simulation_bind_legion_orders(PharaohWindowsSimulation *s,
    PharaohNativeLegionOrderContext *out)
{
    if (s == NULL || out == NULL || s->water_routing.routing_tiles == NULL ||
            s->fighting.walkers == NULL || s->walker_cycle.current_walker == NULL) return 0;
    PharaohRoutingSearchState *const search = pharaoh_mission_scene_route_search(s->scene);
    PharaohCityWarningContext *const warnings = pharaoh_windows_simulation_city_warnings(s);
    void *const formations = native(s, PHARAOH_SCENE_NATIVE_FORMATIONS, 50u * 144u);
    int16_t *const slots = native(s, PHARAOH_SCENE_NATIVE_SLOT_WALKERS, 2);
    if (search == NULL || warnings == NULL || formations == NULL || slots == NULL) return 0;
    /* The search reads BCA2D8 natively; the line shares its distance, queue
       and source/head/tail scalars (native_orders.h contract). */
    search->grid_start = pharaoh_mission_scene_geometry(s->scene)->grid_start;
    s->legion_water = s->water_routing;
    s->legion_water.distance = (uint32_t *)(void *)search->distance;
    s->legion_water.queue = (uint32_t *)(void *)search->queue_items;
    s->legion_water.start = (uint32_t *)(void *)&search->source_offset;
    s->legion_water.queue_head = (uint32_t *)(void *)&search->queue_head;
    s->legion_water.queue_tail = (uint32_t *)(void *)&search->queue_tail;
    s->legion_water.origin = &search->grid_start;
    out->formations = (PharaohNativeLegionRecord *)formations;
    out->walkers = s->saved->view.walkers;
    out->slot_walkers = slots;
    out->route = (PharaohNativeOrderRouteContext){search, &s->fighting};
    out->line = (PharaohNativeOrderLineContext){&s->legion_water,
        (const volatile uint32_t *)s->saved->view.terrain};
    out->warnings = warnings;
    out->current_walker_id = (const volatile uint32_t *)(const void *)s->walker_cycle.current_walker;
    return 1;
}

/* The saved-game load 0x004D5100 clears the music cell 0x00F55B94 and
   rebuilds the repair queue through the allocation owner 0x0045B3E0. */
int32_t *pharaoh_windows_simulation_sound_playing(
    PharaohWindowsSimulation *simulation)
{
    return simulation != NULL ? &simulation->g.sound_playing : NULL;
}

PharaohBuildingAllocationContext *pharaoh_windows_simulation_building_allocation(
    PharaohWindowsSimulation *simulation)
{
    return simulation != NULL ? &simulation->allocation : NULL;
}

PharaohWindowsCityMessages *pharaoh_windows_simulation_city_messages(
    PharaohWindowsSimulation *simulation)
{
    return simulation != NULL && simulation->messages_bound ? &simulation->messages : NULL;
}

PharaohCityUndoLiveContext *pharaoh_windows_simulation_undo_live(PharaohWindowsSimulation *simulation)
{
    return simulation != NULL && simulation->undo_live.load != NULL ? &simulation->undo_live : NULL;
}

void pharaoh_windows_simulation_bind_undo_backups(PharaohWindowsSimulation *s,
    const PharaohCityUndoLiveContext *backups)
{
    if (s == NULL) return;
    PharaohCityUndoLiveContext *const u = &s->undo_live;
    PharaohMissionRecordsState *const records = pharaoh_mission_scene_mission_records(s->scene);
    u->state = backups != NULL ? backups->state : NULL;
    u->maps = backups != NULL ? backups->maps : NULL;
    u->maintenance = backups != NULL ? backups->maintenance : NULL;
    u->pyramid = backups != NULL ? backups->pyramid : NULL;
    u->capture = backups != NULL ? backups->capture : NULL;
    u->storage = &s->cart.storage;                  /* 0x0045AFE0 */
    u->farms = s->farm_growth.draw;                 /* 0x00488E60 */
    u->mausoleum = &pharaoh_mission_scene_monument_images(s->scene)->mausoleum; /* 0x004E0C80 */
    u->formations = native(s, PHARAOH_SCENE_NATIVE_FORMATIONS,
        50u * (uint32_t)sizeof(PharaohCityUndoFormation)); /* 0x00BCB9C8 */
    u->finished_legions = records == NULL ? NULL : /* 0x006FDCBC */
        (const PharaohConstructionSavedLegion *)(const void *)records->finished.legions;
    u->started_legions = records == NULL ? NULL : /* 0x006FDCE4 */
        (PharaohConstructionSavedLegion *)(void *)records->started.legions;
    u->ferry = &s->ferry;
    /* Treasury and yearly construction cost of player records 0x00EA1870. */
    s->undo_commit.cities = (PharaohConstructionCommitCity *)(void *)s->saved->view.players;
}

const PharaohConstructionCommitContext *pharaoh_windows_simulation_undo_commit(
    const PharaohWindowsSimulation *simulation)
{
    return simulation != NULL && simulation->undo_commit.routing != NULL ? &simulation->undo_commit : NULL;
}

void pharaoh_windows_simulation_bind_player_cells(PharaohWindowsSimulation *s,
    int32_t *construction_tool, const PharaohWindowsUnitSelectionCells *units)
{
    if (s == NULL || units == NULL) return;
    if (construction_tool != NULL) s->outcome.construction_tool = construction_tool;
    if (units->selected_transport == NULL || units->selected_warship == NULL) return;
    s->selected_transport = s->transport_ship.selected_transport = units->selected_transport;
    s->transport_active = s->transport_ship.selected_transport_active = units->transport_active;
    s->selected_warship = s->warship.selected_warship = units->selected_warship;
    s->warship_active = s->warship.selected_warship_active = units->warship_active;
}

void pharaoh_windows_simulation_bind_construction(PharaohWindowsSimulation *s,
    PharaohWindowsSimulationConstruction *out)
{
    *out = (PharaohWindowsSimulationConstruction){
        .placement_cost = (uint32_t *)(uintptr_t)s->lifecycle.placement_cursor,
        .undo_cursor = s->lifecycle.undo_cursor, .undo_ticks = s->lifecycle.undo_ticks,
        .undo_ready = s->lifecycle.undo_ready,
        .undo_tool = (int32_t *)(uintptr_t)s->lifecycle.building_tool,
        .placed_count = &s->g.roads_placed,
        .tile_rows = &s->g.tile_rows, .tile_columns = &s->g.tile_columns,
        .raw_orientation = &s->g.lift_raw_orientation,
        .adjusted_orientation = &s->g.lift_orientation,
        .route_start = (uint32_t *)(void *)&s->g.route_source,
        .route_head = (uint32_t *)(void *)&s->g.route_head,
        .route_tail = (uint32_t *)(void *)&s->g.route_tail,
        .route_calls = native(s, PHARAOH_SCENE_NATIVE_ROUTE_SEARCH_COUNT, 4),
        .route_marks = s->g.deferred_visits,
        .rotation = (uint32_t *)(void *)&s->g.build_rotation,
        .dock_count = s->lifecycle.dock_count, .roads = &s->roads, .displaced = &s->displaced,
        .dock_access = &s->dock_access, .ferry_queues = s->ferry.queues,
        .invasion_search_flag = &s->g.invasion_search_flag,
        .current_event_index = &s->g.current_event_index,
        .scenario_start_year = native(s, PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR, 2),
        .year = (const int32_t *)(const void *)s->day.year,
        .month = (const int32_t *)(const void *)s->day.month,
        .events = native(s, PHARAOH_SCENE_NATIVE_EVENT_MANAGER, 0x48b6),
        .farm_draw = &s->farm_growth.draw};
}

/* Fills every member of the 0x0040A160 context from the live simulation; returns 0 if a member has no owner. */
int32_t pharaoh_windows_simulation_bind_advisors(PharaohWindowsSimulation *simulation,
    PharaohAdvisorInitializeContext *out)
{
    PharaohWindowsSimulation *s = simulation;
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    if (s == NULL || s->saved == NULL || s->tick.current_player == NULL || s->day.month == NULL
            || s->labor.categories == NULL || s->food_update.enabled == NULL) {
        if (s != NULL) {
            char line[96];
            (void)snprintf(line, sizeof line, "LostTomb: advisor initialize base owners %d%d%d%d%d\n",
                s->saved != NULL, s->tick.current_player != NULL, s->day.month != NULL,
                s->labor.categories != NULL, s->food_update.enabled != NULL);
            pharaoh_windows_diagnostic_log(line);
        }
        return 0;
    }
    uint8_t *const manager = native(s, PHARAOH_SCENE_NATIVE_EVENT_MANAGER, 0x48b6);
    PharaohSceneUi *const ui = pharaoh_mission_scene_ui(s->scene);
    s->advisor_taxes = taxes_context(s);
    s->advisor_finance = bailout_finance(s);
    /* 0x004E9500: input EA5DB0; courthouse EA5B98/EA5FBC, dentist EA5B94, health
       EA5BAC; education EA5B80/EA5B84, entertainment EA5B7C/EA5BF8, religion
       EA5BC0/EA5BC4/EA5BC8; outputs EA5C80/EA5C8C/EA5C94/EA5C98/EA5C90. */
    s->advisor_reasons = (PharaohAdvisorReasonState){
        .sentiment_low_mood_cause = PLAYER_FIELD(s, sentiment_low_mood_cause),
        .no_immigration_cause = PLAYER_FIELD(s, no_immigration_cause),
        .health_demand = PLAYER_FIELD(s, health_demand),
        .education_demand = PLAYER_FIELD(s, education_demand),
        .entertainment_demand = PLAYER_FIELD(s, entertainment_demand),
        .religion_demand = PLAYER_FIELD(s, religion_demand),
        .houses_missing_courthouse = PLAYER_FIELD(s, houses_missing_courthouse),
        .houses_missing_any_courthouse = PLAYER_FIELD(s, houses_missing_any_courthouse),
        .houses_missing_dentist = PLAYER_FIELD(s, houses_missing_dentist),
        .houses_missing_health = PLAYER_FIELD(s, houses_missing_health),
        .houses_missing_more_education = PLAYER_FIELD(s, houses_missing_more_education),
        .houses_missing_education = PLAYER_FIELD(s, houses_missing_education),
        .houses_missing_more_entertainment = PLAYER_FIELD(s, houses_missing_more_entertainment),
        .houses_missing_entertainment = PLAYER_FIELD(s, houses_missing_entertainment),
        .houses_missing_religion = PLAYER_FIELD(s, houses_missing_religion),
        .houses_missing_second_religion = PLAYER_FIELD(s, houses_missing_second_religion),
        .houses_missing_third_religion = PLAYER_FIELD(s, houses_missing_third_religion)};
    s->advisor_formations = formation_counts(s, manager);
    s->advisor_monuments = ratings_monuments(s);
    s->advisor_culture = culture_context(s);
    s->advisor_prosperity = prosperity_context(s, &s->advisor_monuments);
    s->advisor_kingdom = kingdom_context(s);
    *out = (PharaohAdvisorInitializeContext){
        .labor = &s->labor, .ferry = &s->ferry, .taxes = &s->advisor_taxes,
        .finance = &s->advisor_finance, .reasons = &s->advisor_reasons, .coverage = ui,
        .food = &s->food_update, .formations = NULL, .walkers = s->saved->view.walkers,
        .current_player = s->tick.current_player,
        .naval_77 = (uint8_t *)(void *)PLAYER_FIELD(s, transport_ships),
        .naval_78 = (uint8_t *)(void *)PLAYER_FIELD(s, military_counts[PHARAOH_PLAYER_COUNT_WARSHIPS]),
        .naval_flagged_78 = (uint8_t *)(void *)PLAYER_FIELD(s, military_counts[PHARAOH_PLAYER_COUNT_WARSHIPS_READY]),
        .culture = &s->advisor_culture, .prosperity = &s->advisor_prosperity,
        .kingdom = &s->advisor_kingdom, .buildings = s->saved->view.buildings,
        .win_house_threshold = (const int32_t *)SCENARIO_CELL(s, house_level),
        .win_house_count = &s->g.win_house_count};
    if (s->advisor_formations.totals[0] != NULL && s->advisor_formations.totals[1] != NULL
            && s->advisor_formations.totals[2] != NULL && s->advisor_formations.totals[3] != NULL && s->advisor_formations.formations != NULL
            && manager != NULL && s->host->figure_models != NULL)
        out->formations = &s->advisor_formations;
    {
        /* Diagnostic: which owner is missing, logged once per distinct mask. */
        static uint32_t reported = 0;
        const uint32_t missing = (ui == NULL ? 1u : 0u) | (s->ferry.buildings == NULL ? 2u : 0u)
            | (labor_reaches_ferry(s) ? 4u : 0u) | (manager == NULL ? 8u : 0u)
            | (out->formations == NULL ? 16u : 0u)
            | (s->advisor_prosperity.scenario_start_year == NULL ? 32u : 0u);
        if (missing != 0 && missing != reported) {
            char line[96];
            reported = missing;
            (void)snprintf(line, sizeof line, "LostTomb: advisor initialize owners missing %08x\n",
                (unsigned)missing);
            pharaoh_windows_diagnostic_log(line);
        }
    }
    /* 0x00459670 reaches ferry landings through the ferry map. */
    return ui != NULL && s->ferry.buildings != NULL && !labor_reaches_ferry(s)
        && manager != NULL && out->formations != NULL
        && s->advisor_prosperity.scenario_start_year != NULL;
}

/* Native 0x004C38F0 for the labor advisor page. */
void pharaoh_windows_simulation_kingdom_explanation(PharaohWindowsSimulation *simulation)
{
    if (simulation != NULL) ratings_kingdom_explanation(simulation);
}

/* The single 0x00775678 cell (lifecycle obelisk state, festival dialog cost step). */
int32_t *pharaoh_windows_simulation_cell_775678(PharaohWindowsSimulation *simulation)
{
    return simulation != NULL ? simulation->lifecycle.obelisk_state : NULL;
}

int32_t pharaoh_windows_simulation_wage_bonus(PharaohWindowsSimulation *simulation)
{
    return simulation != NULL ? ratings_wage_bonus(simulation) : 0;
}

/* Advisor pages: entertainment (0x00528950) runs 0x004E9890 with 0 and the culture
   update 0x004550E0 before drawing. */
void pharaoh_windows_simulation_update_god_mood(PharaohWindowsSimulation *s, int32_t advance)
{
    if (s != NULL) gods_mood_step(s, advance);
}

void pharaoh_windows_simulation_calculate_culture(PharaohWindowsSimulation *s)
{
    if (s != NULL) entertainment_step(s);
}

/* The luxury goods context of 0x004B0A40 for the trade advisor list (0x0055A0E0). */
int32_t pharaoh_windows_simulation_bind_luxury(PharaohWindowsSimulation *s,
    PharaohLuxuryGoodsContext *c)
{
    if (s == NULL || c == NULL || s->saved == NULL || s->tick.current_player == NULL) return 0;
    *c = (PharaohLuxuryGoodsContext){
        .cities = (const PharaohLuxuryTradeCity *)(const void *)s->saved->view.empire_cities,
        .players = (const uint8_t *)(const void *)s->saved->view.players,
        .current_player = (const uint32_t *)(const void *)s->tick.current_player,
        .cultures = pharaoh_empire_culture_table, .city_has_trade_limit = trade_limit,
        .user_data = s};
    return 1;
}

/* 0x00446610 inputs for advisor pages: next invasion 0x0044BB90 and running 0x0044D700.
   Returns 0 while the event manager, calendar or start year cells are unbound. */
int32_t pharaoh_windows_simulation_bind_invasion_tokens(PharaohWindowsSimulation *s,
    PharaohMessageTokenContext *c)
{
    if (s == NULL || c == NULL || native(s, PHARAOH_SCENE_NATIVE_EVENT_MANAGER, 4) == NULL ||
        s->day.year == NULL || s->day.month == NULL ||
        native(s, PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR, 2) == NULL) return 0;
    *c = (PharaohMessageTokenContext){.next_invasion = advisor_next_invasion,
        .event_is_running = advisor_event_running, .user_data = s};
    return 1;
}

/* ---- map-load steps of the custom map load 0x004DE600 ---- */

/* 0x005E4C20 (three rows by 0x00784CB0) and 0x005E4CB0 (six rows by
   0x00784B94 + 0x00784CB0 * 2), 48 bytes each, read from the pinned EXE.
   0x004BB3F0 reads only the walker type (+0), count (+8) and mode (+0x2C). */
static const PharaohHerdSpawnRule herd_wide_rules[3] = {
    {.walker_type = 68, .member_count = 7, .allocation_mode = 9},
    {.walker_type = 70, .member_count = 7, .allocation_mode = 9},
    {.walker_type = 69, .member_count = 7, .allocation_mode = 9}};
static const PharaohHerdSpawnRule herd_short_rules[6] = {
    {.walker_type = 84, .member_count = 3, .allocation_mode = 9},
    {.walker_type = 102, .member_count = 6, .allocation_mode = 9},
    {.walker_type = 82, .member_count = 1, .allocation_mode = 9},
    {.walker_type = 103, .member_count = 4, .allocation_mode = 9},
    {.walker_type = 83, .member_count = 7, .allocation_mode = 9},
    {.walker_type = 104, .member_count = 2, .allocation_mode = 9}};
/* 0x005CD978, the sixteen member offsets around a short-range herd point. */
static const PharaohHerdSpawnOffset herd_short_offsets[16] = {
    {0, 0}, {0, -1}, {1, 0}, {0, 1}, {-1, 0}, {1, -1}, {1, 1}, {-1, 1},
    {-1, -1}, {1, -1}, {1, 1}, {-1, 1}, {-1, -1}, {1, 0}, {-1, 0}, {0, 0}};

static int walker_create_ready(const PharaohWindowsSimulation *s)
{
    return s->names_ok && s->walker_create.walkers != NULL &&
        s->walker_create.ferry_queues != NULL &&
        s->walker_create.group_children != NULL &&
        s->walker_create.formations != NULL &&
        s->walker_create.name_counters != NULL &&
        s->walker_create.random != NULL && s->walker_create.tile_chain != NULL &&
        s->walker_create.created_sequence != NULL &&
        s->walker_create.highest_walker_id != NULL &&
        s->host->game_random_generator.values != NULL &&
        s->host->game_random_generator.pool != NULL &&
        s->host->game_random_generator.pool_index != NULL;
}

/* ---- the army tick 0x004B7790 ---- */

/* Native 0x005DCB1C: regroup spots [13 layouts][4 orientations][20 formations]. */
static const int32_t army_regroup_offsets[13 * 80][2] = {
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, 8}, {3, 8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {8, -3}, {8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, -8}, {3, -8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {-8, -3}, {-8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-6, 0}, {6, 0}, {-6, 2}, {6, 2}, {-2, 4}, {4, 6}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -6}, {0, 6}, {2, -6}, {2, 6}, {4, -2}, {6, 4}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-6, 0}, {6, 0}, {-6, -2}, {6, -2}, {-4, -6}, {4, -6}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -6}, {0, 6}, {-2, -6}, {-2, 6}, {-6, -4}, {-6, 4}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-6, 0}, {6, 0}, {-6, 2}, {6, 2}, {-2, 4}, {4, 6}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -6}, {0, 6}, {2, -6}, {2, 6}, {4, -2}, {6, 4}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-6, 0}, {6, 0}, {-6, -2}, {6, -2}, {-4, -6}, {4, -6}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -6}, {0, 6}, {-2, -6}, {-2, 6}, {-6, -4}, {-6, 4}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-6, 0}, {6, 0}, {-6, 2}, {6, 2}, {-2, 4}, {4, 6}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -6}, {0, 6}, {2, -6}, {2, 6}, {4, -2}, {6, 4}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-6, 0}, {6, 0}, {-6, -2}, {6, -2}, {-4, -6}, {4, -6}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -6}, {0, 6}, {-2, -6}, {-2, 6}, {-6, -4}, {-6, 4}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-6, 0}, {6, 0}, {-6, 2}, {6, 2}, {-2, 4}, {4, 6}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -6}, {0, 6}, {2, -6}, {2, 6}, {4, -2}, {6, 4}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-6, 0}, {6, 0}, {-6, -2}, {6, -2}, {-4, -6}, {4, -6}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -6}, {0, 6}, {-2, -6}, {-2, 6}, {-6, -4}, {-6, 4}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, 8}, {3, 8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {8, -3}, {8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, -8}, {3, -8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {-8, -3}, {-8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, 8}, {3, 8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {8, -3}, {8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, -8}, {3, -8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {-8, -3}, {-8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, 8}, {3, 8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {8, -3}, {8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, -8}, {3, -8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {-8, -3}, {-8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, 8}, {3, 8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {8, -3}, {8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, -8}, {3, -8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {-8, -3}, {-8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, 8}, {3, 8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {8, -3}, {8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, -8}, {3, -8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {-8, -3}, {-8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, 8}, {3, 8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {8, -3}, {8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, -8}, {3, -8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {-8, -3}, {-8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-4, 0}, {4, 0}, {-12, 0}, {12, 0}, {-4, 12}, {4, 12}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -4}, {0, 4}, {0, -12}, {0, 12}, {12, -4}, {12, 4}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-4, 0}, {4, 0}, {-12, 0}, {12, 0}, {-4, -12}, {4, -12}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -4}, {0, 4}, {0, -12}, {0, 12}, {-12, -4}, {-12, 4}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, 8}, {3, 8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {8, -3}, {8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, -8}, {3, -8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {-8, -3}, {-8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
};
/* Native 0x005E4C20..0x005E4DCF: three herd rules by difficulty, then from 0x005E4CB0
   six rules by variant + difficulty * 2, 48 bytes each. */
static const uint32_t army_herd_rules[108] = {
    68, 262144, 7, 0, 4, 8, 5, 0, 0, 0, 0, 9,
    70, 0, 7, 0, 4, 8, 10, 0, 0, 0, 0, 9,
    69, 0, 7, 0, 4, 8, 8, 0, 0, 0, 0, 9,
    84, 262148, 3, 0, 16, 0, 0, 1, 90, 4, 10, 9,
    102, 0, 6, 0, 16, 30, 2, 0, 30, 6, 0, 9,
    82, 262148, 1, 0, 32, 0, 0, 1, 50, 2, 0, 9,
    103, 0, 4, 1, 12, 18, 10, 0, 18, 14, 0, 9,
    83, 33554432, 7, 1, 8, 16, 10, 0, 16, 10, 0, 9,
    104, 0, 2, 0, 20, 20, 7, 0, 20, 6, 0, 9,
};
/* Native 0x005DEB9C: four 100-entry attack priority lists, then the fallback 0x005DEEBC. */
static const int16_t army_attack_targets[500] = {
    71, 72, 70, 191, 193, 190, 102, 103, 100, 101, 105, 194, 224, 104, 196, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    85, 84, 87, 86, 184, 187, 188, 189, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    187, 188, 189, 79, 78, 77, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16,
    15, 14, 13, 12, 11, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    94, 185, 186, 55, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    187, 188, 189, 79, 78, 77, 29, 28, 27, 26, 25, 85, 84, 32, 33, 98, 65, 66, 67, 68,
    69, 87, 86, 184, 30, 31, 47, 46, 53, 51, 24, 23, 22, 21, 20, 206, 114, 177, 178, 179,
    231, 113, 112, 111, 110, 71, 72, 70, 74, 75, 76, 60, 61, 62, 63, 64, 34, 36, 37, 35,
    94, 185, 186, 19, 18, 17, 16, 15, 49, 106, 107, 216, 161, 217, 162, 109, 108, 90, 102, 103,
    104, 101, 100, 194, 105, 224, 55, 81, 180, 92, 14, 13, 12, 11, 10, 0, 0, 0, 0, 0,
};

static void invasion_post_message(void *data, int32_t message, int32_t a, int32_t b,
    int32_t parameters, int32_t force);

static PharaohScenarioPlayerRuntime *army_player(PharaohWindowsSimulation *s)
{
    return &s->saved->view.players[*s->tick.current_player];
}

static void army_build_routing(void *data, int32_t x, int32_t y, int32_t a, int32_t b)
{
    (void)reach_citizen(data, x, y, a, b); /* 0x0051B040 */
}

static void army_route_land(void *data, int32_t x, int32_t y, int32_t a, int32_t b,
    int32_t flags, int32_t max_tiles) /* 0x0051A420 */
{
    (void)pharaoh_map_routing_weighted_distances(&sim(data)->land_routing, x, y, a, b, flags,
        max_tiles);
}

static void army_figures(void *data) /* 0x004B7C80 */
{
    PharaohWindowsSimulation *s = data;
    pharaoh_formation_calculate_figures(&s->soldier_formations);
    for (int32_t i = 0; i < 4; ++i) s->g.army_totals[i] = (int32_t)*s->soldier_formations.totals[i];
}

static void army_strength(void *data) { pharaoh_update_soldier_strength(&sim(data)->army_enemy); }
static int32_t army_max_strength(void *data, int32_t x, int32_t y, int32_t radius)
{
    return pharaoh_get_maximum_soldier_strength(&sim(data)->army_enemy, x, y, radius);
}
static uint8_t army_target_building(void *data, int32_t id)
{
    return pharaoh_set_enemy_target_building(&sim(data)->army_enemy, id);
}
static void army_reset_walkers(void *data, int32_t id)
{
    pharaoh_reset_enemy_walkers(&sim(data)->army_enemy, id);
}
static void army_flee(void *data) { pharaoh_set_enemies_fleeing(&sim(data)->army_enemy); }
static void army_destination(void *data, int32_t id)
{
    pharaoh_formation_set_enemy_destination(&sim(data)->army_legion, id);
}
static int32_t army_move_to(void *data, int32_t id, int32_t x, int32_t y)
{
    return pharaoh_formation_enemy_move_to(&sim(data)->army_legion, id, x, y);
}
static void army_legion_totals(void *data) /* 0x004B77D0 */
{
    PharaohWindowsSimulation *s = data;
    pharaoh_formation_calculate_legion_totals(
        (PharaohFormationTotalsRecord *)(void *)s->army.formations, s->saved->view.walkers,
        native(s, PHARAOH_SCENE_NATIVE_LEGION_COUNT, 4),
        native(s, PHARAOH_SCENE_NATIVE_LAST_LEGION_ID, 4),
        (int32_t *)(void *)&army_player(s)->kind13_formations); /* 0x00EA5F08 */
}
static void army_directions(void *data) /* 0x004B8130 */
{
    PharaohWindowsSimulation *s = data;
    pharaoh_formation_update_directions((PharaohFormationTotalsRecord *)(void *)s->army.formations,
        s->saved->view.walkers);
}
static void army_damage(void *data) /* 0x004B7920 */
{
    pharaoh_legion_decrease_walker_damage(sim(data)->saved->view.walkers);
}
static void army_morale(void *data) /* 0x004B79F0 */
{
    pharaoh_formation_update_monthly_morale_deployed(sim(data)->army_legion.formations);
}
static void army_max_walkers(void *data) /* 0x004B8080, records 1..49 */
{
    pharaoh_legions_set_max_walkers(sim(data)->army_legion.formations + 1);
}
static void army_legion_update(void *data) /* 0x004B8B20, records 1..6 */
{
    PharaohWindowsSimulation *s = data;
    const PharaohScenarioPlayerRuntime *player = army_player(s);
    pharaoh_formation_legion_update(s->army_legion.formations + 1, s->saved->view.walkers,
        s->army.slot_walkers, player->enemy_presence_ticks, /* 0x00EA5EA4 */
        player->rioters, /* 0x00EA5C9C */
        player->attacking_natives, /* 0x00EA5F98 */
        (int32_t)*s->soldier_formations.totals[3]); /* 0x00D0563C */
}

static int army_bind(PharaohWindowsSimulation *s)
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    const PharaohSavedGameGeometry *geometry = pharaoh_mission_scene_geometry(s->scene);
    PharaohRoutingSearchState *search = pharaoh_mission_scene_route_search(s->scene);
    void *formations = native(s, PHARAOH_SCENE_NATIVE_FORMATIONS, 50u * 144u);
    int16_t *slots = native(s, PHARAOH_SCENE_NATIVE_SLOT_WALKERS, 2);
    uint8_t *manager = native(s, PHARAOH_SCENE_NATIVE_EVENT_MANAGER, 4);
    const int16_t *variant = native(s, PHARAOH_SCENE_NATIVE_PREDATOR_KIND, 2);
    uint8_t *strength = pharaoh_mission_scene_soldier_strength(s->scene);
    const uint32_t *current = (const uint32_t *)(const void *)s->tick.current_player;

    if (formations == NULL || slots == NULL || manager == NULL || variant == NULL ||
        strength == NULL || search == NULL || s->soldier_formations.formations == NULL ||
        s->soldier_formations.totals[0] == NULL || s->soldier_formations.totals[1] == NULL ||
        s->soldier_formations.totals[2] == NULL || s->soldier_formations.totals[3] == NULL ||
        s->land_routing.search_count == NULL || !walker_create_ready(s)) return 0;
    s->army_enemy = (PharaohEnemyQueryContext){.walkers = v->walkers,
        .formations = (PharaohEnemyFormation *)formations,
        .buildings = (const PharaohEnemyTargetBuilding *)(const void *)v->buildings,
        .soldier_strength = strength, .walker_grid = v->walker_ids,
        .routing_distance = search->distance, .map_width = &s->g.map_width,
        .map_height = &s->g.map_height, .grid_origin = &geometry->grid_start,
        .map_result_x = result_cell_x(s), .map_result_y = result_cell_y(s),
        .target_distance_x = &s->g.distance_x, .target_distance_y = &s->g.distance_y,
        .current_player = current,
        .enemies_to_leave = &v->players->enemies_to_leave, /* 0x00EA5E40 */
        .message_use_popup = (int32_t *)(void *)&s->g.event_popup,
        .attack_priority = army_attack_targets, .attack_fallback = army_attack_targets + 400,
        .crt_random = s->random, .post_message = invasion_post_message,
        .build_enemy_routing = army_build_routing, .user_data = s};
    s->army_legion = (PharaohLegionNativeContext){.buildings = v->buildings,
        .formations = (PharaohNativeLegionRecord *)formations, .walkers = v->walkers,
        .routing_distance = search->distance, .terrain = v->terrain,
        .walker_grid = v->walker_ids, .map_width = &s->g.map_width,
        .map_height = &s->g.map_height, .grid_origin = &geometry->grid_start,
        .layouts = (const PharaohFormationLayoutSpot *)(const void *)soldier_layouts,
        .move_offsets = s->g.legion_move_offsets, .result_x = &s->g.legion_result_x,
        .result_y = &s->g.legion_result_y, .target_distance_x = &s->g.distance_x,
        .target_distance_y = &s->g.distance_y, .current_player = current,
        .player_meeting_x = &v->players->meeting_point_x, /* 0x00EA5E10 */
        .player_meeting_y = &v->players->meeting_point_y, /* 0x00EA5E14 */
        .calculate_figures = army_figures, .build_routing = army_build_routing,
        .route_land = army_route_land, .user_data = s};
    s->army_operations = (PharaohArmyOperations){army_strength, army_max_strength,
        army_target_building, army_reset_walkers, army_flee, army_destination, army_move_to,
        army_legion_totals, army_figures, army_directions, army_damage, army_morale,
        army_max_walkers, army_legion_update};
    s->army = (PharaohArmyUpdateContext){.formations = (PharaohArmyFormation *)formations,
        .walkers = v->walkers, .slot_walkers = slots,
        .events = (PharaohScenarioEvent *)(void *)(manager + 4),
        .event_count = (const int32_t *)(const void *)manager,
        .invasion_search_flag = &s->g.invasion_search_flag,
        .current_event_index = &s->g.current_event_index,
        .players = (const PharaohArmyPlayer *)(const void *)v->players, .current_player = current,
        .formation_totals = s->g.army_totals, .soldier_strength_ticks = &s->g.soldier_strength_ticks,
        .map_result_x = result_cell_x(s), .map_result_y = result_cell_y(s),
        .move_result_x = &s->g.legion_result_x, .move_result_y = &s->g.legion_result_y,
        .regroup_offsets = army_regroup_offsets, .routing = &s->land_routing,
        .difficulty = SCENARIO_CELL(s, saved_difficulty), .herd_variant = variant,
        .herd_rules = (const PharaohArmyHerdRule *)(const void *)army_herd_rules,
        .variant_rules = (const PharaohArmyHerdRule *)(const void *)(army_herd_rules + 36),
        .spawn_offsets = animal_spots,
        .spawn_offsets_alt = (const int32_t (*)[2])(const void *)herd_short_offsets,
        .buildings = v->buildings, .terrain = v->terrain, .building_grid = v->building_ids,
        .grid_origin = &geometry->grid_start, .terrain_kind = &s->animal_terrain,
        .random = &s->host->game_random_generator, .crt_random = s->random,
        .walker_create = &s->walker_create, .operations = &s->army_operations, .user_data = s};
    return 1;
}

static int32_t herd_allocate(void *data, int32_t type, int32_t mode,
    int32_t orientation, int32_t x, int32_t y)
{
    PharaohWindowsSimulation *const s = data;
    PharaohFormationTotalsRecord *formations =
        native(s, PHARAOH_SCENE_NATIVE_FORMATIONS, 50u * 144u);
    return pharaoh_formation_allocate_group(formations, (uint16_t)type, mode,
        orientation, (uint16_t)x, (uint16_t)y);
}

static uint32_t herd_terrain_allowed(void *data, uint32_t terrain, int8_t mode)
{
    return pharaoh_editor_terrain_kind_result(
        &((PharaohWindowsSimulation *)data)->animal_terrain, terrain, mode);
}

static int32_t herd_create(void *data, uint8_t owner, int32_t type, int32_t x,
    int32_t y, int8_t direction)
{
    return pharaoh_walker_create(&((PharaohWindowsSimulation *)data)->walker_create,
        owner, type, x, y, direction);
}

/* ---- the animal target search 0x004EC990 ----
   Its predicate 0x004EAE20 and fallback 0x004EC7C0 (and that one's action
   setter 0x004EC4A0) take no context, so the searching simulation is kept
   for the length of the search. The range rows 0x005E4CD4 are the predator
   rows 0x005E4CB4 from +0x20. */
static const int32_t animal_actions[4] = {19, 18, 26, 25}; /* 0x005E4E70 */
static const int32_t animal_directions[8] = {-228, -227, 1, 229, 228, 227, -1, -229}; /* 0x005E4E0C */
static const PharaohDirectionPair32 animal_coordinates[8] = { /* 0x005E4E30 */
    {0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}};
static PharaohWindowsSimulation *animal_owner;
static void animal_search_target(void *data, int32_t walker);

static uint8_t animal_is_boat(void *data, int32_t type) /* 0x004EADA0 */
{
    (void)data;
    return WalkerTypeIsBoat(type);
}

static int32_t animal_target_predicate(uint32_t tile, uint32_t self) /* 0x004EAE20 */
{
    PharaohWindowsSimulation *const s = animal_owner;
    const PharaohTileTargetLive c = {.user_data = s, .is_boat = animal_is_boat,
        .walker_grid = s->saved->view.walker_ids,
        .walker_type_stats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figure_models + 4), /* 0x007090CC + 4 */
        .walkers = s->saved->view.walkers};
    return pharaoh_walker_tile_target_live(&c, (int32_t)tile, (int32_t)self);
}

/* 0x004EC4A0 reaches 0x004EC990 again for the other actions; the chooser
   0x004EC7C0 discards the destination it returns. */
static uint32_t animal_other_destination(void *data, int32_t walker)
{
    animal_search_target(data, walker);
    return 0;
}

static void animal_set_action(int32_t walker, int32_t action) /* 0x004EC4A0 */
{
    PharaohWindowsSimulation *const s = animal_owner;
    const PharaohWaterDestinationLive c = {.walkers = s->saved->view.walkers,
        .random = s->host->game_random_generator, .terrain = s->saved->view.terrain,
        .directions = animal_directions, .coordinates = animal_coordinates,
        .search = &s->animal_search, .user = s, .other_destination = animal_other_destination};
    (void)pharaoh_walker_water_destination_live(&c, walker, (uint32_t)action);
}

static void animal_fallback(int32_t walker) /* 0x004EC7C0 */
{
    const PharaohAnimalActionContext c = {.walkers = animal_owner->saved->view.walkers,
        .random = &animal_owner->host->game_random_generator, .actions = animal_actions,
        .set_action = animal_set_action};
    pharaoh_animal_choose_action(&c, walker);
}

static void animal_search_target(void *data, int32_t walker) /* 0x004EC990 */
{
    PharaohWindowsSimulation *const s = data;
    PharaohWindowsSimulation *const previous = animal_owner;
    const PharaohWalkerTargetSearchContext c = {.walkers = s->saved->view.walkers,
        .scenario_index = SCENARIO_CELL(s, predator_variant), .scenario_mode = SCENARIO_CELL(s, saved_difficulty),
        .range_table = (const uint8_t *)(const void *)
            &((const HostAnimalTerrainRow *)(const void *)predator_terrain)->target_distance,
        .search = &s->animal_search, .target_predicate = animal_target_predicate,
        .fallback = animal_fallback};
    if (c.scenario_index == NULL || c.scenario_mode == NULL || s->animal_search.tile_flags == NULL) {
        s->unbound_callbacks |= MISSING_GOD_EFFECT;
        return;
    }
    animal_owner = s;
    pharaoh_walker_search_target(&c, walker);
    animal_owner = previous;
}

/* ---- predators: crocodile 82, hyena 83, hippo 84, asp 102, lion 103, scorpion 104 ---- */

static void predator_apply_action(int32_t walker, int32_t action) /* 0x004ECA70 */
{
    PharaohWindowsSimulation *const s = animal_owner;
    const PharaohRandomDestinationContext c = {.walkers = s->saved->view.walkers,
        .random = s->host->game_random_generator, .terrain = s->saved->view.terrain,
        .search = &s->animal_search};
    (void)pharaoh_walker_random_destination_live(&c, walker, (uint32_t)action);
}

static const int32_t predator_rest_actions[2] = {19, 18}; /* 0x005E4EE0 */

static void predator_choose(void *data, int32_t walker) /* 0x004ECD40 */
{
    PharaohWindowsSimulation *const s = data;
    PharaohWindowsSimulation *const previous = animal_owner;
    const PharaohWalkerRandomActionLive c = {.walkers = s->saved->view.walkers,
        .random = &s->host->game_random_generator, .actions = predator_rest_actions,
        .apply = predator_apply_action};
    animal_owner = s;
    pharaoh_walker_choose_random_action(&c, walker);
    animal_owner = previous;
}

static void predator_hunt(void *data, int32_t walker) /* 0x004EAEC0 */
{
    PharaohWindowsSimulation *const s = data;
    PharaohWindowsSimulation *const previous = animal_owner;
    PharaohHunterTargetContext c = {.walkers = s->saved->view.walkers,
        .difficulty = SCENARIO_CELL(s, predator_variant), .mode = SCENARIO_CELL(s, saved_difficulty),
        .rules = (const PharaohHunterRule *)(const void *)(predator_terrain + 7), /* 0x005E4CD0 */
        .random = s->random, .search = &s->animal_search, .callback = animal_target_predicate,
        .user = s, .time_ms = herd_milliseconds};
    if (c.difficulty == NULL || c.mode == NULL || s->animal_search.tile_flags == NULL) {
        s->unbound_callbacks |= MISSING_GOD_EFFECT;
        return;
    }
    animal_owner = s;
    (void)pharaoh_walker_hunter_target_live(&c, walker);
    animal_owner = previous;
}

static void predator_fallback(void *data, int32_t walker) /* 0x004EC7C0 */
{
    PharaohWindowsSimulation *const previous = animal_owner;
    animal_owner = data;
    animal_fallback(walker);
    animal_owner = previous;
}

static void crocodile_action(void *data)
{
    pharaoh_walker_crocodile_action_live(&((PharaohWindowsSimulation *)data)->predator);
}

static void hyena_action(void *data)
{
    pharaoh_walker_hyena_action_live(&((PharaohWindowsSimulation *)data)->predator);
}

static void hippo_action(void *data)
{
    pharaoh_walker_hippo_action_live(&((PharaohWindowsSimulation *)data)->predator);
}

static void asp_action(void *data)
{
    pharaoh_walker_asp_action_live(&((PharaohWindowsSimulation *)data)->predator);
}

static void lion_action(void *data)
{
    pharaoh_walker_lion_action_live(&((PharaohWindowsSimulation *)data)->predator);
}

static void scorpion_action(void *data)
{
    pharaoh_walker_scorpion_action_live(&((PharaohWindowsSimulation *)data)->predator);
}

static void bind_predators(PharaohWindowsSimulation *s, const int32_t (*groups)[2],
    const uint8_t *formations, const PharaohMapSurfaceContext *surface)
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    s->predator = (PharaohPredatorLive){.user_data = s, .sound = soldier_sound,
        .melee = walker_melee, .corpse_tick = gatherer_wait, .move = gatherer_move,
        .detach_slot = walker_detach_slot, .choose_action = predator_choose,
        .hunt = predator_hunt, .die_sound = herd_die_sound, .find_spot = bird_spot,
        .fallback = predator_fallback, .search_target = animal_search_target,
        .random = s->host->game_random_generator,
        .current_walker = s->walker_cycle.current_walker,
        .current_player = (const uint32_t *)(const void *)s->tick.current_player,
        .players = (uint8_t *)(void *)v->players, .terrain = v->terrain,
        .formations = formations, .orientation = surface->orientation,
        .image_direction = &s->g.walker_direction, .image_groups = groups,
        .spot_offsets = (const int32_t (*)[2])(const void *)herd_short_offsets, /* 0x005CD978 */
        .far_offsets = animal_spots, /* 0x005CDB78 */ .side_show = pharaoh_windows_cheats_side_show(),
        .walker_type_stats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figure_models + 4), /* 0x007090D0 */
        .walkers = v->walkers};
    walker_actions[82] = crocodile_action;
    walker_actions[83] = hyena_action;
    walker_actions[84] = hippo_action;
    walker_actions[102] = asp_action;
    walker_actions[103] = lion_action;
    walker_actions[104] = scorpion_action;
}

static void player_soldier_refresh_tile(void *data, int32_t walker) /* 0x004B53B0 */
{
    pharaoh_walker_refresh_tile_ordinal(&((PharaohWindowsSimulation *)data)->tile_chain, walker);
}

static int32_t player_soldier_nearest_enemy(void *data, int32_t x, int32_t y, int32_t range,
    int32_t walker) /* 0x004999E0 */
{
    return pharaoh_walker_find_nearest_enemy_candidate(
        &((PharaohWindowsSimulation *)data)->naval_navigation, x, y, range, walker);
}

static void player_soldier_fire(void *data, int32_t walker, int32_t x, int32_t y,
    int32_t to_x, int32_t to_y, int32_t kind) /* 0x004B45C0 */
{
    (void)hunter_projectile(data, walker, x, y, to_x, to_y, kind);
}

static void player_soldier_scan(void *data, int32_t walker) /* 0x004B1700 */
{
    pharaoh_walker_scan_neighbor_contacts(&((PharaohWindowsSimulation *)data)->walker_contact,
        walker);
}

static char player_soldier_ferry(void *data, int32_t walker) /* 0x004A35E0 */
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_walker_is_queued_for_ferry(s->saved->view.walkers,
        s->walker_create.ferry_queues, walker) ? 1 : 0;
}

static void player_soldier_action(void *data)
{
    pharaoh_walker_soldier_action_live(&((PharaohWindowsSimulation *)data)->player_soldier);
}

static void bind_player_soldiers(PharaohWindowsSimulation *s, const int32_t (*groups)[2],
    uint8_t *formations, const PharaohMapSurfaceContext *surface,
    const PharaohSavedGameGeometry *geometry, const uint8_t *alternate_images)
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    s->player_soldier = (PharaohSoldierLive){.user_data = s, .ferry_drown = soldier_remove,
        .melee = walker_melee, .corpse_tick = gatherer_wait,
        .refresh_tile = player_soldier_refresh_tile, .move = gatherer_move,
        .detach_slot = walker_detach_slot, .combat_target = ballista_target,
        .nearest_enemy = player_soldier_nearest_enemy,
        .target_direction = soldier_target_direction, .fire = player_soldier_fire,
        .scan_contacts = player_soldier_scan, .queued_for_ferry = player_soldier_ferry,
        .leave_tile = walker_detach_tile,
        .current_walker = s->walker_cycle.current_walker,
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .players = v->players, .terrain = v->terrain,
        .grid_start = (const int32_t *)(const void *)&geometry->grid_start,
        .orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .distance_x = &s->g.distance_x, .distance_y = &s->g.distance_y,
        .alternate_images = (const char *)(const void *)alternate_images, /* 0x00784CBD */
        .image_groups = groups, .turn_offsets = pharaoh_soldier_turn_offsets,
        .formation_spots = pharaoh_soldier_formation_spots,
        .frame_tables = pharaoh_soldier_frame_tables,
        .figure_models = (const PharaohFigureModelRecord *)(const void *)s->host->figure_models,
        .formations = (PharaohArmyFormation *)(void *)formations, .walkers = v->walkers};
    walker_actions[11] = player_soldier_action;
    walker_actions[12] = player_soldier_action;
    walker_actions[13] = player_soldier_action;
}

static int32_t tomb_kind_of(const PharaohWindowsSimulation *s, const void *object)
{
    for (int32_t k = 0; k < 4; ++k) if (object == &s->tomb_jobs[k]) return k;
    return -1;
}

static uint8_t tomb_blocked(void *self, int32_t building) /* vtable +0x24, 0x005477E0 */
{
    PharaohWindowsSimulation *s = self;
    return pharaoh_royal_tomb_worker_active(s->saved->view.buildings, s->saved->view.walkers,
        building);
}

static void tomb_update_image(void *data, void *object, int32_t building) /* 0x005468D0 */
{
    PharaohWindowsSimulation *s = data;
    PharaohWindowsTombImages tomb;
    const int32_t k = tomb_kind_of(s, object);
    if (object == &s->sun_temple_job) { /* sun temple vtable +0x18, 0x00541920 */
        pharaoh_sun_temple_update_map(&s->monument_images->sun_temple, building);
        return;
    }
    if (object == &s->complex_jobs[0] || object == &s->complex_jobs[3]) { /* 0x004017A0 */
        pharaoh_monument_update_image_parts(&s->monument_images->complex[object == &s->complex_jobs[0] ? 0 : 3],
            building);
        return;
    }
    if (object == &s->complex_jobs[1]) { /* lighthouse vtable +0x18, 0x004E69C0 */
        pharaoh_lighthouse_update_map(&s->monument_images->complex[1], building);
        return;
    }
    if (object == &s->complex_jobs[2]) { /* library vtable +0x18, 0x0040DCA0 */
        pharaoh_library_update_map(&s->monument_images->complex[2], building);
        return;
    }
    if (k < 0 || s->tomb_images == NULL || !s->tomb_images(s->tomb_images_data, k, &tomb)) {
        pharaoh_windows_diagnostic_log("LostTomb: royal tomb image update skipped (tomb images unbound)\n");
        return;
    }
    pharaoh_royal_tomb_update_map(&tomb.images, building);
}

static uint8_t tomb_goods_complete(void *data) /* 0x004EA930 */
{
    PharaohWindowsSimulation *s = data;
    const int32_t *delivered = native(s, PHARAOH_SCENE_NATIVE_MONUMENT_DELIVERED, 36u * 4u);
    const int32_t *required = native(s, PHARAOH_SCENE_NATIVE_MONUMENT_REQUIRED, 36u * 4u);
    if (delivered == NULL || required == NULL) return 0;
    return pharaoh_monument_resources_complete(delivered, required);
}

static PharaohBaseMonumentProgress *tomb_progress_context(PharaohWindowsSimulation *s)
{
    PharaohBuildMenuContext *menu = pharaoh_mission_scene_build_menu_live(s->scene);
    return menu != NULL && menu->monuments != NULL ? menu->monuments->royal_tombs : NULL;
}

static int32_t tomb_progress(void *data, void *object, int32_t building, int32_t mode)
{
    PharaohWindowsSimulation *s = data;
    PharaohBaseMonumentProgress *c = tomb_progress_context(s);
    int32_t *out = (int32_t *)(intptr_t)mode; /* the stage owners pass no output */
    if (c == NULL) return 0;
    switch (tomb_kind_of(s, object)) {
    case 0: return pharaoh_small_royal_tomb_progress(c, building, out);   /* 0x00545740 */
    case 1: return pharaoh_medium_royal_tomb_progress(c, building, out);  /* 0x00558BE0 */
    case 2: return pharaoh_large_royal_tomb_progress(c, building, out);   /* 0x00555E80 */
    case 3: return pharaoh_grand_royal_tomb_progress(c, building, out);   /* 0x0054F470 */
    default: return 0;
    }
}

static int32_t tomb_chamber_count(void *data, void *object) /* vtable +0x38 */
{
    switch (tomb_kind_of(data, object)) {
    case 0: return pharaoh_small_royal_tomb_chamber_count();
    case 1: return pharaoh_medium_royal_tomb_chamber_count();
    case 2: return pharaoh_large_royal_tomb_chamber_count();
    case 3: return pharaoh_grand_royal_tomb_chamber_count();
    default: return 0;
    }
}

static int32_t tomb_part_count(void *data, void *object) /* vtable +0x3C */
{
    switch (tomb_kind_of(data, object)) {
    case 0: return pharaoh_small_royal_tomb_part_count();
    case 1: return pharaoh_medium_royal_tomb_part_count();
    case 2: return pharaoh_large_royal_tomb_part_count();
    case 3: return pharaoh_grand_royal_tomb_part_count();
    default: return 0;
    }
}

static int32_t artisan_paint_task(void *data, int32_t x, int32_t y, int32_t walker) /* 0x004BC2E0 */
{
    PharaohWindowsSimulation *s = data;
    (void)x; (void)y;
    return pharaoh_tomb_artisan_find_paint_task(&s->monument_laborer, walker);
}

static int32_t artisan_lamp_task(void *data, int32_t x, int32_t y, int32_t walker) /* 0x004BC3B0 */
{
    PharaohWindowsSimulation *s = data;
    (void)x; (void)y;
    return pharaoh_tomb_artisan_find_lamp_task(&s->monument_laborer, walker);
}

static void artisan_work_tick(void *data, void *object, int32_t building, int32_t walker,
    int32_t phase) /* 0x00547E20 */
{
    pharaoh_royal_tomb_walker_work_tick(&((PharaohWindowsSimulation *)data)->monument_stage,
        object, building, walker, (uint8_t)phase);
}

static void tomb_artisan_action(void *data)
{
    pharaoh_walker_tomb_artisan_action_live(&((PharaohWindowsSimulation *)data)->tomb_artisan);
}

static void bind_tomb_works(PharaohWindowsSimulation *s, const int32_t (*groups)[2],
    const PharaohMapSurfaceContext *surface)
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMonumentWorkEntry *entries = (PharaohMonumentWorkEntry *)(void *)(uintptr_t)
        s->saved->monument_data.royal_tomb; /* 0x005BE508 bindings */
    PharaohCrtRandom *random = pharaoh_mission_scene_random(s->scene); /* 0x00604950 */
    const PharaohRoadAccessMap *access = pharaoh_mission_scene_access_map(s->scene);
    if (random == NULL || access == NULL) return;
    for (int32_t k = 0; k < 4; ++k)
        s->tomb_jobs[k] = (PharaohMonumentJobObject){.self = s, .blocked = tomb_blocked,
            .fetch_flag = &s->tomb_fetch[k], .entries = entries};
    s->monument_laborer = (PharaohMonumentLaborerContext){.buildings = v->buildings,
        .walkers = v->walkers, .tombs = {&s->tomb_jobs[0], &s->tomb_jobs[1],
            &s->tomb_jobs[2], &s->tomb_jobs[3]}, .storage = &s->storage_source};
    s->monument_stage = (PharaohMonumentStageContext){
        .buildings = (PharaohMonumentStageBuilding *)(void *)v->buildings, .walkers = v->walkers,
        .tomb_work_entries = entries, .scripts = pharaoh_monument_animation_scripts,
        .script_count = PHARAOH_MONUMENT_ANIMATION_SCRIPT_COUNT, .random = random,
        .small_tomb_object = &s->tomb_jobs[0], .medium_tomb_object = &s->tomb_jobs[1],
        .large_tomb_object = &s->tomb_jobs[2], .grand_tomb_object = &s->tomb_jobs[3],
        .update_image = tomb_update_image, .victory_goals_reached = tomb_goods_complete,
        .small_tomb_progress = tomb_progress, .medium_tomb_progress = tomb_progress,
        .large_tomb_progress = tomb_progress, .grand_tomb_progress = tomb_progress,
        .object_part_count = tomb_part_count, .object_chamber_count = tomb_chamber_count,
        .user_data = s};
    s->tomb_artisan = (PharaohTombArtisanLive){.user_data = s, .corpse_tick = gatherer_wait,
        .melee = walker_melee, .queued_for_ferry = hunter_ferry,
        .find_paint_task = artisan_paint_task, .find_lamp_task = artisan_lamp_task,
        .remove_route = walker_detach_slot, .road_within = criminal_road_within,
        .roam_ticks = roam_update, .move_ticks = gatherer_move, .work_tick = artisan_work_tick,
        .small_tomb = &s->tomb_jobs[0], .medium_tomb = &s->tomb_jobs[1],
        .large_tomb = &s->tomb_jobs[2],
        .current_walker = s->walker_cycle.current_walker,
        .result_x = access->result_x, .result_y = access->result_y, /* 0x0047FE60 results */
        .building_grid = v->building_ids, .orientation = surface->orientation,
        .image_direction = &s->g.walker_direction,
        .walk_image = &groups[694][0], .death_image = &groups[695][0], /* 0x00F57164, 0x00F5716C */
        .work_image = &groups[697][0], /* 0x00F5717C */
        .corpse_offsets = walker_corpse_offsets,
        .walker_type_stats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figure_models + 4), /* 0x007090D0 */
        .random = s->host->game_random_generator, .buildings = v->buildings,
        .walkers = v->walkers};
    walker_actions[108] = tomb_artisan_action;
}

int pharaoh_windows_simulation_hippo_stomp(PharaohWindowsSimulation *s,
    const uint8_t *window, const int32_t *tile_x, const int32_t *tile_y)
{
    const PharaohSavedGameGeometry *geometry;
    if (s == NULL || !walker_create_ready(s) || s->animal_terrain.mode_allowed == NULL ||
            (geometry = pharaoh_mission_scene_geometry(s->scene)) == NULL)
        return 0;
    const PharaohCheatHippoStompContext c = {.current_window = window,
        .tile_x = tile_x, .tile_y = tile_y, .grid_origin = &geometry->grid_start,
        .terrain = s->saved->view.terrain, .offsets = herd_short_offsets,
        .formations = native(s, PHARAOH_SCENE_NATIVE_FORMATIONS, 50u * 144u),
        .walkers = s->saved->view.walkers, .random = &s->host->game_random_generator,
        .user_data = s, .allocate = herd_allocate, .terrain_allowed = herd_terrain_allowed,
        .create = herd_create, .search_target = animal_search_target};
    if (c.formations == NULL) return 0;
    names_load(s);
    pharaoh_cheat_hippo_stomp(&c);
    names_store(s);
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x00482A90 (set, ORs 0x80) and
   0x00482B50 (clear, ANDs 0x7F); the two differ only in that operation.
   They flag the square around (x, y) in the byte grid 0x00B67D1C and leave
   the scan cells 0x00D3B4E0 (row), 0x00D3B4E4 (column) and 0x00BC9768
   (offset) as the native does. */
static void native_land_flag(PharaohWindowsSimulation *s, int32_t x, int32_t y,
    int32_t size, int32_t radius, int set)
{
    const PharaohSavedGameGeometry *g = pharaoh_mission_scene_geometry(s->scene);
    uint8_t *grid = native(s, PHARAOH_SCENE_NATIVE_EDGE_GRID, 228u * 228u);
    int32_t x0 = x - radius, y0 = y - radius;
    int32_t x1 = x + size + radius - 1, y1 = y + size + radius - 1;
    uint32_t offset;
    if (grid == NULL) return;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= g->width) x1 = g->width - 1;
    if (y1 >= g->height) y1 = g->height - 1;
    offset = (uint32_t)(g->grid_start + y0 * 228 + x0);
    s->g.service_row = (uint32_t)y0;
    s->g.service_cursor = offset;
    if (y0 > y1) return;
    s->g.service_row = (uint32_t)(y1 + 1);
    for (int32_t row = y0; row <= y1; ++row) {
        s->g.service_column = (uint32_t)x0;
        if (x0 <= x1) {
            for (int32_t column = x0; column <= x1; ++column, ++offset)
                grid[offset] = set ? (uint8_t)(grid[offset] | 0x80u) :
                    (uint8_t)(grid[offset] & 0x7fu);
            s->g.service_column = (uint32_t)(x1 + 1);
        }
        offset += (uint32_t)(x0 - x1 + 227);
    }
    s->g.service_cursor = offset;
}

static void native_land_mark(void *data, int32_t x, int32_t y, int32_t size,
    int32_t radius)
{ native_land_flag(data, x, y, size, radius, 1); }

static void native_land_unmark(void *data, int32_t x, int32_t y, int32_t size,
    int32_t radius)
{ native_land_flag(data, x, y, size, radius, 0); }

int32_t pharaoh_windows_simulation_map_load_step(PharaohWindowsSimulation *s,
    uint32_t native_address, const PharaohWindowsSimulationMapLoadCells *cells)
{
    PharaohRandomGeneratorContext *random;
    const PharaohSavedSceneViews *v;
    const PharaohSavedGameGeometry *geometry;
    if (s == NULL || s->saved == NULL || s->scene == NULL) return 0;
    random = &s->host->game_random_generator;
    v = &s->saved->view;
    geometry = pharaoh_mission_scene_geometry(s->scene);
    switch (native_address) {
    case 0x004860D0u:
        if (s->vegetation.land_base == NULL || s->land_routing.search_count == NULL)
            return 0;
        pharaoh_map_vegetation_grow_live(&s->vegetation);
        return 1;
    case 0x004BBC10u: {
        const PharaohFloodWalkerSpawnContext c = {
            .suppressed = (const int32_t *)(const void *)&s->host->editor_flag_605a3c,
            .spawn_x = SCENARIO_CELL(s, fishing_point_x), .spawn_y = SCENARIO_CELL(s, fishing_point_y),
            .pool_index = random->pool_index, .pool = random->pool,
            .iv1 = random->values != NULL ? &random->values->seed_1 : NULL,
            .iv2 = random->values != NULL ? &random->values->seed_2 : NULL,
            .random1_15 = random->values != NULL ? &random->values->random_1_15_bit : NULL,
            .random1_7 = random->values != NULL ? &random->values->random_1_7_bit : NULL,
            .random1_3 = random->values != NULL ? &random->values->random_1_3_bit : NULL,
            .random2_15 = random->values != NULL ? &random->values->random_2_15_bit : NULL,
            .random2_7 = random->values != NULL ? &random->values->random_2_7_bit : NULL,
            .random2_3 = random->values != NULL ? &random->values->random_2_3_bit : NULL,
            .create = &s->walker_create, .crt_random = s->random, .walkers = v->walkers};
        if (!walker_create_ready(s) || c.spawn_x == NULL || c.spawn_y == NULL ||
            s->random == NULL) return 0;
        names_load(s);
        pharaoh_flood_spawn_walkers(&c);
        names_store(s);
        return 1;
    }
    case 0x004BB3F0u: {
        const PharaohHerdInitializeLive c = {
            .difficulty = SCENARIO_CELL(s, saved_difficulty), .variant = SCENARIO_CELL(s, predator_variant),
            .suppress = (const int32_t *)(const void *)&s->host->editor_flag_605a3c,
            .wide_rules = herd_wide_rules, .short_rules = herd_short_rules,
            .short_x = SCENARIO_CELL(s, short_entry_x), .short_y = SCENARIO_CELL(s, short_entry_y),
            .wide_x = SCENARIO_CELL(s, wide_entry_x), .wide_y = SCENARIO_CELL(s, wide_entry_y),
            .short_offsets = herd_short_offsets,
            .wide_offsets = (const PharaohHerdSpawnOffset *)(const void *)animal_spots,
            .terrain = v->terrain, .grid_origin = &geometry->grid_start,
            .formations = native(s, PHARAOH_SCENE_NATIVE_FORMATIONS, 50u * 144u),
            .walkers = v->walkers, .random = random, .user_data = s,
            .allocate = herd_allocate, .terrain_allowed = herd_terrain_allowed,
            .create = herd_create};
        if (!walker_create_ready(s) || c.difficulty == NULL || c.variant == NULL ||
            c.short_x == NULL || c.short_y == NULL || c.wide_x == NULL ||
            c.wide_y == NULL || c.formations == NULL ||
            s->animal_terrain.mode_allowed == NULL) return 0;
        names_load(s);
        pharaoh_herds_initialize_live(&c);
        names_store(s);
        return 1;
    }
    case 0x0046D480u: {
        PharaohNativeSettlementContext c = {
            .buildings = (uint8_t *)(void *)v->buildings,
            .highest_building = s->lifecycle.highest_building_id,
            .terrain = v->terrain, .building_ids = v->building_ids,
            .images = (int32_t *)(void *)v->images,
            .tile_variant = native(s, PHARAOH_SCENE_NATIVE_RANDOM_GRID, 228u * 228u),
            .map_width = &geometry->width, .map_height = &geometry->height,
            .grid_start = &geometry->grid_start, .grid_row_skip = &geometry->grid_border,
            .map_editor_mode = (const int32_t *)(const void *)&s->host->editor_flag_605a3c,
            .hut_image = SCENARIO_CELL(s, hut_image), .meeting_image = SCENARIO_CELL(s, meeting_image),
            .crops_image = SCENARIO_CELL(s, crops_image),
            .native_group = (const int32_t *)(const void *)
                &s->host->sprite_tags[452].image_index, /* 0x00F569D4 */
            .crops_group = (const int32_t *)(const void *)
                &s->host->sprite_tags[325].image_index, /* 0x00F565DC */
            .players = (uint8_t *)(void *)v->players,
            .current_player = (const uint32_t *)(const void *)v->current_player,
            .meeting_count = s->lifecycle.well_count,     /* 0x0078D7F0 */
            .meeting_scan_count = s->lifecycle.well_index, /* 0x0078D7F4 */
            .meeting_ids = native(s, PHARAOH_SCENE_NATIVE_WELL_LIST, 1000u),
            .distance_x = cells != NULL ? (int32_t *)(void *)cells->distance_x : NULL,
            .distance_y = cells != NULL ? (int32_t *)(void *)cells->distance_y : NULL,
            .user = s, .clear_tiles = merge_clear, .allocate = merge_allocate,
            .land_mark = native_land_mark, .land_unmark = native_land_unmark};
        if (c.highest_building == NULL || c.tile_variant == NULL || c.hut_image == NULL ||
            c.meeting_image == NULL || c.crops_image == NULL || c.current_player == NULL ||
            c.meeting_count == NULL || c.meeting_scan_count == NULL ||
            c.meeting_ids == NULL || c.distance_x == NULL || c.distance_y == NULL ||
            s->tiles.surface == NULL || s->allocation.surface == NULL ||
            s->host->sprite_tags == NULL) return 0;
        pharaoh_native_settlements_build(&c);
        return 1;
    }
    default:
        return 0;
    }
}

struct PharaohWalkerCreateContext *pharaoh_windows_simulation_walker_create(
    PharaohWindowsSimulation *s)
{
    return s != NULL && walker_create_ready(s) ? &s->walker_create : NULL;
}

int32_t pharaoh_windows_simulation_editor_clear_building(PharaohWindowsSimulation *s,
    int32_t building, int32_t x, int32_t y)
{
    if (s == NULL || s->tiles.surface == NULL) return 0;
    pharaoh_map_clear_building_tiles(&s->tiles, building, x, y); /* 0x0047C480 */
    return 1;
}

int32_t pharaoh_windows_simulation_editor_delete_building(PharaohWindowsSimulation *s,
    int32_t building)
{
    if (s == NULL || s->saved == NULL || !lifecycle_bound_ok(s)) return 0;
    names_load(s);
    pharaoh_building_delete(&s->lifecycle, building); /* 0x0046AC10 */
    names_store(s);
    return 1;
}

int32_t pharaoh_windows_simulation_editor_animal_terrain(PharaohWindowsSimulation *s,
    uint32_t terrain, int8_t wide, uint32_t *allowed)
{
    if (s == NULL || s->animal_terrain.mode_allowed == NULL || allowed == NULL) return 0;
    *allowed = pharaoh_editor_terrain_kind_result(&s->animal_terrain, terrain, wide); /* 0x004EC410 */
    return 1;
}

const PharaohEditorTerrainKindContext *pharaoh_windows_simulation_editor_terrain_kinds(
    PharaohWindowsSimulation *s)
{
    return s != NULL && s->animal_terrain.mode_allowed != NULL ? &s->animal_terrain : NULL;
}

const PharaohDesirabilityRingContext *pharaoh_windows_simulation_desirability_rings(
    PharaohWindowsSimulation *s)
{
    return s != NULL && s->desirability_rings.rings != NULL ? &s->desirability_rings : NULL;
}

int32_t pharaoh_windows_simulation_set_river_entry(PharaohWindowsSimulation *s,
    int32_t x, int32_t y, int32_t generate)
{
    PharaohFloodEffectsContext c;
    if (s == NULL || s->saved == NULL || s->random == NULL ||
        s->walker_cycle.current_walker == NULL || !walker_create_ready(s) ||
        !lifecycle_bound_ok(s)) return 0;
    c = (PharaohFloodEffectsContext){
        .suppressed = (const int32_t *)(const void *)&s->host->editor_flag_605a3c,
        .current_walker = (const int32_t *)(const void *)s->walker_cycle.current_walker, /* 0x00D056F8 */
        .scenario_flag = SCENARIO_CELL(s, scenario_flag),
        .spawn_x = SCENARIO_CELL(s, fishing_point_x), .spawn_y = SCENARIO_CELL(s, fishing_point_y),
        .random = s->host->game_random_generator, .crt_random = s->random,
        .create = &s->walker_create, .lifecycle = &s->lifecycle,
        .walkers = s->saved->view.walkers};
    if (c.scenario_flag == NULL || c.spawn_x == NULL || c.spawn_y == NULL) return 0;
    names_load(s);
    pharaoh_flood_spawn_effects_live(&c, x, y, generate);
    names_store(s);
    return 1;
}

void pharaoh_windows_simulation_new_game_cells(PharaohWindowsSimulation *s,
    PharaohWindowsSimulationNewGameCells *out)
{
    *out = (PharaohWindowsSimulationNewGameCells){0};
    if (s == NULL) return;
    out->outcome = (uint8_t *)(void *)&s->g.outcome;
    out->population_failure = &s->g.population_failure;
    out->force_win = &s->g.force_win;
    out->highest_walker = &s->g.highest_walker;
    out->invasion_search_flag = &s->g.invasion_search_flag;
    out->current_event_index = &s->g.current_event_index;
    for (uint32_t i = 0; i < 4; ++i) out->tick47[i] = &s->g.tick47[i];
}

/* ---- the invasion launch 0x00446A30 and its tile collapse 0x00469140 ---- */

static void collapse_kill_sentries(void *data, int32_t x, int32_t y) /* 0x004B7510 */
{
    PharaohWindowsSimulation *s = data;
    pharaoh_walker_kill_tower_sentries_at((PharaohWalkerQueryRecord *)(void *)s->saved->view.walkers,
        x, y, (uint32_t *)(void *)&s->g.distance_x, (uint32_t *)(void *)&s->g.distance_y);
}
static void collapse_clear_rect(void *data, int32_t id, int32_t x, int32_t y, int32_t w,
    int32_t h)
{ pharaoh_map_clear_building_rect(&sim(data)->lifecycle, id, x, y, w, h); }
static void collapse_complex_parts(void *data, int32_t id)
{ pharaoh_building_complex_clear_parts(&sim(data)->lifecycle, id); }
static void collapse_undo_venue(void *data, int32_t id, int32_t kind)
{ pharaoh_city_undo_venue_remove(&sim(data)->undo_live, id, kind); }
static void collapse_money_values(void *data) /* 0x004684E0 */
{
    PharaohWindowsSimulation *s = sim(data);
    pharaoh_building_refresh_money_values(s->saved->view.buildings,
        s->lifecycle.highest_building_id, money_value, s);
}
static void collapse_dust(void *data, int32_t x, int32_t y, int32_t size, uint8_t collapse)
{ pharaoh_building_spawn_dust(&sim(data)->lifecycle, x, y, size, collapse); }
static void collapse_linked_parts(void *data, int32_t id, int32_t flag)
{ pharaoh_building_destroy_linked_parts(&sim(data)->lifecycle, id, flag); }

/* 0x00497B90: sentries left on a marked wall tile move to a free tile or
   return to their tower. The scan cells 0x00BC9768 and 0x00D3B4E4/E0 are
   the shared native scratch. */
static void collapse_repair_sentries(void *data)
{
    PharaohWindowsSimulation *s = sim(data);
    const PharaohSavedGameGeometry *g = pharaoh_mission_scene_geometry(s->scene);
    PharaohCityRotationWalkerContext c = {.tile_chain = &s->tile_chain,
        .buildings = s->saved->view.buildings, .slot_walkers = s->ferry.slot_walkers,
        .marked_tiles = pharaoh_mission_scene_routing(s->scene)->walls, /* 0x00EBAB20 */
        .origin = &g->grid_start, .width = &g->width, .height = &g->height,
        .current_walker = (const volatile uint32_t *)(const void *)s->lifecycle.current_walker_id,
        .search_tile = (int32_t *)(void *)&s->g.service_cursor,
        .result_x = (int32_t *)(void *)&s->g.service_column,
        .result_y = (int32_t *)(void *)&s->g.service_row};
    pharaoh_city_rotation_repair_sentries(&c);
}
static void collapse_wall_region(void *data, int32_t x, int32_t y, int32_t size)
{ pharaoh_map_refresh_wall_region(pharaoh_mission_scene_surface(sim(data)->scene), x, y, size); }
static void collapse_channel_region(void *data, int32_t x0, int32_t y0, int32_t x1, int32_t y1,
    int32_t flag)
{
    pharaoh_map_refresh_channel_region(pharaoh_mission_scene_surface(sim(data)->scene),
        x0, y0, x1, y1, (uint32_t)flag);
}
static void collapse_routing_citizen(void *data)
{ pharaoh_map_routing_initialize_citizen(pharaoh_mission_scene_routing(sim(data)->scene)); }
static void collapse_routing_noncitizen(void *data)
{ pharaoh_map_routing_initialize_noncitizen(pharaoh_mission_scene_routing(sim(data)->scene)); }
static void collapse_routing_walls(void *data)
{ pharaoh_map_routing_initialize_walls(pharaoh_mission_scene_routing(sim(data)->scene)); }
static void collapse_sound(void *data, int32_t id)
{
    PharaohWindowsSimulation *s = sim(data);
    pharaoh_sound_effect_request(&s->messages.sound, &s->messages.sound_operations, id);
}

static int collapse_context(PharaohWindowsSimulation *s, PharaohCellCollapseContext *c)
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    const PharaohSavedGameGeometry *g = pharaoh_mission_scene_geometry(s->scene);
    const PharaohMapBuildingUndo *undo = pharaoh_mission_scene_undo(s->scene);
    if (!lifecycle_bound_ok(s) || s->undo_live.load == NULL || !s->messages_bound ||
        undo == NULL || v->heat_grid == NULL || s->ferry.slot_walkers == NULL)
        return 0;
    *c = (PharaohCellCollapseContext){.buildings = (uint8_t *)(void *)v->buildings,
        .highest_building = s->lifecycle.highest_building_id, .building_ids = v->building_ids,
        .terrain = v->terrain, .players = (uint8_t *)(void *)v->players,
        .current_player = s->tick.current_player,
        .difficulty = (const uint32_t *)(const void *)&s->host->settings.difficulty,
        .undo_venue_flag = (int32_t *)(void *)s->undo_live.paved_refresh_pending, /* 0x0077567C */
        .money_popup = (int32_t *)(void *)&s->g.event_popup,
        .heat = (int16_t *)(void *)v->heat_grid, .grid_start = &g->grid_start,
        .routing_dirty = (int32_t *)(void *)undo->available, /* 0x00BC9694 */
        .user = s, .kill_sentries_at = collapse_kill_sentries,
        .clear_building_rect = collapse_clear_rect, .complex_clear_parts = collapse_complex_parts,
        .undo_venue_remove = collapse_undo_venue, .refresh_money_values = collapse_money_values,
        .post_warning = sentiment_post_warning, .spawn_dust = collapse_dust,
        .destroy_linked_parts = collapse_linked_parts, .repair_sentries = collapse_repair_sentries,
        .refresh_wall_region = collapse_wall_region,
        .refresh_channel_region = collapse_channel_region,
        .routing_init_citizen = collapse_routing_citizen,
        .routing_init_noncitizen = collapse_routing_noncitizen,
        .routing_init_walls = collapse_routing_walls, .play_sound = collapse_sound,
        .routing_update_citizen_rect = merge_citizen_rect,
        .routing_update_noncitizen_rect = merge_noncitizen_rect};
    return 1;
}

/* The native read of BYTE +0x36 through the null event record. */
static void invasion_null_event_fault(void *data)
{
    (void)data;
    (void)*(volatile const uint8_t *)(uintptr_t)0x36u;
}

static int32_t invasion_create(void *data, uint8_t owner, int32_t type, int32_t x, int32_t y,
    int32_t direction) /* 0x004B4800 */
{ return herd_create(data, owner, type, x, y, (int8_t)direction); }
static void invasion_free_water(void *data, int32_t *x, int32_t *y) /* 0x004467A0 */
{ (void)pharaoh_map_water_find_free_tile(&sim(data)->flood_search, x, y); }
static void invasion_name(void *data, int32_t walker) /* 0x004B5AF0 */
{
    PharaohWindowsSimulation *s = data;
    pharaoh_walker_name_set((PharaohWalkerQueryRecord *)(void *)s->saved->view.walkers,
        native(s, PHARAOH_SCENE_NATIVE_FORMATIONS, 50u * 144u), &s->name_counters, walker);
}
static void invasion_combat(void *data, int32_t walker) /* 0x00446650 */
{
    PharaohWindowsSimulation *s = data;
    PharaohWalkerCombatInitContext c = {
        .walkers = (PharaohWalkerQueryRecord *)(void *)s->saved->view.walkers,
        .properties = (const PharaohWalkerTypeProperties *)(const void *)s->host->figure_models,
        .players = (uint8_t *)(void *)s->saved->view.players,
        .current_player = s->tick.current_player};
    pharaoh_walker_init_combat(&c, walker);
}
static void invasion_transport(void *data, int32_t walker) /* 0x004620C0 */
{
    PharaohWindowsSimulation *s = data;
    pharaoh_boat_init_transport((PharaohWalkerQueryRecord *)(void *)s->saved->view.walkers,
        walker, (const PharaohWalkerTypeProperties *)(const void *)s->host->figure_models);
}
static void invasion_collapse(void *data, int32_t x, int32_t y, int32_t tile) /* 0x00469140 */
{
    PharaohCellCollapseContext c;
    if (collapse_context(data, &c)) pharaoh_city_cell_collapse(&c, x, y, tile);
}

/* The difficulty table 0x005D19B0, read from the pinned EXE. */
static const int32_t invasion_difficulty_percent[5] = {40, 60, 80, 100, 120};

static int invasion_bind(PharaohWindowsSimulation *s, PharaohInvasionLaunchContext *c,
    PharaohInvasionLaunchOperations *o)
{
    uint8_t *manager = native(s, PHARAOH_SCENE_NATIVE_EVENT_MANAGER, 4u + 150u * 0x7cu);
    uint8_t *formations = native(s, PHARAOH_SCENE_NATIVE_FORMATIONS, 50u * 144u);
    const PharaohFigureModelRecord *models = s->host->figure_models; /* 0x007090CC */
    PharaohCellCollapseContext probe;
    if (manager == NULL || formations == NULL || models == NULL || !walker_create_ready(s) ||
        s->flood_search.water == NULL || s->day.month == NULL || !collapse_context(s, &probe))
        return 0;
    *c = (PharaohInvasionLaunchContext){.events = manager + 4,
        .event_count = (const int32_t *)(const void *)manager,
        .invasion_counter = native(s, PHARAOH_SCENE_NATIVE_INVASION_SEQUENCE, 2),
        .point_x = SCENARIO_CELL(s, invasion_point_x), .point_y = SCENARIO_CELL(s, invasion_point_y),
        .sea_points = SCENARIO_CELL(s, sea_landing_x),
        .entry_x = SCENARIO_CELL(s, quake_x), .entry_y = SCENARIO_CELL(s, quake_y),
        .exit_x = SCENARIO_CELL(s, land_exit_x), .exit_y = SCENARIO_CELL(s, land_exit_y),
        .map_width = SCENARIO_CELL(s, map_width), .map_height = SCENARIO_CELL(s, map_height),
        .map_grid_start = &pharaoh_mission_scene_geometry(s->scene)->grid_start,
        .terrain = s->saved->view.terrain,
        .difficulty = (const int32_t *)(const void *)&s->host->settings.difficulty,
        .difficulty_percent = invasion_difficulty_percent,
        .enemy_percent_a = &models[EnemyInfantryModel].invasion_percentage, .enemy_percent_b = &models[EnemyArcherModel].invasion_percentage,
        .enemy_percent_c = &models[EnemyChariotModel].invasion_percentage, .kingdom_percent_a = &models[KingdomInfantryModel].invasion_percentage,
        .kingdom_percent_b = &models[KingdomArcherModel].invasion_percentage, .kingdom_percent_c = &models[KingdomChariotModel].invasion_percentage,
        .pharaoh_percent = &models[BedouinModel].invasion_percentage,
        .walkers = (uint8_t *)(void *)s->saved->view.walkers,
        .formation_fields = (uint8_t *)(void *)&((PharaohArmyFormation *)(void *)formations)->home_y, /* 0x00BCBA00 */
        .month = s->day.month, .random = s->host->game_random_generator};
    *o = (PharaohInvasionLaunchOperations){.user_data = s, .create_walker = invasion_create,
        .free_water_tile = invasion_free_water, .name_walker = invasion_name,
        .init_combat = invasion_combat, .init_transport = invasion_transport,
        .collapse_cell = invasion_collapse, .allocate_formation = herd_allocate,
        .null_event_fault = invasion_null_event_fault};
    return c->invasion_counter != NULL && c->point_x != NULL && c->point_y != NULL &&
        c->sea_points != NULL && c->entry_x != NULL && c->entry_y != NULL &&
        c->exit_x != NULL && c->exit_y != NULL && c->map_width != NULL &&
        c->map_height != NULL;
}

/* 0x00446A30; 0 when the city cannot host it (the native "no tile"). */
static int32_t invasion_launch(void *data, int32_t kind, int32_t size, int32_t point,
    int32_t target, int32_t event)
{
    PharaohWindowsSimulation *s = data;
    PharaohInvasionLaunchContext c;
    PharaohInvasionLaunchOperations o;
    int32_t tile;
    if (!invasion_bind(s, &c, &o)) {
        s->unbound_callbacks |= MISSING_INVASION;
        return 0;
    }
    names_load(s);
    tile = pharaoh_invasion_launch(&c, &o, kind, size, point, target, event);
    names_store(s);
    {
        char line[96];
        (void)snprintf(line, sizeof line, "LostTomb: invasion kind %d size %d point %d -> tile %d\n",
            (int)kind, (int)size, (int)point, (int)tile);
        pharaoh_windows_diagnostic_log(line);
    }
    return tile;
}

static void invasion_post_message(void *data, int32_t message, int32_t a, int32_t b,
    int32_t parameters, int32_t force) /* 0x004E0CF0 */
{
    pharaoh_city_message_post(&sim(data)->messages.publish, message, (uint32_t)a, (uint32_t)b,
        (const int16_t *)(uintptr_t)(uint32_t)parameters, (uint8_t)force);
}

int pharaoh_windows_simulation_mock_attack(PharaohWindowsSimulation *s, int which)
{
    PharaohInvasionLaunchContext c;
    PharaohInvasionLaunchOperations o;
    if (s == NULL || s->saved == NULL || !s->messages_bound || !invasion_bind(s, &c, &o))
        return 0;
    const PharaohCheatMockAttackOperations m = {.user_data = s, .launch = invasion_launch,
        .post_message = invasion_post_message,
        .enemy_type = SCENARIO_CELL(s, enemy_kind), .invasion_counter = c.invasion_counter,
        .message_urgent = (int32_t *)(void *)&s->g.event_popup};
    if (m.enemy_type == NULL) return 0;
    if (which == 2) pharaoh_cheat_mock_attack_2(&m);
    else pharaoh_cheat_mock_attack_1(&m);
    return 1;
}

/* ---- the scenario invasion event 0x00451540 ---- */

_Static_assert(offsetof(PharaohEditorEventList, events) == 4,
    "the event list starts with the native manager 0x00785D70");

static uint8_t *invasion_manager(PharaohWindowsSimulation *s)
{ return native(s, PHARAOH_SCENE_NATIVE_EVENT_MANAGER, 4u + 150u * 0x7cu); }

static PharaohEventCalendarView invasion_calendar(PharaohWindowsSimulation *s)
{
    return (PharaohEventCalendarView){
        .scenario_start_year = native(s, PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR, 2),
        .current_year = s->day.year, .current_month = s->day.month};
}

static PharaohEventQueryContext invasion_query(PharaohWindowsSimulation *s)
{
    const uint8_t *manager = invasion_manager(s);
    int32_t count;
    memcpy(&count, manager, sizeof count);
    return (PharaohEventQueryContext){
        .events = (const PharaohScenarioEvent *)(const void *)(manager + 4),
        .event_count = (size_t)count, .reason_phrases = &s->host->event_reason_table};
}

/* ---- ships: enemy transport 92 (0x004ADF60), enemy warship 93 (0x004AEE10),
   Egyptian warship 100 (0x004AF970), Egyptian transport 101 (0x004AFC40) ---- */

/* 0x005DC24C, [target facing][ship direction], read from the pinned EXE. */
static const uint8_t naval_ram_divisors[64] = {
    5, 3, 1, 2, 4, 2, 1, 3, 3, 5, 3, 1, 2, 4, 2, 1, 1, 3, 5, 3, 1, 2, 4, 2,
    2, 1, 3, 5, 3, 1, 2, 4, 4, 2, 1, 3, 5, 3, 1, 2, 2, 4, 2, 1, 3, 5, 3, 1,
    1, 2, 4, 2, 1, 3, 4, 3, 3, 1, 2, 4, 3, 1, 3, 5};

/* Three native callees take no user argument; one simulation owns them. */
static PharaohWindowsSimulation *naval_owner;

static void naval_refresh(PharaohWindowsSimulation *s)
{
    walker_sound_refresh(s);
    /* The water line 0x0040C180 shares the route search scalars. */
    (void)pharaoh_windows_simulation_bind_legion_orders(s, &s->naval_orders);
    s->naval_query = invasion_query(s);
    s->naval_calendar = invasion_calendar(s);
    naval_owner = s;
}

static void naval_warning(void *data, int32_t event, int32_t grid) /* 0x004463C0 */
{
    PharaohWindowsSimulation *s = sim(data);
    if (!s->messages_bound) {
        s->unbound_callbacks |= MISSING_WALKER;
        return;
    }
    pharaoh_invasion_warning_post(&s->naval_warning, event, (uint32_t)grid);
}

static int32_t naval_adjust(void *data, int32_t value, int32_t percent) /* 0x004CDE40 */
{
    (void)data;
    return pharaoh_adjust_by_percentage(value, percent);
}

static int32_t naval_percent(void *data, int32_t value, int32_t total) /* 0x004CDE60 */
{
    (void)data;
    return pharaoh_scale_value_to_percent(value, total).value;
}

static int32_t naval_create(void *data, int32_t owner, int32_t type, int32_t x, int32_t y,
    int32_t direction) /* 0x004B4800 */
{
    return create_walker(data, (uint8_t)owner, type, x, y, (int8_t)direction);
}

static void naval_move_ship(void *data, int32_t walker, int32_t cautious) /* 0x004A5680 */
{
    pharaoh_walker_update_boat_speed(&sim(data)->naval_navigation, walker, cautious);
}

static int32_t naval_warship_ram_target(void *data, int32_t walker) /* 0x004A5A80 */
{
    PharaohWindowsSimulation *s = sim(data);
    return pharaoh_warship_find_ram_target(s->saved->view.walkers, s->saved->view.walker_ids,
        pharaoh_mission_scene_geometry(s->scene)->grid_start, walker);
}

static int32_t naval_enemy_ram_target(void *data, int32_t walker) /* 0x004A5C10 */
{
    return pharaoh_enemy_ship_find_ram_target(&sim(data)->enemy_ship, walker);
}

static void naval_ram_sound(void *data, int32_t divisor) /* 0x004A5880 */
{
    pharaoh_enemy_ship_play_ram_sound(&sim(data)->enemy_ship, divisor);
}

static void naval_dust(void *data, int32_t x, int32_t y, int32_t size, int32_t collapse)
{
    collapse_dust(data, x, y, size, (uint8_t)collapse); /* 0x0048C0E0 */
}

static uint8_t naval_docked(void *data, int32_t walker) /* 0x004A4300 */
{
    PharaohWindowsSimulation *s = sim(data);
    return pharaoh_ship_is_docked(s->saved->view.walkers, s->saved->view.buildings, walker)
        ? 1u : 0u;
}

static int32_t naval_find_enemy(void *data, int32_t walker, int32_t range) /* 0x004BCAE0 */
{
    PharaohWindowsSimulation *s = sim(data);
    return pharaoh_warship_find_enemy(s->saved->view.walkers, s->walker_contact.properties,
        walker, range, result_cell_x(s), result_cell_y(s), &s->g.ranged_limit,
        &s->g.distance_x, &s->g.distance_y);
}

static void naval_projectile(void *data, int32_t walker, int32_t x, int32_t y, int32_t to_x,
    int32_t to_y, int32_t kind) /* 0x004B45C0 */
{
    (void)hunter_projectile(data, walker, x, y, to_x, to_y, kind);
}

static int32_t naval_closest(void *data, int32_t walker, int32_t size, int32_t any) /* 0x004A5560 */
{
    return pharaoh_ship_find_closest(&sim(data)->enemy_ship, walker, size, any);
}

static uint8_t naval_direction(void *data, int32_t x, int32_t y, int32_t to_x, int32_t to_y)
{
    (void)data;
    return pharaoh_map_general_direction(x, y, to_x, to_y); /* 0x0051CBA0 */
}

static void naval_escape(void *data, int32_t *x, int32_t *y, int32_t dx0, int32_t dy0,
    int32_t dx1, int32_t dy1, int32_t dx2, int32_t dy2, int32_t walker) /* 0x004A4850 */
{
    pharaoh_enemy_ship_pick_escape_point(&sim(data)->enemy_ship, x, y, dx0, dy0, dx1, dy1, dx2,
        dy2, walker);
}

static uint8_t naval_landing(void *data, int32_t *x, int32_t *y) /* 0x004AEAB0 */
{
    return pharaoh_enemy_ship_landing_water_tile(&sim(data)->enemy_ship, x, y);
}

static void naval_reroute(void *data) /* 0x004AECE0 */
{
    pharaoh_enemy_ship_reroute_tick(&sim(data)->enemy_ship);
}

static void naval_sink(void *data, int32_t walker) /* 0x004AD340 */
{
    pharaoh_enemy_ship_sink(sim(data)->saved->view.walkers, walker);
}

static int32_t naval_water_line(void *data, int32_t x, int32_t y, int32_t to_x, int32_t to_y,
    int32_t *out_x, int32_t *out_y) /* 0x0040C180 */
{
    return pharaoh_legion_water_farthest_on_line(&sim(data)->naval_orders.line, x, y, to_x, to_y,
        out_x, out_y);
}

static void naval_ship_move(void *data, int32_t walker, int32_t mode) /* 0x004A5680 */
{
    naval_move_ship(data, walker, mode);
}

static void naval_transport_wait(void *data, int32_t walker, int32_t *moving) /* 0x004AD350 */
{
    PharaohWindowsSimulation *s = sim(data);
    const int16_t *exit = s->naval.river_exit;
    pharaoh_enemy_transport_wait(s->saved->view.walkers, s->ferry.slot_walkers, walker, moving,
        exit[0], exit[1], naval_water_line, s);
}

static void naval_transport_move(void *data, int32_t walker, int32_t *moving) /* 0x004AD450 */
{
    pharaoh_transport_enemy_move(&sim(data)->naval_transport, walker, moving);
}

static void naval_warship_wait(void *data, int32_t walker, int32_t *moving) /* 0x004AE1F0 */
{
    PharaohWindowsSimulation *s = sim(data);
    const int16_t *entry = s->naval.river_entry;
    (void)moving;
    pharaoh_enemy_warship_wait(s->saved->view.walkers, s->ferry.slot_walkers, walker, entry[0],
        entry[1]);
}

static void naval_warship_move(void *data, int32_t walker, int32_t *moving) /* 0x004AE270 */
{
    PharaohWindowsSimulation *s = sim(data);
    pharaoh_enemy_warship_move(s->saved->view.walkers, s->ferry.slot_walkers, walker, moving,
        naval_ship_move, s);
}

static void naval_warship_attack(void *data, int32_t walker, int32_t *moving) /* 0x004AE650 */
{
    pharaoh_enemy_warship_attack_live(&sim(data)->naval_attack, walker, moving);
}

static void naval_warship_leave(void *data, int32_t walker, int32_t *moving) /* 0x004AEC80 */
{
    PharaohWindowsSimulation *s = sim(data);
    pharaoh_enemy_warship_leave(s->saved->view.walkers, s->ferry.slot_walkers, walker,
        *s->walker_cycle.current_walker, moving, naval_ship_move, s);
}

static void naval_warship_shoot(void *data, int32_t walker) /* 0x004AED10 */
{
    pharaoh_walker_ranged_attack_live(&sim(data)->naval_ranged, walker);
}

static int32_t naval_target_at(void *data, int32_t grid, int32_t walker) /* 0x004A5A20 */
{
    PharaohWindowsSimulation *s = sim(data);
    return pharaoh_warship_find_target_at(s->saved->view.walkers, s->saved->view.walker_ids,
        grid, walker);
}

static void naval_sound(void *data, int32_t sound) /* 0x0053B090 */
{
    collapse_sound(data, sound);
}

static int32_t naval_combat_target(int32_t walker, int32_t distance) /* 0x004BCF40 */
{
    return pharaoh_walker_combat_target_from_walker(&naval_owner->naval_scan, walker, distance);
}

static int32_t naval_water_route(int32_t slot, int32_t x, int32_t y, int32_t to_x, int32_t to_y,
    int32_t mode) /* 0x0051DC10 */
{
    return path_water(naval_owner, slot, x, y, to_x, to_y, mode);
}

static void naval_ram(int32_t walker, int32_t *moving) /* 0x004AE2C0 */
{
    pharaoh_enemy_warship_ram(&naval_owner->naval, walker, moving);
}

#define NAVAL_ACTION(name, function) \
    static void name(void *data) { naval_refresh(sim(data)); function(&sim(data)->naval); }
NAVAL_ACTION(enemy_transport_action, pharaoh_enemy_transport_action)
NAVAL_ACTION(enemy_warship_action, pharaoh_enemy_warship_action)
NAVAL_ACTION(egyptian_warship_action, pharaoh_egyptian_warship_action)
NAVAL_ACTION(egyptian_transport_action, pharaoh_egyptian_transport_action)
#undef NAVAL_ACTION

static void bind_naval(PharaohWindowsSimulation *s, const int32_t (*groups)[2])
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    const PharaohSavedGameGeometry *geometry = pharaoh_mission_scene_geometry(s->scene);
    PharaohSceneRouting *routing = pharaoh_mission_scene_routing(s->scene);
    void *formations = native(s, PHARAOH_SCENE_NATIVE_FORMATIONS, 50u * 144u);
    const int16_t *entry = SCENARIO_CELL(s, river_entry_x), *exit = SCENARIO_CELL(s, river_exit_x);
    const int32_t *landing_x = SCENARIO_CELL(s, sea_landing_x), *landing_y = SCENARIO_CELL(s, sea_landing_y);
    int16_t *sequence = native(s, PHARAOH_SCENE_NATIVE_INVASION_SEQUENCE, 2);
    PharaohNavalWalker *ships = (PharaohNavalWalker *)(void *)v->walkers;
    if (formations == NULL || entry == NULL || exit == NULL || landing_x == NULL ||
        landing_y == NULL || sequence == NULL) return;
    s->naval_warning = (PharaohInvasionWarningContext){.query = &s->naval_query,
        .cities = (const PharaohEmpireCityRecord *)(const void *)v->empire_cities,
        .calendar = &s->naval_calendar, .warning_argument = sequence,
        .event_popup = &s->g.event_popup, .messages = &s->messages.publish};
    s->enemy_ship = (PharaohEnemyShipContext){.walkers = ships, .walker_grid = v->walker_ids,
        .grid_origin = &geometry->grid_start, .current_walker_id = s->walker_cycle.current_walker,
        .landing_x = landing_x, .landing_y = landing_y, .warship_find_target_at = naval_target_at,
        .water_farthest_on_line = naval_water_line, .water_find_free_tile = invasion_free_water,
        .play_sound = naval_sound, .remove_route = walker_detach_slot, .user_data = s};
    s->naval_transport = (PharaohTransportContext){.walkers = ships,
        .formations = (PharaohTransportFormation *)formations,
        .properties = s->walker_contact.properties, .grid_origin = &geometry->grid_start,
        .move_ticks = gatherer_move, .remove_route = walker_detach_slot, .user_data = s};
    s->naval_navigation = (PharaohWalkerNavigationLive2){.walkers = v->walkers,
        .buildings = v->buildings, .marks = (const uint8_t *)(const void *)routing->walls,
        .origin = &geometry->grid_start, .width = &s->g.map_width, .height = &s->g.map_height,
        .result_tile = (int32_t *)(void *)&s->g.service_cursor,
        .result_x = result_cell_x(s), .result_y = result_cell_y(s),
        .formation_targets = (const uint8_t *)(const void *)
            &((const PharaohArmyFormation *)(const void *)formations)->target_formation_id, /* 0x00BCBA54 */
        .best_distance = &s->g.ranged_limit, .distance_x = &s->g.distance_x,
        .distance_y = &s->g.distance_y,
        .models = (const PharaohFigureModelRecord *)(const void *)s->host->figure_models,
        .user_data = s, .move = gatherer_move};
    /* The wall sentry roams through the navigation context bound here. */
    if (s->wall_sentry.walkers != NULL && s->wall_target.enabled != NULL)
        walker_actions[42] = wall_sentry_action;
    s->naval_scan = (PharaohCombatTargetScanContext){.walkers = v->walkers,
        .formations = (const PharaohNativeLegionRecord *)formations,
        .properties = s->walker_contact.properties,
        .current_walker_id = s->walker_cycle.current_walker, .best_distance = &s->g.ranged_limit,
        .distance_x = &s->g.distance_x, .distance_y = &s->g.distance_y,
        .result_y = result_cell_y(s), .result_x = result_cell_x(s),
        .projectile = &s->projectile_path};
    s->naval_attack = (PharaohEnemyWarshipAttackLive){.walkers = v->walkers,
        .properties = s->walker_contact.properties, .random = s->random,
        .projectiles = &s->projectiles, .water = s->water_routing.routing_tiles,
        .map_base = &geometry->grid_start, .month = (const int32_t *)(const void *)s->day.month,
        .distance_dx = &s->g.distance_x, .distance_dy = &s->g.distance_y,
        .route_owners = s->ferry.slot_walkers, .find_target = naval_combat_target,
        .water_route = naval_water_route, .ram_live = naval_ram};
    s->naval_ranged = (PharaohRangedAttackLive){.walkers = v->walkers,
        .properties = s->walker_contact.properties, .target_x = result_cell_x(s),
        .target_y = result_cell_y(s), .projectiles = &s->projectiles,
        .find_target = naval_combat_target, .divide_fault = animal_divide_fault};
    s->naval = (PharaohNavalContext){.walkers = ships,
        .formations = (PharaohNavalFormation *)formations,
        .properties = s->walker_contact.properties,
        .current_walker_id = s->walker_cycle.current_walker,
        .current_player = (const uint32_t *)(const void *)s->tick.current_player,
        .enemy_ship_ticks = &v->players->enemy_presence_ticks,
        .game_month = (const int32_t *)(const void *)s->day.month,
        .random_value = (const int32_t *)(const void *)
            &s->host->game_random_generator.values->random_1_7_bit,
        .crt_random = s->random, .invasion_sequence = sequence, .river_entry = entry,
        .river_exit = exit, .terrain = v->terrain, .grid_origin = &geometry->grid_start,
        .view_orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .ram_divisors = naval_ram_divisors, .target_distance_x = &s->g.distance_x,
        .target_distance_y = &s->g.distance_y, .sinking_image = &groups[588][0],
        .enemy_transport_moving_image = &groups[260][0],
        .enemy_transport_corpse_image = &groups[261][0],
        .enemy_transport_idle_image = &groups[262][0],
        .enemy_warship_moving_image = &groups[263][0],
        .enemy_warship_corpse_image = &groups[264][0],
        .enemy_warship_idle_image = &groups[265][0],
        .egyptian_warship_moving_image = &groups[642][0],
        .egyptian_warship_corpse_image = &groups[643][0],
        .egyptian_warship_idle_image = &groups[644][0],
        .egyptian_transport_moving_image = &groups[646][0],
        .egyptian_transport_corpse_image = &groups[647][0],
        .egyptian_transport_idle_image = &groups[648][0],
        .move_ticks = gatherer_move, .remove_route = walker_detach_slot,
        .nearest_free_land = walker_nearest, .collapse_cell = invasion_collapse,
        .invasion_warning = naval_warning, .adjust_by_percentage = naval_adjust,
        .percent_of = naval_percent, .allocate_formation = herd_allocate,
        .create_walker = naval_create, .name_walker = invasion_name,
        .move_ship = naval_move_ship, .warship_find_ram_target = naval_warship_ram_target,
        .enemy_find_ram_target = naval_enemy_ram_target, .play_ram_sound = naval_ram_sound,
        .spawn_dust = naval_dust, .ship_is_docked = naval_docked, .find_enemy = naval_find_enemy,
        .create_projectile = naval_projectile, .find_closest_ship = naval_closest,
        .general_direction = naval_direction, .pick_escape = naval_escape,
        .landing_water_tile = naval_landing, .reroute_tick = naval_reroute, .sink = naval_sink,
        .transport_wait = naval_transport_wait, .transport_move = naval_transport_move,
        .warship_wait = naval_warship_wait, .warship_move = naval_warship_move,
        .warship_attack = naval_warship_attack, .warship_leave = naval_warship_leave,
        .warship_shoot = naval_warship_shoot, .user_data = s};
    naval_owner = s;
    walker_actions[92] = enemy_transport_action;
    walker_actions[93] = enemy_warship_action;
    walker_actions[100] = egyptian_warship_action;
    walker_actions[101] = egyptian_transport_action;
}

/* ---- protestor 22 (0x00492580), showman retire 97 (0x004AF4C0), plague
   citizen 98 (0x004AF4E0), frog 106 (0x004AFEB0), mummy 109 (0x004B0EC0) ---- */

static void misc_patrol(void *data, int32_t walker) /* 0x004B1DF0 */
{
    pharaoh_walker_patrol_set_target(&sim(data)->patrol, walker);
}

static void misc_cross_country(void *data, int32_t walker, int32_t x, int32_t y, int32_t to_x,
    int32_t to_y, int32_t mode) /* 0x004B4220 */
{
    pharaoh_walker_cross_country_setup(&sim(data)->saved->view.walkers[walker], x, y, to_x, to_y,
        mode);
}

static void misc_displaced(void *data, int32_t player, int32_t x, int32_t y, int32_t people)
{
    pharaoh_city_spawn_displaced_population(&sim(data)->displaced, player, x, y, people);
}

static void misc_debug(void *data, const char *text) /* OutputDebugStringA */
{
    (void)data;
    pharaoh_windows_diagnostic_log(text);
}

static void protestor_action(void *data)
{
    PharaohWindowsSimulation *s = sim(data);
    pharaoh_protestor_action(s->saved->view.walkers, *s->walker_cycle.current_walker,
        walker_corpse_offsets, s->misc_groups[72][0], s->misc_groups[71][0]);
}

#define MISC_ACTION(name, function, context) \
    static void name(void *data) { walker_sound_refresh(sim(data)); function(&sim(data)->context); }
MISC_ACTION(mummy_action, pharaoh_walker_mummy_action_live, mummy)
MISC_ACTION(plague_citizen_action, pharaoh_walker_plague_citizen_action_live, plague_citizen)
MISC_ACTION(showman_retire_action, pharaoh_walker_showman_retire_live, showman_retire)
MISC_ACTION(frog_action, pharaoh_walker_frog_action_live, frog)
#undef MISC_ACTION

/* ---- ferry 76 (0x004A3B70) ---- */

static int32_t ferry_passengers(void *data, int32_t walker) /* 0x004A34B0 */
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_walker_formation_positive_count(s->saved->view.walkers, walker, s->ferry_rows);
}

static int32_t ferry_queue_size(void *data, const PharaohFerryQueueRecord *queue) /* 0x004F6630 */
{
    (void)data;
    return pharaoh_ring_queue_size(&queue->queue);
}

static void ferry_board(void *data, int32_t ferry, int32_t building, int32_t count) /* 0x004A36E0 */
{
    pharaoh_ferry_board_passengers(&((PharaohWindowsSimulation *)data)->ferry_boarding, ferry,
        building, count);
}

static void ferry_water_next_to(void *data, int32_t x, int32_t y, int32_t size) /* 0x004806C0 */
{
    (void)pharaoh_map_water_tile_next_to(&((PharaohWindowsSimulation *)data)->ferry_shore, x, y,
        (uint32_t)size);
}

static void ferry_unload(void *data, int32_t walker, int32_t building) /* 0x004A38A0 */
{
    pharaoh_transport_unload_live(&((PharaohWindowsSimulation *)data)->ferry_unload, walker,
        building);
}

static void ferry_wait_schedule(void *data, int32_t walker, int32_t interval) /* 0x004A3B00 */
{
    (void)pharaoh_walker_wait_schedule_live(&((PharaohWindowsSimulation *)data)->walker_speed,
        walker, interval);
}

/* 0x0047A1C0 reads only the column argument; the row is unused. */
static int32_t ferry_swept(void *data, int32_t x, int32_t y)
{
    const PharaohMapSurfaceContext *surface =
        pharaoh_mission_scene_surface(((PharaohWindowsSimulation *)data)->scene);
    (void)y;
    return pharaoh_map_sweep_has_passed(*surface->sweep_countdown, *surface->sweep_start, x);
}

static int32_t fishing_wharf(void *data, int32_t walker) /* 0x00480B80 */
{
    return pharaoh_water_find_available_building(&((PharaohWindowsSimulation *)data)->fishing_water,
        walker);
}

static int32_t fishing_point(void *data, int32_t walker) /* 0x00480C60 */
{
    return pharaoh_water_find_nearest_waypoint(&((PharaohWindowsSimulation *)data)->fishing_water,
        walker);
}

static int32_t fishing_blocked(void *data, int32_t walker) /* 0x00480D60 */
{
    return pharaoh_water_space_blocked(&((PharaohWindowsSimulation *)data)->fishing_water, walker);
}

static void fishing_boat_action(void *data)
{
    pharaoh_walker_fishing_boat_action_live(&((PharaohWindowsSimulation *)data)->fishing_boat);
}

static void ferry_action(void *data)
{
    pharaoh_walker_ferry_action_live(&((PharaohWindowsSimulation *)data)->ferry_walker);
}

/* ---- trade ship 20 (0x00491A90) ---- */

#define SHIP(data) ((PharaohWindowsSimulation *)(data))

static int32_t ship_claim(void *data, int32_t walker) /* 0x004808A0 */
{
    return pharaoh_dock_claim_position(&SHIP(data)->ship_water, walker);
}

static int32_t ship_waiting_position(void *data, int32_t walker) /* 0x004809B0 */
{
    return pharaoh_dock_find_waiting_position(&SHIP(data)->ship_water, walker);
}

static int32_t ship_dock_index(void *data, int32_t building) /* 0x00480860 */
{
    const PharaohWaterTargetContext *w = &SHIP(data)->ship_water;
    return pharaoh_dock_registry_index(*w->dock_count,
        (const int16_t *)(uintptr_t)w->players[*w->current_player].dock_ids, building);
}

static uint32_t ship_assignment_invalid(void *data, int32_t walker) /* 0x00495AF0 */
{
    const PharaohSavedSceneViews *v = &SHIP(data)->saved->view;
    return pharaoh_trade_ship_assignment_invalid(v->walkers, v->buildings, walker);
}

static int32_t ship_can_leave(void *data, int32_t walker) /* 0x00495A40 */
{
    const PharaohSavedSceneViews *v = &SHIP(data)->saved->view;
    return pharaoh_trade_ship_can_leave_dock(v->walkers, v->buildings, walker);
}

static void trade_ship_action(void *data)
{
    pharaoh_walker_trade_ship_action_live(&SHIP(data)->trade_ship);
}
#undef SHIP

static void bind_trade_ship(PharaohWindowsSimulation *s, const int32_t (*groups)[2])
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    const PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    const PharaohCityBuildingCounts *counts = pharaoh_mission_scene_counts(s->scene);
    if (counts == NULL || s->fishing_water.walkers == NULL) return;
    s->ship_water = s->fishing_water;
    s->ship_water.current_player = s->tick.current_player;
    s->ship_water.dock_count = (const int32_t *)(const void *)&counts->total[75];                      /* 0x00705C1C */
    s->ship_water.players = (const PharaohNativeDockPlayer *)(const void *)
        v->players->dock_building_ids;                                    /* 0x00EA5CD0 */
    s->trade_ship = (PharaohTradeShipLive){.user_data = s, .melee = walker_melee,
        .corpse_tick = gatherer_wait, .move = gatherer_move, .detach_slot = walker_detach_slot,
        .water_next_to = ferry_water_next_to, .claim_dock = ship_claim,
        .waiting_position = ship_waiting_position, .dock_index = ship_dock_index,
        .assignment_invalid = ship_assignment_invalid, .can_leave_dock = ship_can_leave,
        .post_message = bailout_post, .sweep_passed = ferry_swept,
        .current_walker = s->walker_cycle.current_walker,
        .result_x = surface->area_x, .result_y = surface->area_y, .walker_heads = v->walker_ids,
        .river_exit_x = SCENARIO_CELL(s, river_exit_x), .river_exit_y = SCENARIO_CELL(s, river_exit_y),
        .event_popup = &s->g.event_popup, .blocked_messages = &s->ship_blocked_messages,
        .orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .image_groups = groups,
        .walker_type_stats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figure_models + 4), /* 0x007090D0 */
        .buildings = v->buildings, .walkers = v->walkers};
    walker_actions[20] = trade_ship_action;
}

static void bind_ferry(PharaohWindowsSimulation *s, const int32_t (*groups)[2])
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    PharaohRoadAccessContext *road = pharaoh_mission_scene_road_access(s->scene);
    const PharaohSavedGameGeometry *geometry = pharaoh_mission_scene_geometry(s->scene);
    PharaohFerryQueueRecord *queues = native(s, PHARAOH_SCENE_NATIVE_FERRY_QUEUES,
        50u * (uint32_t)sizeof(PharaohFerryQueueRecord));
    PharaohFerryPathRecord *paths = native(s, PHARAOH_SCENE_NATIVE_GROUP_CHILDREN,
        50u * (uint32_t)sizeof(PharaohFerryPathRecord));
    int16_t *slots = native(s, PHARAOH_SCENE_NATIVE_SLOT_WALKERS, 2);
    if (surface == NULL || road == NULL || geometry == NULL || queues == NULL || paths == NULL ||
        slots == NULL || surface->sweep_countdown == NULL || surface->sweep_start == NULL) return;
    s->ferry_rows = (const PharaohFormationValueRow *)(const void *)((const uint8_t *)paths + 4);
    s->ferry_shore = (PharaohFerryMapContext){
        .origin = (const uint32_t *)(const void *)&geometry->grid_start,
        .terrain = v->terrain, .ring_offsets = road->ring_offsets,
        .ring_xy = (const int32_t (*)[2])(const void *)road->ring_xy,
        .current_tile = surface->current_tile, .adjacent_flags = surface->adjacent,
        .result_x = surface->area_x, .result_y = surface->area_y};
    s->ferry_boarding = (PharaohFerryBoardingContext){.walkers = v->walkers,
        .buildings = v->buildings, .queues = queues, .paths = paths, .slot_walkers = slots,
        .tile_chain = &s->tile_chain};
    s->ferry_unload = (PharaohTransportUnloadLive){.walkers = v->walkers,
        .buildings = v->buildings, .passengers = (int32_t (*)[11])(void *)((uint8_t *)paths + 4),
        .grid_origin = &geometry->grid_start, .road = road, .tile_chain = &s->tile_chain};
    s->ferry_walker = (PharaohFerryLive){.user_data = s, .scale_to_percent = naval_percent,
        .passenger_count = ferry_passengers, .queue_size = ferry_queue_size,
        .board_passengers = ferry_board, .water_tile_next_to = ferry_water_next_to,
        .unload = ferry_unload, .wait_schedule = ferry_wait_schedule, .corpse_tick = gatherer_wait,
        .sweep_has_passed = ferry_swept, .current_walker = s->walker_cycle.current_walker,
        .result_x = surface->area_x, .result_y = surface->area_y,
        .orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .labor_models = &s->host->building_models[0].laborers, /* 0x00705EB8 */
        .ferry_queues = queues, .paths = paths,
        .sail_image = &groups[177][0], .sink_image = &groups[178][0],
        .idle_image = &groups[179][0], .wreck_image = &groups[588][0],
        .swept_sail_image = &groups[705][0], .swept_sink_image = &groups[706][0],
        .swept_idle_image = &groups[707][0], .buildings = v->buildings, .walkers = v->walkers};
    walker_actions[76] = ferry_action;
    s->fishing_water = (PharaohWaterTargetContext){.walkers = v->walkers, .buildings = v->buildings,
        .walker_heads = v->walker_ids, .terrain = v->terrain,
        .width = &s->g.map_width, .height = &s->g.map_height,
        .origin = (const uint32_t *)(const void *)&geometry->grid_start,
        .point_x = SCENARIO_CELL(s, fishing_point_x), .point_y = SCENARIO_CELL(s, fishing_point_y),
        .result_x = (uint32_t *)(void *)surface->area_x,
        .result_y = (uint32_t *)(void *)surface->area_y,
        .difference_x = (uint32_t *)(void *)&s->g.distance_x,
        .difference_y = (uint32_t *)(void *)&s->g.distance_y};
    s->fishing_boat = (PharaohFishingBoatLive){.user_data = s, .find_wharf = fishing_wharf,
        .water_tile_next_to = ferry_water_next_to, .detach_slot = walker_detach_slot,
        .move = gatherer_move, .space_blocked = fishing_blocked, .corpse_tick = gatherer_wait,
        .scale_to_percent = naval_percent, .find_fishing_point = fishing_point,
        .current_walker = s->walker_cycle.current_walker,
        .result_x = surface->area_x, .result_y = surface->area_y,
        .sweep_countdown = surface->sweep_countdown, .orientation = surface->orientation,
        .image_direction = &s->g.walker_direction,
        .walker_type_stats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figure_models + 4), /* 0x007090D0 */
        .labor_models = &s->host->building_models[0].laborers, /* 0x00705EB8 */
        .image_groups = groups, .buildings = v->buildings, .walkers = v->walkers};
    walker_actions[25] = fishing_boat_action;
    bind_trade_ship(s, groups);
}

/* ---- cart pusher 4 (0x0048B620) ---- */

#define CART(data) (&((PharaohWindowsSimulation *)(data))->cart)

static void cart_image(void *data, int32_t walker) /* 0x0048B4A0 */
{
    pharaoh_walker_cart_image_live(&CART(data)->image, walker);
}

static int32_t cart_nearest(void *data, uint32_t walker, const int32_t *tiles, int32_t count)
{
    return pharaoh_walker_route_to_closest(&((PharaohWindowsSimulation *)data)->closest_route,
        (int32_t)walker, tiles, count); /* 0x004B28F0 */
}

static int32_t cart_food_nearest(void *data, int32_t walker, const int32_t *tiles, int32_t count)
{
    return cart_nearest(data, (uint32_t)walker, tiles, count);
}

/* Native road-access searches write one result pair 0x00D3B4E4/0x00D3B4E0,
   which their callers then read. The scene keeps the search result and the
   surface pair apart, so a found tile is copied into the surface pair. */
static int32_t road_access_result(PharaohWindowsSimulation *s, int32_t found)
{
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    if (found != 0 && surface != NULL && surface->area_x != NULL && surface->area_y != NULL) {
        *surface->area_x = s->lifecycle.road_access->result_x;
        *surface->area_y = s->lifecycle.road_access->result_y;
    }
    return found;
}

static int32_t cart_road_access(void *data, int32_t x, int32_t y, int32_t size) /* 0x00480180 */
{
    PharaohWindowsSimulation *s = data;
    return road_access_result(s, pharaoh_map_has_road_access(s->lifecycle.road_access, x, y, size));
}

static int32_t cart_granary_road_access(void *data, int32_t x, int32_t y) /* 0x004806A0 */
{
    PharaohWindowsSimulation *s = data;
    return road_access_result(s, pharaoh_map_has_road_access_granary(s->lifecycle.road_access, x, y));
}

static int32_t cart_follow_link(void *data, int32_t building) /* 0x00475B50 */
{
    return pharaoh_building_follow_link(((PharaohWindowsSimulation *)data)->saved->view.buildings,
        building);
}

static int32_t cart_storage_amount(void *data, int32_t building, int32_t resource) /* 0x0045D510 */
{
    return pharaoh_storageyard_resource_amount(
        ((PharaohWindowsSimulation *)data)->saved->view.buildings, building, resource);
}

static uint32_t cart_industry_city(void *data, int32_t x, int32_t y, uint32_t resource,
    uint32_t network) /* 0x0045F7B0 */
{
    return (uint32_t)pharaoh_industry_monument_destination(&CART(data)->industry,
        &CART(data)->industry_ops, (uint32_t)x, (uint32_t)y, (int32_t)resource, network);
}

static uint32_t cart_industry(void *data, uint32_t walker, uint32_t resource, uint32_t network)
{
    return (uint32_t)pharaoh_industry_delivery_destination(&CART(data)->industry,
        &CART(data)->industry_ops, walker, (int32_t)resource, network); /* 0x0045EAB0 */
}

static uint32_t cart_storage_yard(void *data, uint32_t source, uint32_t walker, uint32_t resource,
    uint32_t network) /* 0x0045ACF0 */
{
    return (uint32_t)pharaoh_storage_delivery_destination(&CART(data)->food.base,
        &CART(data)->storage_ops, (int32_t)source, walker, (int32_t)resource, network);
}

static uint32_t cart_granary(void *data, uint32_t force, uint32_t walker, uint32_t resource,
    uint32_t network) /* 0x0045D9E0 */
{
    return (uint32_t)pharaoh_food_delivery_destination(&CART(data)->food, &CART(data)->food_ops,
        (int32_t)force, (int32_t)walker, (int32_t)resource, network);
}

static uint32_t cart_choose(void *data, int32_t walker, int32_t network) /* 0x0048AE50 */
{
    return pharaoh_delivery_choose_destination_live(&CART(data)->destination, (uint32_t)walker,
        (uint32_t)network);
}

static void cart_finish(void *data, int32_t amount, int32_t walker, int32_t network)
{
    pharaoh_delivery_finish_live(&CART(data)->finish, amount, (uint32_t)walker,
        (uint32_t)network); /* 0x0048AEF0 */
}

static int32_t cart_storage_deliver(void *data, int32_t player, int32_t building,
    int32_t resource, int32_t amount) /* 0x0045B2A0 */
{
    return pharaoh_city_undo_storage_deliver(&CART(data)->storage, (uint32_t)player, building,
        resource, amount);
}

static int32_t cart_granary_add(void *data, int32_t building, int32_t resource, int32_t produced,
    int32_t amount) /* 0x0045E220 */
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_granary_add_resource(s->saved->view.buildings, s->cart.storage.storages,
        building, resource, produced, amount, PLAYER_FIELD(s, food_produced_this_month));
}

static int32_t cart_workshop_add(void *data, int32_t building, int32_t amount, int32_t resource)
{
    PharaohWindowsSimulation *s = data;
    static const uint32_t gold_tutorial = 1; /* 0x00579520, read from the pinned EXE */
    PharaohWorkshopInputState state = {.treasury = PLAYER_FIELD(s, treasury),
        .gold_delivered = PLAYER_FIELD(s, gold_delivered),
        .gold_delivery_total = PLAYER_FIELD(s, gold_income_current_year),
        .scenario_mode = (int32_t)s->host->settings.is_custom_scenario, /* 0x00E38EBC */
        .tutorial_scenario = gold_tutorial,
        .mission_id = (uint8_t)s->host->settings.mission_id,      /* 0x00E38EA8 */
        .tutorial_gold_complete = s->cart.tutorial_flags + 4,      /* 0x007027BC */
        .set_tutorial_flag = mood_tutorial, .user_data = s};
    return pharaoh_building_workshop_add_input(s->saved->view.buildings, building, amount,
        resource, &state); /* 0x0045FE20 */
}

static int32_t cart_recruiter_add(void *data, int32_t building, int32_t amount, int32_t resource)
{
    return pharaoh_building_recruiter_add_input(
        (PharaohHouseEconomyRecord *)(void *)((PharaohWindowsSimulation *)data)->saved->view.buildings,
        building, amount, resource); /* 0x00460890 */
}

static uint8_t cart_is_farm(void *data, int32_t building) /* 0x00488030 */
{
    return pharaoh_building_is_farm(((PharaohWindowsSimulation *)data)->saved->view.buildings,
        building);
}

static uint8_t cart_farm_occupied(void *data, int32_t building) /* 0x004894A0 */
{
    return (uint8_t)pharaoh_building_has_active_occupant(
        pharaoh_mission_scene_occupancy(((PharaohWindowsSimulation *)data)->scene), building);
}

static uint8_t cart_ferry(void *data, int32_t walker) /* 0x004A35E0 */
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_walker_is_queued_for_ferry(s->saved->view.walkers,
        s->walker_create.ferry_queues, walker) ? 1u : 0u;
}

#define WAREHOUSE(data) (&((PharaohWindowsSimulation *)(data))->warehouseman)

static int32_t warehouse_find_source(void *data, int32_t building, int32_t resource, int32_t flags)
{
    return pharaoh_storage_find_source(&((PharaohWindowsSimulation *)data)->storage_source, building,
        resource, (int8_t)flags); /* 0x0045BB50 */
}

static void warehouse_gathering_rank(void *data, int32_t building, int32_t *first, int32_t *second,
    int32_t *first_percent, int32_t *second_percent, int32_t *first_source, int32_t *second_source)
{
    PharaohWindowsSimulation *s = data;
    pharaoh_storage_gathering_rank(&s->gathering, &s->gathering_ops, building, first, second,
        first_percent, second_percent, first_source, second_source); /* 0x0045B880 */
}

static int32_t warehouse_distance(void *data, int32_t x1, int32_t y1, int32_t x2, int32_t y2,
    int32_t region1, int32_t region2) /* 0x0045DC50 */
{
    return pharaoh_map_distance_with_penalty(&((PharaohWindowsSimulation *)data)->storage_distance,
        x1, y1, x2, y2, region1, region2);
}

static int32_t warehouse_granary_remove(void *data, int32_t player, int32_t building,
    int32_t resource, int32_t amount) /* 0x0045E360 */
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_granary_remove_resource((volatile PharaohHouseEconomyRecord *)(void *)
        s->saved->view.buildings, (volatile PharaohGranaryResourceBank *)(void *)
        s->saved->view.players->granary_food_totals, /* 0x00EA60AC */
        player, building, resource, amount);
}

static int32_t warehouse_withdraw(void *data, int32_t player, int32_t building, int32_t resource,
    int32_t amount) /* 0x0045B570 */
{
    return pharaoh_storage_withdraw(&CART(data)->stock, player, building, resource, amount);
}

static int32_t warehouse_getting_destination(void *data, int32_t walker, int32_t resource,
    int32_t network) /* 0x0045DCC0 */
{
    return pharaoh_granary_getting_destination_live(WAREHOUSE(data), walker, resource, network);
}

static int32_t warehouse_request_destination(void *data, int32_t walker, int32_t resource,
    int32_t network) /* 0x0045F450 */
{
    return pharaoh_building_request_destination_live(WAREHOUSE(data), walker, resource, network);
}

static int32_t warehouse_getting_source(void *data, int32_t getter) /* 0x0045DE80 */
{
    return pharaoh_granary_getting_source_live(WAREHOUSE(data), getter);
}

static int32_t warehouse_take_food(void *data, int32_t getter, int32_t source) /* 0x0045E150 */
{
    return pharaoh_granary_take_food_live(WAREHOUSE(data), getter, source);
}

static void warehouse_unload(void *data, int32_t amount, int32_t walker, int32_t network,
    int32_t finish) /* 0x0048CAA0 */
{
    pharaoh_walker_warehouseman_unload_live(WAREHOUSE(data), amount, walker, network, finish);
}

static void warehouseman_action(void *data)
{
    pharaoh_walker_warehouseman_action_live(WAREHOUSE(data));
}

/* Native 0x005DC23C: cart offsets by image direction, read from the pinned EXE. */
static const int8_t warehouse_cart_offsets[8][2] = {
    {13, -7}, {18, -1}, {12, 7}, {0, 11}, {-13, 6}, {-18, -1}, {-13, -7}, {0, -12}};

static void cart_action(void *data)
{
    pharaoh_walker_cart_pusher_action_live(&CART(data)->live);
}

static void bind_warehouseman(PharaohWindowsSimulation *s, const int32_t (*groups)[2],
    const PharaohBuildingStorageRecord *storages, const int32_t *highest, const uint8_t *networks)
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    const PharaohSavedGameGeometry *geometry = pharaoh_mission_scene_geometry(s->scene);
    PharaohConstructionSupportContext *support = pharaoh_mission_scene_construction_support(s->scene);
    const PharaohResourceAvailabilityContext *yards = pharaoh_mission_scene_resource_availability(s->scene);
    const PharaohGranarySupplyContext *granaries = pharaoh_mission_scene_granary_supply(s->scene);
    const int32_t *food_count = pharaoh_mission_scene_food_count(s->scene);
    const int32_t *food_ids = pharaoh_mission_scene_food_ids(s->scene);
    const PharaohStorageSourceSlot *slots = (const PharaohStorageSourceSlot *)(const void *)
        ((const uint8_t *)(const void *)storages + 4); /* 0x007900BC */
    if (support == NULL || yards == NULL || granaries == NULL || granaries->candidates == NULL ||
        food_count == NULL || food_ids == NULL) return;
    s->storage_distance = (PharaohWaterTargetContext){.walkers = v->walkers,
        .buildings = v->buildings, .origin = (const uint32_t *)(const void *)&geometry->grid_start,
        .difference_x = (uint32_t *)(void *)&s->g.distance_x,
        .difference_y = (uint32_t *)(void *)&s->g.distance_y};
    s->storage_source = (PharaohStorageSourceContext){.buildings = v->buildings, .slots = slots,
        .slot_count = support->highest_storage,
        .players = (const uint8_t *)(const void *)v->players,
        .current_player = s->tick.current_player, .distance = &s->storage_distance,
        .result_x = surface->area_x, .result_y = surface->area_y};
    s->gathering = (PharaohStorageGatheringContext){
        .buildings = (const uint8_t *)(const void *)v->buildings,
        .storage_policies = storages[0].resource_state, /* 0x007900C2 */
        .players = (const uint8_t *)(const void *)v->players,
        .current_player = s->tick.current_player,
        .road_x = surface->area_x, .road_y = surface->area_y,
        .granary_count = food_count, .granary_resources = food_ids,
        .yard_count = yards->resource_count, .yard_resources = yards->resources};
    s->gathering_ops = (PharaohStorageGatheringOperations){.user_data = s,
        .storage_amount = cart_storage_amount, .gathering_source = warehouse_find_source};
    s->warehouseman = (PharaohWarehousemanLive){.user_data = s, .melee = walker_melee,
        .corpse_tick = gatherer_wait, .cart_image = cart_image, .detach_slot = walker_detach_slot,
        .move = gatherer_move, .follow_link = cart_follow_link, .queued_for_ferry = cart_ferry,
        .gathering_rank = warehouse_gathering_rank, .find_source = warehouse_find_source,
        .monument_destination = cart_industry_city, .industry_destination = cart_industry,
        .food_destination = cart_granary, .getting_destination = warehouse_getting_destination,
        .storage_destination = cart_storage_yard,
        .request_destination = warehouse_request_destination,
        .getting_source = warehouse_getting_source, .storage_deliver = cart_storage_deliver,
        .granary_add = cart_granary_add, .workshop_add = cart_workshop_add,
        .recruiter_add = cart_recruiter_add, .unload = warehouse_unload,
        .take_food = warehouse_take_food, .granary_remove = warehouse_granary_remove,
        .storage_withdraw = warehouse_withdraw, .choose_destination = cart_choose,
        .nearest = cart_food_nearest, .distance = warehouse_distance,
        .current_walker = s->walker_cycle.current_walker,
        .result_x = surface->area_x, .result_y = surface->area_y, .road_networks = networks,
        .players = (const uint8_t *)(const void *)v->players,
        .current_player = s->tick.current_player, .editor_active = s->cart.food.editor_active,
        .highest_building = highest,
        .model_workers = &s->host->building_models[0].laborers, /* 0x00705EB8 */
        .grid_origin = (const int32_t *)(const void *)&geometry->grid_start,
        .candidate_count = &s->g.candidate_count, .candidate_tiles = s->g.candidate_tiles,
        .candidate_buildings = s->g.candidate_buildings,
        .granary_list = (const int16_t *)(const void *)granaries->candidates, /* 0x0078D8D4 */
        .granary_count = (const int32_t *)(const void *)granaries->candidate_count,
        .picked_food = &s->picked_food, .slots = slots, .orientation = surface->orientation,
        .image_direction = &s->g.walker_direction, .image_groups = groups,
        .corpse_offsets = walker_corpse_offsets, .cart_offsets = warehouse_cart_offsets,
        .walker_type_stats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figure_models + 4), /* 0x007090D0 */
        .buildings = v->buildings, .walkers = v->walkers};
    walker_actions[9] = warehouseman_action;
}

/* ---- trade caravan 19 (0x00491420), native trader 58 (0x0049A150) ---- */

#define TRADE(data) (&((PharaohWindowsSimulation *)(data))->trade_checks)

static uint32_t trade_can_export(void *data, uint32_t player, int32_t trader, int32_t resource)
{
    return pharaoh_walker_phrase_trade_can_export(TRADE(data), player, trader, resource);
}

static uint32_t trade_can_import(void *data, uint32_t player, int32_t trader, int32_t resource)
{
    return pharaoh_walker_phrase_trade_can_import(TRADE(data), player, trader, resource);
}

static uint32_t trade_yard_can_export(void *data, int32_t walker, uint32_t owner, int32_t yard,
    uint32_t trader)
{
    return pharaoh_walker_phrase_storage_can_export(TRADE(data), walker, owner, yard, (int32_t)trader);
}

static uint32_t trade_yard_can_import(void *data, int32_t walker, uint32_t owner, int32_t yard,
    uint32_t trader)
{
    return pharaoh_walker_phrase_storage_can_import(TRADE(data), walker, owner, yard, (int32_t)trader);
}

static uint32_t trader_can_export(void *data, int32_t walker, uint32_t owner, int32_t yard,
    int32_t trader)
{
    return trade_yard_can_export(data, walker, owner, yard, (uint32_t)trader);
}

static uint32_t trader_can_import(void *data, int32_t walker, uint32_t owner, int32_t yard,
    int32_t trader)
{
    return trade_yard_can_import(data, walker, owner, yard, (uint32_t)trader);
}

static int32_t trader_yard(void *data, int32_t walker, int32_t x, int32_t y, int32_t trader,
    int32_t region)
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_trader_yard_search(&s->trader_yard, &s->trader_yard_ops, walker, x, y, trader,
        region);
}

static int32_t trader_export(void *data, int32_t player, int32_t building, int32_t trader)
{
    return pharaoh_storage_trade_export(&((PharaohWindowsSimulation *)data)->warehouse, player,
        building, trader);
}

static int32_t trader_import(void *data, int32_t player, int32_t building, int32_t trader)
{
    return pharaoh_storage_trade_import(&((PharaohWindowsSimulation *)data)->warehouse, player,
        building, trader);
}

static void trader_bought(void *data, int32_t walker, int32_t resource) /* 0x00444BD0 */
{
    PharaohWindowsSimulation *s = data;
    pharaoh_trader_record_bought_resource(s->walker_create.trader_records, s->trade_prices,
        s->saved->view.walkers, walker, resource);
}

static void trader_sold(void *data, int32_t walker, int32_t resource) /* 0x00444B80 */
{
    PharaohWindowsSimulation *s = data;
    pharaoh_trader_record_sold_resource(s->walker_create.trader_records, s->trade_prices,
        s->saved->view.walkers, walker, resource);
}

static void trade_caravan_action(void *data)
{
    pharaoh_walker_trade_caravan_action_live(&((PharaohWindowsSimulation *)data)->trader);
}

static void native_trader_action(void *data)
{
    pharaoh_walker_native_trader_action_live(&((PharaohWindowsSimulation *)data)->trader);
}
#undef TRADE

/* ---- dock pusher 38 (0x00494F70) ---- */

#define SIM(data) ((PharaohWindowsSimulation *)(data))

static int32_t dock_import_capacity(void *data, int32_t yard, int32_t resource, int32_t amount)
{
    return pharaoh_yard_import_capacity(&SIM(data)->yard_import, yard, resource, amount); /* 0x004454D0 */
}

static int32_t dock_import_yard(void *data, int32_t x, int32_t y, uint8_t trader, int32_t region,
    uint8_t network) /* 0x00445670 */
{
    return pharaoh_import_yard_search(&SIM(data)->import_yard, &SIM(data)->import_yard_ops, x, y,
        trader, region, network);
}

static int32_t dock_export_yard(void *data, int32_t x, int32_t y, uint8_t trader, int32_t region,
    uint8_t network) /* 0x00445AC0 */
{
    return pharaoh_export_yard_search(&SIM(data)->export_yard, &SIM(data)->export_yard_ops, x, y,
        trader, region, network);
}

static int32_t dock_import_destination(void *data, int32_t dock) /* 0x00495840 */
{
    return pharaoh_fishing_trade_select_destination(&SIM(data)->dock_import, dock);
}

static int32_t dock_export_destination(void *data, int32_t dock) /* 0x00495950 */
{
    return pharaoh_fishing_select_destination(&SIM(data)->dock_export, dock);
}

static int32_t dock_ra_adjust(void *data, int32_t limit) /* 0x004C5240 */
{
    const PharaohWalkerPhraseContext *t = &SIM(data)->trade_checks;
    const volatile PharaohWalkerPhrasePlayer *p = &t->players[*t->current_player];
    return pharaoh_gods_ra_adjust_value(limit, p->native_ea61f4, p->native_ea61f6,
        p->native_ea61f8);
}

static void dock_deliver(void *data, uint32_t player, int32_t yard, int32_t resource,
    int32_t amount) /* 0x0045B2A0 */
{
    (void)cart_storage_deliver(data, (int32_t)player, yard, resource, amount);
}

static void dock_withdraw(void *data, uint32_t player, int32_t yard, int32_t resource,
    int32_t amount) /* 0x0045B570 */
{
    (void)warehouse_withdraw(data, (int32_t)player, yard, resource, amount);
}

static int32_t dock_buy_into_yard(void *data, int32_t yard, int32_t resource, int32_t city,
    int32_t ship) /* 0x00445980 */
{
    return pharaoh_ship_buy_into_yard(&SIM(data)->ship_buy, &SIM(data)->ship_buy_ops, yard,
        resource, city, ship);
}

static int32_t dock_sell_from_yard(void *data, int32_t yard, int32_t resource, int32_t city,
    int32_t ship) /* 0x00445E50 */
{
    return pharaoh_ship_sell_from_yard(&SIM(data)->ship_sell, &SIM(data)->ship_sell_ops, yard,
        resource, city, ship);
}

static void dock_pusher_action(void *data)
{
    pharaoh_walker_dock_pusher_action_live(&SIM(data)->dock_pusher);
}

static void bind_dock_pusher(PharaohWindowsSimulation *s, const int32_t (*groups)[2],
    const PharaohBuildingStorageRecord *storages)
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    uint8_t *players = (uint8_t *)(void *)v->players;
    if (s->ferry_shore.terrain == NULL || s->ferry.slot_walkers == NULL) return;
    s->yard_import = (PharaohYardImportContext){.buildings = v->buildings, .storages = storages,
        .players = players, .current_player = s->tick.current_player,
        .import_limits = s->trade_checks.export_keep}; /* 0x00775810 */
    s->import_yard_ops = (PharaohImportYardOperations){.user_data = s,
        .can_import = trade_can_import, .storage_amount = cart_storage_amount,
        .import_capacity = dock_import_capacity, .distance = warehouse_distance,
        .road_access = cart_road_access};
    s->import_yard = (PharaohImportYardContext){.buildings = (const uint8_t *)(const void *)v->buildings,
        .players = players, .current_player = s->tick.current_player,
        .storage_policies = s->trader_yard.storage_policies, .importable = s->trader_yard.importable,
        .road_x = surface->area_x, .road_y = surface->area_y};
    s->export_yard_ops = (PharaohExportYardOperations){.user_data = s,
        .can_export = trade_can_export, .storage_amount = cart_storage_amount,
        .distance = warehouse_distance, .road_access = cart_road_access};
    s->export_yard = (PharaohExportYardContext){.buildings = (const uint8_t *)(const void *)v->buildings,
        .players = players, .current_player = s->tick.current_player,
        .exportable = s->trader_yard.exportable, .road_x = surface->area_x, .road_y = surface->area_y};
    s->dock_import = (PharaohFishingTradeLive){.walkers = v->walkers, .buildings = v->buildings,
        .resources = (const PharaohWalkerPhraseResource *)(const void *)s->walker_create.trader_records,
        .players = players, .current_walker = s->walker_cycle.current_walker,
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .result_x = surface->area_x, .result_y = surface->area_y, .user = s,
        .select_destination = dock_import_yard};
    s->dock_export = (PharaohFishingContext){.walkers = v->walkers, .buildings = v->buildings,
        .current_walker = s->walker_cycle.current_walker,
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .players = players, .result_x = surface->area_x, .result_y = surface->area_y,
        .map = &s->ferry_shore, .slot_walkers = s->ferry.slot_walkers, .user_data = s,
        .select_destination = dock_export_yard};
    s->ship_buy_ops = (PharaohShipBuyOperations){.user_data = s, .ra_adjust = dock_ra_adjust,
        .deliver = dock_deliver, .record_sold = trader_sold};
    s->ship_buy = (PharaohShipBuyContext){.import = &s->yard_import, .walkers = v->walkers,
        .cities = (const PharaohEmpireCityRecord *)(const void *)v->empire_cities, /* 0x0077DE00 */
        .route_limits = s->trade_checks.route_limits,
        .route_traded = (int32_t *)(uintptr_t)s->trade_checks.route_traded,
        .buy_prices = (const int32_t *)(const void *)s->trade_prices, .players = players,
        .current_player = s->tick.current_player};
    s->ship_sell_ops = (PharaohShipSellOperations){.user_data = s, .stock = cart_storage_amount,
        .withdraw = dock_withdraw, .record_bought = trader_bought};
    s->ship_sell = (PharaohShipSellContext){.buildings = v->buildings, .walkers = v->walkers,
        .cities = (const PharaohEmpireCityRecord *)(const void *)v->empire_cities,
        .route_traded = (int32_t *)(uintptr_t)s->trade_checks.route_traded,
        .export_limits = s->trade_checks.export_keep,
        .trade_prices = (const int32_t *)(const void *)s->trade_prices, .players = players,
        .current_player = s->tick.current_player};
    s->dock_pusher = (PharaohDockPusherLive){.user_data = s, .melee = walker_melee,
        .corpse_tick = gatherer_wait, .move = gatherer_move, .detach_slot = walker_detach_slot,
        .queued_for_ferry = cart_ferry, .cart_image = cart_image,
        .import_destination = dock_import_destination,
        .export_destination = dock_export_destination,
        .buy_into_yard = dock_buy_into_yard, .sell_from_yard = dock_sell_from_yard,
        .current_walker = s->walker_cycle.current_walker, .terrain = s->ferry_shore.terrain,
        .orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .image_groups = groups, .corpse_offsets = walker_corpse_offsets,
        .cart_offsets = warehouse_cart_offsets,
        .walker_type_stats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figure_models + 4), /* 0x007090D0 */
        .buildings = v->buildings, .walkers = v->walkers};
    walker_actions[38] = dock_pusher_action;
}

/* ---- walker generation 0x00462180 ---- */

/* The native result cells 0x00D3B4E4/0x00D3B4E0 are one global: the map
   surface copy follows every road access query. */
static int32_t gen_road_access(void *data, int32_t x, int32_t y, int32_t size) /* 0x00480180 */
{
    return cart_road_access(data, x, y, size);
}

static const int32_t gen_tutorial_mission = 4; /* 0x00579600, read from the pinned EXE */

static void gen_floodplain_walker(void *data, int32_t building) /* 0x00467220 */
{
    pharaoh_work_camp_spawn_floodplain_walker(&SIM(data)->gen_camp, building);
}

/* Monument job objects (pyramids, tombs, sun temples) are not hosted yet:
   these owners find no monument work. */
static int32_t gen_monument_job(void *data, int32_t x, int32_t y, int32_t walker) /* 0x004BC140 */
{
    PharaohWindowsSimulation *s = data;
    if (s->laborer_dispatch.jobs == NULL) return 0;
    return pharaoh_laborer_find_monument_job(&s->laborer_dispatch, x, y, walker);
}

static int32_t gen_paint_task(void *data, int32_t x, int32_t y, int32_t walker) /* 0x004BC2E0 */
{
    PharaohWindowsSimulation *s = data;
    (void)x; (void)y;
    if (s->monument_laborer.buildings == NULL) return 0;
    return pharaoh_tomb_artisan_find_paint_task(&s->monument_laborer, walker);
}

static int32_t gen_lamp_task(void *data, int32_t x, int32_t y, int32_t walker) /* 0x004BC3B0 */
{
    PharaohWindowsSimulation *s = data;
    (void)x; (void)y;
    if (s->monument_laborer.buildings == NULL) return 0;
    return pharaoh_tomb_artisan_find_lamp_task(&s->monument_laborer, walker);
}

static int32_t gen_waiting_mason(void *data, int32_t building, uint8_t flag) /* 0x004F29E0 */
{
    PharaohWindowsSimulation *s = data;
    if (s->laborer_dispatch.jobs == NULL) return 0;
    return pharaoh_pyramid_find_waiting_mason(&s->pyramid_selection, building, flag);
}

static uint8_t gen_level_tile(void *data, int32_t building, int32_t *x, int32_t *y,
    uint8_t flag) /* 0x004F3370 */
{
    PharaohWindowsSimulation *s = data;
    if (s->laborer_dispatch.jobs == NULL) return 0;
    return pharaoh_pyramid_find_level_tile(&s->pyramid_construction, building, x, y, flag);
}

static uint8_t gen_pending_piece(void *data, int32_t building) /* 0x004EFD90 */
{
    PharaohWindowsSimulation *s = data;
    if (s->laborer_dispatch.jobs == NULL) return 0;
    return pharaoh_pyramid_piece_has_pending_work(s->saved->view.buildings, building,
        (uint32_t)*s->laborer_jobs.summary->style, s->laborer_jobs.summary->bent_half_layer_bytes);
}

static int32_t gen_pyramid_target(void *data, int32_t walker, int32_t building) /* 0x004F3000 */
{
    PharaohWindowsSimulation *s = data;
    if (s->laborer_dispatch.jobs == NULL) return 0;
    return pharaoh_laborer_pyramid_set_layout_target(s->saved->view.walkers, s->saved->view.buildings,
        walker, building, *s->laborer_jobs.summary->style, s->laborer_jobs.mastaba_first_part_by_size,
        s->laborer_jobs.pyramid_first_part_by_size);
}

static int32_t gen_farm_growth(void *data, int32_t building) /* 0x004883D0 */
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_overlay_farm_progress_percent(s->saved->view.buildings, building,
        *pharaoh_mission_scene_program(s->scene)->farm_progress_max);
}

static void gen_start_production(void *data, int32_t building) /* 0x00455C30 */
{
    pharaoh_industry_start_new_production(SIM(data)->saved->view.buildings, building);
}

static int32_t gen_produced(void *data, int32_t building) /* 0x00455BF0 */
{
    return pharaoh_industry_has_produced_resource(SIM(data)->saved->view.buildings, building);
}

static void gen_place_farm(void *data, int32_t building, int32_t value) /* 0x00488E60 */
{
    PharaohWindowsSimulation *s = data;
    if (s->farm_growth.draw != NULL) pharaoh_city_undo_place_farm(s->farm_growth.draw, building,
        (uint8_t)value);
}

static uint8_t gen_farm_water(void *data, int32_t building) /* 0x004890F0 */
{
    return (uint8_t)pharaoh_farm_has_water_access(SIM(data)->saved->view.buildings, building);
}

static void gen_reduce_fertility(void *data, int32_t building, int32_t percent) /* 0x00489180 */
{
    PharaohWindowsSimulation *s = data;
    pharaoh_farm_reduce_fertility(pharaoh_mission_scene_occupancy(s->scene), building, percent,
        s->saved->view.fertility);
}

static void gen_laborer_find_work(void *data, int32_t walker) /* 0x004BEEB0 */
{
    pharaoh_laborer_find_work_live(&SIM(data)->gen_laborer, walker);
}

static int32_t gen_route_exists(void *data, int32_t x, int32_t y, int32_t to_x, int32_t to_y) /* 0x00519840 */
{
    return (int32_t)reach_road(data, x, y, to_x, to_y);
}

static int32_t gen_storage_source(void *data, int32_t building, int32_t resource, int8_t flags) /* 0x0045BB50 */
{
    return warehouse_find_source(data, building, resource, flags);
}

/* The shipwright order slots: five 0x1C-byte dynamic queues at 0x009783C0
   (the repair queue cells). 0x004A4340 indexes them from 0x009783A4 and
   0x004069E0 reads each count from 0x009783B0, both with 1-based queue ids. */
static uint8_t *ship_queue_cells(PharaohWindowsSimulation *s)
{
    return (uint8_t *)(void *)s->allocation.repair_queue;
}

static const PharaohShipwrightOrderRecord *ship_orders(PharaohWindowsSimulation *s)
{
    return (const PharaohShipwrightOrderRecord *)(const void *)
        (ship_queue_cells(s) + 0x0c - sizeof(PharaohShipwrightOrderRecord)); /* 0x009783B0 */
}

const PharaohShipwrightOrderRecord *pharaoh_windows_simulation_shipwright_orders(
    PharaohWindowsSimulation *simulation)
{
    return simulation != NULL && simulation->allocation.repair_queue != NULL ?
        ship_orders(simulation) : NULL;
}

static int32_t gen_boat_destination(void *data, uint32_t type) /* 0x00460EA0 */
{
    const PharaohSavedSceneViews *v = &SIM(data)->saved->view;
    return pharaoh_shipwright_boat_destination(v->buildings, v->walkers, type);
}

static uint8_t gen_boat_needed(void *data, int32_t *type) /* 0x00460FB0 */
{
    const PharaohSavedSceneViews *v = &SIM(data)->saved->view;
    return pharaoh_shipwright_boat_needed(v->buildings, v->walkers, type);
}

_Static_assert(sizeof(PharaohBuildingRepairQueueEntry) == sizeof(PharaohDynamicQueueSlot),
    "the 0x009783C0 buffers hold 0x1C-byte queue slots");

static uint8_t gen_boat_order_pop(void *data, int32_t building, int32_t *value) /* 0x00460F70 */
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_building_queue_pop((const PharaohBuildingQueueSelectorRecord *)(const void *)
        s->saved->view.buildings, building, (PharaohDynamicQueueSlot *)(void *)ship_queue_cells(s),
        value);
}

static uint32_t gen_water_next(void *data, int32_t x, int32_t y, uint32_t size) /* 0x004806C0 */
{
    return pharaoh_map_water_tile_next_to(&SIM(data)->ferry_shore, x, y, size);
}

static void gen_boat_combat(void *data, int32_t walker) /* 0x00461F90 */
{
    pharaoh_walker_reset_combat(&SIM(data)->gen_combat_reset, walker);
}

static int32_t gen_ferry_allocate(void *data) /* 0x0046F140 */
{
    return pharaoh_ferry_path_allocate((PharaohFerryPathRecord *)(void *)
        SIM(data)->generation.ferry_path_words);
}

static int32_t gen_temple_road(void *data, int32_t x, int32_t y, int32_t orientation) /* 0x00480460 */
{
    return road_access_result(SIM(data), pharaoh_map_has_road_access_temple_complex(
        SIM(data)->lifecycle.road_access, x, y, orientation));
}

static uint8_t gen_market_image(void *data, int32_t building) /* 0x004673C0 */
{
    return pharaoh_market_update_image(&SIM(data)->gen_market_image, building);
}

static void gen_market_supply(void *data, int32_t building, int32_t radius) /* 0x00455CC0 */
{
    PharaohWindowsSimulation *s = data;
    pharaoh_bazaar_update_supply(s->saved->view.buildings, *s->lifecycle.highest_building_id,
        s->host->house_models, building, radius, &s->g.distance_x, &s->g.distance_y);
}

static int32_t gen_market_destination(void *data, int32_t building, uint8_t goods, int32_t *items,
    uint8_t *ready) /* 0x00456FC0 */
{
    return pharaoh_market_find_storage_destination(&SIM(data)->gen_market_search, building, goods,
        items, ready);
}

static void gen_market_distances(void *data, int32_t x, int32_t y) /* 0x00519A30 */
{
    pharaoh_map_routing_entertainer_distances(&SIM(data)->land_routing, x, y);
}

static int32_t gen_storage_send(void *data, int32_t building, int32_t wanted, bool granary)
{
    PharaohWindowsSimulation *s = data;
    if (granary)
        return pharaoh_granary_resource_to_send((const PharaohGranaryDispatchBuilding *)(const void *)
            s->saved->view.buildings, s->host->building_models, s->gen_yard_storages, building,
            wanted); /* 0x0045CE90 */
    return pharaoh_storage_yard_dispatch(&s->gen_yard, &s->gen_yard_ops, building, wanted); /* 0x0045BF00 */
}

static void gen_storage_remove(void *data, int32_t player, int32_t building, int32_t resource,
    int32_t amount, bool granary)
{
    if (granary) (void)warehouse_granary_remove(data, player, building, resource, amount); /* 0x0045E360 */
    else (void)warehouse_withdraw(data, player, building, resource, amount); /* 0x0045B570 */
}

static int32_t gen_storage_count(void *data, int32_t first, int32_t second) /* 0x0045BB30 */
{
    (void)data;
    return pharaoh_storage_count_wanted(first, second);
}

static void gen_storage_choose(void *data, int32_t first, int32_t second, int32_t count,
    uint8_t *choose_second, uint8_t *prefer_first, uint32_t *action) /* 0x004611D0 */
{
    (void)data;
    pharaoh_storage_choose_wanted(first, second, count, choose_second, prefer_first, action);
}

static uint32_t gen_time(void *data) /* timeGetTime: profiling only, result unused */
{
    (void)data;
    return 0;
}

static void gen_native_crops(void *data, int32_t building) /* 0x0047C260 */
{
    PharaohWindowsSimulation *s = data;
    pharaoh_native_crops_advance(s->saved->view.buildings, building, s->gen_image_grid,
        s->gen_groups[325][0]); /* 0x00F565DC */
}

static void gen_recruit_type(void *data, int32_t building) /* 0x004B76B0 */
{
    /* The legion context binds with the army step, after the walker hosts. */
    if (SIM(data)->army_legion.buildings != NULL)
        pharaoh_formation_update_recruit_type(&SIM(data)->army_legion, building);
}

static void gen_recruit_soldier(void *data, int32_t building) /* 0x004B70C0 */
{
    (void)pharaoh_recruiter_create_soldier_live(&SIM(data)->gen_recruitment, building);
}

static int32_t gen_find_academy(void *data, int32_t formation) /* 0x004B75C0 */
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_find_closest_academy(s->saved->view.buildings, s->host->building_models,
        (const PharaohArmyFormation *)(const void *)s->soldier_formations.formations, formation,
        &s->g.distance_x, &s->g.distance_y);
}

static int32_t gen_training_bonus(void *data, int32_t academy) /* 0x004C4160, full EAX */
{
    PharaohWindowsSimulation *s = data;
    const PharaohScenarioPlayerRuntime *player = &s->saved->view.players[*s->tick.current_player];
    int16_t special;
    int32_t building;
    memcpy(&special, &player->temple_complex_enabled, sizeof special);   /* 0x00EA5CE8 */
    memcpy(&building, &player->temple_complex_building_id, sizeof building); /* 0x00EA5F9C */
    if (special != 0 && pharaoh_building_group_index(s->saved->view.buildings, building) == 3)
        return academy != 0 ? 35 : 10;
    return academy != 0 ? 25 : 0;
}

static void bind_walker_generation(PharaohWindowsSimulation *s, const int32_t (*groups)[2],
    const PharaohBuildingStorageRecord *storages, const int32_t *highest, const int32_t *legions)
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    const PharaohSavedGameGeometry *geometry = pharaoh_mission_scene_geometry(s->scene);
    PharaohConstructionSupportContext *support = pharaoh_mission_scene_construction_support(s->scene);
    const PharaohCityBuildingCounts *counts = pharaoh_mission_scene_counts(s->scene);
    PharaohRoadAccessContext *road = s->lifecycle.road_access;
    uint8_t *players = (uint8_t *)(void *)v->players;
    const int8_t *desirability = native(s, PHARAOH_SCENE_NATIVE_DESIRABILITY_GRID, 228u * 228u);
    PharaohFerryPathRecord *paths = native(s, PHARAOH_SCENE_NATIVE_GROUP_CHILDREN,
        50u * (uint32_t)sizeof(PharaohFerryPathRecord)); /* 0x009784DC */
    uint8_t *reset = native_or(s, PHARAOH_SCENE_NATIVE_OSIRIS_DOUBLE_YIELD_USED, 1, &s->g.generation_reset);
    int32_t *soldiers = native_or(s, PHARAOH_SCENE_NATIVE_SOLDIERS_AVAILABLE, 4, &s->g.soldiers_available);
    s->gen_image_grid = native(s, PHARAOH_SCENE_NATIVE_IMAGE_GRID, 228u * 228u * 4u);
    s->gen_groups = groups;
    s->gen_yard_storages = storages;
    if (road == NULL || support == NULL || counts == NULL || highest == NULL || legions == NULL ||
        desirability == NULL || paths == NULL || s->gen_image_grid == NULL ||
        s->tutorial.flags == NULL || s->gathering.buildings == NULL ||
        s->soldier_formations.formations == NULL) return;
    s->gen_camp = (PharaohWorkCampContext){.buildings = v->buildings, .walkers = v->walkers,
        .walker_create = &s->walker_create, .road_access = road,
        .industry = pharaoh_mission_scene_farm_query(s->scene), .patrol = &s->patrol,
        .models = s->labor_models, .players = (const PharaohFloodPlayer *)(const void *)v->players,
        .current_player = s->tick.current_player};
    s->gen_guild = (PharaohGuildSpawnContext){.buildings = (uint8_t *)(void *)v->buildings,
        .walkers = (uint8_t *)(void *)v->walkers,
        .models = (const uint8_t *)(const void *)s->host->building_models,
        .road_x = &road->result_x, .road_y = &road->result_y,
        .current_walker = s->walker_cycle.current_walker, .user = s,
        .has_road_access = gen_road_access, .spawn_floodplain_walker = gen_floodplain_walker,
        .create_walker = create_walker, .set_patrol_target = misc_patrol,
        .detach_slot_link = walker_detach_slot, .find_monument_job = gen_monument_job,
        .find_paint_task = gen_paint_task, .find_lamp_task = gen_lamp_task};
    s->gen_laborer_ops = (PharaohLaborerWorkOperations){.user_data = s, .is_farm = cart_is_farm,
        .active_occupant = cart_farm_occupied, .resource_permitted = production_resource_blocked,
        .road_access = gen_road_access, .route_exists = gen_route_exists,
        .road_nearby = criminal_road_within, .waiting_mason = gen_waiting_mason,
        .level_tile = gen_level_tile, .pending_piece = gen_pending_piece,
        .storage_source = gen_storage_source, .pyramid_target = gen_pyramid_target,
        .detach_slot = walker_detach_slot};
    s->gen_laborer = (PharaohLaborerWorkLive){.flood_state = &s->g.flood_state,
        .highest_building = highest, .locust_countdown = native(s, PHARAOH_SCENE_NATIVE_LOCUST_COUNTDOWN, 4),
        .pyramid_style = pharaoh_mission_scene_pyramid_style(s->scene),
        .pyramid_parts = (const int32_t *)(const void *)pharaoh_pyramid_part_counts,
        .mastaba_parts = (const int32_t *)(const void *)pharaoh_mastaba_part_counts,
        .candidate_count = native_or(s, PHARAOH_SCENE_NATIVE_WELL_COUNT, 4, &s->g.well_count),
        .candidate_cursor = native_or(s, PHARAOH_SCENE_NATIVE_WELL_INDEX, 4, &s->g.well_index),
        .candidate_ids = native(s, PHARAOH_SCENE_NATIVE_WELL_LIST, 1000u), .distance_dx = &s->g.distance_x,
        .distance_dy = &s->g.distance_y, .result_x = &road->result_x, .result_y = &road->result_y,
        .current_walker = s->walker_cycle.current_walker, .building_grid = v->building_ids,
        .buildings = v->buildings, .walkers = v->walkers, .ops = &s->gen_laborer_ops};
    if (s->gen_laborer.locust_countdown == NULL || s->gen_laborer.candidate_ids == NULL) return;
    s->gen_farm = (PharaohFarmHarvestContext){.crop_harvest_enabled = s->g.farm_schedule,
        .buildings = v->buildings, .walkers = v->walkers, .osiris_double_yield_used = reset,
        .operations = {.is_farm = cart_is_farm, .is_on_floodplain = cart_farm_occupied,
            .growth_percentage = gen_farm_growth, .start_new_production = gen_start_production,
            .place_farm = gen_place_farm, .has_water_access = gen_farm_water,
            .reduce_fertility = gen_reduce_fertility, .laborer_find_work = gen_laborer_find_work},
        .user_data = s};
    s->gen_map = (PharaohMapTerrainView){.terrain = v->terrain, .origin = geometry->grid_start,
        .width = s->g.map_width, .height = s->g.map_height};
    s->gen_water_supply = (PharaohWaterSupplyImageContext){.buildings = v->buildings,
        .map = &s->gen_map, .surface = surface, .desirability = desirability,
        .image_base = &groups[338][0]}; /* 0x00F56644 */
    s->gen_recruiter = (PharaohRecruiterSpawnContext){.buildings = v->buildings,
        .walkers = v->walkers, .walker_create = &s->walker_create, .road_access = road,
        .highest_building_id = highest,
        .soldiers_available = soldiers,
        .result_x = &road->result_x, .result_y = &road->result_y};
    s->gen_combat_reset = (PharaohWalkerCombatResetContext){.walkers = v->walkers,
        .properties = (const PharaohWalkerTypeProperties *)(const void *)s->host->figure_models};
    s->gen_market_image = (PharaohMarketImageContext){.surface = surface,
        .buildings = v->buildings, .desirability = desirability,
        .fancy_image = &groups[314][0], .normal_image = &groups[291][0]}; /* 0x00F56584/0x00F564CC */
    s->gen_market_search = (PharaohMarketStorageSearchContext){.buildings = v->buildings,
        .slots = (const PharaohStorageSourceSlot *)(const void *)
            ((const uint8_t *)(const void *)storages + 4), /* 0x007900BC */
        .slot_count = support->highest_storage, .players = players,
        .current_player = s->tick.current_player,
        .kingdom_supplies_grain = (const int32_t *)(const void *)&s->g.food_editor_active,
        .distance_x = &s->g.distance_x, .distance_y = &s->g.distance_y,
        .counts = s->market_scratch.counts, .tiles = s->market_scratch.tiles,
        .storages = s->market_scratch.storages, .nearest = s->market_scratch.nearest,
        .grid_start = (const int32_t *)(const void *)&geometry->grid_start,
        .route_distance = s->land_routing.distance, .calculate_distances = gen_market_distances,
        .user_data = s, .food_count = pharaoh_mission_scene_food_count(s->scene),
        .foods = pharaoh_mission_scene_food_ids(s->scene)};
    s->gen_yard_ops = (PharaohYardDispatchOperations){.user_data = s,
        .storage_amount = cart_storage_amount, .resource_blocked = production_resource_blocked};
    s->gen_yard = (PharaohYardDispatchContext){.buildings = (const uint8_t *)(const void *)v->buildings,
        .highest_building = highest,
        .storage_policies = storages[0].resource_state, /* 0x007900C2 */
        .model_workers = &s->host->building_models[0].laborers, /* 0x00705EB8 */
        .players = players, .current_player = s->tick.current_player,
        .road_networks = pharaoh_mission_scene_road_regions(s->scene),
        .map_grid_start = (const int32_t *)(const void *)&geometry->grid_start,
        .workshop_count = (const int32_t *)(const void *)&counts->active[95], /* 0x007058B8 */
        .monument_sites = legions,
        .gather_resource = native_or(s, PHARAOH_SCENE_NATIVE_GATHER_RESOURCE, 4, &s->g.gather_resource)};
    s->gen_recruitment = (PharaohRecruitmentLiveContext){
        .formations = (PharaohFormationCountRecord *)(void *)s->soldier_formations.formations,
        .buildings = v->buildings, .walkers = v->walkers, .create = &s->walker_create,
        .road = road, .counts = &s->soldier_formations, .result_x = &road->result_x,
        .result_y = &road->result_y, .distance_dx = &s->g.distance_x,
        .distance_dy = &s->g.distance_y,
        .grid_origin = (const int32_t *)(const void *)&geometry->grid_start, .user_data = s,
        .find_academy = gen_find_academy, .training_bonus_eax = gen_training_bonus};
    s->generation = (PharaohWalkerGenerationLive){.buildings = v->buildings, .walkers = v->walkers,
        .models = s->host->building_models, .highest_building = highest,
        .soldiers_available = soldiers,
        .special_spawned = native_or(s, PHARAOH_SCENE_NATIVE_SPECIAL_WALKER_SPAWNED, 4, &s->g.special_spawned),
        .reset_player_flag = reset, .players = players,
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .road = road, .create = &s->walker_create, .camp = &s->gen_camp, .patrol = &s->patrol,
        .guild = &s->gen_guild, .farm = &s->gen_farm, .water_supply = &s->gen_water_supply,
        .recruiter = &s->gen_recruiter, .water = &s->fishing_water, .surface = surface,
        .tutorial = &s->tutorial, .desirability = desirability,
        .water_image_flags = native(s, PHARAOH_SCENE_NATIVE_RANDOM_GRID, 228u * 228u), .image_grid = (uint32_t *)(void *)s->gen_image_grid,
        .water_image_base = &groups[452][0], /* 0x00F569D4 */
        .tutorial_override = (const int32_t *)(const void *)&s->host->settings.is_custom_scenario,
        .mission_id = &s->host->settings.mission_id, .tutorial_mission = &gen_tutorial_mission,
        .tutorial_blocked = s->tutorial.flags + 12, .tutorial_ready = s->tutorial.flags + 11,
        .tutorial_counter = native(s, PHARAOH_SCENE_NATIVE_TUTORIAL_COUNTER, 4),
        .gatherer_enabled_4b = &s->g.vegetation_found[0], /* 0x00978D98 */
        .gatherer_enabled_5a = &s->g.vegetation_found[2], /* 0x00978D9A */
        .random = &s->host->game_random_generator,
        .free_boats = pharaoh_mission_scene_cheat_allow_all(s->scene), /* 0x00605A0C */
        .fishing_boat_work = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figure_models + 4 + 25 * 56), /* 0x00709648 */
        .ferry_path_words = (int32_t *)(void *)paths,
        .boat_destination = gen_boat_destination, .boat_needed = gen_boat_needed,
        .boat_order_pop = gen_boat_order_pop, .water_next = gen_water_next,
        .boat_init_transport = invasion_transport, .boat_init_combat = gen_boat_combat,
        .ferry_allocate = gen_ferry_allocate,
        .priest_name_counters = native_or(s, PHARAOH_SCENE_NATIVE_PRIEST_NAME_COUNTERS, 20, s->g.priest_names),
        .temple_road = gen_temple_road,
        .market_food_count = pharaoh_mission_scene_food_count(s->scene),
        .market_foods = pharaoh_mission_scene_food_ids(s->scene),
        .market_tick = native(s, PHARAOH_SCENE_NATIVE_DAY, 4), .market_image = gen_market_image,
        .market_supply = gen_market_supply, .market_destination = gen_market_destination,
        .storage_resource_states = storages[0].resource_state, /* 0x007900C2 */
        .granary_road = cart_granary_road_access, .storage_requests = warehouse_gathering_rank,
        .storage_send = gen_storage_send, .yard_amount = cart_storage_amount,
        .storage_remove = gen_storage_remove, .storage_count = gen_storage_count,
        .storage_choose = gen_storage_choose, .user = s, .time_get_time = gen_time,
        .produced = gen_produced, .start_production = gen_start_production,
        .native_crops = gen_native_crops, .recruit_type = gen_recruit_type,
        .recruit_soldier = gen_recruit_soldier};
    s->generation_bound = s->generation.water_image_flags != NULL &&
        s->generation.tutorial_counter != NULL && s->generation.market_tick != NULL &&
        s->generation.free_boats != NULL && s->generation.market_food_count != NULL &&
        s->generation.market_foods != NULL && s->gen_laborer.pyramid_style != NULL;
}

/* ---- transport ship 77 (0x004A4FD0), warship 78 (0x004A7030) ---- */

static void *ship_allocate(void *user, uint32_t bytes)
{
    (void)user;
    return malloc(bytes);
}

static void ship_release(void *user, void *allocation)
{
    (void)user;
    free(allocation);
}

static const PharaohHistoryMemory ship_memory = {NULL, ship_allocate, ship_release};

static void ship_dock_tile(void *context, int32_t x, int32_t y, uint8_t size, int16_t *result_x,
    int16_t *result_y) /* 0x004806C0 through the shared result cells */
{
    PharaohWindowsSimulation *s = context;
    const PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    ferry_water_next_to(s, x, y, size);
    *result_x = (int16_t)*surface->area_x;
    *result_y = (int16_t)*surface->area_y;
}

static void ship_assign_dock(void *data, int32_t walker) /* 0x004A45D0 */
{
    PharaohWindowsSimulation *s = data;
    pharaoh_transport_assign_dock(s->saved->view.buildings, s->saved->view.walkers, ship_orders(s),
        s->ferry.slot_walkers, *s->walker_cycle.current_walker, walker, ship_dock_tile, s);
}

static int32_t ship_order_rank(void *data, int32_t building) /* 0x004069E0 */
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_shipwright_order_rank(s->saved->view.buildings, building, ship_orders(s));
}

static int32_t ship_best_dock(void *data, int32_t walker) /* 0x00406A30 */
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_ship_find_best_dock(s->saved->view.buildings, s->saved->view.walkers,
        ship_orders(s), walker);
}

static void ship_enqueue(void *data, int32_t walker, int32_t building) /* 0x004A4340 */
{
    PharaohWindowsSimulation *s = data;
    const PharaohWalkerQueueBindings c = {
        .buildings = (const PharaohBuildingQueueSelectorRecord *)(const void *)s->saved->view.buildings,
        .walkers = (const uint8_t *)(const void *)s->saved->view.walkers,
        .queues = (PharaohDynamicQueueSlot *)(void *)
            (ship_queue_cells(s) - sizeof(PharaohDynamicQueueSlot)), /* 0x009783A4 */
        .memory = &ship_memory};
    (void)pharaoh_walker_enqueue_for_building(&c, walker, building);
}

static int32_t ship_find_enemy(void *data, int32_t walker, int32_t range) /* 0x004BCAE0 */
{
    /* The warship search writes the shared result pair 0x00D3B4E4/0x00D3B4E0 itself. */
    return naval_find_enemy(data, walker, range);
}

/* Transport ships 0x004A4C40.. call these without a null check. */
static void transport_land_line(void *data, int32_t x, int32_t y, int32_t to_x, int32_t to_y,
    int32_t *out_x, int32_t *out_y) /* 0x0040BDA0 */
{
    PharaohWindowsSimulation *s = data;
    (void)pharaoh_windows_simulation_bind_legion_orders(s, &s->naval_orders);
    (void)pharaoh_unit_land_farthest_on_line(&s->naval_orders.line, x, y, to_x, to_y,
        out_x, out_y);
}

static void transport_legion_move(void *data, int32_t x, int32_t y, int32_t formation,
    int32_t mode) /* 0x004B6400 */
{
    PharaohWindowsSimulation *s = data;
    (void)pharaoh_windows_simulation_bind_legion_orders(s, &s->naval_orders);
    (void)pharaoh_formation_legion_move_to_native(&s->naval_orders, x, y, formation,
        (uint8_t)mode);
}

static int32_t ship_nearest_enemy(void *data, int32_t walker, int32_t distance) /* 0x004BCD60 */
{
    PharaohWindowsSimulation *s = data;
    const PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    return pharaoh_windows_ship_nearest_enemy(s->saved->view.walkers, &s->projectile_path,
        &s->g.ranged_limit, &s->g.distance_x, &s->g.distance_y, surface->area_x, surface->area_y,
        walker, distance);
}

static uint32_t ship_water_next(void *data, int32_t x, int32_t y, int32_t size) /* 0x004806C0 */
{
    return gen_water_next(data, x, y, (uint32_t)size);
}

static uint32_t ship_general_direction(void *data, int32_t x, int32_t y, int32_t to_x, int32_t to_y)
{
    return naval_direction(data, x, y, to_x, to_y); /* 0x0051CBA0 */
}

static void ship_flood_move(void *data, void *world, int32_t walker) /* 0x004BE4A0 */
{
    (void)world;
    pharaoh_flood_move_walker_to_dry_tile(&SIM(data)->flood_end, walker);
}

static void ship_transport_sink(void *data, int32_t walker) /* 0x004A46F0 */
{
    pharaoh_transport_sink(&SIM(data)->naval_transport, walker);
}

static void ship_wait_at_building(void *data, int32_t walker, int32_t building, int32_t *moving) /* 0x004A4770 */
{
    (void)moving;
    pharaoh_fishing_wait_at_building(&SIM(data)->dock_export, walker, building);
}

#define SHIP_STEP(name, function, context) \
    static void name(void *data, int32_t walker, int32_t *moving) \
    { function(&SIM(data)->context, walker, moving); }
SHIP_STEP(ship_move_to_dock, pharaoh_boat_move_to_dock, boat_dock)            /* 0x004A4950 */
SHIP_STEP(ship_evade, pharaoh_boat_evade, boat_dock)                          /* 0x004A4A80 */
SHIP_STEP(ship_sail_to_dock, pharaoh_transport_sail_to_dock, naval_transport) /* 0x004A4C40 */
SHIP_STEP(ship_sail_to_legion, pharaoh_transport_sail_to_legion, naval_transport) /* 0x004A4D00 */
SHIP_STEP(ship_sail_to_landing, pharaoh_transport_sail_to_landing, naval_transport) /* 0x004A4E10 */
SHIP_STEP(ship_wait_at_wharf, pharaoh_warship_wait_at_wharf_live, warship_helpers) /* 0x004A58E0 */
SHIP_STEP(ship_sail_to_destination, pharaoh_warship_sail_to_destination, naval) /* 0x004A6890 */
SHIP_STEP(ship_move_to_attack, pharaoh_warship_move_to_attack, naval)         /* 0x004A6160 */
SHIP_STEP(ship_patrol, pharaoh_warship_patrol_live, warship_patrol)           /* 0x004A6300 */
SHIP_STEP(ship_warship_evade, pharaoh_warship_evade, naval)                   /* 0x004A6970 */
SHIP_STEP(ship_return_to_dock, pharaoh_warship_return_to_dock_live, warship_helpers) /* 0x004A6B40 */
SHIP_STEP(ship_attack_ship, pharaoh_warship_attack_ship, naval)               /* 0x004A6D40 */
#undef SHIP_STEP

static void ship_docked(void *data, int32_t walker) /* 0x004A4F60 */
{
    pharaoh_transport_docked(&SIM(data)->naval_transport, walker);
}

static void ship_fire(void *data, int32_t walker) /* 0x004A6BF0 */
{
    pharaoh_warship_fire_at_enemy_live(&SIM(data)->warship_helpers, walker);
}

static void ship_face_enemy(void *data, int32_t walker) /* 0x004A6CC0 */
{
    pharaoh_warship_face_enemy_live(&SIM(data)->warship_helpers, walker);
}

static void ship_refresh_route(void *data, int32_t walker) /* 0x004B3340 */
{
    (void)pharaoh_walker_peek_route_direction_live(&SIM(data)->warship_helpers, walker);
}

static void transport_ship_action(void *data)
{
    pharaoh_walker_transport_ship_action_live(&SIM(data)->transport_ship);
}

static void warship_action(void *data)
{
    pharaoh_walker_warship_action_live(&SIM(data)->warship);
}

static void bind_ships(PharaohWindowsSimulation *s, const int32_t (*groups)[2])
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    const uint8_t *exit_x = SCENARIO_CELL(s, river_entry_x), *exit_y = SCENARIO_CELL(s, river_entry_y);
    uint8_t *route_bytes = native(s, PHARAOH_SCENE_NATIVE_ROUTE_BYTES, 500000);
    const PharaohWalkerTypeProperties *properties =
        (const PharaohWalkerTypeProperties *)(const void *)s->host->figure_models; /* 0x007090CC */
    const int32_t *stats = (const int32_t *)(const void *)
        ((const uint8_t *)s->host->figure_models + 4); /* 0x007090D0 */
    if (exit_x == NULL || exit_y == NULL || route_bytes == NULL || s->naval.walkers == NULL ||
        s->naval_transport.walkers == NULL || s->flood_end.walkers == NULL ||
        s->dock_export.walkers == NULL || s->allocation.repair_queue == NULL) return;
    s->naval_transport.detach_from_tile = walker_detach_tile;   /* 0x004B5420 */
    s->naval_transport.attach_to_tile = tick_attach;            /* 0x004B52F0 */
    s->naval_transport.wait_tick = gatherer_wait;               /* 0x004B1D50 */
    s->naval_transport.calculate_figures = army_figures;        /* 0x004B7C80 */
    s->naval_transport.dock_order_rank = ship_order_rank;       /* 0x004069E0 */
    s->naval_transport.find_best_dock = ship_best_dock;         /* 0x00406A30 */
    s->naval_transport.assign_dock = ship_assign_dock;          /* 0x004A45D0 */
    s->naval_transport.enqueue_for_building = ship_enqueue;     /* 0x004A4340 */
    s->naval_transport.land_farthest_on_line = transport_land_line;
    s->naval_transport.nearest_free_land = walker_nearest;      /* 0x004AD880 */
    s->naval_transport.legion_move_to = transport_legion_move;
    s->naval_transport.find_nearest_enemy = ship_nearest_enemy; /* 0x004BCD60 */
    s->naval_transport.target_direction = soldier_target_direction; /* 0x0051CD80 */
    s->boat_dock = (PharaohBoatDockContext){.walkers = v->walkers, .properties = properties,
        .buildings = (PharaohBoatDockBuilding *)(void *)v->buildings,
        .map_result_x = surface->area_x, .map_result_y = surface->area_y, .user_data = s,
        .move_ticks = gatherer_move, .remove_route = walker_detach_slot, .is_docked = naval_docked,
        .water_tile_next_to = ferry_water_next_to, .find_closest = naval_closest,
        .general_direction = ship_general_direction, .pick_escape_point = naval_escape};
    s->warship_helpers = (PharaohWarshipHelpersLive){.user_data = s,
        .water_tile_next_to = ship_water_next, .detach_slot = walker_detach_slot,
        .update_boat_speed = naval_move_ship, .order_rank = ship_order_rank,
        .find_best_dock = ship_best_dock, .assign_dock = ship_assign_dock, .enqueue = ship_enqueue,
        .find_enemy = ship_find_enemy, .fire_projectile = hunter_projectile,
        .nearest_enemy = ship_nearest_enemy, .target_direction = soldier_target_direction,
        .general_direction = naval_direction, .result_x = surface->area_x,
        .result_y = surface->area_y, .walker_type_stats = stats, .route_bytes = route_bytes,
        .buildings = v->buildings, .walkers = v->walkers};
    s->warship_patrol = (PharaohWarshipPatrolLive){.walkers = v->walkers, .properties = properties,
        .projectiles = &s->projectiles, .slot_walkers = s->ferry.slot_walkers,
        .distance_dx = &s->g.distance_x, .distance_dy = &s->g.distance_y,
        .enemy_x = result_cell_x(s), .enemy_y = result_cell_y(s),
        .enemy_best_distance = &s->g.ranged_limit, .user_data = s, .move_ship = naval_move_ship,
        .move_to_attack = ship_move_to_attack};
    s->transport_ship = (PharaohTransportShipLive){.user_data = s,
        .flood_move_to_dry = ship_flood_move, .water_tile_next_to = ferry_water_next_to,
        .scale_to_percent = naval_percent, .assign_dock = ship_assign_dock,
        .sink = ship_transport_sink, .wait_at_building = ship_wait_at_building,
        .move_to_dock = ship_move_to_dock, .evade = ship_evade,
        .sail_to_dock = ship_sail_to_dock, .sail_to_legion = ship_sail_to_legion,
        .sail_to_landing = ship_sail_to_landing, .docked = ship_docked,
        .move_ticks = gatherer_move, .remove_route = walker_detach_slot,
        .sweep_has_passed = ferry_swept, .flood_world = s->flood_end.world,
        .current_walker = s->walker_cycle.current_walker,
        .result_x = surface->area_x, .result_y = surface->area_y,
        .exit_point_x = exit_x, .exit_point_y = exit_y, .orientation = surface->orientation,
        .image_direction = &s->g.walker_direction,
        .selected_transport = s->selected_transport != NULL ? s->selected_transport : &s->g.selected_transport,
        .selected_transport_active = s->transport_active != NULL ? s->transport_active : &s->g.transport_selected,
        .sail_image = &groups[73][0], .sink_image = &groups[74][0], .idle_image = &groups[75][0],
        .wreck_image = &groups[588][0], .marker_image = &groups[495][0],
        .swept_sail_image = &groups[702][0], .swept_sink_image = &groups[703][0],
        .swept_idle_image = &groups[704][0], .walker_type_stats = stats,
        .buildings = v->buildings, .walkers = v->walkers};
    s->warship = (PharaohWarshipLive){.user_data = s, .remove_route = walker_detach_slot,
        .water_tile_next_to = ferry_water_next_to, .scale_to_percent = naval_percent,
        .assign_dock = ship_assign_dock, .sink = naval_sink, .wait_at_wharf = ship_wait_at_wharf,
        .fire_at_enemy = ship_fire, .sail_to_destination = ship_sail_to_destination,
        .move_to_attack = ship_move_to_attack, .patrol = ship_patrol,
        .evade = ship_warship_evade, .return_to_dock = ship_return_to_dock,
        .face_enemy = ship_face_enemy, .attack_ship = ship_attack_ship,
        .move_ticks = gatherer_move, .refresh_route = ship_refresh_route,
        .current_walker = s->walker_cycle.current_walker,
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .players = (uint8_t *)(void *)v->players,
        .result_x = surface->area_x, .result_y = surface->area_y,
        .exit_point_x = exit_x, .exit_point_y = exit_y, .orientation = surface->orientation,
        .selected_warship = s->selected_warship != NULL ? s->selected_warship : &s->g.selected_warship,
        .selected_warship_active = s->warship_active != NULL ? s->warship_active : &s->g.warship_selected,
        .sail_image = &groups[180][0], .sink_image = &groups[181][0], .idle_image = &groups[182][0],
        .wreck_image = &groups[588][0], .marker_image = &groups[495][0],
        .walker_type_stats = stats, .buildings = v->buildings, .walkers = v->walkers};
    walker_actions[77] = transport_ship_action;
    walker_actions[78] = warship_action;
}

static int walker_generation_step(PharaohWindowsSimulation *s)
{
    const PharaohScenarioPlayerRuntime *player;
    if (!s->generation_bound) return 0;
    player = &s->saved->view.players[*s->tick.current_player];
    s->g.flood_state = pharaoh_mission_scene_flood_state(s->scene); /* 0x00D386D4 */
    s->gen_farm.day = *s->generation.market_tick;                     /* 0x0078D7C4 */
    s->gen_farm.flood_state = s->g.flood_state;
    memcpy(&s->gen_farm.osiris_double_farm_yield, &player->osiris_double_farm_yield, 4); /* 0x00EA6204 */
    pharaoh_walker_generation_live(&s->generation);
    return 1;
}
#undef SIM

/* ---- bazaar buyer, type 39 ---- */

static PharaohWindowsSimulation *buyer_owner;

static void buyer_find_sources(int32_t walker, int32_t building) /* 0x00456760 */
{
    pharaoh_bazaar_find_sources(&buyer_owner->bazaar_sources, &buyer_owner->bazaar_source_ops,
        walker, building);
}

static void buyer_shop(void *data, int32_t walker, int32_t bazaar, int32_t source) /* 0x00496060 */
{
    pharaoh_buyer_dispatch_and_choose_next(&((PharaohWindowsSimulation *)data)->buyer_next,
        walker, bazaar, source);
}

static void market_buyer_action(void *data)
{
    pharaoh_walker_market_buyer_action_live(&((PharaohWindowsSimulation *)data)->market_buyer);
}

static void bind_market_buyer(PharaohWindowsSimulation *s, const int32_t (*groups)[2],
    const PharaohBuildingStorageRecord *storages)
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    uint8_t *players = (uint8_t *)(void *)v->players;
    const PharaohMarketStorageSearchContext *m = &s->gen_market_search;
    if (m->slot_count == NULL || s->ferry.slot_walkers == NULL) return;
    buyer_owner = s;
    s->bazaar_sources = (PharaohBazaarSourceContext){.buildings = (uint8_t *)(void *)v->buildings,
        .walkers = (const uint8_t *)(const void *)v->walkers,
        .storages = (const uint8_t *)(const void *)storages + 4, /* 0x007900BC */
        .storage_count = m->slot_count, .players = players,
        .current_player = s->tick.current_player,
        .editor_active = &s->g.food_editor_active,
        .distance_x = m->distance_x, .distance_y = m->distance_y,
        .map_grid_start = m->grid_start, .counts = s->market_scratch.counts,
        .tiles = (int32_t (*)[4000])(void *)s->market_scratch.tiles,
        .sources = (int32_t (*)[4000])(void *)s->market_scratch.storages,
        .selected = s->market_scratch.nearest};
    s->bazaar_source_ops = (PharaohBazaarSourceOperations){.user_data = s,
        .storage_amount = cart_storage_amount, .nearest_tile = closest_road,
        .follow_link = cart_follow_link};
    s->buyer_load = (PharaohBuyerLoadContext){.walkers = v->walkers, .buildings = v->buildings,
        .bazaars = (const PharaohBazaarStockRecord *)(const void *)v->buildings,
        .players = (const PharaohBuyerPlayerStockpile *)(const void *)players,
        .current_player = s->tick.current_player, .create = &s->walker_create,
        .storage = &s->cart.stock,
        .granaries = (volatile PharaohHouseEconomyRecord *)(void *)v->buildings,
        .granary_banks = (volatile PharaohGranaryResourceBank *)(void *)
            v->players->granary_food_totals}; /* 0x00EA60AC */
    s->buyer_dispatch = (PharaohBuyerDispatchContext){.walkers = v->walkers,
        .slot_walkers = s->ferry.slot_walkers,
        .current_walker = s->walker_cycle.current_walker, .user_data = &s->buyer_load,
        .load_food = pharaoh_buyer_load_food_callback,
        .load_goods = pharaoh_buyer_load_goods_callback};
    s->buyer_destination = (PharaohBuyerDestinationContext){.walkers = v->walkers,
        .buildings = v->buildings, .road = pharaoh_mission_scene_road_access(s->scene)};
    s->buyer_next = (PharaohBuyerNextStopBindings){.dispatch = &s->buyer_dispatch,
        .destination = &s->buyer_destination, .buildings = v->buildings,
        .source_by_resource = s->market_scratch.nearest, .release_previous = buyer_find_sources};
    s->market_buyer = (PharaohMarketBuyerLive){.user_data = s, .melee = walker_melee,
        .corpse_tick = gatherer_wait, .move = gatherer_move, .detach_slot = walker_detach_slot,
        .queued_for_ferry = cart_ferry, .shop = buyer_shop,
        .current_walker = s->walker_cycle.current_walker,
        .orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .image_groups = groups, .corpse_offsets = walker_corpse_offsets,
        .walker_type_stats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figure_models + 4), /* 0x007090D0 */
        .buildings = v->buildings, .walkers = v->walkers};
    walker_actions[39] = market_buyer_action;
}

static void bind_traders(PharaohWindowsSimulation *s, const int32_t (*groups)[2],
    const PharaohBuildingStorageRecord *storages)
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    int32_t *exportable = native(s, PHARAOH_SCENE_NATIVE_RESOURCE_EXPORTABLE, 36u * 4u), *importable = native(s, PHARAOH_SCENE_NATIVE_RESOURCE_IMPORTABLE, 36u * 4u);
    s->trade_prices = native(s, PHARAOH_SCENE_NATIVE_RESOURCE_PRICES, 36u * 8u);
    if (s->trade_prices == NULL || s->walker_create.trader_records == NULL ||
        s->warehouse.buildings == NULL || s->storage_distance.difference_x == NULL) return;
    s->trade_checks = (PharaohWalkerPhraseContext){.walkers = v->walkers, .buildings = v->buildings,
        .players = (PharaohWalkerPhrasePlayer *)(void *)v->players,
        .current_player = s->tick.current_player, .models = s->host->building_models,
        .storages = storages,
        .traders = (const PharaohWalkerPhraseTrader *)(const void *)v->empire_cities, /* 0x0077DE00 */
        .route_limits = native(s, PHARAOH_SCENE_NATIVE_TRADE_LIMITS, 20u * 36u * 4u),
        .route_traded = native(s, PHARAOH_SCENE_NATIVE_TRADE_TRADED, 20u * 36u * 4u),
        .export_keep = pharaoh_mission_scene_export_keep(s->scene)}; /* 0x00775810 */
    if (s->trade_checks.route_limits == NULL || s->trade_checks.route_traded == NULL ||
        s->trade_checks.export_keep == NULL) return;
    s->trader_yard_ops = (PharaohTraderYardOperations){.user_data = s,
        .can_export = trade_can_export, .can_import = trade_can_import,
        .yard_can_import = trade_yard_can_import, .yard_can_export = trade_yard_can_export,
        .distance = warehouse_distance, .road_access = cart_road_access};
    s->trader_yard = (PharaohTraderYardContext){.buildings = (const uint8_t *)(const void *)v->buildings,
        .walkers = (const uint8_t *)(const void *)v->walkers,
        .players = (uint8_t *)(void *)v->players, .current_player = s->tick.current_player,
        .storage_policies = storages[0].resource_state, /* 0x007900C2 */
        .storage_slot_flags = &storages[0].empty_all, /* 0x007900C1 */
        .exportable = exportable != NULL ? exportable : s->trade_scratch[0],
        .importable = importable != NULL ? importable : s->trade_scratch[1],
        .road_x = surface->area_x, .road_y = surface->area_y};
    s->trader = (PharaohTraderWalkerLive){.user_data = s, .melee = walker_melee,
        .corpse_tick = gatherer_wait, .move = gatherer_move, .detach_slot = walker_detach_slot,
        .queued_for_ferry = cart_ferry, .yard_search = trader_yard,
        .storage_can_export = trader_can_export, .storage_can_import = trader_can_import,
        .trade_export = trader_export, .trade_import = trader_import,
        .record_bought = trader_bought, .record_sold = trader_sold,
        .current_walker = s->walker_cycle.current_walker,
        .result_x = surface->area_x, .result_y = surface->area_y,
        .players = (const uint8_t *)(const void *)v->players,
        .current_player = s->tick.current_player,
        .traders = (const uint8_t *)(const void *)v->empire_cities, /* 0x0077DE00 */
        .route_traded = (int32_t *)(uintptr_t)s->trade_checks.route_traded,
        .orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .image_groups = groups, .corpse_offsets = walker_corpse_offsets,
        .cart_offsets = warehouse_cart_offsets,
        .walker_type_stats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figure_models + 4), /* 0x007090D0 */
        .buildings = v->buildings, .walkers = v->walkers};
    /* Caravan export 0x0045D010 and import 0x0045D370: prices 0x005D2C48, the
       route rules, withdraw 0x0045B4D0 and delivery over the cart storage cells. */
    s->warehouse.prices = s->trade_prices;
    s->warehouse.trade_rules = &s->trade_checks;
    s->warehouse.withdraw = &s->cart.stock;
    s->warehouse.deliver = &s->cart.storage;
    walker_actions[19] = trade_caravan_action;
    walker_actions[58] = native_trader_action;
    bind_dock_pusher(s, groups, storages);
    bind_walker_generation(s, groups, storages, native(s, PHARAOH_SCENE_NATIVE_HIGHEST_BUILDING, 4),
        native(s, PHARAOH_SCENE_NATIVE_LEGION_COUNT, 4));
    bind_ships(s, groups);
    bind_market_buyer(s, groups, storages);
}

static void bind_cart(PharaohWindowsSimulation *s, const int32_t (*groups)[2])
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    const PharaohSavedGameGeometry *geometry = pharaoh_mission_scene_geometry(s->scene);
    const PharaohCityBuildingCounts *counts = pharaoh_mission_scene_counts(s->scene);
    struct PharaohFloodWorld *world = pharaoh_mission_scene_flood_world(s->scene);
    const int32_t *highest = native(s, PHARAOH_SCENE_NATIVE_HIGHEST_BUILDING, 4);
    const int32_t *legions = native(s, PHARAOH_SCENE_NATIVE_LEGION_COUNT, 4);
    const uint8_t *networks = pharaoh_mission_scene_road_regions(s->scene); /* 0x00A76AEC */
    const PharaohSceneRouting *routing = pharaoh_mission_scene_routing(s->scene);
    const PharaohBuildingStorageRecord *storages = native(s, PHARAOH_SCENE_NATIVE_STORAGE_RECORDS, 0xc4u);
    uint8_t *flags = native(s, PHARAOH_SCENE_NATIVE_TUTORIAL_FLAGS, 26);
    PharaohScenarioPlayerRuntime *const p0 = v->players; /* player 0 */
    if (surface == NULL || geometry == NULL || counts == NULL || world == NULL || highest == NULL ||
        legions == NULL || networks == NULL || routing == NULL || storages == NULL || flags == NULL ||
        s->lifecycle.road_access == NULL || s->walker_create.ferry_queues == NULL) return;
    s->cart.tutorial_flags = flags;
    s->cart.image = (PharaohCartImageContext){.walkers = v->walkers,
        .groups = (const PharaohCartImageGroup *)(const void *)groups,
        .default_image = &groups[116][0], .special_image = &groups[145][0]};
    s->cart.industry_ops = (PharaohIndustryDeliveryOperations){.user_data = s,
        .resource_blocked = production_resource_blocked, .nearest = cart_nearest,
        .road_access = cart_road_access};
    s->cart.industry = (PharaohIndustryDeliveryContext){.buildings = (uint8_t *)(void *)v->buildings,
        .highest_building = highest, .players = (const uint8_t *)(const void *)v->players,
        .current_player = s->tick.current_player, .map_grid_start = &geometry->grid_start,
        .candidate_count = &s->g.candidate_count, .candidate_tiles = s->g.candidate_tiles,
        .candidate_buildings = s->g.candidate_buildings,
        .road_x = surface->area_x, .road_y = surface->area_y,
        .workshop_count = (const int32_t *)(const void *)&counts->active[95], /* 0x007058B8 */
        .monument_sites = legions};
    s->cart.storage_ops = (PharaohStorageDestinationOperations){.user_data = s,
        .follow_link = cart_follow_link, .storage_amount = cart_storage_amount,
        .road_access = cart_road_access, .nearest = cart_nearest};
    s->cart.food_ops = (PharaohFoodDestinationOperations){.user_data = s,
        .granary_road_access = cart_granary_road_access, .nearest = cart_food_nearest};
    s->cart.food = (PharaohFoodDestinationContext){
        .base = {.buildings = (const uint8_t *)(const void *)v->buildings,
            .highest_building = highest,
            .storage_policies = storages[0].resource_state, /* 0x007900C2 */
            .model_workers = &s->host->building_models[0].laborers,        /* 0x00705EB8 */
            .understaffed = &s->cart.understaffed,
            .road_x = surface->area_x, .road_y = surface->area_y,
            .map_grid_start = &geometry->grid_start, .candidate_count = &s->g.candidate_count,
            .candidate_tiles = s->g.candidate_tiles,
            .candidate_buildings = s->g.candidate_buildings},
        .editor_active = native_or(s, PHARAOH_SCENE_NATIVE_FOOD_EDITOR, 4, &s->g.food_editor_active),
        .players = (const uint8_t *)(const void *)v->players,
        .current_player = s->tick.current_player, .walkers = (uint8_t *)(void *)v->walkers,
        .granaries = (uint8_t *)(void *)v->buildings};
    s->cart.destination = (PharaohDeliveryDestinationLive){.walkers = v->walkers, .user_data = s,
        .industry_city = cart_industry_city, .industry_delivery = cart_industry,
        .storage_delivery = cart_storage_yard, .food_delivery = cart_granary};
    s->cart.finish = (PharaohDeliveryFinishLive){.buildings = v->buildings,
        .destination = &s->cart.destination, .result_x = surface->area_x,
        .result_y = surface->area_y};
    s->cart.stock = (PharaohStorageWithdrawContext){.buildings = v->buildings,
        .withdrawn = (uint32_t *)(void *)p0->resources_withdrawn, .stored = (uint32_t *)(void *)p0->resources_stored,
        .tile_images = surface->image_ids, .pile_image_first = &s->host->sprite_tags[StoragePileTag].image_index,
        .extended_pile_image_first = &s->host->sprite_tags[StorageExtendedPileTag].image_index,
        .empty_image = &s->host->sprite_tags[StorageEmptyTag].image_index, .city_cursor = (int16_t *)(void *)&p0->storage_city_cursor};
    s->cart.storage = (PharaohCityUndoStorageContext){.buildings = v->buildings,
        .storages = storages, .highest_building_id = highest,
        .current_player = s->tick.current_player, .stock = &s->cart.stock};
    bind_warehouseman(s, groups, storages, highest, networks);
    bind_traders(s, groups, storages);
    s->cart.live = (PharaohCartPusherLive){.user_data = s, .melee = walker_melee,
        .corpse_tick = gatherer_wait, .cart_image = cart_image, .remove_route = walker_detach_slot,
        .choose_destination = cart_choose, .move_ticks = gatherer_move,
        .follow_link = cart_follow_link, .storage_deliver = cart_storage_deliver,
        .granary_add = cart_granary_add, .workshop_add = cart_workshop_add,
        .recruiter_add = cart_recruiter_add, .finish = cart_finish, .is_farm = cart_is_farm,
        .farm_occupied = cart_farm_occupied, .queued_for_ferry = cart_ferry,
        .current_walker = s->walker_cycle.current_walker, .orientation = surface->orientation,
        .image_direction = &s->g.walker_direction, .flood_state = &world->state,
        .understaffed = &s->cart.understaffed, .result_x = surface->area_x,
        .result_y = surface->area_y, .road_networks = networks,
        .land_routing = routing->citizen, /* 0x00EE0C50 */
        .players = (const uint8_t *)(const void *)v->players,
        .current_player = s->tick.current_player, .image_groups = groups,
        .corpse_offsets = walker_corpse_offsets,
        .walker_type_stats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figure_models + 4), /* 0x007090D0 */
        .buildings = v->buildings, .walkers = v->walkers};
    walker_actions[4] = cart_action;
}
#undef CART

/* ---- tax collector 7 (0x0048C2B0), architect 8 (0x0048C6A0) ---- */

static void tax_collector_action(void *data)
{
    pharaoh_walker_tax_collector_action_live(&((PharaohWindowsSimulation *)data)->cross_roamer);
}

static void architect_action(void *data)
{
    pharaoh_walker_architect_action_live(&((PharaohWindowsSimulation *)data)->cross_roamer);
}

static int32_t entertainer_venue(void *data, int32_t walker) /* 0x00467450 */
{
    return pharaoh_entertainer_determine_destination(
        &((PharaohWindowsSimulation *)data)->entertainer_venue, walker);
}

static void entertainer_show_days(void *data, int32_t walker) /* 0x00468530 */
{
    PharaohWindowsSimulation *s = data;
    pharaoh_entertainer_update_show_days(s->saved->view.walkers, s->saved->view.buildings, walker);
}

static void entertainer_action(void *data)
{
    pharaoh_walker_entertainer_action_live(&((PharaohWindowsSimulation *)data)->entertainer);
}

static void bind_cross_roamers(PharaohWindowsSimulation *s, const int32_t (*groups)[2])
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    const PharaohSceneRouting *routing = pharaoh_mission_scene_routing(s->scene);
    if (surface == NULL || routing == NULL) return;
    s->cross_roamer = (PharaohCrossCountryRoamerLive){.user_data = s, .melee = walker_melee,
        .corpse_tick = gatherer_wait, .road_within = criminal_road_within,
        .cross_country_setup = misc_cross_country, .cross_country_advance = spear_advance,
        .patrol_target = misc_patrol, .roam_ticks = roam_update, .move_ticks = gatherer_move,
        .current_walker = s->walker_cycle.current_walker, .result_x = surface->area_x,
        .result_y = surface->area_y, .building_grid = routing->building_ids,
        .orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .image_groups = groups, .corpse_offsets = walker_corpse_offsets,
        .walker_type_stats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figure_models + 4), /* 0x007090D0 */
        .buildings = v->buildings, .walkers = v->walkers};
    walker_actions[7] = tax_collector_action;
    walker_actions[8] = architect_action;
    {
        const int32_t *highest = native(s, PHARAOH_SCENE_NATIVE_HIGHEST_BUILDING, 4);
        const PharaohSavedGameGeometry *geometry = pharaoh_mission_scene_geometry(s->scene);
        if (highest == NULL || geometry == NULL || s->walker_create.ferry_queues == NULL) return;
        s->entertainer_venue = (PharaohEntertainerDestinationContext){.walkers = v->walkers,
            .buildings = v->buildings, .highest_building_id = highest,
            .small_list_count = native_or(s, PHARAOH_SCENE_NATIVE_WELL_COUNT, 4,
                &s->g.well_count), /* 0x0078D7F0 */
            .candidate_count = &s->g.candidate_count, .candidate_tiles = s->g.candidate_tiles,
            .candidate_buildings = s->g.candidate_buildings,
            .grid_origin = &geometry->grid_start, .routing = &s->land_routing, .user_data = s,
            .add_route_to_closest = cart_food_nearest};
        s->entertainer = (PharaohEntertainerLive){.user_data = s, .melee = walker_melee,
            .corpse_tick = gatherer_wait, .road_within = criminal_road_within,
            .cross_country_setup = misc_cross_country, .cross_country_advance = spear_advance,
            .find_venue = entertainer_venue, .update_show_days = entertainer_show_days,
            .remove_route = walker_detach_slot, .roam_ticks = roam_update,
            .move_ticks = gatherer_move, .queued_for_ferry = cart_ferry,
            .current_walker = s->walker_cycle.current_walker, .result_x = surface->area_x,
            .result_y = surface->area_y, .orientation = surface->orientation,
            .image_direction = &s->g.walker_direction, .image_groups = groups,
            .walker_type_stats = s->cross_roamer.walker_type_stats,
            .buildings = v->buildings, .walkers = v->walkers};
        walker_actions[15] = walker_actions[16] = walker_actions[17] = walker_actions[18] =
            walker_actions[105] = entertainer_action;
    }
}

static void bind_misc(PharaohWindowsSimulation *s, const int32_t (*groups)[2])
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    PharaohSceneRouting *routing = pharaoh_mission_scene_routing(s->scene);
    const int32_t *limit = native(s, PHARAOH_SCENE_NATIVE_MUMMY_LIMIT, 4), *plague = native(s, PHARAOH_SCENE_NATIVE_SOUND_COUNTDOWN_SECOND, 4);
    const int32_t *stats = (const int32_t *)(const void *)
        ((const uint8_t *)s->host->figure_models + 4); /* 0x007090D0 */
    if (limit == NULL || plague == NULL) return;
    s->misc_groups = groups;
    s->patrol = (PharaohGodEffectContext){
        .buildings = (PharaohGodEffectBuilding *)(void *)v->buildings,
        .walkers = (PharaohGodEffectWalker *)(void *)v->walkers,
        .road_map = pharaoh_mission_scene_access_map(s->scene),
        .map_width = &s->g.map_width, .map_height = &s->g.map_height};
    s->mummy = (PharaohMummyLive){.user_data = s, .corpse_tick = gatherer_wait,
        .create = naval_create, .init_roaming = misc_patrol, .melee = walker_melee,
        .road_within = criminal_road_within, .roam_ticks = roam_update,
        .random = s->host->game_random_generator,
        .current_walker = s->walker_cycle.current_walker,
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .mummy_limit = limit, .orientation = surface->orientation,
        .image_direction = &s->g.walker_direction, .walk_image = &groups[699][0],
        .death_image = &groups[700][0], .attack_image = &groups[701][0], .walkers = v->walkers};
    s->plague_citizen = (PharaohPlagueCitizenLive){.user_data = s,
        .road_within = criminal_road_within, .set_cross_country = misc_cross_country,
        .move_cross_country = spear_advance, .init_roaming = misc_patrol,
        .roam_ticks = roam_update, .current_walker = s->walker_cycle.current_walker,
        .result_x = result_cell_x(s), .result_y = result_cell_y(s),
        .orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .shadow_image = &groups[116][0], .citizen_image = &groups[242][0],
        .death_image = &groups[244][0], .corpse_offsets = walker_corpse_offsets,
        .building_grid = routing->building_ids, .buildings = v->buildings,
        .walkers = v->walkers};
    s->showman_retire = (PharaohShowmanRetireLive){
        .current_walker = s->walker_cycle.current_walker, .walkers = v->walkers};
    s->frog = (PharaohFrogLive){.user_data = s, .corpse_tick = gatherer_wait,
        .road_within = criminal_road_within, .move_ticks = gatherer_move,
        .remove_route = walker_detach_slot, .set_cross_country = misc_cross_country,
        .move_cross_country = spear_advance, .spawn_displaced = misc_displaced,
        .output_debug = misc_debug, .current_walker = s->walker_cycle.current_walker,
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .plague_countdown = plague, .result_x = result_cell_x(s),
        .result_y = result_cell_y(s), .orientation = surface->orientation,
        .image_direction = &s->g.walker_direction, .walk_image = &groups[681][0],
        .death_image = &groups[684][0], .corpse_offsets = walker_corpse_offsets,
        .walker_type_stats = stats, .random = s->host->game_random_generator,
        .buildings = v->buildings, .walkers = v->walkers};
    walker_actions[22] = protestor_action;
    walker_actions[97] = showman_retire_action;
    walker_actions[98] = plague_citizen_action;
    walker_actions[106] = frog_action;
    walker_actions[109] = mummy_action;
}

/* ---- constable 88 (0x004ABE40), magistrate 89 (0x004AC450), festival
   priest 91 (0x004ACEB0) ---- */

static int32_t law_first_target(void *data, int32_t x, int32_t y, const int32_t *offsets,
    int32_t count) /* 0x00518B30 */
{
    return pharaoh_map_routing_citizen_find_first_of_any(
        pharaoh_mission_scene_route_search(sim(data)->scene), x, y, offsets, count);
}

static void law_engage(void *data, int32_t walker) /* 0x0048E6F0 */
{
    PharaohWindowsSimulation *s = sim(data);
    const PharaohScenarioPlayerRuntime *player = &s->saved->view.players[*s->tick.current_player];
    int32_t breach;
    memcpy(&breach, &player->law_breach, sizeof breach); /* 0x00EA5DB4 */
    (void)pharaoh_constable_try_engage_enemy(s->saved->view.walkers, s->ferry.slot_walkers,
        walker, breach, (int32_t)*s->soldier_formations.totals[3], &s->g.enemy_count,
        &s->g.ranged_limit, s->g.enemy_ids, s->g.enemy_offsets, &s->g.distance_x,
        &s->g.distance_y, law_first_target, s);
}

static int32_t law_target_lost(void *data, int32_t walker) /* 0x004B46B0 */
{
    return (int32_t)pharaoh_walker_linked_target_valid(sim(data)->saved->view.walkers, walker);
}

static void constable_action(void *data)
{
    walker_sound_refresh(sim(data));
    pharaoh_walker_constable_action_live(&sim(data)->constable);
}

static void magistrate_action(void *data)
{
    walker_sound_refresh(sim(data));
    pharaoh_walker_magistrate_action_live(&sim(data)->magistrate);
}

static void festival_priest_action(void *data)
{
    PharaohWindowsSimulation *s = sim(data);
    const PharaohScenarioPlayerRuntime *player = &s->saved->view.players[*s->tick.current_player];
    s->festival_priest.festival_x = (const int32_t *)(const void *)&player->festival_square_x;
    s->festival_priest.festival_y = (const int32_t *)(const void *)&player->festival_square_y;
    pharaoh_walker_festival_priest_action_live(&s->festival_priest);
}

static void bind_law(PharaohWindowsSimulation *s, const int32_t (*groups)[2])
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    PharaohSceneRouting *routing = pharaoh_mission_scene_routing(s->scene);
    const uint8_t *models = (const uint8_t *)s->host->figure_models; /* 0x007090CC */
    if (s->soldier_formations.totals[3] == NULL ||
        pharaoh_mission_scene_route_search(s->scene) == NULL) return;
    s->constable = (PharaohConstableLive){.user_data = s, .look_for_criminals = law_engage,
        .play_sound = soldier_sound, .melee = walker_melee, .corpse_tick = gatherer_wait,
        .road_within = criminal_road_within, .set_cross_country = misc_cross_country,
        .move_cross_country = spear_advance, .init_roaming = misc_patrol,
        .roam_ticks = roam_update, .remove_route = walker_detach_slot,
        .move_ticks = gatherer_move, .target_lost = law_target_lost,
        .current_walker = s->walker_cycle.current_walker,
        .result_x = result_cell_x(s), .result_y = result_cell_y(s),
        .building_grid = routing->building_ids, .orientation = surface->orientation,
        .image_direction = &s->g.walker_direction, .walk_image = &groups[59][0],
        .death_image = &groups[60][0], .attack_image = &groups[61][0],
        .corpse_offsets = walker_corpse_offsets,
        .walker_type_stats = (const int32_t *)(const void *)(models + 4), /* 0x007090D0 */
        .buildings = v->buildings, .walkers = v->walkers};
    s->magistrate = (PharaohMagistrateLive){.common = s->constable,
        .walk_image = &groups[251][0], .death_image = &groups[252][0]};
    s->festival_priest = (PharaohFestivalPriestLive){.user_data = s, .move_ticks = gatherer_move,
        .remove_route = walker_detach_slot, .temple_god = tick_group, .crt_random = s->random,
        .current_walker = s->walker_cycle.current_walker, .orientation = surface->orientation,
        .image_direction = &s->g.walker_direction, .image_groups = &groups[0][0],
        .walker_type_speeds = &s->host->figure_models[0].speed, /* 0x007090EC */
        .buildings = v->buildings, .walkers = v->walkers};
    walker_actions[88] = constable_action;
    walker_actions[89] = magistrate_action;
    walker_actions[91] = festival_priest_action;
}

/* ---- sled 86 (0x004AB980), sled puller 96 (0x004AF2C0) ---- */

/* 0x005700F4, four rows of three grid offsets, read from the pinned EXE. */
static const int32_t monument_neighbor_offsets[12] = {
    458, 2, 456, 454, 456, -2, -458, -2, -456, -454, -456, 2};

/* 0x005DF72C */
static const char monument_follow_text[] = "follow_figure_closely following off pyramid\r\n";

static void monument_debug(const char *text) /* OutputDebugStringA */
{
    pharaoh_windows_diagnostic_log(text);
}

static int32_t sled_of_puller(void *data, int32_t walker, int32_t *depth) /* 0x004A34F0 */
{
    return pharaoh_walker_find_chain_type_55(sim(data)->saved->view.walkers, walker, depth);
}

static void sled_follow(void *data, int32_t walker, int32_t leader, int32_t steps,
    int32_t delay) /* 0x004B23C0 */
{
    pharaoh_walker_follow_closely_live(&sim(data)->follower, walker, leader, steps, delay);
}

static void sled_action(void *data)
{
    pharaoh_walker_sled_action_live(&sim(data)->sled);
}

static void sled_puller_action(void *data)
{
    pharaoh_walker_sled_puller_action_live(&sim(data)->sled_puller);
}

static void bind_sleds(PharaohWindowsSimulation *s, const int32_t (*groups)[2])
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    PharaohSceneRouting *routing = pharaoh_mission_scene_routing(s->scene);
    const PharaohSavedGameGeometry *geometry = pharaoh_mission_scene_geometry(s->scene);
    const int32_t *style = pharaoh_mission_scene_pyramid_style(s->scene); /* 0x005E4EF4 */
    if (style == NULL) return;
    s->monument_motion = (PharaohMonumentWorkerMotionContext){.walkers = v->walkers,
        .buildings = v->buildings, .current_walker_id = s->walker_cycle.current_walker,
        .tile_chains = &s->tile_chain,
        .map_origin = (const uint32_t *)(const void *)&geometry->grid_start,
        .view_orientation = (const uint32_t *)(const void *)surface->orientation,
        .pyramid_style = (const uint32_t *)(const void *)style,
        .building_id_grid = routing->building_ids, .neighbor_offsets = monument_neighbor_offsets,
        .pyramid_part_counts = pharaoh_pyramid_part_counts,
        .mastaba_part_counts = pharaoh_mastaba_part_counts,
        .pyramid_shapes = (const int32_t *)(const void *)
            &pharaoh_pyramid_image_initial_data.regular[0][0], /* 0x005E4EF8 */
        .mastaba_shapes = (const int32_t *)(const void *)
            &pharaoh_pyramid_image_initial_data.mastaba[0][0]}; /* 0x005E6578 */
    s->follower = (PharaohFollowerLive){.walkers = v->walkers, .chain = &s->tile_chain,
        .monument = &s->monument_motion, .map_base = &geometry->grid_start,
        .terrain = v->terrain, .bridge = v->building_damage_grid, /* 0x00ADC36C */
        .debug_text = monument_follow_text, .debug = monument_debug};
    s->sled = (PharaohSledLive){.user_data = s, .sled_of_puller = sled_of_puller,
        .follow_closely = sled_follow, .current_walker = s->walker_cycle.current_walker,
        .orientation = surface->orientation, .image_groups = &groups[0][0], .walkers = v->walkers};
    s->sled_puller = (PharaohSledPullerLive){.user_data = s, .sled_of_puller = sled_of_puller,
        .follow_closely = sled_follow, .current_walker = s->walker_cycle.current_walker,
        .orientation = surface->orientation, .pull_image = &groups[160][0],
        .walk_image = &groups[161][0], .walkers = v->walkers};
    walker_actions[86] = sled_action;
    walker_actions[96] = sled_puller_action;
}

/* ---- guild builders: carpenter 79 (0x004A7600), bricklayer 80 (0x004A7EA0),
   stonemason 81 (0x004A8800) ---- */

/* Constant delays at 0x005E4EE8/0x005E4EEC/0x005E4EF0; the pinned executable
   only reads them. */
static const int32_t guild_build_delays[3] = {41, 69, 40};

/* The native qsort compare 0x004F24B0 and the pyramid finder 0x004F0190 take
   no context; they read the simulation's globals. */
static PharaohWindowsSimulation *guild_builder_simulation;

static int frontier_compare(const void *left, const void *right) /* 0x004F24B0 */
{
    PharaohWindowsSimulation *s = guild_builder_simulation;
    const PharaohPyramidSummaryContext *summary = s->pyramid_selection.summary;
    return pharaoh_pyramid_frontier_compare(&s->frontier_sort, s->saved->view.buildings,
        (uint32_t)*summary->style,
        (const PharaohMonumentLayoutPair *)(const void *)
            &pharaoh_pyramid_work_words[PHARAOH_PYRAMID_WORK_PYRAMID_PAIRS],
        (const PharaohMonumentLayoutPair *)(const void *)
            &pharaoh_pyramid_work_words[PHARAOH_PYRAMID_WORK_MASTABA_PAIRS],
        left, right);
}

static void frontier_sort(void *data, int32_t *parts, uint32_t count) /* 0x00562069 */
{
    guild_builder_simulation = data;
    pharaoh_crt_qsort(parts, count, sizeof parts[0], frontier_compare);
}

static int32_t builder_find_job(void *data, int32_t x, int32_t y, int32_t walker) /* 0x004BC140 */
{
    return pharaoh_laborer_find_monument_job(&((PharaohWindowsSimulation *)data)->laborer_dispatch,
        x, y, walker);
}

static int32_t pyramid_assign(void *data, int32_t a, int32_t b, int32_t walker,
    int32_t mode) /* 0x004EFE30 */
{
    return pharaoh_pyramid_assign_worker(&((PharaohWindowsSimulation *)data)->pyramid_assign,
        a, b, walker, mode);
}

static int32_t bricklayer_find_job(void *data, int32_t x, int32_t y, int32_t walker) /* 0x004BC480 */
{
    return pharaoh_pyramid_dispatch_worker_mode0(
        &((PharaohWindowsSimulation *)data)->pyramid_dispatch, x, y, walker);
}

static int32_t priority_pyramid(int32_t x, int32_t y, int32_t walker) /* 0x004F0190 */
{
    return pharaoh_pyramid_assign_worker_mode1(&guild_builder_simulation->pyramid_dispatch,
        x, y, walker);
}

static int32_t priority_tomb_e5(void *data, int32_t x, int32_t y, int32_t walker) /* 0x00545BE0 */
{
    PharaohWindowsSimulation *s = data;
    (void)x; (void)y;
    return pharaoh_tomb_find_work_e5(&s->monument_laborer, &s->tomb_jobs[0], walker);
}

static int32_t priority_tomb_ea(void *data, int32_t x, int32_t y, int32_t walker) /* 0x005590C0 */
{
    PharaohWindowsSimulation *s = data;
    (void)x; (void)y;
    return pharaoh_tomb_find_work_ea(&s->monument_laborer, &s->tomb_jobs[1], walker);
}

static int32_t priority_tomb_eb(void *data, int32_t x, int32_t y, int32_t walker) /* 0x00556430 */
{
    PharaohWindowsSimulation *s = data;
    (void)x; (void)y;
    return pharaoh_tomb_find_work_eb(&s->monument_laborer, &s->tomb_jobs[2], walker);
}

static int32_t priority_tomb_ec(void *data, int32_t x, int32_t y, int32_t walker) /* 0x0054FB40 */
{
    PharaohWindowsSimulation *s = data;
    (void)x; (void)y;
    return pharaoh_tomb_find_work_ec(&s->monument_laborer, &s->tomb_jobs[3], walker);
}

static int32_t stonemason_find_job(void *data, int32_t x, int32_t y, int32_t walker) /* 0x004BC1E0 */
{
    guild_builder_simulation = data;
    return pharaoh_laborer_find_priority_job(&((PharaohWindowsSimulation *)data)->laborer_priority,
        x, y, walker);
}

static void builder_reset_travel(void *data, int32_t walker) /* 0x004F1CB0 */
{
    PharaohWindowsSimulation *s = data;
    pharaoh_monument_worker_reset_travel(s->saved->view.walkers, s->saved->view.building_ids, walker);
}

static int32_t builder_advance_travel(void *data, int32_t walker, int32_t amount) /* 0x004F1D10 */
{
    return pharaoh_monument_worker_advance_travel(&((PharaohWindowsSimulation *)data)->monument_motion,
        walker, (int16_t)amount);
}

static void builder_snap(void *data, int32_t walker) /* 0x004F2410 */
{
    pharaoh_monument_worker_snap_to_target(&((PharaohWindowsSimulation *)data)->monument_motion, walker);
}

static void builder_ramp(void *data, int32_t walker, int32_t mode, int32_t failed,
    int32_t ready) /* 0x004F04D0 */
{
    pharaoh_pyramid_walker_walk_on_ramp(&((PharaohWindowsSimulation *)data)->pyramid_selection,
        walker, mode, (uint8_t)failed, (uint8_t)ready);
}

static void builder_select_piece(void *data, int32_t walker, int32_t refresh, int32_t failed,
    int32_t ready, int32_t travelling) /* 0x004F0EF0 */
{
    pharaoh_pyramid_worker_select_piece(&((PharaohWindowsSimulation *)data)->pyramid_selection,
        walker, (uint8_t)refresh, (uint8_t)failed, (uint8_t)ready, (uint8_t)travelling);
}

static void stonemason_arrive(void *data, int32_t walker) /* 0x004F2230 */
{
    pharaoh_pyramid_stonemason_arrive_part(&((PharaohWindowsSimulation *)data)->pyramid_selection,
        walker);
}

static void builder_pyramid_work(void *data, int32_t part, int32_t walker) /* 0x004EF3A0 */
{
    PharaohWindowsSimulation *s = data;
    pharaoh_pyramid_carpenter_work_tick(&s->pyramid_construction, s->saved->view.walkers, part,
        walker);
}

static void builder_block_work(void *data, int32_t part, int32_t walker) /* 0x004EEB60 */
{
    pharaoh_pyramid_block_work_tick_live(&((PharaohWindowsSimulation *)data)->block_work, part,
        walker);
}

static void builder_temple_work(void *data, int32_t a, int32_t b, int32_t phase) /* 0x004EEF10 */
{
    pharaoh_pyramid_temple_worker_live(&((PharaohWindowsSimulation *)data)->temple_worker, a, b,
        (uint8_t)phase);
}

static void builder_sphinx_work(void *data, int32_t building, int32_t walker,
    int32_t phase) /* 0x00420130 */
{
    PharaohWindowsSimulation *s = data;
    (void)building;
    s->sphinx_work.stage = &s->saved->view.players[*s->tick.current_player].sphinx_stage;
    pharaoh_sphinx_walker_work_tick(&s->sphinx_work, walker, (uint8_t)phase);
}

static void builder_obelisk_work(void *data, int32_t building, int32_t walker,
    int32_t phase) /* 0x004E5D10 */
{
    pharaoh_obelisk_walker_work_tick(&((PharaohWindowsSimulation *)data)->obelisk_work, building,
        walker, (uint8_t)phase);
}

/* Monument object vtable +0x20: library 0x0040EB90, caesareum 0x00417490 and
   lighthouse 0x004E6AE0. */
static void builder_work_tile(void *data, void *object, int32_t building, int32_t *x, int32_t *y)
{
    PharaohWindowsSimulation *s = data;
    const PharaohBuildingTypeRecord *buildings = s->saved->view.buildings;
    if (object == &s->complex_jobs[2])
        (void)pharaoh_library_work_tile(buildings, (const PharaohLibraryEntranceDefinition *)(const void *)
            &s->monument_images->library_object.parts[0].preserved_word_2, building, x, y); /* 0x006FD62C */
    else if (object == &s->complex_jobs[0])
        (void)pharaoh_caesareum_work_tile(buildings,
            *pharaoh_mission_scene_surface(s->scene)->orientation, building, x, y);
    else if (object == &s->complex_jobs[1])
        (void)pharaoh_lighthouse_work_tile(buildings, building, x, y);
}

static void builder_caesareum_spot(void *data, int32_t building, int32_t walker,
    uint8_t done) /* 0x00420E20 */
{
    pharaoh_caesareum_walker_work_tick_spot(&((PharaohWindowsSimulation *)data)->complex_spots[0],
        building, walker, done);
}

static void builder_lighthouse_spot(void *data, int32_t building, int32_t walker,
    uint8_t done) /* 0x00421120 */
{
    pharaoh_lighthouse_walker_work_tick_spot(&((PharaohWindowsSimulation *)data)->complex_spots[1],
        building, walker, done);
}

static void builder_library_spot(void *data, int32_t building, int32_t walker,
    uint8_t done) /* 0x004207E0 */
{
    pharaoh_library_walker_work_tick_spot(&((PharaohWindowsSimulation *)data)->complex_spots[2],
        building, walker, done);
}

static void builder_unbound_work(const char *monument)
{
    char line[96];
    snprintf(line, sizeof line, "LostTomb: %s work skipped (monument context unbound)\n", monument);
    pharaoh_windows_diagnostic_log(line);
}

static void builder_sun_temple_work(void *data, int32_t building, int32_t walker,
    int32_t phase) /* 0x00541DE0 */
{
    PharaohWindowsSimulation *s = data;
    if (s->sun_temple_work.images == NULL) {
        builder_unbound_work("sun temple");
        return;
    }
    pharaoh_sun_temple_walker_work_tick(&s->sun_temple_work, building, walker, (uint8_t)phase);
}

static void builder_mausoleum_work(void *data, int32_t building, int32_t walker,
    int32_t phase) /* 0x004E0050 */
{
    PharaohWindowsSimulation *s = data;
    if (s->monument_images == NULL) {
        builder_unbound_work("mausoleum");
        return;
    }
    pharaoh_mausoleum_walker_work_tick(&s->monument_images->mausoleum, building, walker, (uint8_t)phase);
}

static void builder_complex_work(void *data, void *object, int32_t building, int32_t walker,
    int32_t phase, const char *name,
    void (*tick)(PharaohMonumentStageContext *, void *, int32_t, int32_t, uint8_t))
{
    PharaohWindowsSimulation *s = data;
    if (s->monument_stage.caesareum_parts == NULL || s->monument_stage.get_work_tile == NULL) {
        builder_unbound_work(name);
        return;
    }
    tick(&s->monument_stage, object, building, walker, (uint8_t)phase);
}

static void builder_caesareum_work(void *data, void *object, int32_t building, int32_t walker,
    int32_t phase) /* 0x00417940 */
{
    builder_complex_work(data, object, building, walker, phase, "caesareum",
        pharaoh_caesareum_walker_work_tick);
}

static void builder_lighthouse_work(void *data, void *object, int32_t building, int32_t walker,
    int32_t phase) /* 0x004E6E70 */
{
    builder_complex_work(data, object, building, walker, phase, "lighthouse",
        pharaoh_lighthouse_walker_work_tick);
}

static void builder_library_work(void *data, void *object, int32_t building, int32_t walker,
    int32_t phase) /* 0x0040F0D0 */
{
    builder_complex_work(data, object, building, walker, phase, "library",
        pharaoh_library_walker_work_tick);
}

static void builder_abu_simbel_work(void *data, void *object, int32_t building, int32_t walker,
    int32_t phase) /* 0x00401F50 */
{
    (void)object;
    pharaoh_abu_simbel_walker_work_tick(&((PharaohWindowsSimulation *)data)->abu_simbel_work,
        building, walker, (uint8_t)phase);
}

static void builder_abu_simbel_find(void *data, void *object, int32_t x, int32_t y, int32_t walker,
    int32_t mode) /* 0x00401ED0 */
{
    (void)object; (void)x; (void)y;
    (void)pharaoh_abu_simbel_find_building_for_walker(
        &((PharaohWindowsSimulation *)data)->monument_laborer, walker, (uint8_t)mode);
}

static void builder_royal_tomb_work(void *data, void *object, int32_t building, int32_t walker,
    int32_t phase) /* 0x00547E20 */
{
    pharaoh_royal_tomb_walker_work_tick(&((PharaohWindowsSimulation *)data)->monument_stage,
        object, building, walker, (uint8_t)phase);
}

static void builder_queue_refresh(void *data, int32_t building) /* 0x004F60D0 */
{
    pharaoh_pyramid_queue_surface_refresh(
        pharaoh_mission_scene_surface(((PharaohWindowsSimulation *)data)->scene), building);
}

static void builder_publish_refresh(void *data) /* 0x004F6130 */
{
    pharaoh_pyramid_publish_surface_queue(
        pharaoh_mission_scene_surface(((PharaohWindowsSimulation *)data)->scene));
}

static uint8_t caesareum_blocked(void *self, int32_t building) /* vtable +0x24, 0x00417590 */
{
    PharaohWindowsSimulation *s = self;
    return pharaoh_caesareum_monument_worker_active(s->saved->view.buildings, s->saved->view.walkers,
        building);
}

static uint8_t lighthouse_blocked(void *self, int32_t building) /* vtable +0x24, 0x004E6B20 */
{
    PharaohWindowsSimulation *s = self;
    return pharaoh_lighthouse_monument_worker_active(s->saved->view.buildings, s->saved->view.walkers,
        building);
}

static uint8_t abu_simbel_blocked(void *self, int32_t building) /* vtable +0x24, 0x00401B40 */
{
    PharaohWindowsSimulation *s = self;
    return pharaoh_abu_simbel_monument_worker_active(s->saved->view.buildings,
        s->saved->view.walkers, building);
}

static uint8_t library_blocked(void *self, int32_t building) /* vtable +0x24, 0x0040EC20 */
{
    PharaohWindowsSimulation *s = self;
    return pharaoh_library_monument_worker_active(s->saved->view.buildings, s->saved->view.walkers,
        building);
}

static void carpenter_action(void *data)
{
    pharaoh_walker_carpenter_action_live(&((PharaohWindowsSimulation *)data)->carpenter);
}

static void bricklayer_action(void *data)
{
    pharaoh_walker_bricklayer_action_live(&((PharaohWindowsSimulation *)data)->bricklayer);
}

static void stonemason_action(void *data)
{
    pharaoh_walker_stonemason_action_live(&((PharaohWindowsSimulation *)data)->stonemason);
}

static void laborer_action(void *data)
{
    pharaoh_walker_laborer_action_live(&((PharaohWindowsSimulation *)data)->laborer);
}

static int32_t laborer_create(void *data, int32_t owner, int32_t type, int32_t x, int32_t y,
    int32_t direction) /* 0x004B4800 */
{
    return create_walker(data, (uint8_t)owner, type, x, y, (int8_t)direction);
}

static void laborer_arrive_at_farm(void *data, int32_t walker) /* 0x004BF920 */
{
    PharaohWindowsSimulation *s = data;
    const int32_t *locusts = (const int32_t *)(const void *)s->saved->destinations[40];
    pharaoh_laborer_arrive_at_farm(s->saved->view.walkers, s->saved->view.buildings,
        (const PharaohBuildingModelRecord *)(const void *)s->host->building_models,
        locusts != NULL ? *locusts : 0, walker);
}

static void laborer_tomb_parts(void *data, void *tomb, int32_t site) /* 0x00547B60 */
{
    pharaoh_royal_tomb_update_part_images(&((PharaohWindowsSimulation *)data)->monument_stage,
        tomb, site);
}

static void laborer_storage_return(void *data, int32_t player, int32_t building,
    int32_t resource, int32_t amount) /* 0x0045B2A0 */
{
    (void)cart_storage_deliver(data, player, building, resource, amount);
}

static uint8_t laborer_pyramid_active(void *data, int32_t building) /* 0x004EEA10 */
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_pyramid_worker_claim_active(s->laborer_jobs.summary, building);
}

static uint8_t laborer_sun_temple_active(void *data, int32_t building) /* 0x00542110 */
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_sun_temple_monument_worker_active(s->saved->view.buildings,
        s->saved->view.walkers, building);
}

static uint8_t laborer_mausoleum_active(void *data, int32_t building) /* 0x004E0530 */
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_mausoleum_monument_worker_active(s->saved->view.buildings,
        s->saved->view.walkers, building);
}

static void laborer_layout_target(void *data, int32_t walker, int32_t building) /* 0x004F3000 */
{
    (void)gen_pyramid_target(data, walker, building);
}

static void laborer_pair_with_mason(void *data, int32_t walker) /* 0x004F2CF0 */
{
    pharaoh_pyramid_laborer_pair_with_mason(&((PharaohWindowsSimulation *)data)->pyramid_selection,
        walker);
}

static uint8_t laborer_partner_working(void *data, int32_t walker) /* 0x004A9730 */
{
    return pharaoh_laborer_partner_is_working(&((PharaohWindowsSimulation *)data)->laborer_jobs,
        walker);
}

static uint8_t laborer_route_has_gap(void *data, int32_t walker) /* 0x004F2BA0 */
{
    PharaohWindowsSimulation *s = data;
    const PharaohPyramidSummaryContext *summary = s->laborer_jobs.summary;
    return pharaoh_monument_worker_route_has_gap(s->saved->view.walkers, s->saved->view.buildings,
        s->saved->view.building_ids, walker, (uint32_t)*summary->style, summary->part_counts,
        summary->mastaba_part_counts);
}

static uint8_t laborer_level_tile(void *data, int32_t building, int32_t *x, int32_t *y,
    int32_t flag) /* 0x004F3370 */
{
    return gen_level_tile(data, building, x, y, (uint8_t)flag);
}

/* The laborer tests only AL of 0x004F4320, so the zero-extended level-tile
   result is enough here. */
static uint32_t laborer_level_tile_eax(void *data, int32_t building, int32_t *x, int32_t *y,
    uint8_t flag)
{
    return gen_level_tile(data, building, x, y, flag);
}

static uint8_t laborer_retarget(void *data, int32_t walker) /* 0x004F4320 */
{
    PharaohWindowsSimulation *s = data;
    const PharaohPyramidRetargetLive c = {s->saved->view.walkers, s->saved->view.buildings,
        &pharaoh_mission_scene_geometry(s->scene)->grid_start, s->saved->view.building_ids,
        laborer_level_tile_eax, s};
    return (uint8_t)pharaoh_pyramid_retarget_worker(&c, walker);
}

static int32_t laborer_waiting_mason(void *data, int32_t building, int32_t flag) /* 0x004F29E0 */
{
    return gen_waiting_mason(data, building, (uint8_t)flag);
}

static void laborer_begin_travel(void *data, int32_t walker, int32_t building, int32_t position,
    int32_t select) /* 0x004F02F0 */
{
    pharaoh_monument_worker_begin_travel(&((PharaohWindowsSimulation *)data)->monument_motion,
        walker, building, (uint16_t)position, (uint8_t)select);
}

static uint8_t laborer_advance_travel(void *data, int32_t walker, int32_t amount) /* 0x004F1D10 */
{
    return (uint8_t)builder_advance_travel(data, walker, amount);
}

static void laborer_deliver_block(void *data, int32_t walker) /* 0x004F2960 */
{
    pharaoh_pyramid_laborer_deliver_block(&((PharaohWindowsSimulation *)data)->pyramid_selection,
        walker);
}

static void laborer_sun_temple_find(void *data, int32_t x, int32_t y, int32_t walker) /* 0x00542A80 */
{
    (void)x; (void)y;
    (void)pharaoh_sun_temple_find_work_for_laborer(&((PharaohWindowsSimulation *)data)->monument_laborer,
        walker);
}

static void laborer_library_work(void *data, int32_t building, int32_t walker, int32_t phase) /* 0x0040F0D0 */
{
    builder_library_work(data, &((PharaohWindowsSimulation *)data)->complex_jobs[2], building,
        walker, phase);
}

static void laborer_library_find(void *data, int32_t x, int32_t y, int32_t walker) /* 0x0040F070 */
{
    PharaohWindowsSimulation *s = data;
    (void)pharaoh_library_find_building_for_walker(&s->complex_checks[2], s->saved->view.buildings,
        x, y, walker, pharaoh_library_check_work_for_walker);
}

static uint8_t laborer_level_wait(void *data, int32_t walker) /* 0x004F4440 */
{
    PharaohWindowsSimulation *s = data;
    PharaohPyramidLevelWaitLive c = {s->saved->view.walkers, s->saved->view.buildings,
        &pharaoh_mission_scene_geometry(s->scene)->grid_start, s->saved->view.building_ids,
        (const uint32_t *)(const void *)s->laborer_jobs.summary->style,
        pharaoh_pyramid_regular_special, pharaoh_pyramid_mastaba_special,
        &s->pyramid_construction};
    return pharaoh_pyramid_level_wait_live(&c, walker);
}

static uint8_t laborer_processing_blocked(void *data) /* 0x004BF9D0 */
{
    return pharaoh_walker_phrase_processing_blocked(&((PharaohWindowsSimulation *)data)->trade_checks);
}

static void laborer_mausoleum_find(void *data, int32_t x, int32_t y, int32_t walker) /* 0x004E0C00 */
{
    (void)x; (void)y;
    (void)pharaoh_mausoleum_find_work_for_walker(&((PharaohWindowsSimulation *)data)->monument_laborer,
        walker);
}

static uint8_t laborer_ferry(void *data, int32_t walker) /* 0x004A35E0 */
{
    return (uint8_t)hunter_ferry(data, walker);
}

static void laborer_output_debug(void *data, const char *text) /* OutputDebugStringA */
{
    (void)data;
    OutputDebugStringA(text);
}

/* The construction operations share one user pointer owned by the scene. */
static PharaohWindowsSimulation *pyramid_owner;
static void pyramid_create_parts(void *data, uint32_t owner, int32_t x, int32_t y,
    uint32_t size, int32_t building) /* 0x004EE780 */
{
    PharaohWindowsSimulation *const s = pyramid_owner;
    (void)data;
    pharaoh_pyramid_create_parts(&s->pyramid_parts, owner, x, y, (int32_t)size, building);
}

static void bind_guild_builders(PharaohWindowsSimulation *s, const int32_t (*groups)[2])
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    PharaohSceneRouting *routing = pharaoh_mission_scene_routing(s->scene);
    const PharaohSavedGameGeometry *geometry = pharaoh_mission_scene_geometry(s->scene);
    PharaohPyramidSummaryContext *summary = pharaoh_mission_scene_pyramid_summary(s->scene);
    PharaohComplexProgressContext *complex = pharaoh_mission_scene_complex_progress(s->scene);
    PharaohConstructionLoadContext *load = pharaoh_mission_scene_construction(s->scene);
    const PharaohSceneMonumentAssets *assets = pharaoh_mission_scene_monument_assets(s->scene);
    PharaohCrtRandom *random = pharaoh_mission_scene_random(s->scene); /* 0x00604950 */
    const PharaohRoadAccessMap *access = pharaoh_mission_scene_access_map(s->scene);
    /* The saved monument rows are live spot bindings, as for the royal tomb entries. */
    PharaohMonumentSceneData *spots = (PharaohMonumentSceneData *)(void *)(uintptr_t)
        &s->saved->monument_data;
    const int32_t *entrance = pharaoh_pyramid_entrance_words; /* 0x005F3878 */
    const int32_t *work = pharaoh_pyramid_work_words;         /* 0x005F5898 */
    const int32_t *current_player = (const int32_t *)(const void *)s->tick.current_player;
    if (summary == NULL || complex == NULL || load == NULL || random == NULL || access == NULL ||
            summary->style == NULL || s->monument_motion.walkers == NULL) {
        pharaoh_windows_diagnostic_log("LostTomb: guild builders unbound (monument scene data missing)\n");
        return;
    }
    s->frontier_sort = (PharaohPyramidFrontierSortState){
        .buildings = (PharaohPyramidBuildingRecord *)(void *)v->buildings,
        .frontier_parts = summary->frontier_parts,
        .regular_layouts = (const PharaohPyramidLayoutEntry *)(const void *)&entrance[1200], /* 0x005F4B38 */
        .mastaba_layouts = (const PharaohPyramidLayoutEntry *)(const void *)
            &entrance[PHARAOH_MASTABA_ENTRANCE_FIRST_WORD], /* 0x005F5498 */
        .sort = frontier_sort, .sort_user_data = s};
    s->pyramid_selection = (PharaohPyramidWorkerSelectionContext){.motion = &s->monument_motion,
        .summary = summary, .frontier_sort = &s->frontier_sort,
        .pyramid_pairs = (const PharaohMonumentLayoutPair *)(const void *)
            &work[PHARAOH_PYRAMID_WORK_PYRAMID_PAIRS],
        .mastaba_pairs = (const PharaohMonumentLayoutPair *)(const void *)
            &work[PHARAOH_PYRAMID_WORK_MASTABA_PAIRS],
        .work_segments = (const PharaohPyramidWorkSegment *)(const void *)
            &work[PHARAOH_PYRAMID_WORK_SEGMENTS],
        .pyramid_selection = (const PharaohPyramidWorkSelectionEntry *)(const void *)&entrance[1200],
        .mastaba_selection = (const PharaohPyramidWorkSelectionEntry *)(const void *)
            &entrance[PHARAOH_MASTABA_ENTRANCE_FIRST_WORD]};
    s->laborer_jobs = (PharaohLaborerJobContext){.summary = summary, .walkers = v->walkers,
        .ramp_counts = summary->descriptor_counts,
        .ramps = (const PharaohPyramidRampEntry (*)[48])(const void *)entrance,
        .mastaba_first_part_by_size = &entrance[PHARAOH_MASTABA_ENTRANCE_FIRST_WORD],
        .pyramid_first_part_by_size = entrance,
        .players = v->players, .current_player = current_player,
        .obelisk_single_entries = (const PharaohAbuSimbelWorkEntry *)(const void *)spots->small_obelisk,
        .obelisk_pair_entries = (const PharaohAbuSimbelWorkEntry *)(const void *)spots->large_obelisk,
        .pyramid_selection = &s->pyramid_selection};
    s->complex_jobs[0] = (PharaohMonumentJobObject){.self = s, .blocked = caesareum_blocked,
        .fetch_flag = &s->complex_fetch[0]};
    s->complex_jobs[1] = (PharaohMonumentJobObject){.self = s, .blocked = lighthouse_blocked,
        .fetch_flag = &s->complex_fetch[1]};
    s->complex_jobs[2] = (PharaohMonumentJobObject){.self = s, .blocked = library_blocked,
        .fetch_flag = &s->complex_fetch[2]};
    s->complex_jobs[3] = (PharaohMonumentJobObject){.self = s, .blocked = abu_simbel_blocked,
        .fetch_flag = &s->complex_fetch[3]};
    {
        /* this+0x58: the kind word of each 13-DWORD part record at this+0x4C
           (0x00401D40 and the material checks read it per part). */
        PharaohSceneMonumentImages *images = pharaoh_mission_scene_monument_images(s->scene);
        for (int32_t k = 0; images != NULL && k < PHARAOH_SCENE_MONUMENT_COUNT; ++k)
            if (images->complex[k].parts != NULL)
                s->complex_jobs[k].stage_by_part = &images->complex[k].parts[0].kind;
    }
    s->complex_checks[0] = (PharaohMonumentCheckObject){&s->monument_laborer, &s->complex_jobs[0],
        (const PharaohMonumentWorkAssignment *)(const void *)spots->caesareum};
    s->complex_checks[1] = (PharaohMonumentCheckObject){&s->monument_laborer, &s->complex_jobs[1],
        (const PharaohMonumentWorkAssignment *)(const void *)spots->lighthouse};
    s->complex_checks[2] = (PharaohMonumentCheckObject){&s->monument_laborer, &s->complex_jobs[2],
        (const PharaohMonumentWorkAssignment *)(const void *)spots->library};
    s->monument_laborer.abu_simbel_assignments =
        (const PharaohMonumentWorkAssignment *)(const void *)spots->abu_simbel;
    s->monument_laborer.abu_simbel = &s->complex_jobs[3];
    s->monument_laborer.sun_temple_assignments =
        (const PharaohMonumentWorkAssignment *)(const void *)spots->sun_temple;
    s->monument_laborer.sun_temple_parts = (const uint32_t *)(const void *)complex->sun_temple_parts;
    s->monument_laborer.mausoleum_parts = (const uint32_t *)(const void *)complex->mausoleum_parts;
    s->laborer_dispatch = (PharaohLaborerDispatchContext){.jobs = &s->laborer_jobs,
        .monuments = &s->monument_laborer,
        .sphinx_entries = (const PharaohSphinxWorkEntry *)(const void *)spots->sphinx,
        .players = (const uint8_t *)(const void *)v->players,
        .current_player = (const uint32_t *)(const void *)current_player,
        .caesareum = &s->complex_checks[0], .lighthouse = &s->complex_checks[1],
        .library = &s->complex_checks[2],
        .caesareum_check = pharaoh_caesareum_check_work_for_walker,
        .lighthouse_check = pharaoh_lighthouse_check_work_for_walker,
        .library_check = pharaoh_library_check_work_for_walker};
    s->laborer_priority = (PharaohLaborerPriorityLive){.dispatch = &s->laborer_dispatch,
        .pyramid = priority_pyramid,
        .tomb = {priority_tomb_e5, priority_tomb_ea, priority_tomb_eb, priority_tomb_ec}};
    s->pyramid_images = (PharaohPyramidImageContext){.surface = surface,
        .data = &pharaoh_pyramid_image_initial_data,
        .regular_counts = pharaoh_pyramid_part_counts, .mastaba_counts = pharaoh_mastaba_part_counts};
    s->pyramid_demolition = (PharaohPyramidDemolitionContext){surface, NULL};
    s->pyramid_construction = (PharaohPyramidConstructionContext){.summary = summary,
        .images = &s->pyramid_images, .demolition = &s->pyramid_demolition,
        .frontier_sort = &s->frontier_sort, .surface = surface, .allocation = &s->allocation,
        .construction = load, .routing = routing,
        .current_player = (const uint32_t *)(const void *)current_player,
        .view_orientation = surface->orientation,
        .grid_start = &geometry->grid_start, .map_width = &geometry->width,
        .map_height = &geometry->height, .terrain = v->terrain, .tile_images = v->images,
        .tile_random = v->random,
        .ground_image_base = (const int32_t *)(const void *)
            &s->host->sprite_tags[500].image_index, /* 0x00F56B54 */
        .complex_temple_by_variant = pharaoh_pyramid_complex_temple_offsets,
        .variant_entry_offsets = pharaoh_pyramid_complex_temple_offsets, /* 0x005F5D08 */
        .segment_blocked = (const int32_t *)(const void *)&surface->pyramid_placement->missing_tile,
        .segment_kind = (const int32_t *)(const void *)&surface->pyramid_placement->missing_type,
        .far_part_offsets = &work[PHARAOH_PYRAMID_WORK_FAR_PART_OFFSETS],
        .stage_distance_mode = &work[PHARAOH_PYRAMID_WORK_STAGE_DISTANCE_MODE],
        .corner_dx = &work[PHARAOH_PYRAMID_WORK_CORNER_DX],
        .corner_dy = &work[PHARAOH_PYRAMID_WORK_CORNER_DY],
        .corner_offsets = &work[PHARAOH_PYRAMID_WORK_CORNER_OFFSETS],
        .step_flags = summary->bent_half_layer_bytes, /* 0x005E68D8 */
        .ramp_counts = summary->descriptor_counts,
        .ramps = (const PharaohPyramidRampEntry (*)[48])(const void *)entrance};
    {
        /* The pyramid tool's commit 0x004EE780 and its entry tile 0x004F5F10. */
        PharaohConstructionLoadOperations *ops = pharaoh_mission_scene_construction_operations(s->scene);
        PharaohConstructionSupportContext *support = pharaoh_mission_scene_construction_support(s->scene);
        const PharaohMapBuildingUndo *undo = pharaoh_mission_scene_undo(s->scene);
        const int32_t *placement = pharaoh_pyramid_placement_words;
        if (ops != NULL && support != NULL && undo != NULL && load->properties != NULL) {
            s->pyramid_entry = (PharaohPyramidEntryContext){.pyramid = &s->pyramid_construction,
                .undo = (PharaohMapBuildingUndo *)(uintptr_t)undo,
                .diamond_x_min = &surface->geometry->diamond_x_min,
                .diamond_y_min = &surface->geometry->diamond_y_min,
                .entry_offsets = &placement[PHARAOH_PYRAMID_PLACEMENT_ENTRY_OFFSETS],
                .mastaba_entry_offsets = &placement[PHARAOH_PYRAMID_PLACEMENT_MASTABA_ENTRY_OFFSETS],
                .entry_size = (const int32_t *)(const void *)load->properties[215].native_00}; /* 0x005D17A8 */
            s->pyramid_parts = (PharaohPyramidPartsContext){.entry = &s->pyramid_entry,
                .support = support,
                .variant = pharaoh_mission_scene_pyramid_size_selector(s->scene), /* 0x005E6970 */
                .part_offsets = (const int32_t (*)[2])(const void *)
                    &placement[PHARAOH_PYRAMID_PLACEMENT_PART_XY],               /* 0x0056F898 */
                .mastaba_part_offsets = (const int32_t (*)[2])(const void *)
                    &placement[PHARAOH_PYRAMID_PLACEMENT_MASTABA_PART_XY],       /* 0x0056FD18 */
                .corner_lists = pharaoh_pyramid_corner_lists,                    /* 0x005F6CD0 */
                .mastaba_corner_lists = pharaoh_mastaba_corner_lists,            /* 0x005F6D58 */
                .farm_display_tile_offsets = (const int32_t *)(const void *)surface->footprints, /* 0x005CC8C0 */
                .terrain = v->terrain, .building_ids = v->building_ids,
                .mark_cursor = (int32_t *)(void *)surface->current_tile};        /* 0x00BC9768 */
            ops->pyramid_create_parts = pyramid_create_parts;
            pyramid_owner = s;
        }
    }
    s->pyramid_assign = (PharaohPyramidAssignContext){.construction = &s->pyramid_construction,
        .walkers = v->walkers, .style_one_three_column_rows = summary->bent_half_layer_bytes,
        .mastaba_entries = (const PharaohPyramidWorkSelectionEntry (*)[16])(const void *)
            &entrance[PHARAOH_MASTABA_ENTRANCE_FIRST_WORD]};
    s->pyramid_dispatch = (PharaohPyramidWorkerDispatchContext){.pyramid_style = summary->style,
        .user_data = s, .assign_worker = pyramid_assign};
    s->temple_worker = (PharaohTempleWorkerLive){.buildings = v->buildings, .walkers = v->walkers,
        .style = summary->style, .temple_types = pharaoh_pyramid_complex_temple_offsets,
        .temple_offsets = pharaoh_pyramid_complex_temple_offsets,
        .grid_origin = &geometry->grid_start, .map_width = &geometry->width,
        .map_height = &geometry->height, .current_player = current_player,
        .target_cell = (const int32_t *)(const void *)&surface->pyramid_placement->missing_tile,
        .target_kind = (const int32_t *)(const void *)&surface->pyramid_placement->missing_type,
        .surface = surface, .allocation = &s->allocation, .construction = load,
        .routing = routing, .terrain = v->terrain, .building_ids = v->building_ids,
        .noncitizen = routing->noncitizen};
    s->block_work = (PharaohPyramidBlockWorkContext){.buildings = v->buildings,
        .walkers = v->walkers, .pyramid_style = summary->style,
        .build_delay_a = &guild_build_delays[0], .build_delay_b = &guild_build_delays[1],
        .remove_delay = &guild_build_delays[2], .view_orientation = surface->orientation,
        .style_one_layer_flags = summary->bent_half_layer_bytes,
        .pyramid_parts = summary->part_counts, .mastaba_parts = summary->mastaba_part_counts,
        .work_segments = (const PharaohPyramidWorkSegment *)(const void *)
            &work[PHARAOH_PYRAMID_WORK_SEGMENTS],
        .summary = summary, .selection = &s->pyramid_selection, .motion = &s->monument_motion,
        .image = &s->pyramid_images, .demolition = &s->pyramid_demolition};
    s->sphinx_work = (PharaohSphinxWorkContext){
        .entries = (PharaohSphinxWorkEntry *)(void *)spots->sphinx, .walkers = v->walkers,
        .scripts = pharaoh_monument_animation_scripts,
        .script_count = PHARAOH_MONUMENT_ANIMATION_SCRIPT_COUNT, .random = random,
        .sprite_libraries = assets != NULL ? assets->libraries : NULL,
        .stage_library_names = load->sphinx_stage_names,
        .fixed_library_name = load->sphinx_fixed_library};
    s->obelisk_work = (PharaohObeliskWorkContext){.buildings = v->buildings, .walkers = v->walkers,
        .small_entries = (PharaohObeliskWorkEntry *)(void *)spots->small_obelisk,
        .large_entries = (PharaohObeliskWorkEntry *)(void *)spots->large_obelisk,
        .scripts = pharaoh_monument_animation_scripts,
        .script_count = PHARAOH_MONUMENT_ANIMATION_SCRIPT_COUNT, .random = random,
        .support = pharaoh_mission_scene_construction_support(s->scene)};
    s->abu_simbel_work = (PharaohAbuSimbelWorkContext){.stage_context = &s->monument_stage,
        .walkers = v->walkers, .monument_object = &s->complex_jobs[3],
        .entries = (PharaohAbuSimbelWorkEntry *)(void *)spots->abu_simbel,
        .scripts = pharaoh_monument_animation_scripts,
        .script_count = PHARAOH_MONUMENT_ANIMATION_SCRIPT_COUNT, .random = random};
    s->sun_temple_job = (PharaohMonumentJobObject){.self = s};
    s->monument_images = pharaoh_mission_scene_monument_images(s->scene);
    s->sun_temple_spots = (PharaohMonumentWorkSpotContext){.stage_context = &s->monument_stage,
        .walkers = v->walkers,
        .entries = (PharaohMonumentWorkEntry *)(void *)spots->sun_temple, /* 0x00596088 */
        .entry_count = (int32_t)(sizeof spots->sun_temple / sizeof spots->sun_temple[0]),
        .monument_object = &s->sun_temple_job, .scripts = pharaoh_monument_animation_scripts,
        .script_count = PHARAOH_MONUMENT_ANIMATION_SCRIPT_COUNT, .random = random};
    s->sun_temple_work = (PharaohSunTempleWorkContext){.buildings = v->buildings,
        .walkers = v->walkers, .part_kinds = &pharaoh_sun_temple_parts[0].kind, /* 0x00601DE4 */
        .spots = &s->sun_temple_spots, .images = &s->monument_images->sun_temple};
    s->monument_laborer.mausoleum_images = &s->monument_images->mausoleum;
    {
        PharaohMonumentWorkSpotBinding *spot_rows[3] = {spots->caesareum, spots->lighthouse,
            spots->library};
        /* Spot rows: caesareum 0x005AD218, lighthouse 0x005B0060, library 0x0059EDF0. */
        static const int32_t spot_counts[3] = {27, 15, 27};
        for (int32_t k = 0; k < 3; ++k)
            s->complex_spots[k] = (PharaohMonumentWorkSpotContext){
                .stage_context = &s->monument_stage, .walkers = v->walkers,
                .entries = (PharaohMonumentWorkEntry *)(void *)spot_rows[k],
                .entry_count = spot_counts[k], .monument_object = &s->complex_jobs[k],
                .scripts = pharaoh_monument_animation_scripts,
                .script_count = PHARAOH_MONUMENT_ANIMATION_SCRIPT_COUNT, .random = random};
        s->monument_stage.caesareum_parts = (const PharaohMonumentPartDesc *)(const void *)
            &s->monument_images->caesareum_object.parts[0].preserved_word_2; /* 0x006FD3BC */
        s->monument_stage.lighthouse_parts = (const PharaohMonumentPartDesc *)(const void *)
            &pharaoh_lighthouse_parts[0].size; /* 0x006DE59C */
        s->monument_stage.abu_simbel_stage_table = pharaoh_abu_simbel_stage_table; /* 0x0056F348 */
        s->monument_stage.caesareum_spot_tick = builder_caesareum_spot;
        s->monument_stage.lighthouse_spot_tick = builder_lighthouse_spot;
        s->monument_stage.library_spot_tick = builder_library_spot;
        s->monument_stage.get_work_tile = builder_work_tile;
    }
    const int32_t *stats = (const int32_t *)(const void *)
        ((const uint8_t *)s->host->figure_models + 4); /* 0x007090D0 */
    s->carpenter = (PharaohCarpenterLive){.user_data = s, .corpse_tick = gatherer_wait,
        .melee = walker_melee, .queued_for_ferry = hunter_ferry, .find_job = builder_find_job,
        .remove_route = walker_detach_slot, .road_within = criminal_road_within,
        .roam_ticks = roam_update, .move_ticks = gatherer_move,
        .reset_travel = builder_reset_travel, .pyramid_work = builder_pyramid_work,
        .sphinx_work = builder_sphinx_work, .obelisk_work = builder_obelisk_work,
        .sun_temple_work = builder_sun_temple_work, .mausoleum_work = builder_mausoleum_work,
        .caesareum_work = builder_caesareum_work, .lighthouse_work = builder_lighthouse_work,
        .library_work = builder_library_work, .abu_simbel_work = builder_abu_simbel_work,
        .abu_simbel_find = builder_abu_simbel_find, .walk_on_ramp = builder_ramp,
        .caesareum = &s->complex_jobs[0], .lighthouse = &s->complex_jobs[1],
        .library = &s->complex_jobs[2], .abu_simbel = &s->complex_jobs[3],
        .current_walker = s->walker_cycle.current_walker,
        .result_x = access->result_x, .result_y = access->result_y,
        .building_grid = v->building_ids, .orientation = surface->orientation,
        .image_direction = &s->g.walker_direction,
        .walk_image = &groups[180][0], .death_image = &groups[181][0],
        .work_image = &groups[182][0], .corpse_offsets = walker_corpse_offsets,
        .walker_type_stats = stats, .random = s->host->game_random_generator,
        .buildings = v->buildings, .walkers = v->walkers};
    s->bricklayer = (PharaohBricklayerLive){.user_data = s, .corpse_tick = gatherer_wait,
        .melee = walker_melee, .queued_for_ferry = hunter_ferry, .find_job = bricklayer_find_job,
        .remove_route = walker_detach_slot, .road_within = criminal_road_within,
        .roam_ticks = roam_update, .move_ticks = gatherer_move,
        .reset_travel = builder_reset_travel, .temple_work = builder_temple_work,
        .block_work = builder_block_work, .sphinx_work = builder_sphinx_work,
        .walk_on_ramp = builder_ramp, .select_piece = builder_select_piece,
        .advance_travel = builder_advance_travel, .snap_to_target = builder_snap,
        .crt_random = river_boat_random,
        .current_walker = s->walker_cycle.current_walker,
        .result_x = access->result_x, .result_y = access->result_y,
        .building_grid = v->building_ids, .terrain = v->terrain,
        .orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .walk_image = &groups[144][0], .death_image = &groups[145][0],
        .work_image = &groups[146][0], .carry_image = &groups[147][0],
        .build_delay = &guild_build_delays[0], .corpse_offsets = walker_corpse_offsets,
        .walker_type_stats = stats, .random = s->host->game_random_generator,
        .buildings = v->buildings, .walkers = v->walkers};
    s->stonemason = (PharaohStonemasonLive){.user_data = s, .corpse_tick = gatherer_wait,
        .melee = walker_melee, .queued_for_ferry = hunter_ferry, .find_job = stonemason_find_job,
        .remove_route = walker_detach_slot, .road_within = criminal_road_within,
        .roam_ticks = roam_update, .move_ticks = gatherer_move,
        .reset_travel = builder_reset_travel, .queue_surface_refresh = builder_queue_refresh,
        .publish_surface_queue = builder_publish_refresh, .detach_from_tile = walker_detach_tile,
        .attach_to_tile = tick_attach, .temple_work = builder_temple_work,
        .block_work = builder_block_work, .sphinx_work = builder_sphinx_work,
        .obelisk_work = builder_obelisk_work, .sun_temple_work = builder_sun_temple_work,
        .mausoleum_work = builder_mausoleum_work, .caesareum_work = builder_caesareum_work,
        .royal_tomb_work = builder_royal_tomb_work, .lighthouse_work = builder_lighthouse_work,
        .library_work = builder_library_work, .abu_simbel_work = builder_abu_simbel_work,
        .walk_on_ramp = builder_ramp, .select_piece = builder_select_piece,
        .arrive_part = stonemason_arrive, .advance_travel = builder_advance_travel,
        .snap_to_target = builder_snap, .crt_random = river_boat_random,
        .caesareum = &s->complex_jobs[0], .small_tomb = &s->tomb_jobs[0],
        .medium_tomb = &s->tomb_jobs[1], .large_tomb = &s->tomb_jobs[2],
        .grand_tomb = &s->tomb_jobs[3], .lighthouse = &s->complex_jobs[1],
        .library = &s->complex_jobs[2], .abu_simbel = &s->complex_jobs[3],
        .current_walker = s->walker_cycle.current_walker,
        .result_x = access->result_x, .result_y = access->result_y,
        .building_grid = v->building_ids, .terrain = v->terrain,
        .orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .walk_image = &groups[185][0], .death_image = &groups[186][0],
        .work_image = &groups[187][0], .carry_image = &groups[190][0],
        .build_delay = &guild_build_delays[0], .corpse_offsets = walker_corpse_offsets,
        .walker_type_stats = stats, .random = s->host->game_random_generator,
        .buildings = v->buildings, .walkers = v->walkers};
    walker_actions[79] = carpenter_action;
    walker_actions[80] = bricklayer_action;
    walker_actions[81] = stonemason_action;
    {
        /* The lighthouse object 0x006DE548 keeps its mode word +0x04 zero. */
        static const int32_t lighthouse_mode = 0;
        PharaohSceneMonumentImages *o = s->monument_images;
        s->laborer = (PharaohLaborerLive){.user_data = s, .melee = walker_melee,
            .corpse_tick = gatherer_wait, .road_within = criminal_road_within,
            .cross_country_setup = misc_cross_country, .cross_country_advance = spear_advance,
            .find_work = gen_laborer_find_work, .move_ticks = gatherer_move,
            .arrive_at_farm = laborer_arrive_at_farm, .detach_slot = walker_detach_slot,
            .roam_ticks = roam_update, .output_debug = laborer_output_debug,
            .update_tomb_parts = laborer_tomb_parts, .storage_withdraw = warehouse_withdraw,
            .storage_return = laborer_storage_return, .create = laborer_create,
            .pyramid_active = laborer_pyramid_active, .sun_temple_active = laborer_sun_temple_active,
            .library_active = library_blocked, .caesareum_active = caesareum_blocked,
            .lighthouse_active = lighthouse_blocked, .mausoleum_active = laborer_mausoleum_active,
            .set_layout_target = laborer_layout_target, .route_to_destination = walker_route_start,
            .pair_with_mason = laborer_pair_with_mason, .reset_travel = builder_reset_travel,
            .partner_working = laborer_partner_working, .route_has_gap = laborer_route_has_gap,
            .level_tile = laborer_level_tile, .retarget = laborer_retarget,
            .waiting_mason = laborer_waiting_mason, .walk_on_ramp = builder_ramp,
            .begin_travel = laborer_begin_travel, .advance_travel = laborer_advance_travel,
            .deliver_block = laborer_deliver_block, .sun_temple_work = builder_sun_temple_work,
            .sun_temple_find = laborer_sun_temple_find, .library_work = laborer_library_work,
            .library_find = laborer_library_find, .level_wait = laborer_level_wait,
            .processing_blocked = laborer_processing_blocked,
            .mausoleum_work = builder_mausoleum_work, .mausoleum_find = laborer_mausoleum_find,
            .queued_for_ferry = laborer_ferry,
            .small_tomb = &s->tomb_jobs[0], .medium_tomb = &s->tomb_jobs[1],
            .large_tomb = &s->tomb_jobs[2], .grand_tomb = &s->tomb_jobs[3],
            .small_tomb_busy = &s->tomb_fetch[0], .medium_tomb_busy = &s->tomb_fetch[1],
            .large_tomb_busy = &s->tomb_fetch[2], .grand_tomb_busy = &s->tomb_fetch[3],
            .caesareum_pending = &o->caesareum_object.header.pending,
            .caesareum_mode = &o->caesareum_object.header.mode,
            .lighthouse_pending = &o->lighthouse_pending, .lighthouse_mode = &lighthouse_mode,
            .library_pending = &o->library_object.header.pending,
            .library_mode = &o->library_object.header.mode,
            .pyramid_countdown = native(s, PHARAOH_SCENE_NATIVE_PYRAMID_COUNTDOWN, 4),
            .current_player = current_player, .current_walker = s->walker_cycle.current_walker,
            .result_x = access->result_x, .result_y = access->result_y,
            .building_grid = v->building_ids, .orientation = surface->orientation,
            .image_direction = &s->g.walker_direction,
            /* 0x00F5608C, 0x00F56094, 0x00F560B4, 0x00F5609C */
            .walk_image = &groups[155][0], .death_image = &groups[156][0],
            .haul_image = &groups[160][0], .work_image = &groups[157][0],
            .corpse_offsets = walker_corpse_offsets, .walker_type_stats = stats,
            .buildings = v->buildings, .walkers = v->walkers};
        walker_actions[85] = laborer_action;
    }
}

static void invasion_capacity_warning(void *data) /* 0x004CE6E0 of 0x005DA174 */
{
    (void)data;
    pharaoh_windows_diagnostic_log("LostTomb: the event list is full\n");
}

/* The editor list owner over a copy of the native manager; year and month
   are the live calendar. */
static PharaohEditorEventList *invasion_list(PharaohWindowsSimulation *s)
{
    static PharaohEditorEventList list;
    const uint8_t *manager = invasion_manager(s);
    const int16_t *start = native(s, PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR, 2);
    memcpy(&list.count, manager, 4u + sizeof list.events);
    list.current_year = *s->day.year;
    list.current_month = *s->day.month;
    list.scenario_start_year = *start;
    list.formations = native(s, PHARAOH_SCENE_NATIVE_FORMATIONS, 50u * 144u);
    list.walkers = (const PharaohWalkerQueryRecord *)(const void *)s->saved->view.walkers;
    list.capacity_warning = invasion_capacity_warning;
    list.user_data = s;
    return &list;
}

static uint8_t invasion_due(void *data, PharaohScenarioEvent *e, int32_t mode) /* 0x0044D680 */
{ return pharaoh_editor_event_due(invasion_list(data), e, mode != 0); }

static PharaohScenarioEvent *invasion_append(void *data, int32_t flags) /* 0x00448D10 */
{
    PharaohWindowsSimulation *s = data;
    PharaohEditorEventList *list = invasion_list(s);
    uint8_t *manager = invasion_manager(s);
    PharaohScenarioEvent *e = pharaoh_editor_event_append(list, flags != 0);
    memcpy(manager, &list->count, 4u + sizeof list->events);
    return e != NULL ? (PharaohScenarioEvent *)(void *)(manager + 4) + (e - list->events) : NULL;
}

static void invasion_reset(void *data, PharaohScenarioEvent *e) /* 0x00448A90 */
{
    PharaohWindowsSimulation *s = data;
    const int16_t *x = SCENARIO_CELL(s, land_entry_x), *y = SCENARIO_CELL(s, land_entry_y);
    (void)pharaoh_scenario_event_reset(e, &s->host->game_random_generator,
        x != NULL ? *x : 0, y != NULL ? *y : 0);
}

static uint8_t invasion_resource_in_range(void *data, PharaohScenarioEvent *e, int32_t resource)
{ (void)data; return pharaoh_event_resource_in_range(e, resource); }

static uint8_t invasion_deferred(void *data, int32_t id) /* 0x0044C430 */
{
    PharaohWindowsSimulation *s = data;
    const uint8_t *manager = invasion_manager(s);
    const PharaohDeferredEventFilter f = {.minimum_index = &s->g.current_event_index,
        .event_count = (const volatile int32_t *)(const void *)manager,
        .events = (const volatile PharaohScenarioEvent *)(const void *)(manager + 4),
        .phase = &s->g.invasion_search_flag};
    return pharaoh_event_deferred_allows(&f, id);
}

static void events_process(void *data, PharaohScenarioEvent *e);

static void invasion_followup(void *data, PharaohScenarioEvent *e, int32_t linked,
    int16_t phrase) /* 0x0044C490 */
{
    PharaohWindowsSimulation *s = data;
    const uint8_t *manager = invasion_manager(s);
    const PharaohEventFollowupContext c = {
        .events = (const PharaohScenarioEvent *)(const void *)(manager + 4),
        .event_count = (const int32_t *)(const void *)manager,
        .month = s->day.month, .year = s->day.year,
        .start_year = native(s, PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR, 2)};
    const PharaohEventFollowupOperations o = {.user_data = s, .append = invasion_append,
        .reset = invasion_reset, .resource_in_range = invasion_resource_in_range,
        .deferred_allows = invasion_deferred, .process_invasion = invasion_event,
        .process = events_process};
    pharaoh_event_schedule_followup(&c, &o, e, linked, phrase);
}

static uint8_t invasion_by_favour(void *data, PharaohScenarioEvent *e) /* 0x0044EF60 */
{
    const PharaohEventQueryContext q = invasion_query(data);
    return pharaoh_event_parent_by_favour(&q, e);
}
static void invasion_payload(void *data, PharaohScenarioEvent *e, PharaohEventMessagePayload *p)
{
    PharaohWindowsSimulation *s = data;
    const PharaohEventQueryContext q = invasion_query(s);
    const PharaohEventCalendarView calendar = invasion_calendar(s);
    pharaoh_event_build_message_payload(e, p,
        (const PharaohEmpireCityRecord *)(const void *)s->saved->view.empire_cities,
        q.events, q.event_count, &calendar);
}
static uint8_t invasion_running(void *data, PharaohScenarioEvent *e) /* 0x0044D700 */
{
    const PharaohEventCalendarView calendar = invasion_calendar(data);
    return pharaoh_event_is_running(e, &calendar);
}
static void invasion_event_post(void *data, int32_t message, int32_t a0, int32_t a1,
    PharaohEventMessagePayload *p) /* 0x004E0CF0 (.., 0) */
{
    pharaoh_city_message_post(&sim(data)->messages.publish, message, (uint32_t)a0, (uint32_t)a1,
        (const int16_t *)(const void *)p, 0);
}
static void invasion_called_off(void *data, PharaohScenarioEvent *e) /* 0x0044EF90 */
{ (void)data; pharaoh_event_invasion_called_off(e); }
static int32_t invasion_months(void *data, PharaohScenarioEvent *e) /* 0x0044D750 */
{
    const PharaohEventCalendarView calendar = invasion_calendar(data);
    return pharaoh_event_months_remaining(e, &calendar);
}
static int32_t invasion_reason(void *data, PharaohScenarioEvent *e, int32_t reason)
{
    const PharaohEventQueryContext q = invasion_query(data);
    return pharaoh_event_reason_phrase(&q, e, reason);
}

static void invasion_event(void *data, PharaohScenarioEvent *e) /* 0x00451540 */
{
    PharaohWindowsSimulation *s = data;
    PharaohInvasionLaunchContext c;
    PharaohInvasionLaunchOperations launch;
    const PharaohInvasionEventState state = {
        .players = (const uint8_t *)(const void *)s->saved->view.players,
        .current_player = s->tick.current_player, .event_popup = &s->g.event_popup,
        .enemy_kind = SCENARIO_CELL(s, enemy_kind), .invasion_point = native(s, PHARAOH_SCENE_NATIVE_INVASION_SEQUENCE, 2)};
    const PharaohInvasionEventOperations o = {.user_data = s,
        .parent_by_favour = invasion_by_favour, .build_payload = invasion_payload,
        .is_running = invasion_running, .post = invasion_event_post,
        .called_off = invasion_called_off, .months_remaining = invasion_months,
        .launch = invasion_launch, .reason_phrase = invasion_reason,
        .schedule_followup = invasion_followup, .due = invasion_due};
    if (!s->messages_bound || state.enemy_kind == NULL || state.invasion_point == NULL ||
        native(s, PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR, 2) == NULL ||
        !invasion_bind(s, &c, &launch)) {
        s->unbound_callbacks |= MISSING_INVASION;
        return;
    }
    pharaoh_invasion_event_process(&state, &o, e);
}

/* ---- the scenario event processor 0x0044C660 ---- */

static size_t events_count(PharaohWindowsSimulation *s)
{
    int32_t count;
    memcpy(&count, invasion_manager(s), sizeof count);
    return count > 0 ? (size_t)count : 0u;
}
static PharaohScenarioEvent *events_first(PharaohWindowsSimulation *s)
{ return (PharaohScenarioEvent *)(void *)(invasion_manager(s) + 4); }

static bool events_is_due(void *data, const PharaohScenarioEvent *e, int32_t any) /* 0x0044D680 */
{ return pharaoh_editor_event_due(invasion_list(data), e, any != 0); }
static PharaohScenarioEvent *events_by_id(void *data, int32_t id) /* 0x0044C0D0 */
{
    PharaohWindowsSimulation *s = data;
    return (PharaohScenarioEvent *)(uintptr_t)pharaoh_scenario_event_by_id(events_first(s),
        events_count(s), id);
}
static int16_t events_announcement(void *data, const PharaohScenarioEvent *e) /* 0x0044F660 */
{ (void)data; return (int16_t)pharaoh_event_announcement_text(e); }
static void events_payload(void *data, const PharaohScenarioEvent *e, int16_t *phrases)
{ invasion_payload(data, (PharaohScenarioEvent *)(uintptr_t)e, (PharaohEventMessagePayload *)(void *)phrases); }
static void events_post(void *data, int32_t type, int32_t a, int32_t b, const int16_t *phrases,
    uint8_t force) /* 0x004E0CF0 */
{
    pharaoh_city_message_post(&sim(data)->messages.publish, type, (uint32_t)a, (uint32_t)b,
        phrases, force);
}
static bool events_chain_target(void *data, const PharaohScenarioEvent *e, int32_t target) /* 0x004496D0 */
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_event_link_distinct_result(events_first(s), events_count(s), e, target) != 0;
}
static int32_t events_reason(void *data, const PharaohScenarioEvent *e, int32_t action)
{ return invasion_reason(data, (PharaohScenarioEvent *)(uintptr_t)e, action); }
static void events_chain(void *data, PharaohScenarioEvent *e, int32_t target, int32_t phrase)
{ invasion_followup(data, e, target, (int16_t)phrase); }
static int32_t events_months(void *data, const PharaohScenarioEvent *e)
{ return invasion_months(data, (PharaohScenarioEvent *)(uintptr_t)e); }

static PharaohRequestTravelContext events_travel(PharaohWindowsSimulation *s)
{
    return (PharaohRequestTravelContext){
        (const PharaohEmpireObjectRecord *)(const void *)s->saved->view.empire_objects,
        (const PharaohEmpireCityRecord *)(const void *)s->saved->view.empire_cities,
        native(s, PHARAOH_SCENE_NATIVE_EMPIRE_ROUTES, 50u * 0x144u)};
}
static int32_t events_until_due(void *data, const PharaohScenarioEvent *e) /* 0x0044C9A0 */
{
    PharaohWindowsSimulation *s = data;
    const PharaohEventCalendarView calendar = invasion_calendar(s);
    const PharaohRequestTravelContext travel = events_travel(s);
    return pharaoh_request_months_until_due(e, &calendar, &travel);
}
static int32_t events_travel_months(void *data, const PharaohScenarioEvent *e) /* 0x0044C110 */
{
    const PharaohRequestTravelContext travel = events_travel(data);
    return pharaoh_request_travel_months(&travel, e);
}

/* The legion request owners over the live legion orders. */
static int events_legions(PharaohWindowsSimulation *s, PharaohNativeLegionOrderContext *orders,
    PharaohLegionRequestContext *legions)
{
    *orders = (PharaohNativeLegionOrderContext){0};
    if (!pharaoh_windows_simulation_bind_legion_orders(s, orders)) return 0;
    *legions = (PharaohLegionRequestContext){.formations = orders->formations,
        .formation_count = 50, .walkers = orders->walkers, .walker_count = 2000,
        .current_player = (uint8_t)*s->tick.current_player,
        .current_walker_id = (int32_t *)(uintptr_t)orders->current_walker_id, /* 0x00D056F8 */
        .force_request_resolution = PLAYER_FIELD(s, force_request_resolution),
        .request_definitions = (const PharaohTroopRequestDefinition *)(const void *)events_first(s),
        .request_definition_count = (int32_t)events_count(s)};
    return 1;
}
static int32_t events_troops_dispatched(void *data, int32_t id) /* 0x00446260 */
{
    PharaohWindowsSimulation *s = data;
    PharaohNativeLegionOrderContext orders;
    PharaohLegionRequestContext legions;
    if (!events_legions(s, &orders, &legions)) {
        s->unbound_callbacks |= MISSING_ARMIES;
        return 0;
    }
    return pharaoh_scenario_troops_request_dispatched(&legions, id);
}
static void events_recall(void *data, int32_t id) /* 0x004B8690 */
{
    PharaohWindowsSimulation *s = data;
    PharaohNativeLegionOrderContext orders;
    PharaohLegionRequestContext legions;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    const PharaohRoadAccessContext *road = pharaoh_mission_scene_road_access(s->scene);
    if (surface == NULL || road == NULL || !events_legions(s, &orders, &legions)) {
        s->unbound_callbacks |= MISSING_ARMIES;
        return;
    }
    PharaohFerryMapContext shore = {
        .origin = (const uint32_t *)(const void *)&pharaoh_mission_scene_geometry(s->scene)->grid_start,
        .terrain = s->saved->view.terrain, .ring_offsets = road->ring_offsets,
        .ring_xy = (const int32_t (*)[2])(const void *)road->ring_xy,
        .current_tile = surface->current_tile, .adjacent_flags = surface->adjacent,
        .result_x = surface->area_x, .result_y = surface->area_y};
    const PharaohRequestRecallLive c = {.legions = &legions,
        .buildings = s->saved->view.buildings, .line = &orders.line, .ferry = &shore,
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .map_result_x = surface->area_x, .map_result_y = surface->area_y};
    pharaoh_formation_recall_request_live(&c, id);
}

static void events_kingdom(void *data, int32_t amount) /* 0x004E96C0 */
{ pharaoh_city_ratings_change_kingdom(PLAYER_FIELD((PharaohWindowsSimulation *)data, kingdom_rating), amount); }
static void events_health(void *data, int32_t amount) /* 0x004E85D0 */
{ pharaoh_city_health_change(PLAYER_FIELD((PharaohWindowsSimulation *)data, health_rating), amount); }
static int32_t events_destroy_first(void *data, int32_t type) /* 0x00469F80 */
{
    PharaohCellCollapseContext c;
    if (!collapse_context(data, &c)) {
        sim(data)->unbound_callbacks |= MISSING_INVASION;
        return 0;
    }
    return pharaoh_city_destroy_first_of_type(&c, type);
}
static int32_t events_route_city(void *data, int32_t route) /* 0x004449D0 */
{
    return pharaoh_empire_city_for_trade_route((const PharaohEmpireCityRecord *)(const void *)
        sim(data)->saved->view.empire_cities, (uint32_t)route);
}
static int32_t events_route_open(void *data, int32_t route) /* 0x00444980 */
{
    return pharaoh_empire_city_is_trade_route_open((const PharaohEmpireCityRecord *)(const void *)
        sim(data)->saved->view.empire_cities, (uint32_t)route);
}
static uint16_t events_city_image(void *data, int32_t object) /* 0x004425C0 */
{
    PharaohWindowsSimulation *s = data;
    const PharaohEmpireImagesContext *images = pharaoh_mission_scene_empire_images(s->scene);
    return (uint16_t)pharaoh_empire_object_city_image(images->objects, object,
        *images->scenario_rank, images->catalog);
}
static int32_t events_object_sells(void *data, int32_t object, int32_t resource) /* 0x00443000 */
{
    return (int32_t)pharaoh_empire_object_city_sells_resource((const PharaohEmpireObjectRecord *)
        (const void *)sim(data)->saved->view.empire_objects, object, (uint32_t)resource);
}
static int32_t events_object_buys(void *data, int32_t object, int32_t resource) /* 0x00443040 */
{
    return (int32_t)pharaoh_empire_object_city_buys_resource((const PharaohEmpireObjectRecord *)
        (const void *)sim(data)->saved->view.empire_objects, object, (uint32_t)resource);
}
static void events_trade_status(void *data, int32_t resource) /* 0x005599C0 */
{
    PharaohWindowsSimulation *s = data;
    const PharaohTradeModeContext t = {
        .players = (PharaohTradeModePlayer *)(void *)s->saved->view.players,
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .cities = (const PharaohEmpireCityRecord *)(const void *)s->saved->view.empire_cities,
        .route_limits = native(s, PHARAOH_SCENE_NATIVE_TRADE_LIMITS, 4)};
    if (t.route_limits != NULL) (void)pharaoh_trade_disable_unavailable_mode(&t, resource);
}

/* 0x0044E7B0: its due query 0x0044D680 is a method of the processed event. */
static PharaohScenarioEvent *events_flood_event;
static uint8_t events_flood_due(void *data, int32_t mode)
{ return events_is_due(data, events_flood_event, mode); }
static void events_flood_lower(void *data) /* 0x004BED00 */
{ FloodManagerDecreaseNextFloodQuality(&sim(data)->flood_begin); }
static void events_flood_raise(void *data) /* 0x004BED40 */
{ FloodManagerIncreaseNextFloodQuality(&sim(data)->flood_begin); }
static int32_t events_announcement32(void *data, PharaohScenarioEvent *e)
{ (void)data; return pharaoh_event_announcement_text(e); }
static void events_flood_post(void *data, int32_t message, PharaohEventMessagePayload *p)
{ invasion_event_post(data, message, 0, 0, p); }
static uint8_t events_link_distinct(void *data, PharaohScenarioEvent *e, int32_t linked)
{ return events_chain_target(data, e, linked) ? 1u : 0u; }
static void events_flood(void *data, PharaohScenarioEvent *e, int32_t quality)
{
    PharaohWindowsSimulation *s = data;
    const PharaohFloodChangeState state = {.editor_active = &s->host->editor_flag_605a3c,
        .event_popup = &s->g.event_popup};
    const PharaohFloodChangeOperations o = {.user_data = s, .due = events_flood_due,
        .reduce_flood = events_flood_lower, .increase_flood = events_flood_raise,
        .announcement_text = events_announcement32, .build_payload = invasion_payload,
        .post = events_flood_post, .link_distinct = events_link_distinct,
        .reason_phrase = invasion_reason, .schedule_followup = invasion_followup};
    if (s->flood_begin.world == NULL) {
        s->unbound_callbacks |= MISSING_INVASION;
        return;
    }
    events_flood_event = e;
    FloodManagerOverrideNextFloodQuality(&state, &o, e, quality);
    events_flood_event = NULL;
}

/* 0x0044E890 stores the gift through the storage owners of the god effects. */
static int32_t events_gift_capacity(void *data, uint32_t player, int32_t resource) /* 0x0045AAC0 */
{
    PharaohWindowsSimulation *s = data;
    GodEffectBinding b;
    int32_t room;
    if (!god_effects_bind(s, &b)) { s->unbound_callbacks |= MISSING_GOD_EFFECT; return 0; }
    room = pharaoh_city_undo_probe_store_capacity(&b.storage, (int32_t)player, resource);
    god_effects_store(s, &b);
    return room;
}
static int32_t events_gift_store(void *data, int32_t resource, int32_t amount, int32_t flags) /* 0x0045AFE0 */
{
    PharaohWindowsSimulation *s = data;
    GodEffectBinding b;
    int32_t stored;
    if (!god_effects_bind(s, &b)) { s->unbound_callbacks |= MISSING_GOD_EFFECT; return 0; }
    stored = pharaoh_city_undo_store_anywhere(&b.storage, resource, amount, (uint8_t)flags);
    god_effects_store(s, &b);
    return stored;
}
static void events_gift_post(void *data, int32_t message, int32_t id, PharaohEventMessagePayload *p)
{ invasion_event_post(data, message, id, 0, p); }
static void events_gift(void *data, PharaohScenarioEvent *e) /* 0x0044E890 */
{
    PharaohWindowsSimulation *s = data;
    const PharaohGiftEventState state = {.players = (uint8_t *)(void *)s->saved->view.players,
        .current_player = s->tick.current_player, .event_popup = &s->g.event_popup,
        .year = s->day.year, .month = s->day.month,
        .start_year = native(s, PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR, 2)};
    const PharaohGiftEventOperations o = {.user_data = s,
        .announcement_text = events_announcement32, .build_payload = invasion_payload,
        .store_capacity = events_gift_capacity, .store_anywhere = events_gift_store,
        .post = events_gift_post, .link_distinct = events_link_distinct,
        .reason_phrase = invasion_reason, .schedule_followup = invasion_followup};
    pharaoh_gift_event_process(&state, &o, e);
}

void pharaoh_windows_simulation_process_gift(PharaohWindowsSimulation *simulation,
    PharaohScenarioEvent *event)
{
    if (simulation != NULL) events_gift(simulation, event);
}

static int events_bind(PharaohWindowsSimulation *s, PharaohEventActionContext *c)
{
    const int8_t *mission = &s->host->settings.mission_id; /* 0x00E38EA8 */
    static const int32_t pottery_mission = 2; /* 0x00579590, read from the pinned EXE */
    if (!s->messages_bound || s->tick.current_player == NULL || s->day.year == NULL ||
        s->day.month == NULL || s->tutorial.flags == NULL ||
        native(s, PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR, 2) == NULL)
        return 0;
    *c = (PharaohEventActionContext){.players = (uint8_t *)(void *)s->saved->view.players,
        .current_player = (const int32_t *)(const void *)s->tick.current_player,
        .event_popup = (int32_t *)(void *)&s->g.event_popup,
        .current_year = s->day.year, .current_month = s->day.month,
        .scenario_start_year = native(s, PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR, 2),
        .current_request = &s->messages.current_request,
        .trade_prices = native(s, PHARAOH_SCENE_NATIVE_RESOURCE_PRICES, 4), .trade_route_limits = native(s, PHARAOH_SCENE_NATIVE_TRADE_LIMITS, 4),
        .cities = (PharaohEmpireCityRecord *)(void *)s->saved->view.empire_cities,
        .objects = (PharaohEmpireObjectRecord *)(void *)s->saved->view.empire_objects,
        .climate = native(s, PHARAOH_SCENE_NATIVE_SAVED_DIFFICULTY, 1), /* 0x00784CB0 */
        .pottery_tutorial_set = s->tutorial.flags + 8, /* 0x007027C0 */
        .mission_id = mission, .pottery_tutorial_mission = &pottery_mission,
        .custom_scenario = native(s, PHARAOH_SCENE_NATIVE_SCENARIO_MODE, 4),
        .is_due = events_is_due, .event_by_id = events_by_id,
        .announcement_text = events_announcement, .build_payload = events_payload,
        .post_message = events_post, .is_chain_target = events_chain_target,
        .reason_phrase = events_reason, .chain_event = events_chain,
        .months_remaining = events_months, .months_until_due = events_until_due,
        .travel_months = events_travel_months, .troops_dispatched = events_troops_dispatched,
        .recall_legions = events_recall, .change_kingdom = events_kingdom,
        .change_health = events_health, .temple_wage_bonus = ratings_wage_bonus,
        .set_tutorial_flag = mood_tutorial, .destroy_first_building = events_destroy_first,
        .city_for_trade_route = events_route_city, .trade_route_open = events_route_open,
        .object_city_image = events_city_image, .object_sells_resource = events_object_sells,
        .object_buys_resource = events_object_buys, .trade_status_update = events_trade_status,
        .start_locusts = cheat_locusts, .frog_plague = cheat_frogs,
        .hailstorm = cheat_hailstorm, .blood_river = cheat_health_sweep,
        .crime_wave = cheat_criminals, .mummies = cheat_spawn_effect,
        .process_flood = events_flood, .process_gift = events_gift, .user_data = s};
    return c->trade_prices != NULL && c->trade_route_limits != NULL && c->climate != NULL &&
        c->custom_scenario != NULL;
}

static void events_process(void *data, PharaohScenarioEvent *e) /* 0x0044C660 */
{
    PharaohWindowsSimulation *s = data;
    PharaohEventActionContext c;
    if (!events_bind(s, &c)) {
        s->unbound_callbacks |= MISSING_INVASION;
        return;
    }
    pharaoh_event_process(&c, e);
}

/* ---- the earthquake step 0x0044BE30 and its tile break 0x0044BD50 ---- */

static void quake_destroy_by_fire(void *data, int32_t building, uint8_t origin) /* 0x0046D100 */
{ pharaoh_building_destroy_by_fire(&sim(data)->lifecycle, building, origin); }
static void quake_fault_image(void *data, int32_t x, int32_t y, int32_t value) /* 0x004798E0 */
{ pharaoh_map_set_fault_image(pharaoh_mission_scene_surface(sim(data)->scene), x, y, value); }
static void quake_refresh_roads(void *data) /* 0x0047B570 */
{ pharaoh_map_refresh_roads(pharaoh_mission_scene_surface(sim(data)->scene)); }
static void quake_refresh_paved(void *data, int32_t x0, int32_t y0, int32_t x1, int32_t y1,
    int32_t mode) /* 0x00475720 */
{
    pharaoh_map_refresh_paved_region(pharaoh_mission_scene_surface(sim(data)->scene),
        x0, y0, x1, y1, (uint32_t)mode);
}

static void quake_break_tile(void *data, int32_t x, int32_t y) /* 0x0044BD50 */
{
    PharaohWindowsSimulation *s = data;
    const PharaohSavedGameGeometry *g = pharaoh_mission_scene_geometry(s->scene);
    const PharaohEarthquakeTileState state = {.buildings = s->saved->view.buildings,
        .building_ids = s->saved->view.building_ids, .terrain = s->saved->view.terrain,
        .grid_start = &g->grid_start, .map_width = &g->width, .map_height = &g->height};
    const PharaohEarthquakeTileOperations o = {.user_data = s,
        .destroy_by_fire = quake_destroy_by_fire, .destroy_linked = collapse_linked_parts,
        .sound = collapse_sound, .set_fault_image = quake_fault_image,
        .refresh_gardens = refresh_gardens, .refresh_roads = quake_refresh_roads,
        .refresh_paved = quake_refresh_paved, .routing_citizen = merge_citizen_rect,
        .routing_noncitizen = merge_noncitizen_rect, .routing_walls = collapse_routing_walls,
        .spawn_dust = collapse_dust};
    pharaoh_earthquake_break_tile(&state, &o, x, y);
}

static int32_t quake_tile_free(void *data, int32_t x, int32_t y) /* 0x0044BD20 */
{
    PharaohWindowsSimulation *s = data;
    return pharaoh_scenario_earthquake_tile_free(s->saved->view.terrain,
        pharaoh_mission_scene_geometry(s->scene)->grid_start, x, y) ? 1 : 0;
}

static void quake_post(void *data, int32_t message, int32_t tile, PharaohEventMessagePayload *p)
{ invasion_event_post(data, message, 0, tile, p); }

static uint8_t earthquake_step(void *data, PharaohScenarioEvent *event)
{
    PharaohWindowsSimulation *s = data;
    const PharaohSavedGameGeometry *g = pharaoh_mission_scene_geometry(s->scene);
    const PharaohEarthquakeStepState state = {.event_popup = &s->g.event_popup,
        .map_grid_start = &g->grid_start, .map_width = &g->width, .map_height = &g->height,
        .random = &s->host->game_random_generator.values->random_1_7_bit}; /* 0x00D3B374 */
    const PharaohEarthquakeStepOperations o = {.user_data = s, .due = invasion_due,
        .break_tile = quake_break_tile, .tile_free = quake_tile_free,
        .announcement_text = events_announcement32, .build_payload = invasion_payload,
        .post = quake_post};
    if (!s->messages_bound || !lifecycle_bound_ok(s) ||
        pharaoh_mission_scene_surface(s->scene) == NULL ||
        s->host->game_random_generator.values == NULL ||
        native(s, PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR, 2) == NULL) {
        s->unbound_callbacks |= MISSING_EARTHQUAKE;
        return 0;
    }
    return pharaoh_earthquake_step(&state, &o, event);
}

/* ---- fireman, type 10 (0x0048DED0) ---- */

static int32_t fireman_dispatch(void *data, int32_t walker) /* 0x0048E5E0 */
{
    return pharaoh_walker_dispatch_to_fire(&sim(data)->fire_dispatch, walker);
}

static int32_t fireman_direction(void *data, int32_t x, int32_t y, int32_t to_x, int32_t to_y)
{
    return (int32_t)naval_direction(data, x, y, to_x, to_y); /* 0x0051CBA0 */
}

static void fireman_action(void *data)
{
    pharaoh_walker_fireman_action_live(&sim(data)->fireman);
}

static void bind_fireman(PharaohWindowsSimulation *s, const int32_t (*groups)[2])
{
    const PharaohSavedSceneViews *v = &s->saved->view;
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    const PharaohSceneRouting *routing = pharaoh_mission_scene_routing(s->scene);
    const int32_t *burning_total = native(s, PHARAOH_SCENE_NATIVE_BURNING_TOTAL, 4);  /* 0x0078D804 */
    const int16_t *burning_list = native(s, PHARAOH_SCENE_NATIVE_BURNING_LIST, 2);    /* 0x0078DD90 */
    const int32_t *burning_count = native_or(s, PHARAOH_SCENE_NATIVE_BURNING_COUNT, 4,
        &s->g.burning_count);                                                         /* 0x0078D7FC */
    if (surface == NULL || routing == NULL || burning_total == NULL || burning_list == NULL) return;
    s->fire_dispatch = (PharaohWalkerFireDispatchContext){.walkers = v->walkers,
        .buildings = v->buildings, .burning_count = burning_total, .burning_ids = burning_list,
        .burning_list_count = burning_count,
        .dispatch_count = &s->fire_search.best_unassigned_distance,
        .search = &s->fire_search, .slot_walkers = s->ferry.slot_walkers};
    s->fireman = (PharaohFiremanLive){.user_data = s, .dispatch_to_fire = fireman_dispatch,
        .melee = walker_melee, .corpse_tick = gatherer_wait, .road_within = criminal_road_within,
        .move_cross_country = spear_advance, .patrol = misc_patrol, .roam_update = roam_update,
        .detach_slot = walker_detach_slot, .move = gatherer_move,
        .cross_country_setup = misc_cross_country, .play_sound = spear_sound,
        .direction_to = fireman_direction, .current_walker = s->walker_cycle.current_walker,
        .orientation = surface->orientation, .image_direction = &s->g.walker_direction,
        .result_x = surface->area_x, .result_y = surface->area_y,
        .distance_x = &s->g.distance_x, .distance_y = &s->g.distance_y,
        .walker_type_stats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figure_models + 4), /* 0x007090D0 */
        .building_ids = routing->building_ids, .image_groups = groups,
        .corpse_offsets = walker_corpse_offsets, .buildings = v->buildings, .walkers = v->walkers};
    walker_actions[10] = fireman_action;
}

/* ---- kingdom road access 0x00457AF0 -------------------------------- */

/* The monument access finders write the road tile of each monument kind. */
static const PharaohBuildingTypeRecord *access_buildings(void *data)
{
    return ((PharaohWindowsSimulation *)data)->saved->view.buildings;
}

static uint8_t access_sun_temple(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00542F40 */
{
    /* The finder indexes the part rows 0x00601DD8 at their fourth DWORD 0x00601DE4. */
    return pharaoh_sun_temple_access_tile(access_buildings(data), id,
        (const PharaohSunTemplePartDefinition *)(const void *)&pharaoh_sun_temple_parts[0].kind,
        x, y);
}

static uint8_t access_library(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x0040EB90 */
{
    PharaohWindowsSimulation *s = data;
    if (s->monument_images == NULL) return 0;
    return pharaoh_library_work_tile(access_buildings(data),
        (const PharaohLibraryEntranceDefinition *)(const void *)
            &s->monument_images->library_object.parts[0].preserved_word_2, id, x, y);
}

static uint8_t access_entrance(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00401AF0 */
{
    return pharaoh_monument_entrance_offset_6_minus_8(access_buildings(data), id, x, y);
}

static uint8_t access_caesareum(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00417490 */
{
    PharaohWindowsSimulation *s = data;
    const PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(s->scene);
    if (surface == NULL || surface->orientation == NULL) return 0;
    return pharaoh_caesareum_work_tile(access_buildings(data), *surface->orientation, id, x, y);
}

static uint8_t access_lighthouse(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x004E6AE0 */
{
    return pharaoh_lighthouse_work_tile(access_buildings(data), id, x, y);
}

static uint8_t access_mausoleum(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x004E0C50 */
{
    return pharaoh_mausoleum_get_work_tile(
        (const PharaohMausoleumWorkTileRecord *)(const void *)access_buildings(data), id, x, y);
}

static PharaohBuildingTypeRecord *access_tomb_buildings(void *data)
{
    return (PharaohBuildingTypeRecord *)(void *)((PharaohWindowsSimulation *)data)->saved->view.buildings;
}

static uint8_t access_small_tomb(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00545A30 */
{
    return (uint8_t)pharaoh_small_royal_tomb_get_access_tile(access_tomb_buildings(data), id, x, y);
}

static uint8_t access_medium_tomb(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00558F00 */
{
    return (uint8_t)pharaoh_medium_royal_tomb_get_access_tile(access_tomb_buildings(data), id, x, y);
}

static uint8_t access_large_tomb(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00556230 */
{
    return (uint8_t)pharaoh_large_royal_tomb_get_access_tile(access_tomb_buildings(data), id, x, y);
}

static uint8_t access_grand_tomb(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x0054F8A0 */
{
    return (uint8_t)pharaoh_grand_royal_tomb_get_access_tile(access_tomb_buildings(data), id, x, y);
}

static void access_explosion(void *data, int32_t x, int32_t y, int32_t size, int32_t mode) /* 0x0048C0E0 */
{
    collapse_dust(data, x, y, size, (uint8_t)mode);
}

/* The houses without a road, the obstructed kingdom road and its repair
   reach the same city owners as the collapse handler. */
static void bind_kingdom_access(PharaohWindowsSimulation *s)
{
    PharaohBuildingAccessOperations *ops = pharaoh_mission_scene_kingdom_operations(s->scene);
    if (ops == NULL) return;
    *ops = (PharaohBuildingAccessOperations){.user_data = s,
        .sun_temple_position = access_sun_temple, .library_position = access_library,
        .entrance_position = access_entrance, .caesareum_position = access_caesareum,
        .lighthouse_position = access_lighthouse, .mausoleum_position = access_mausoleum,
        .small_tomb_position = access_small_tomb, .medium_tomb_position = access_medium_tomb,
        .large_tomb_position = access_large_tomb, .grand_tomb_position = access_grand_tomb,
        .displace_house = misc_displaced, .post_problem = sentiment_post_warning,
        .post_message = invasion_post_message, .remove_special = collapse_complex_parts,
        .remove_footprint = collapse_clear_rect, .clear_farm_tiles = collapse_undo_venue,
        .explosion_cloud = access_explosion, .clear_parts = collapse_linked_parts,
        .refresh_water = merge_citizen_rect, .refresh_citizen = merge_noncitizen_rect};
}

/* ---- city ambient stream of the game frame 0x004D6F9F ---------------- */

_Static_assert(offsetof(PharaohSettingsFile, sound_city_volume) -
    offsetof(PharaohSettingsFile, sound_music_volume) == 2 * sizeof(int32_t),
    "stream volumes 0x00E38EC8 are music, speech and city");

/* 0x005F9058: the monument value the selector compares with 1000; no native
   code writes it, so it keeps its initial 10000. */
static const int32_t ambient_monument_value = 10000;

static void ambient_raise(void *data, uint32_t channel) /* 0x0053B790 */
{
    PharaohWindowsSimulation *s = data;
    PharaohWindowsStartupHost *h = s->host;
    const PharaohSoundVolumeStepBindings step = {.enabled = &h->sound.ready,
        .stream_enabled = h->sound.state.stream_handles,
        .max_volume = &h->settings.sound_music_volume, .device = &h->sound.state,
        .ops = &h->sound.stream_operations};
    pharaoh_sound_stream_raise_volume(&step, channel);
}

void pharaoh_windows_simulation_ambient_stream(PharaohWindowsSimulation *s, uint8_t window,
    const uint32_t scores[12], const uint32_t *total)
{
    PharaohWindowsStartupHost *h;
    const int32_t *locusts, *sound_second, *sound_third;
    if (s == NULL || scores == NULL || total == NULL) return;
    h = s->host;
    locusts = native(s, PHARAOH_SCENE_NATIVE_LOCUST_COUNTDOWN, 4);
    sound_third = native(s, PHARAOH_SCENE_NATIVE_SOUND_COUNTDOWN_THIRD, 4);
    sound_second = native(s, PHARAOH_SCENE_NATIVE_SOUND_COUNTDOWN_SECOND, 4);
    if (locusts == NULL || sound_third == NULL || sound_second == NULL) return;
    if (*locusts != 0 || *sound_third != 0 || *sound_second != 0) return;
    if (h->city_scroll_requested != 0) {
        /* 0x0053B6F0 on channel 2 while the camera scrolls. */
        int32_t unused_music = 0, unused_speech = 0;
        const PharaohSoundStreamFadeContext fade = {&h->sound.state,
            &h->sound.stream_operations, &h->sound.ready, &unused_music, &unused_speech};
        pharaoh_sound_stream_fade_down(&fade, 2);
    } else if (window == WindowCity || window == WindowBuildingInfo ||
            window == WindowMessageDialog) {
        const PharaohScenarioPlayerRuntime *player =
            &s->saved->view.players[*s->saved->view.current_player];
        PharaohAmbientSelectContext c = {.enabled = &h->sound.ready,
            .scores = (const int32_t *)(const void *)scores,
            .total = (const int32_t *)(const void *)total,
            .population = &player->population, .monument_value = &ambient_monument_value,
            .active = &h->settings.sound_city_enabled, .current = &s->ambient_stream_current,
            .sound = &h->sound.state, .ops = &h->sound.stream_operations,
            .user = s, .fade_up = ambient_raise};
        pharaoh_ambient_select_live(&c);
    } else if (pharaoh_digital_sound_stream_is_playing(&h->sound.state, 2,
            &h->sound.stream_operations) != 0) {
        pharaoh_digital_sound_stream_close(&h->sound.state, 2, &h->sound.stream_operations);
    }
}

const PharaohCityOverlayRefreshContext *pharaoh_windows_simulation_tomb_overlay(
    PharaohWindowsSimulation *s)
{
    if (s == NULL || s->tomb_images == NULL || s->lifecycle.highest_building_id == NULL)
        return NULL;
    for (int32_t k = 0; k < 4; ++k)
        if (!s->tomb_images(s->tomb_images_data, k, &s->tomb_overlay_images[k])) return NULL;
    s->tomb_overlay = (PharaohCityOverlayRefreshContext){
        .highest_building_id = (const int32_t *)(const void *)s->lifecycle.highest_building_id,
        .buildings = s->saved->view.buildings,
        .tombs = {&s->tomb_overlay_images[0].images, &s->tomb_overlay_images[1].images,
            &s->tomb_overlay_images[2].images, &s->tomb_overlay_images[3].images}};
    return &s->tomb_overlay;
}
