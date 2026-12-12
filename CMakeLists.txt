cmake_minimum_required(VERSION 3.25)

project(LostTomb LANGUAGES C RC)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(pharaoh_game STATIC
    game/monuments/obelisk_queries.c
    game/scenario/saved_game_upgrades.c
    game/scenario/saved_history.c
    game/scenario/saved_walker_names.c
    game/scenario/saved_event_upgrade.c
    game/scenario/saved_game_schema.c
    game/monuments/build_requirements.c
    game/monuments/laborer_jobs.c
    game/core/x87_numeric.c
    game/core/projectile_angle.c
    game/core/projectile_direction.c
    game/walker/cross_country_setup.c
    game/walker/sound.c
    game/walker/projectile_create.c
    game/walker/projectile_path.c
    game/walker/walker_target_search.c
    game/walker/ferry_boarding.c
    game/walker/contact.c
    game/walker/motion.c
    game/walker/combat_steps.c
    game/walker/chain_callbacks.c
    game/monuments/base_progress.c
    game/commerce/export_keep.c
    game/commerce/luxury_goods.c
    game/monuments/pyramid_work_queries.c
    game/monuments/pyramid_claim.c
    game/monuments/pyramid_progress.c
    game/monuments/pyramid_construction.c
    game/simulation/flood_canals.c
    game/simulation/flood_end.c
    game/building/work_camp.c
    game/commerce/storage_source.c
    game/monuments/laborer_job_finders.c
    game/monuments/monument_laborer_checks.c
    game/monuments/monument_material_checks.c
    game/monuments/monument_placement.c
    game/monuments/pyramid_workers.c
    game/monuments/complex_progress.c
    game/map/road_network.c
    game/map/water_routing.c
    game/building/dock_access.c
    game/map/road_access.c
    game/building/linked_parts.c
    game/scenario/scene_counts.c
    game/scenario/scene_ui.c
    game/population/health_coverage.c
    game/population/food_supply_query.c
    game/ui/build_menu.c
    game/core/integer_round_up.c
    game/ui/city_ingame_dispatch.c
    game/ui/window_procedure_keys.c
    game/ui/city_input_program_data.c
    game/ui/city_input_action_bindings.c
    game/ui/editor_city_tools.c
    game/ui/editor_city_route_actions_live.c
    game/ui/building_info_live.c
    game/ui/building_info_program_data.c
    game/ui/building_info_actions_live.c
    game/ui/building_info_action_bindings.c
    game/ui/city_pending_actions.c
    game/ui/walker_phrase_live.c
    game/ui/city_undo_live.c
    game/ui/building_info_draw_live.c
    game/ui/building_info_panels.c
    game/ui/industry_panels.c
    game/ui/ship_panels.c
    game/ui/building_info_draw_bindings.c
    game/ui/building_info_init_support.c
    game/ui/building_info_init_bindings.c
    game/ui/building_info_content_live.c
    game/ui/unit_panel_live.c
    game/ui/unit_command_ui.c
    game/assets/sprite_pixel_conversion.c
    game/assets/sprite_fetch_rows.c
    game/assets/sprite_pixel_loading.c
    game/assets/sprite_auxiliary.c
    game/assets/sprite_libraries.c
    game/assets/sprite_library_read.c
    game/commerce/market_selection.c
    game/commerce/market_storage_search.c
    game/commerce/storage_queries.c
    game/commerce/storage_withdraw.c
    game/commerce/granary_repair.c
    game/commerce/granary_supply.c
    game/city/advisor_reasons.c
    game/city/advisor_finance.c
    game/city/finance_money.c
    game/ui/advisor_initialize.c
    game/ui/advisor_open.c
    game/scenario/tutorial_advisors.c
    game/scenario/tutorial_messages.c
    game/ui/event_text_format.c
    game/ui/event_phrase_keys.c
    game/ui/monument_names.c
    game/ui/city_input_actions.c
    game/ui/city_map_input.c
    game/ui/construction_input.c
    game/ui/construction_finish.c
    game/editor/terrain_refresh.c
    game/editor/elevation.c
    game/map/construction_routes.c
    game/map/construction_footprint.c
    game/map/wall_construction.c
    game/map/route_tile_placement.c
    game/map/land_route_fill.c
    game/map/route_walk.c
    game/map/construction_route_actions.c
    game/map/construction_connections.c
    game/map/surface_paint.c
    game/map/bridge_placement.c
    game/map/bridge_removal.c
    game/monuments/pyramid_demolition.c
    game/monuments/placement.c
    game/building/construction_resource_warnings.c
    game/building/construction_commit_support.c
    game/building/construction_site_checks.c
    game/building/construction_basic_warnings.c
    game/building/housing_warnings.c
    game/building/housing_construction.c
    game/building/demolition.c
    game/building/construction_commit.c
    game/building/construction_preview.c
    game/runtime/sound_effect_player.c
    game/building/entertainment_construction.c
    game/building/construction_undo.c
    game/monuments/pyramid_preview.c
    game/ui/message_dialog_live.c
    game/city/labor.c
    game/map/ferry_routing.c
    game/building/ferry_queues.c
    game/city/taxes.c
    game/city/prosperity.c
    game/city/food_rate.c
    game/military/formation_counts.c
    game/military/construction_alert.c
    game/military/request_dispatch.c
    game/scenario/request_dispatch.c
    game/ui/city_message_policy.c
    game/ui/city_message_publish.c
    game/scenario/tutorial_complete.c
    game/city/food_supply.c
    game/commerce/trader_records.c
    game/building/construction_warnings.c
    game/building/occupancy_query.c
    game/building/type_queries.c
    game/building/farm_harvest.c
    game/building/venue_geometry.c
    game/building/tick_counters.c
    game/building/sphinx_queries.c
    game/core/record_geometry.c
    game/core/ring_queue.c
    game/core/intrusive_list.c
    game/core/byte_tokenizer.c
    game/scenario/saved_scene_storage.c
    game/scenario/saved_scene_reader.c
    game/scenario/saved_game_io.c
    game/scenario/saved_routes.c
    game/scenario/player_relayout.c
    game/core/crt_random.c
    game/core/compression_tables.c
    game/core/memory_fill.c
    game/core/compression_io.c
    game/core/pk_explode.c
    game/core/pk_implode.c
    game/runtime/compression_buffer.c
    game/runtime/crt_x87_math.c
    game/runtime/crt_ieee_raise.c
    game/runtime/crt_math_dispatch.c
    game/runtime/crt_asin.c
    game/core/pk_explode_data.c
    game/core/memory_strings.c
    game/core/text_length.c
    game/core/integer_clamp.c
    game/core/percentage_adjust.c
    game/core/percentage_scale.c
    game/core/static_objects.c
    game/core/static_lifetimes.c
    game/editor/city_detail_buttons.c
    game/editor/event_buttons.c
    game/editor/event_list.c
    game/editor/select_list.c
    game/editor/city_route_buttons.c
    game/editor/empire_object_nudge.c
    game/editor/god_buttons.c
    game/editor/map_reset.c
    game/editor/map_dialog_action.c
    game/editor/modal_actions.c
    game/editor/monument_buttons.c
    game/editor/numeric_dialog.c
    game/editor/option_buttons.c
    game/editor/navigation_buttons.c
    game/editor/permission_buttons.c
    game/editor/popup_actions.c
    game/editor/route_geometry.c
    game/editor/validation.c
    game/editor/terrain_kinds.c
    game/events/event_actions.c
    game/events/event_queries.c
    game/events/gift_buttons.c
    game/military/enemy_queries.c
    game/military/army_update.c
    game/military/enemy_ship_queries.c
    game/military/naval_behavior.c
    game/military/legion_orders.c
    game/military/native_orders.c
    game/military/legion_requests.c
    game/military/academy_queries.c
    game/military/recruiter_spawn.c
    game/military/shipwright_demand.c
    game/military/transport_boats.c
    game/military/boat_dock_states.c
    game/military/ship_status.c
    game/monuments/stages.c
    game/monuments/monument_objects.c
    game/monuments/sphinx_work.c
    game/monuments/abu_simbel_work.c
    game/monuments/monument_work_spots.c
    game/monuments/pyramid_frontier_sort.c
    game/monuments/provision_kinds.c
    game/monuments/burial_goods.c
    game/monuments/definitions.c
    game/monuments/scenario_slots.c
    game/monuments/tile_removal.c
    game/monuments/startup_geometry.c
    game/monuments/mausoleum_projection.c
    game/monuments/royal_tomb_queries.c
    game/monuments/mausoleum_projection.c
    game/map/service_visit.c
    game/map/routing_search.c
    game/map/terrain_queries.c
    game/map/scene_grid.c
    game/map/venue_tiles.c
    game/map/image_context.c
    game/map/tile_adjacency.c
    game/population/age_counts.c
    game/population/demography_tables.c
    game/population/culture_metrics.c
    game/population/house_services.c
    game/population/house_evolve.c
    game/population/service_provision.c
    game/population/house_economy.c
    game/population/house_consumption.c
    game/population/migration.c
    game/city/labor_unemployment.c
    game/commerce/warehouse_trade.c
    game/building/lifecycle.c
    game/building/lifecycle_data.c
    game/building/fire.c
    game/core/crt_qsort.c
    game/religion/god_effects.c
    game/religion/god_curses.c
    game/religion/god_dispatch.c
    game/religion/building_types.c
    game/religion/bast_blessing.c
    game/rendering/overlay_columns.c
    game/rendering/overlay_tiles.c
    game/rendering/overlay_metrics.c
    game/rendering/minimap_native_metrics.c
    game/rendering/minimap_metric_bindings.c
    game/rendering/open_tomb_overlay.c
    game/rendering/monument_spot_animation.c
    game/rendering/monument_spot_draw.c
    game/rendering/monument_scene_data.c
    game/rendering/sun_temple_draw.c
    game/rendering/abu_simbel_draw.c
    game/rendering/obelisk_draw.c
    game/rendering/pyramid_draw.c
    game/rendering/pyramid_walker_draw.c
    game/rendering/granary_draw.c
    game/rendering/temple_annex_draw.c
    game/rendering/building_animation_offset.c
    game/rendering/building_stock_draw.c
    game/rendering/primitives.c
    game/rendering/building_animations.c
    game/rendering/image_draw.c
    game/rendering/terrain_diamond.c
    game/rendering/city_object_layers.c
    game/rendering/city_building_ghost.c
    game/rendering/construction_ghost_parts.c
    game/rendering/city_ground.c
    game/rendering/overlay_top.c
    game/rendering/city_top.c
    game/rendering/city_render.c
    game/rendering/water_lift_image.c
    game/rendering/debug_sprite.c
    game/rendering/sprite_cycle.c
    game/rendering/sprite_raw_blit.c
    game/rendering/sprite_rle_blit.c
    game/rendering/upper_sprite_draw.c
    game/runtime/frame_gate.c
    game/runtime/graphics_frame_restore.c
    game/runtime/figure_action_none.c
    game/runtime/placement_destructors.c
    game/runtime/graphics_directdraw_enable.c
    game/runtime/graphics_device_startup.c
    game/runtime/graphics_display_configuration.c
    game/runtime/graphics_screen_resize.c
    game/runtime/graphics_surfaces.c
    game/runtime/graphics_surfaces_clear.c
    game/runtime/graphics_surface_context.c
    game/runtime/graphics_refresh.c
    game/runtime/graphics_startup.c
    game/runtime/platform_measure_speed.c
    game/runtime/file_loading.c
    game/runtime/file_list.c
    game/runtime/file_size.c
    game/runtime/game_file_upgrade.c
    game/runtime/crt_error_translation.c
    game/runtime/crt_calendar.c
    game/runtime/crt_heap_resize.c
    game/runtime/crt_heap_alloc.c
    game/runtime/crt_startup_leaves.c
    game/runtime/crt_numeric_bits.c
    game/runtime/crt_varargs.c
    game/runtime/crt_signal_table.c
    game/runtime/crt_stream_buffer.c
    game/runtime/chunk_io.c
    game/runtime/crt_unwind_state.c
    game/runtime/crt_lowio.c
    game/runtime/crt_file_length.c
    game/runtime/crt_new_handler_dispatch.c
    game/runtime/crt_multibyte.c
    game/runtime/crt_runtime_leaves.c
    game/runtime/crt_stack_probe.c
    game/runtime/walker_action_profile.c
    game/runtime/legacy_stream_pool.c
    game/runtime/current_directory.c
    game/runtime/file_directory_reset.c
    game/runtime/file_exists.c
    game/runtime/file_path_helpers.c
    game/runtime/file_media_root.c
    game/runtime/file_exists_media_fallback.c
    game/runtime/file_extension_operations.c
    game/runtime/file_read_part.c
    game/runtime/file_positioned_writing.c
    game/runtime/file_writing.c
    game/runtime/loading_text.c
    game/runtime/animation_frame_state.c
    game/runtime/animation_tick_counters.c
    game/runtime/random_generator.c
    game/runtime/simulation_tick.c
    game/runtime/native_leaf_queries.c
    game/runtime/pending_ui_state.c
    game/runtime/autosave_dispatch.c
    game/runtime/city_player_countdown.c
    game/runtime/mouse_update.c
    game/runtime/game_tick_gate.c
    game/runtime/camera_scroll.c
    game/runtime/application_startup.c
    game/runtime/application_settings_shutdown.c
    game/runtime/application_game_shutdown.c
    game/runtime/application_message_loop.c
    game/runtime/application_window_messages.c
    game/runtime/application_window_activation.c
    game/runtime/digital_sound_stream.c
    game/runtime/sound_stream_fade.c
    game/runtime/smack_video_shutdown.c
    game/runtime/application_startup_prepare.c
    game/runtime/application_winmain_run.c
    game/runtime/application_shutdown.c
    game/runtime/cursor_selection.c
    game/runtime/input_transient_reset.c
    game/runtime/status_log_append.c
    game/runtime/status_log_format.c
    game/runtime/status_log_timestamp.c
    game/runtime/format_unbounded.c
    game/runtime/screen_background_dispatch.c
    game/runtime/event_reason_phrases.c
    game/runtime/application_media_probe.c
    game/runtime/application_window.c
    game/runtime/application_window_startup.c
    game/runtime/application_display_startup.c
    game/runtime/model_text.c
    game/runtime/music_manager.c
    game/runtime/music_population.c
    game/runtime/sound_file_table.c
    game/runtime/sound_file_id_load.c
    game/runtime/sound_effect_files.c
    game/runtime/sound_effect_initialization.c
    game/runtime/building_sound_files.c
    game/runtime/sound_effect_request.c
    game/runtime/sound_initialization.c
    game/runtime/digital_sound_device.c
    game/runtime/city_sound.c
    game/runtime/game_data_loading.c
    game/runtime/text_catalog.c
    game/runtime/text_loading.c
    game/runtime/trade_recommendations.c
    game/runtime/tax_sentiment_model.c
    game/runtime/video_player.c
    game/runtime/video_blit.c
    game/runtime/smacker_window_video_start.c
    game/runtime/timed_window_transition.c
    game/runtime/startup_window_transition.c
    game/runtime/startup_foreground_slice.c
    game/runtime/startup_frame_slice.c
    game/runtime/fast_forward_note.c
    game/runtime/settings_ini.c
    game/runtime/settings_load.c
    game/runtime/building_model_loading.c
    game/runtime/figure_model_loading.c
    game/runtime/game_state_initialization.c
    game/runtime/lifecycle_guard_live.c
    game/runtime/city_view.c
    game/runtime/city_rotation.c
    game/runtime/city_warning_clear.c
    game/map/map_ring.c
    game/monuments/pyramid_tile_query.c
    game/map/surface_queries.c
    game/map/grid_geometry.c
    game/map/pyramid_surface.c
    game/map/vegetation_tiles.c
    game/map/surface_tiles.c
    game/building/kingdom_access.c
    game/map/access_routing.c
    game/map/animal_routing.c
    game/map/building_access_queries.c
    game/map/native_leaf_flags.c
    game/map/water_targets.c
    game/map/terrain_ring_distance.c
    game/map/dune_region.c
    game/map/floodplain_normalize.c
    game/map/moisture_rebuild.c
    game/map/moisture_numeric.c
    game/map/moisture_queries.c
    game/scenario/scene_surface.c
    game/map/construction_region_images.c
    game/map/road_images.c
    game/map/deepwater.c
    game/map/floodplain_images.c
    game/map/water_images.c
    game/map/surface_refresh_all.c
    game/map/entry_exit_flags.c
    game/map/surface_image_tables.c
    game/map/channel_images.c
    game/map/surface_regions.c
    game/map/surface_packing.c
    game/monuments/mausoleum_images.c
    game/monuments/pyramid_images.c
    game/monuments/pyramid_image_data.c
    game/building/venue_images.c
    game/monuments/image_updates.c
    game/monuments/image_queries.c
    game/monuments/royal_tomb_images.c
    game/building/temple_images.c
    game/building/temple_image_tables.c
    game/map/rotated_buildings.c
    game/map/water_building_images.c
    game/map/desirability_rings.c
    game/map/surface_placement.c
    game/map/farm_tiles.c
    game/building/allocation.c
    game/building/construction_load.c
    game/building/construction_support.c
    game/building/allocation_definitions.c
    game/building/house_health.c
    game/building/vacant_lots.c
    game/runtime/city_warning.c
    game/map/building_tiles.c
    game/map/house_water.c
    game/map/house_image_data.c
    game/runtime/text_input_state.c
    game/runtime/startup_asset_loading.c
    game/runtime/window_geometry.c
    game/runtime/settings_default_names.c
    game/scenario/campaign_start.c
    game/scenario/campaign_continue.c
    game/scenario/campaign_records.c
    game/scenario/campaign_mission_load.c
    game/scenario/scenario_state_read.c
    game/scenario/saved_game_state_read.c
    game/scenario/saved_game_initialize.c
    game/scenario/mission_schema.c
    game/scenario/scene_assets.c
    game/scenario/scene_routing.c
    game/scenario/scene_record_rebuild.c
    game/scenario/scene_records.c
    game/scenario/scene_economy.c
    game/simulation/flood_lists.c
    game/simulation/flood_build.c
    game/scenario/scene_initialize_bindings.c
    game/scenario/scene_asset_bindings.c
    game/scenario/scene_industry.c
    game/scenario/scene_storage.c
    game/scenario/scenario_load_map.c
    game/scenario/scenario_init_custom.c
    game/scenario/scenario_new_game_setup.c
    game/scenario/scenario_start_mission.c
    game/scenario/request_travel.c
    game/scenario/scenario_start_bindings.c
    game/scenario/map_file_load.c
    game/scenario/map_file_exists.c
    game/scenario/scenario_preview.c
    game/scenario/campaign_profile_load.c
    game/scenario/campaign_availability.c
    game/scenario/campaign_file.c
    game/scenario/mission_records.c
    game/scenario/definition_counts.c
    game/simulation/finance_calendar.c
    game/simulation/culture_ratings.c
    game/simulation/disease.c
    game/simulation/industry_production.c
    game/simulation/industry_queries.c
    game/simulation/farm_initialization.c
    game/simulation/flood_simulation.c
    game/simulation/flood_settings.c
    game/commerce/empire_queries.c
    game/commerce/our_city_resource.c
    game/commerce/empire_city_init.c
    game/commerce/empire_route_geometry.c
    game/commerce/empire_images.c
    game/commerce/resource_supply.c
    game/ui/message_tokens.c
    game/ui/city_message_text.c
    game/ui/token_expansion.c
    game/ui/cheat_actions.c
    game/ui/economy_actions.c
    game/ui/settings_actions.c
    game/ui/menu_system_actions.c
    game/ui/building_info_industry_live.c
    game/ui/building_info_services_live.c
    game/ui/building_info_monuments_live.c
    game/ui/label_text.c
    game/ui/main_menu.c
    game/ui/menu_button_frame.c
    game/ui/main_menu_action.c
    game/ui/campaign_menu.c
    game/ui/mission_intermezzo.c
    game/ui/victory_dialog.c
    game/ui/mission_views.c
    game/ui/event_list_scroll.c
    game/ui/briefing.c
    game/ui/briefing_hint.c
    game/ui/tooltip_goods.c
    game/ui/tooltip_text_panels.c
    game/ui/rich_text.c
    game/ui/custom_map_selection.c
    game/ui/family_menu_actions.c
    game/ui/player_profile_actions.c
    game/ui/family_options.c
    game/ui/load_save_actions.c
    game/ui/file_selector.c
    game/ui/menu_option_reset.c
    game/ui/load_save_dialog.c
    game/ui/menu_modal_buttons.c
    game/ui/menu_tail_actions.c
    game/ui/message_actions.c
    game/ui/selection_button_actions.c
    game/ui/table_actions.c
    game/ui/map_selection_rating.c
    game/ui/map_selection_invasions.c
    game/ui/player_selection.c
    game/ui/panel_frame.c
    game/ui/front_menu_input.c
    game/ui/front_menu_action.c
    game/ui/front_menu_render.c
    game/ui/high_scores.c
    game/ui/small_button_callbacks.c
    game/ui/message_box.c
    game/ui/menu_dialog.c
    game/ui/bitmap_font.c
    game/ui/cheat_lookup.c
    game/ui/generic_button_focus.c
    game/ui/menu_dropdown_draw.c
    game/ui/menu_dropdown_input.c
    game/scenario/mission_scene.c
    game/scenario/mission_scene_program.c
    game/ui/image_button_input.c
    game/ui/empire_hit_testing.c
    game/ui/options_windows.c
    game/ui/empire_window_draw.c
    game/ui/message_list_draw.c
    game/ui/festival_window.c
    game/scenario/saved_scene_native.c
    game/runtime/game_main.c
    game/ui/file_dialog_confirm.c
    game/editor/event_edit_window.c
    game/ui/map_selection_window_draw.c
    game/rendering/venue_ghost.c
    game/editor/event_summary.c
    game/rendering/rotating_building_ghost.c
    game/rendering/triple_building_ghost.c
    game/military/invasion_launch.c
    game/building/industry_production.c
    game/simulation/tick_phases.c
    game/events/gift_event.c
    game/events/invasion_event.c
    game/population/house_food_consumption.c
    game/commerce/bazaar_sources.c
    game/commerce/industry_delivery.c
    game/commerce/trader_spawn.c
    game/editor/empire_resource_validation.c
    game/editor/empire_file_routes.c
    game/events/earthquake_step.c
    game/events/event_followup.c
    game/commerce/storage_gathering_rank.c
    game/commerce/resource_availability.c
    game/ui/empire_object_place.c
    game/map/water_lift_propagation.c
    game/commerce/export_yard_search.c
    game/commerce/storage_delivery_destination.c
    game/simulation/day_tick.c
    game/rendering/paired_building_ghost.c
    game/rendering/ferry_ghost.c
    game/scenario/city_score.c
    game/ui/map_selection_list_draw.c
    game/ui/mission_speech_files.c
    game/ui/mission_speech_screen.c
    game/simulation/debt_bailout.c
    game/commerce/ship_sell_from_yard.c
    game/editor/event_list_window.c
    game/events/flood_change_event.c
    game/commerce/ship_buy_from_yard.c
    game/building/building_requirements.c
    game/events/event_wrappers.c
    game/rendering/overlay_column_draw.c
    game/events/request_status.c
    game/commerce/yard_import_capacity.c
    game/events/invasion_warning.c
    game/editor/scenario_settings_window.c
    game/rendering/water_building_ghost3.c
    game/scenario/mission_result_record.c
    game/rendering/water_lift_ghost.c
    game/ui/city_hotkeys.c
    game/ui/icon_row_pick.c
    game/editor/editor_drag_apply.c
    game/rendering/editor_tool_ghost.c
    game/events/earthquake_tile.c
    game/events/event_manager_init.c
    game/simulation/debt_penalty.c
    game/ui/list_slider_drag.c
    game/events/event_month_tick.c
    game/simulation/flood_editor_refresh.c
    game/ui/cheat_window.c
    game/assets/sprite_manager_lifecycle_live.c
    game/building/farm_growth.c
    game/building/nearby_service.c
    game/building/percentage_caption.c
    game/building/record_leaf_queries.c
    game/building/special_access.c
    game/building/walker_generation_live.c
    game/city/health_rating_live.c
    game/city/sentiment_update_live.c
    game/commerce/buyer_destination.c
    game/commerce/buyer_dispatch.c
    game/commerce/buyer_load.c
    game/commerce/buyer_next_stop.c
    game/commerce/delivery_destination_live.c
    game/commerce/delivery_finish_live.c
    game/commerce/storage_visible_live.c
    game/commerce/trade_mode_live.c
    game/editor/paint_apply_live.c
    game/editor/region_bitmap_live.c
    game/editor/route_remove_point_live.c
    game/map/animal_neighbor_live.c
    game/map/entertainer_distances.c
    game/map/ferry_crossing_live.c
    game/map/fertility_refresh_all.c
    game/map/fertility_region.c
    game/map/grid_reset.c
    game/map/reachability_variants.c
    game/map/route_extensions.c
    game/map/route_targets_and_paths.c
    game/map/terrain_target_search.c
    game/map/terrain_updates_live.c
    game/map/vegetation_growth_live.c
    game/map/weighted_target_live.c
    game/military/formation_create_live.c
    game/military/formation_morale_live.c
    game/military/formation_spawn_live.c
    game/military/herd_initialize_live.c
    game/military/recruitment_live.c
    game/military/request_recall_live.c
    game/monuments/completion_live.c
    game/monuments/construction_live.c
    game/monuments/goal_score_live.c
    game/monuments/large_construction_live.c
    game/monuments/mausoleum_preview_live.c
    game/monuments/placement_preview_live.c
    game/monuments/pyramid_assign_worker.c
    game/monuments/pyramid_block_work_live.c
    game/monuments/pyramid_level_wait_live.c
    game/monuments/pyramid_worker_dispatch.c
    game/monuments/resource_consumption_live.c
    game/monuments/pyramid_entrance_tables.c
    game/monuments/pyramid_work_tables.c
    game/monuments/pyramid_placement_tables.c
    game/monuments/sun_temple_parts.c
    game/monuments/mausoleum_parts.c
    game/monuments/complex_monument_tables.c
    game/scenario/scene_monument_images.c
    game/monuments/temple_worker_live.c
    game/monuments/tomb_work_search.c
    game/monuments/undo_mausoleum_parts.c
    game/platform/directdraw_import.c
    game/platform/windows_physical_memory.c
    game/population/player_census_live.c
    game/religion/effect_spawn_live.c
    game/religion/god_mood_live.c
    game/rendering/bitmap_rows_live.c
    game/rendering/preview_construct_live.c
    game/rendering/preview_wrappers.c
    game/rendering/temple_complex_preview_live.c
    game/runtime/ambient_select_live.c
    game/runtime/ambient_tile_live.c
    game/runtime/block_io_live.c
    game/runtime/command_line_tail_live.c
    game/runtime/crt_control_dispatch.c
    game/runtime/crt_decimal_operations_live.c
    game/runtime/crt_decimal_output_live.c
    game/runtime/crt_decimal_parse96.c
    game/runtime/crt_eh_control_live.c
    game/runtime/crt_eh_search_live.c
    game/runtime/crt_entry_live.c
    game/runtime/crt_format_extension.c
    game/runtime/crt_format_live.c
    game/runtime/crt_getcwd_live.c
    game/runtime/crt_integer_parse_live.c
    game/runtime/crt_io_extensions.c
    game/runtime/crt_math_two_arg_live.c
    game/runtime/crt_message_box_live.c
    game/runtime/crt_multiply96_live.c
    game/runtime/crt_process_live.c
    game/runtime/crt_scale96_live.c
    game/runtime/crt_stream_open_dispatch.c
    game/runtime/crt_stream_operations_live.c
    game/runtime/decimal_assignment.c
    game/runtime/destructors_live.c
    game/runtime/dual_buffer_release.c
    game/runtime/eh_dispatch_live.c
    game/runtime/eh_try_range_live.c
    game/runtime/environment_and_descriptors.c
    game/runtime/environment_install_live.c
    game/runtime/exception_filter_live.c
    game/runtime/exit_and_format_wrappers.c
    game/runtime/float_convert_live.c
    game/runtime/frame_pixel_effect_live.c
    game/runtime/game_frame_live.c
    game/runtime/heap_format_leaves.c
    game/runtime/locale_bridge_live.c
    game/runtime/locale_case_live.c
    game/runtime/lowio_open_live.c
    game/runtime/lowio_read_live.c
    game/runtime/lowio_write_live.c
    game/runtime/mbcase_live.c
    game/runtime/media_file_live.c
    game/runtime/music_config_live.c
    game/runtime/numeric_rounding.c
    game/runtime/placement_construct_live.c
    game/runtime/quoted_settings_live.c
    game/runtime/runtime_message_live.c
    game/runtime/signal_raise_live.c
    game/runtime/sound_available_slot.c
    game/runtime/sound_catalog_live.c
    game/runtime/sound_volume_step.c
    game/runtime/spatial_provider_live.c
    game/runtime/spatial_sound_live.c
    game/runtime/sprite_sound_leaves.c
    game/runtime/stream_and_text_leaves.c
    game/scenario/load_extensions.c
    game/scenario/map_load_reset_live.c
    game/scenario/mission_outcome_live.c
    game/scenario/replay_availability_cache.c
    game/scenario/scenario_save_live.c
    game/simulation/flood_list_process.c
    game/simulation/flood_season_live.c
    game/simulation/flood_season_updates.c
    game/simulation/flood_tile_live.c
    game/ui/active_tooltip_live.c
    game/ui/additional_draw_leaves.c
    game/ui/advisor_festival_live.c
    game/ui/advisor_graphs_live.c
    game/ui/advisor_hint_live.c
    game/ui/advisor_panels_live.c
    game/ui/building_warning_live.c
    game/ui/centered_text_pair_live.c
    game/ui/city_summary_live.c
    game/ui/coverage_advisors_live.c
    game/ui/dialog_controls_live.c
    game/ui/dispatch_leaf.c
    game/ui/empire_city_trade_live.c
    game/ui/empire_editor_info_live.c
    game/ui/empire_map_live.c
    game/ui/empire_window_frame.c
    game/ui/file_menu_draw_live.c
    game/ui/finance_advisor_live.c
    game/ui/focus_buttons_live.c
    game/ui/foreground_dispatch_live.c
    game/ui/health_religion_advisors_live.c
    game/ui/help_panel_live.c
    game/ui/high_score_store_live.c
    game/ui/high_score_update_live.c
    game/ui/input_dispatch_partial.c
    game/ui/list_scroll_live.c
    game/ui/menu_panels_live.c
    game/ui/message_dialog_draw_live.c
    game/ui/message_window_live.c
    game/ui/modal_buttons_live.c
    game/ui/modal_dispatch_live.c
    game/ui/monument_provision_live.c
    game/ui/objective_panel_live.c
    game/ui/panel_and_slider.c
    game/ui/panel_extensions.c
    game/ui/population_advisor_live.c
    game/ui/profile_draw_live.c
    game/ui/ratings_advisor_live.c
    game/ui/relative_draw_wrappers.c
    game/ui/request_advisor_live.c
    game/ui/resource_list_live.c
    game/ui/resource_quantity_live.c
    game/ui/resource_settings_live.c
    game/ui/scenario_general_panel_live.c
    game/ui/scenario_goals_live.c
    game/ui/scenario_monument_live.c
    game/ui/scenario_panels_live.c
    game/ui/scroll_marker_live.c
    game/ui/selection_list_live.c
    game/ui/text_cursor_live.c
    game/ui/tooltip_hover_live.c
    game/ui/tooltip_overlay_live.c
    game/ui/warning_draw_live.c
    game/ui/warning_input_live.c
    game/ui/warning_scroll_live.c
    game/ui/window_extensions_live.c
    game/walker/animal_choices.c
    game/walker/cart_image_live.c
    game/walker/combat_reset.c
    game/walker/combat_target_live.c
    game/walker/combat_target_scan_live.c
    game/walker/entertainer_destination.c
    game/walker/fishing_live.c
    game/walker/fishing_trade_live.c
    game/walker/follow_and_attack_live.c
    game/walker/herd_target_live.c
    game/walker/hunter_target_live.c
    game/walker/laborer_work_live.c
    game/walker/law_walkers_live.c
    game/walker/criminal_live.c
    game/walker/hunter_live.c
    game/walker/tomb_artisan_live.c
    game/walker/frog_live.c
    game/walker/carpenter_live.c
    game/runtime/crt_static_constructors.c
    game/walker/laborer_live.c
    game/walker/warship_helpers_live.c
    game/walker/tile_target_live.c
    game/walker/naval_walkers_live.c
    game/walker/lumberjack_live.c
    game/walker/bedouin_live.c
    game/walker/enemy_soldier_live.c
    game/walker/festival_priest_live.c
    game/walker/fishing_spot_live.c
    game/walker/explosion_live.c
    game/walker/noble_live.c
    game/walker/tower_sentry_live.c
    game/walker/market_buyer_live.c
    game/walker/market_trader_live.c
    game/walker/priest_live.c
    game/walker/caravan_donkey_live.c
    game/walker/standard_bearer_live.c
    game/walker/service_roamers_live.c
    game/walker/cart_pusher_live.c
    game/walker/cross_country_roamers_live.c
    game/walker/entertainer_live.c
    game/walker/marker_walkers_live.c
    game/walker/arrow_live.c
    game/walker/bird_live.c
    game/walker/locust_live.c
    game/walker/fishing_boat_live.c
    game/walker/wall_sentry_live.c
    game/walker/warehouseman_live.c
    game/walker/trader_live.c
    game/walker/fireman_live.c
    game/walker/mummy_live.c
    game/walker/plague_citizen_live.c
    game/walker/reed_gatherer_live.c
    game/walker/sled_live.c
    game/walker/spear_live.c
    game/walker/sled_puller_live.c
    game/walker/showman_live.c
    game/walker/navigation_live2.c
    game/walker/projectile_target_live.c
    game/walker/random_destination_live.c
    game/walker/ranged_attack_live.c
    game/walker/route_closest.c
    game/walker/route_direction_live.c
    game/walker/route_to_destination_live.c
    game/walker/service_choices_live.c
    game/walker/service_dispatch_live.c
    game/walker/service_roam_live.c
    game/walker/soldier_tick_live.c
    game/walker/speed_schedule_live.c
    game/walker/target_extensions.c
    game/walker/target_from_walker.c
    game/walker/target_herd_live.c
    game/walker/target_search_live.c
    game/walker/terrain_check_live.c
    game/walker/transport_unload_live.c
    game/walker/update_cycle_live.c
    game/walker/migrant_actions_live.c
    game/walker/service_actions_live.c
    game/walker/herd_actions_live.c
    game/walker/predator_live.c
    game/walker/soldier_live.c
    game/walker/walker_more_actions.c
    game/walker/warship_patrol_live.c
    game/walker/water_destination_live.c
    game/military/legion_focus_cycle.c
    game/walker/combat_init.c
    game/events/event_recurrence.c
    game/runtime/file_list_index.c
    game/events/request_due_months.c
    game/rendering/house_status_overlay.c
    game/ui/notice_screen.c
    game/commerce/undo_store_probe.c
    game/population/house_image_refresh.c
    game/ui/cheat_submit.c
    game/ui/fullscreen_images.c
    game/ui/popup_message.c
    game/ui/editor_gods_window.c
    game/ui/generic_button_input.c
    game/ui/button_layout.c
    game/ui/menu_button_layout_init.c
    game/ui/window_layout_key.c
    game/ui/window_layout.c
    game/ui/ui_text_layout.c
    game/ui/city_mission_status.c
    game/ui/placement_cost.c
    game/ui/panel_blocks.c
    game/ui/debug_info.c
    game/ui/city_debug_grid.c
    game/ui/city_message_queue.c
    game/ui/button_border.c
    game/ui/window_state_actions.c
    game/ui/walker_portrait.c
    game/ui/walker_voice_names.c
    game/ui/storage_order_foreground.c
    game/ui/display_confirmation.c
    game/runtime/main_menu_open.c
    game/ui/menu_screens.c
    game/ui/title_menu_background.c
    game/ui/monument_tokens.c
    game/ui/political_actions.c
    game/ui/sidebar_layout.c
    game/ui/sidebar_background.c
    game/ui/sidebar_content.c
    game/ui/city_topbar.c
    game/ui/city_chrome_draw.c
    game/rendering/minimap.c
    game/rendering/minimap_walkers.c
    game/rendering/minimap_image.c
    game/rendering/walker_overlay.c
    game/rendering/walker_draw.c
    game/rendering/minimap_building.c
    game/ui/transport_cursor.c
    game/ui/terrain_panels.c
    game/ui/view_invalidation.c
    game/walker/record_queries.c
    game/walker/tile_chain.c
    game/walker/create.c
    game/population/displaced.c
    game/walker/create.c
    game/building/house_merge.c
    game/city/cell_collapse.c
    game/city/rating_updates.c
    game/map/desirability_rebuild.c
    game/monuments/guild_spawners.c
    game/population/criminals.c
    game/population/native_settlements.c
    game/core/dynamic_queue_growth.c
    game/ui/advisor_windows.c
    game/ui/military_advisor.c
    game/ui/military_overseer_actions.c
    game/ui/tab_strip_draw.c
    game/runtime/crt_eh_vector.c
    game/runtime/crt_iostream.c
    game/runtime/crt_quicktime_glue.c
    game/runtime/input_capture_close.c
)

