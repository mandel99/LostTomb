# Tutankhamun / clean Graphify comparison

- Upstream commit: `57fa2938e15d0183eb8db9e3074bed00e03065dc`
- Clean commit: `2c6cc65e97e6898418a5c2361b36ce0562182b68` (dirty worktree graph)
- Upstream focused graph: 8941 nodes, 35935 edges
- Clean focused graph: 11996 nodes, 31871 edges
- Normalized callable labels: 6044 upstream, 6766 clean, 748 shared

The low name overlap is expected: clean deliberately renames native owners, splits large routines and contains generated/native-address units. Treat the lists below as discovery leads, not missing-function proof.

## Largest upstream-only name groups

| Callables | Upstream file | Examples |
|---:|---|---|
| 95 | `src/game/window/building_info.c` | `bottom_buttons_y`, `building_height_class`, `building_info_draw_function`, `building_info_tile_terrain_kind`, `building_info_toggle_dc` |
| 72 | `src/game/window/building_info_monuments.c` | `abu_simbel_report`, `built`, `caesareum_report`, `caesareum_stage_text`, `count_text_drawn` |
| 63 | `src/game/map/tiles.c` | `any_neighbour_not_empty`, `block_around`, `canal_mouth_or_water_image`, `canal_mouth_side`, `deep_or_shore_water_image` |
| 63 | `src/game/figure/military.c` | `attack_is_same_direction`, `category_attacks`, `charge_is_at_full_strength`, `criminal_start`, `explosion_cloud_word` |
| 60 | `src/game/building/construction_place.c` | `building_construction_clear_land_tool`, `building_construction_is_drag_tool`, `building_construction_place`, `building_construction_place_garden`, `building_construction_place_houses` |
| 54 | `src/game/figure/carriers.c` | `bazaar_resource_slot`, `bazaar_slot_resource`, `building_granary_take_wanted`, `buyer_at_storage`, `buyer_best_slot` |
| 52 | `src/game/scenario/scenario_events.c` | `chain_action`, `chain_completed`, `city_status_message_type`, `city_status_new_type`, `contaminated_water_health_loss` |
| 50 | `src/game/figure/laborer.c` | `add_farm_candidates`, `add_monument_candidates`, `after_failed_move`, `assign_farm`, `assign_pyramid` |
| 50 | `src/game/building/building_figure.c` | `bazaar_inventory_index`, `building_figure_generate`, `cart_capacity`, `check_buyer`, `count_guild_workers` |
| 49 | `src/game/figure/service.c` | `area_begin`, `area_run`, `area_walk`, `bast_complex_tile`, `building_field` |
| 49 | `src/game/building/construction_warnings.c` | `check_imported_material`, `check_material_and_limestone`, `check_single_material`, `check_workshop`, `construction_warning_check_artisans` |
| 48 | `src/game/figure/animals.c` | `animal_find_flee_tile_from`, `animal_find_free_neighbour_direction`, `animal_find_nearest_figure_of_types`, `animal_find_nearest_figure_of_types_in_state`, `animal_find_reachable_tile_in_area` |
| 48 | `src/game/window/map_selection.c` | `bracket_of`, `bracket_value`, `chains_to`, `count_gods`, `count_requests` |
| 47 | `src/game/figure/walkers.c` | `advance_animation`, `building_walker_action`, `building_walker_begin`, `building_walker_state`, `check_building_figure` |
| 47 | `src/game/figure/figure_data.c` | `cheat_side_show_enabled_get`, `cheat_side_show_enabled_set`, `enemy_army_totals_get`, `enemy_formation_layout`, `enemy_formation_layout_block` |
| 47 | `src/game/window/building_info_industry.c` | `draw_description`, `draw_line`, `draw_number`, `draw_producer_state`, `draw_production` |
| 47 | `src/game/editor/editor_event_buttons.c` | `event_amount_button`, `event_amount_chosen`, `event_attack_target_button`, `event_has_link`, `event_invader_button` |
| 46 | `src/game/window/building_info_storage.c` | `bazaar_goods_count`, `bazaar_has_food`, `building_info_orders_rows`, `building_storageyard_get_space_info`, `clamp_storage_yard_first_row` |
| 45 | `src/game/window/building_info_ships.c` | `choose_transport_order_by_cursor`, `close_to_city`, `company_text`, `current_order_button`, `draw_company_on_board` |
| 42 | `src/game/widget/tooltip.c` | `activate_box_tooltip`, `activate_button_tooltip`, `activate_overlay_tooltip`, `append_cstr`, `bazaar_text` |
| 41 | `src/game/window/advisors_kingdom.c` | `advisor_donation_arrow`, `burial_provisions_all`, `burial_provisions_back`, `burial_provisions_less`, `burial_provisions_limit` |
| 41 | `src/game/window/building_info_military.c` | `charioteers_charging`, `close_to_city`, `damage_text`, `draw_described_building`, `draw_description_panel` |
| 41 | `src/game/io/game_file_upgrade.c` | `clear_monument_completion_shown`, `draw_route_segment`, `figure_is_alive`, `game_file_assign_figure_name_groups`, `game_file_build_empire_route_path` |
| 40 | `src/game/building/building_figure_helpers.c` | `building_bazaar_update_image`, `building_bazaar_update_supply`, `building_count_figures_of`, `building_festival_celebrant_name_group`, `building_festival_celebrant_role` |
| 39 | `src/game/window/message_dialog.c` | `advisor_button`, `draw_city_behind`, `draw_city_message_body`, `draw_content`, `draw_first_image` |

## Shared-name call edges

- Upstream comparable edges: 373
- Clean comparable edges: 244
- Exact shared edges: 187

Complete machine-readable candidates and graph hashes are in the paired JSON file.

## Review of the new upstream delta

The clean project previously cited Tutankhamun commit `a012b1a137b1d5307a2382bfea8efacbbc8dbe43`.
The current upstream adds 16 commits and changes 78 repository files. Only 28 changed
files are under `src/game/`; the rest are primarily Android packaging, platform host,
language data, documentation and CI.

The new work falls into these groups:

- Akhenaten engine switching, Android packaging and host-process launch support;
- touch pause, touch construction, empire-map dragging and overlay-menu touch behavior;
- French language loading and text data;
- buffered platform logging and bug-report wording;
- one shared accented-glyph raise helper used by rich text.

The first four groups are port features rather than evidence for the pinned original
executable, so they were not copied into clean. Importing them would expand the host
surface without improving native gameplay equivalence. The accented-glyph change was
checked separately: clean already preserves the original rich-text calculation in
`game/ui/rich_text.c` and the matching normal-text calculation in
`game/ui/bitmap_font.c`. No C behavior needed to be imported from this upstream delta.

## How to use the candidates

The highest-yield navigation groups are building-info dispatch, map tiles, military
figures, construction placement, carriers and scenario events. Before treating any
entry as absent, search the clean graph for its callers and native-address owner, then
verify the contract against the pinned EXE/REA evidence. The 187 exact shared-name call
edges are useful anchors; nonmatching edges are not failures until renamed, inlined and
callback owners have been resolved.