add_executable(pharaoh_sprite_real_data_verify
    tests/sprite_library_real_data.c
)
target_link_libraries(pharaoh_sprite_real_data_verify PRIVATE pharaoh_game)
target_link_options(pharaoh_sprite_real_data_verify PRIVATE /STACK:2097152)

add_executable(pharaoh_campaign_file_emulation
    tests/campaign_file_emulation.c
)
target_link_libraries(pharaoh_campaign_file_emulation PRIVATE pharaoh_game)
target_link_options(pharaoh_campaign_file_emulation PRIVATE /STACK:2097152)

add_executable(pharaoh_application_directory_verify
    tests/application_directory.c
)
target_link_libraries(pharaoh_application_directory_verify PRIVATE pharaoh_game)

target_include_directories(pharaoh_game
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/game/include"
)

if(MSVC)
    # /Brepro on the compiler and the archiver drops timestamps, and the
    # deterministic path map writes the checkout root as "." into each object
    # and archive member name, so the same sources give the same
    # pharaoh_game.lib bytes in any checkout (migration records bind its hash).
    file(TO_NATIVE_PATH "${CMAKE_CURRENT_SOURCE_DIR}" pharaoh_source_root)
    target_compile_options(pharaoh_game PRIVATE /W4 /WX /Brepro
        /experimental:deterministic "/pathmap:${pharaoh_source_root}=.")
    set_property(TARGET pharaoh_game APPEND PROPERTY STATIC_LIBRARY_OPTIONS /Brepro)
else()
    target_compile_options(pharaoh_game PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

if(WIN32)
    set(pharaoh_bootstrap_sources
        game/platform/windows_bootstrap.c
        game/platform/windows_clock.c
        game/platform/windows_application_window.c
        game/platform/windows_graphics.c
        game/platform/windows_startup.c
        game/platform/windows_startup_files.c
        game/platform/windows_startup_host.c
        game/platform/windows_mission_runtime.c
        game/platform/windows_custom_scenario.c
        game/platform/windows_editor.c
        game/platform/windows_simulation.c
        game/platform/windows_ship_targets.c
        game/platform/windows_city_messages.c
        game/platform/windows_timed_window.c
        game/platform/windows_crt_runtime.c
        game/platform/windows_city_ui.c
        game/platform/windows_city_construction.c
        game/platform/windows_building_info.c
        game/platform/windows_advisors.c
        game/platform/windows_menu_state.c
        game/platform/windows_game_input.c
        game/platform/windows_startup_dispatch.c
        game/platform/windows_sound.c
        game/platform/windows_bink.c
        game/platform/windows_debug_frame.c
        game/platform/windows_smacker.c
        game/platform/windows_video_io.c
        game/platform/windows_frame_gate.c
        game/platform/windows_message_list.c
        game/platform/windows_event_text.c
        game/platform/windows_cheats.c
        game/platform/windows_city_keys.c
        game/platform/windows_display_mode.c
        game/platform/windows_debug_panels.c
        game/platform/windows_status_log.c
    )
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/resources/Application.ico" AND
       EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/resources/cursors/default.cur")
        list(APPEND pharaoh_bootstrap_sources resources/PharaohClean.rc)
    endif()
    add_executable(pharaoh_clean_bootstrap WIN32 ${pharaoh_bootstrap_sources})
    target_include_directories(pharaoh_clean_bootstrap PRIVATE resources)
    target_link_libraries(pharaoh_clean_bootstrap PRIVATE pharaoh_game
        user32 gdi32 shell32 ole32 winmm ddraw)
    if(MSVC)
        target_compile_options(pharaoh_clean_bootstrap PRIVATE /W4 /WX)
    endif()
    set_target_properties(pharaoh_clean_bootstrap PROPERTIES
        OUTPUT_NAME "LostTomb"
    )
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(pharaoh_window_geometry_test tests/window_geometry_test.c game/runtime/window_geometry.c)
    target_include_directories(pharaoh_window_geometry_test PRIVATE game/include)
    if(MSVC)
        target_compile_options(pharaoh_window_geometry_test PRIVATE /W4 /WX)
    endif()
    add_test(NAME pharaoh_window_geometry_test COMMAND pharaoh_window_geometry_test)
    add_executable(pharaoh_menu_screens_test tests/menu_screens_test.c game/ui/menu_screens.c)
    target_include_directories(pharaoh_menu_screens_test PRIVATE game/include)
    if(MSVC)
        target_compile_options(pharaoh_menu_screens_test PRIVATE /W4 /WX)
    endif()
    add_test(NAME pharaoh_menu_screens_test COMMAND pharaoh_menu_screens_test)
    add_executable(pharaoh_clean_tests tests/clean_game_test.c)
    target_link_libraries(pharaoh_clean_tests PRIVATE pharaoh_game)
    if(MSVC)
        target_compile_options(pharaoh_clean_tests PRIVATE /W4 /WX)
    else()
        target_compile_options(pharaoh_clean_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME pharaoh_clean_tests COMMAND pharaoh_clean_tests)

    add_executable(pharaoh_startup_asset_loading_test
        tests/startup_asset_loading_test.c
    )
    target_link_libraries(pharaoh_startup_asset_loading_test PRIVATE pharaoh_game)
    if(MSVC)
        target_compile_options(pharaoh_startup_asset_loading_test PRIVATE /W4 /WX)
    else()
        target_compile_options(pharaoh_startup_asset_loading_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME pharaoh_startup_asset_loading_test
        COMMAND pharaoh_startup_asset_loading_test)

    add_executable(pharaoh_application_media_probe_test
        tests/application_media_probe_test.c
    )
    target_link_libraries(pharaoh_application_media_probe_test PRIVATE pharaoh_game)
    if(MSVC)
        target_compile_options(pharaoh_application_media_probe_test PRIVATE /W4 /WX)
    else()
        target_compile_options(pharaoh_application_media_probe_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME pharaoh_application_media_probe_test
        COMMAND pharaoh_application_media_probe_test)

    add_executable(pharaoh_application_window_test
        tests/application_window_test.c
    )
    target_link_libraries(pharaoh_application_window_test PRIVATE pharaoh_game)
    if(MSVC)
        target_compile_options(pharaoh_application_window_test PRIVATE /W4 /WX)
    else()
        target_compile_options(pharaoh_application_window_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME pharaoh_application_window_test
        COMMAND pharaoh_application_window_test)

    add_executable(pharaoh_application_window_startup_test
        tests/application_window_startup_test.c
    )
    target_link_libraries(pharaoh_application_window_startup_test PRIVATE pharaoh_game)
    if(MSVC)
        target_compile_options(pharaoh_application_window_startup_test PRIVATE /W4 /WX)
    else()
        target_compile_options(pharaoh_application_window_startup_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME pharaoh_application_window_startup_test
        COMMAND pharaoh_application_window_startup_test)

    add_executable(pharaoh_event_reason_phrases_test
        tests/event_reason_phrases_test.c
    )
    target_link_libraries(pharaoh_event_reason_phrases_test PRIVATE pharaoh_game)
    if(MSVC)
        target_compile_options(pharaoh_event_reason_phrases_test PRIVATE /W4 /WX)
    else()
        target_compile_options(pharaoh_event_reason_phrases_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME pharaoh_event_reason_phrases_test
        COMMAND pharaoh_event_reason_phrases_test)

    add_executable(pharaoh_main_menu_open_test
        tests/main_menu_open_test.c
    )
    target_link_libraries(pharaoh_main_menu_open_test PRIVATE pharaoh_game)
    if(MSVC)
        target_compile_options(pharaoh_main_menu_open_test PRIVATE /W4 /WX)
    else()
        target_compile_options(pharaoh_main_menu_open_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME pharaoh_main_menu_open_test
        COMMAND pharaoh_main_menu_open_test)

    add_executable(pharaoh_campaign_profile_load_test
        tests/campaign_profile_load_test.c
    )
    target_link_libraries(pharaoh_campaign_profile_load_test PRIVATE pharaoh_game)
    if(MSVC)
        target_compile_options(pharaoh_campaign_profile_load_test PRIVATE /W4 /WX)
    else()
        target_compile_options(pharaoh_campaign_profile_load_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME pharaoh_campaign_profile_load_test
        COMMAND pharaoh_campaign_profile_load_test)

    add_executable(pharaoh_campaign_mission_selection_test
        tests/campaign_mission_selection_test.c)
    target_link_libraries(pharaoh_campaign_mission_selection_test
        PRIVATE pharaoh_game)
    if(MSVC)
        target_compile_options(pharaoh_campaign_mission_selection_test
            PRIVATE /W4 /WX)
    else()
        target_compile_options(pharaoh_campaign_mission_selection_test
            PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME pharaoh_campaign_mission_selection_test
        COMMAND pharaoh_campaign_mission_selection_test)

    add_executable(pharaoh_startup_geometry_test
        tests/startup_geometry_test.c)
    target_link_libraries(pharaoh_startup_geometry_test PRIVATE pharaoh_game)
    if(MSVC)
        target_compile_options(pharaoh_startup_geometry_test PRIVATE /W4 /WX)
    else()
        target_compile_options(pharaoh_startup_geometry_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME pharaoh_startup_geometry_test
        COMMAND pharaoh_startup_geometry_test)

    add_executable(pharaoh_sound_file_table_test
        tests/sound_file_table_test.c)
    target_link_libraries(pharaoh_sound_file_table_test PRIVATE pharaoh_game)
    if(MSVC)
        target_compile_options(pharaoh_sound_file_table_test PRIVATE /W4 /WX)
    else()
        target_compile_options(pharaoh_sound_file_table_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME pharaoh_sound_file_table_test
        COMMAND pharaoh_sound_file_table_test)

    add_executable(pharaoh_music_population_test
        tests/music_population_test.c)
    target_link_libraries(pharaoh_music_population_test PRIVATE pharaoh_game)
    if(MSVC)
        target_compile_options(pharaoh_music_population_test PRIVATE /W4 /WX)
    else()
        target_compile_options(pharaoh_music_population_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME pharaoh_music_population_test
        COMMAND pharaoh_music_population_test)

    add_executable(pharaoh_high_scores_test
        tests/high_scores_test.c)
    target_link_libraries(pharaoh_high_scores_test PRIVATE pharaoh_game)
    if(MSVC)
        target_compile_options(pharaoh_high_scores_test PRIVATE /W4 /WX)
    else()
        target_compile_options(pharaoh_high_scores_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME pharaoh_high_scores_test
        COMMAND pharaoh_high_scores_test)

    add_executable(pharaoh_message_box_test tests/message_box_test.c)
    target_link_libraries(pharaoh_message_box_test PRIVATE pharaoh_game)
    if(MSVC)
        target_compile_options(pharaoh_message_box_test PRIVATE /W4 /WX)
    else()
        target_compile_options(pharaoh_message_box_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME pharaoh_message_box_test COMMAND pharaoh_message_box_test)

    add_executable(pharaoh_menu_button_frame_test
        tests/menu_button_frame_test.c)
    target_link_libraries(pharaoh_menu_button_frame_test PRIVATE pharaoh_game)
    if(MSVC)
        target_compile_options(pharaoh_menu_button_frame_test PRIVATE /W4 /WX)
    else()
        target_compile_options(pharaoh_menu_button_frame_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME pharaoh_menu_button_frame_test
        COMMAND pharaoh_menu_button_frame_test)

    add_executable(pharaoh_front_menu_exit_test tests/front_menu_exit_test.c)
    target_link_libraries(pharaoh_front_menu_exit_test PRIVATE pharaoh_game)
    if(MSVC)
        target_compile_options(pharaoh_front_menu_exit_test PRIVATE /W4 /WX)
    else()
        target_compile_options(pharaoh_front_menu_exit_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME pharaoh_front_menu_exit_test COMMAND pharaoh_front_menu_exit_test)

    add_executable(pharaoh_front_menu_action_test
        tests/front_menu_action_test.c
    )
    target_link_libraries(pharaoh_front_menu_action_test PRIVATE pharaoh_game)
    if(MSVC)
        target_compile_options(pharaoh_front_menu_action_test PRIVATE /W4 /WX)
    else()
        target_compile_options(pharaoh_front_menu_action_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME pharaoh_front_menu_action_test
        COMMAND pharaoh_front_menu_action_test)
endif()
