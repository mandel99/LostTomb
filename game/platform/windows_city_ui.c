#include "pharaoh/platform/windows_city_ui.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/platform/windows_clock.h"
#include "pharaoh/ui/debug_info.h"
#include "pharaoh/ui/label_text.h"
#include "pharaoh/ui/menu_panels_live.h"
#include "pharaoh/ui/window_ids.h"
#include "pharaoh/ui/popup_message.h"
#include "pharaoh/ui/focus_buttons_live.h"
#include "pharaoh/ui/unit_panel_live.h"
#include "pharaoh/ui/help_panel_live.h"

#include "pharaoh/ui/advisor_graphs_live.h"
#include "pharaoh/ui/ratings_advisor_live.h"
#include "pharaoh/scenario/mission_scene.h"
#include "pharaoh/scenario/scene_counts.h"
#include "pharaoh/rendering/minimap_metric_bindings.h"
#include "pharaoh/scenario/saved_scene_native.h"
#include "pharaoh/ui/walker_voice_names.h"
#include "pharaoh/ui/building_info_live.h"
#include "pharaoh/ui/building_info_industry_live.h"
#include "pharaoh/ui/building_info_program_data.h"
#include "pharaoh/ui/building_info_action_bindings.h"
#include "pharaoh/ui/building_info_draw_bindings.h"
#include "pharaoh/ui/building_info_services_live.h"
#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/platform/windows_simulation.h"
#include "pharaoh/platform/windows_advisors.h"
#include "pharaoh/platform/windows_city_keys.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/platform/windows_city_construction.h"
#include <mmsystem.h>
#include "pharaoh/ui/city_chrome_draw.h"
#include "pharaoh/ui/button_border.h"
#include "pharaoh/ui/coverage_advisors_live.h"
#include "pharaoh/ui/panel_and_slider.h"
#include "pharaoh/ui/city_input_actions.h"
#include "pharaoh/ui/city_input_program_data.h"
#include "pharaoh/ui/city_input_action_bindings.h"
#include "pharaoh/platform/windows_timed_window.h"
#include "pharaoh/ui/window_state_actions.h"
#include "pharaoh/ui/sidebar_content.h"
#include "pharaoh/ui/sidebar_layout.h"
#include "pharaoh/rendering/minimap_image.h"
#include "pharaoh/rendering/minimap_building.h"
#include "pharaoh/rendering/walker_overlay.h"
#include "pharaoh/ui/city_ingame_dispatch.h"
#include "pharaoh/ui/construction_input.h"
#include "pharaoh/ui/construction_finish.h"
#include "pharaoh/ui/menu_dropdown_draw.h"
#include "pharaoh/ui/window_draw_operations.h"
#include "pharaoh/ui/options_windows.h"
#include "pharaoh/ui/tooltip_hover_live.h"
#include "pharaoh/ui/tooltip_overlay_live.h"
#include "pharaoh/ui/tooltip_text_panels.h"
#include "pharaoh/ui/resource_quantity_live.h"
#include "pharaoh/ui/building_warning_live.h"
#include "pharaoh/building/record_leaf_queries.h"
#include "pharaoh/building/percentage_caption.h"
#include "pharaoh/ui/active_tooltip_live.h"
#include "pharaoh/runtime/pending_ui_state.h"
#include "pharaoh/platform/windows_menu_state.h"
#include "pharaoh/platform/windows_mission_runtime.h"
#include "pharaoh/platform/windows_building_info.h"
#include "pharaoh/ui/window_extensions_live.h"
#include "pharaoh/commerce/storage_visible_live.h"
#include "pharaoh/core/static_objects.h"
#include "pharaoh/core/integer_clamp.h"
#include <stddef.h>
#include "pharaoh/ui/resource_list_live.h"
#include "pharaoh/ui/list_scroll_live.h"
#include "pharaoh/ui/advisor_festival_live.h"
#include "pharaoh/ui/additional_draw_leaves.h"
#include "pharaoh/ui/city_summary_live.h"
#include "pharaoh/ui/advisor_graphs_live.h"
#include "pharaoh/ui/warning_draw_live.h"
#include "pharaoh/ui/briefing_hint.h"
#include "pharaoh/runtime/city_warning_clear.h"
#include "pharaoh/platform/windows_city_messages.h"
#include "pharaoh/platform/windows_cheats.h"
#include "pharaoh/scenario/scenario_metadata.h"
#include "pharaoh/platform/windows_editor.h"
#include "pharaoh/ui/selection_list_live.h"
#include "pharaoh/ui/active_tooltip_live.h"
#include "pharaoh/ui/editor_city_tools.h"
#include "pharaoh/editor/scenario_settings_window.h"
#include "pharaoh/editor/navigation_buttons.h"
#include "pharaoh/editor/city_route_buttons.h"
#include "pharaoh/editor/event_buttons.h"
#include "pharaoh/editor/event_edit_window.h"
#include "pharaoh/editor/modal_actions.h"
#include "pharaoh/map/moisture.h"
#include "pharaoh/map/surface_tiles.h"
#include "pharaoh/runtime/text_input_state.h"
#include "pharaoh/runtime/platform_measure_speed.h"
#include "pharaoh/ui/file_menu_draw_live.h"
#include "pharaoh/events/event_queries.h"
#include "pharaoh/ui/city_mission_status.h"
#include "pharaoh/ui/panel_extensions.h"
#include "pharaoh/ui/scenario_general_panel_live.h"
#include "pharaoh/ui/scenario_panels_live.h"
#include "pharaoh/ui/scenario_goals_live.h"
#include "pharaoh/ui/scenario_monument_live.h"
#include "pharaoh/ui/editor_gods_window.h"
#include "pharaoh/ui/event_list_scroll.h"
#include "pharaoh/ui/file_menu_draw_live.h"
#include "pharaoh/ui/main_menu.h"
#include "pharaoh/ui/image_button_input.h"
#include "pharaoh/editor/event_list_window.h"
#include "pharaoh/editor/event_list.h"
#include "pharaoh/editor/event_summary.h"
#include "pharaoh/editor/numeric_dialog.h"
#include "pharaoh/editor/popup_actions.h"
#include "pharaoh/editor/permission_buttons.h"
#include "pharaoh/editor/god_buttons.h"
#include "pharaoh/editor/monument_buttons.h"
#include "pharaoh/editor/option_buttons.h"
#include "pharaoh/commerce/resource_availability.h"
#include "pharaoh/commerce/our_city_resource.h"
#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/editor/empire_resource_validation.h"
#include "pharaoh/building/building_requirements.h"
#include "pharaoh/monuments/stages.h"
#include "pharaoh/monuments/provision_kinds.h"
#include "pharaoh/monuments/definitions.h"
#include "pharaoh/monuments/goal_score_live.h"
#include "pharaoh/scenario/definition_counts.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "windows_city_ui_defaults.inc"
#include "windows_city_ui_menu_rows.inc"

#define ROW_COUNT(rows) ((int16_t)(sizeof(rows)/sizeof((rows)[0])))
/* Dropdown header data over the native rows. The game action arrays are
   filled in open_ui by windows_menu_state.c; a row without a bound owner keeps
   a NULL invoke, and the dropdown skips it. See NEXT.md for the open rows. */
static const PharaohMenuDropdownRow *const game_items[4]={game_rows_0,game_rows_1,game_rows_2,game_rows_3};
static const PharaohMenuDropdownRow *const editor_items[4]={editor_rows_0,editor_rows_1,editor_rows_2,editor_rows_3};
static const int16_t game_counts[4]={ROW_COUNT(game_rows_0),ROW_COUNT(game_rows_1),ROW_COUNT(game_rows_2),ROW_COUNT(game_rows_3)};
static const int16_t editor_counts[4]={ROW_COUNT(editor_rows_0),ROW_COUNT(editor_rows_1),ROW_COUNT(editor_rows_2),ROW_COUNT(editor_rows_3)};
static PharaohMenuDropdownAction game_actions_0[ROW_COUNT(game_rows_0)];
static PharaohMenuDropdownAction game_actions_1[ROW_COUNT(game_rows_1)];
static PharaohMenuDropdownAction game_actions_2[ROW_COUNT(game_rows_2)];
static PharaohMenuDropdownAction game_actions_3[ROW_COUNT(game_rows_3)];
static PharaohMenuDropdownAction editor_actions_0[ROW_COUNT(editor_rows_0)];
static PharaohMenuDropdownAction editor_actions_1[ROW_COUNT(editor_rows_1)];
static PharaohMenuDropdownAction editor_actions_2[ROW_COUNT(editor_rows_2)];
static PharaohMenuDropdownAction editor_actions_3[ROW_COUNT(editor_rows_3)];
static const PharaohMenuDropdownHeaderData game_header_data[4]={
    {&game_items[0],&game_counts[0],game_actions_0},{&game_items[1],&game_counts[1],game_actions_1},
    {&game_items[2],&game_counts[2],game_actions_2},{&game_items[3],&game_counts[3],game_actions_3}};
static const PharaohMenuDropdownHeaderData editor_header_data[4]={
    {&editor_items[0],&editor_counts[0],editor_actions_0},{&editor_items[1],&editor_counts[1],editor_actions_1},
    {&editor_items[2],&editor_counts[2],editor_actions_2},{&editor_items[3],&editor_counts[3],editor_actions_3}};

/* Build popup geometry, indexed by item count. Entries 0..24 are the native
   table at Pharaoh.exe 0x005CF63C ({y_offset, width}, read from the pinned
   executable). Item counts reach 30, so all 31 native entries are kept. */
#define BUILD_POPUP_SIZE_COUNT 31
static const PharaohCityBuildPopupSize build_popup_sizes[BUILD_POPUP_SIZE_COUNT]={
    {44,45},{322,9},{306,10},{274,12},{258,13},{226,15},{210,16},{178,18},{162,19},
    {130,21},{114,22},{82,24},{66,25},{34,27},{18,28},{-14,30},{-30,31},{-46,32},
    {-62,33},{-78,34},{-78,35},{-94,36},{-94,37},{-110,38},{-110,39},
    {162,19},{162,19},{162,19},{162,19},{162,19},{162,19}};

/* Money suffix for the popup cost text: the native call passes the address
   0x0057C048 itself (evidence pseudocode: the calls of pharaoh_bitmap_text_draw_number_native
   0x004CCE00). Its bytes are one space. */
static const char build_popup_money_postfix[]=" ";

/* Build popup item rectangles: Pharaoh.exe 0x005C28A8, 30 rows of 28 bytes (first four words). */
static const PharaohMenuRect build_popup_rects[30]={
    {0,0,256,20},
    {0,24,256,44},
    {0,48,256,68},
    {0,72,256,92},
    {0,96,256,116},
    {0,120,256,140},
    {0,144,256,164},
    {0,168,256,188},
    {0,192,256,212},
    {0,216,256,236},
    {0,240,256,260},
    {0,264,256,284},
    {0,288,256,308},
    {0,312,256,332},
    {0,336,256,356},
    {0,360,256,380},
    {0,384,256,404},
    {0,408,256,428},
    {0,432,256,452},
    {0,456,256,476},
    {0,480,256,500},
    {0,504,256,524},
    {0,528,256,548},
    {0,552,256,572},
    {0,576,256,596},
    {0,600,256,620},
    {0,624,256,644},
    {0,648,256,668},
    {0,672,256,692},
    {0,696,256,716},
};

static uint32_t pending_problem_clock(void *user_data)
{(void)user_data;return pharaoh_windows_time_ms();}

/* 0x005763D8 holds nine rows; the input passes ten, so the tenth record is
   the bytes that follow the table: a 0,0 rectangle reaching 26704,29281 with
   trigger 0, which only takes the focus. */
enum {EditorDialogButtonCount=10,EditorDialogFocusCount=8,
    EditorScenarioNameField=5, /* 0x00784914, initialized by 0x004DE600 */
    BriefImageTag=28,BriefImageLateTag=748, /* F55C94, F57314 */
    NormalFontTag=635,InputFontTag=637}; /* F56F8C, F56F9C */
struct PharaohWindowsCityUi {
    PharaohUiLayoutState layout;
    PharaohBuildingInfoLiveState info_state;
    PharaohBuildingInfoLiveContext info;
    PharaohBuildingInfoLiveInitContext info_initialize;
    PharaohInfoIndustryLiveContext industry;
    PharaohInfoServicesLiveContext services;
    PharaohSquareButtonRecord info_tax_arrows[2];
    PharaohBuildingInfoProgramData info_program;
    PharaohBuildingInfoActionBindings info_actions;
    PharaohBuildingInfoActionsLiveContext info_action_world;
    PharaohUnitCommandUiContext info_units;
    PharaohNativeLegionOrderContext info_orders;
    PharaohFerryMapContext info_shore;
    PharaohUnitPanelLiveContext info_unit_panel;
    uint32_t info_pixel_format; /* 0x00E3914C */
    PharaohBuildingInfoInitBindings info_init_bindings;
    PharaohWindowsBuildingInfoWorld *info_world; /* 0x004F7E50 world owners */
    uint8_t info_advisor_hover; /* 0x00E38DC8, cleared when no advisor button is hit */
    PharaohBuildingInfoDrawBindings info_draw_bindings;
    PharaohInfoPreviewContext info_previews;
    PharaohInfoWalkerContentContext info_walkers;
    PharaohInfoWalkerPortraitCodeContext info_portrait_codes;
    PharaohWalkerPortraitImages info_portrait_images;
    int32_t info_projected_x,info_projected_y;   /* 0x00D3B4E4/0x00D3B4E0 */
    int32_t info_picture_x,info_picture_y;       /* 0x00D3B5E0/0x00D3B5DC */
    uint16_t info_picture_width,info_picture_height; /* 0x00D3B5BE/0x00D3B5BC */
    uint8_t info_pictures[35000];                /* seven 48x96-byte pictures */
    const PharaohWalkerSoundContext *info_walker_sound;
    PharaohInfoVoiceStreamContext info_voice_stream;
    PharaohInfoWalkerVoiceContext info_voice;
    PharaohInfoWalkerSelectionVoiceContext info_selection_voice;
    char info_voice_filename[260];               /* 0x00F55A20 scratch */
    PharaohInfoTerrainContentContext info_terrain;
    PharaohInfoProgramBorrowed info_borrowed;
    PharaohStorageInfoDrawContext info_drawing;
    PharaohInfoLayoutDrawContext info_layout;
    PharaohBitmapTextCenteredNativeContext coverage_number; /* advisor pages 9/10 */
    /* Advisor page 6: scroll bar owner, square button input and focus 7056B0. */
    const PharaohPlayerListScroll *resource_scroll;
    PharaohSquareButtonInputState resource_square_input;
    int32_t square_focus;
    void (*square_action)(void *,uint32_t);void *square_action_data; /* other pages' tokens */
    /* Advisor page 11: border bindings of 0x005292B0. */
    const PharaohAdditionalBorderBindings *festival_border;
    uint32_t summary_fault_reported;
    PharaohPanelFrameNativeContext info_inner,info_outer;
    PharaohBitmapWrappedNativeContext info_wrapped;
    PharaohBitmapTextCatalogWrappedNativeContext info_catalog;
    PharaohInfoContentDrawContext info_content;
    PharaohInfoSquareDrawContext info_square_drawing;
    PharaohSquareButtonInputState info_square_input;
    PharaohImageButtonInputState info_image_input;
    PharaohButtonHitState info_image_focus;
    PharaohGenericButtonInputState info_generic_input;
    PharaohGenericButtonFocusState info_generic_focus;
    PharaohButtonLayoutState info_button_layout;
    PharaohButtonLayoutOperations info_button_layout_operations;
    int32_t info_focus_primary,info_focus_secondary,info_focus_building;
    PharaohFoodSupplyQueryContext info_food;
    PharaohMapHouseWaterContext info_water;
    PharaohUiLayoutIo io;
    PharaohUiLayoutTextContext layout_text;
    PharaohUiLayoutContext layout_context;
    PharaohGenericButton label_buttons[30]; /* initialize writes right only */
    PharaohLayoutHighlightState highlight;
    PharaohLayoutHighlightDrawing highlight_drawing;
    PharaohUiTextLayoutContext text;
    PharaohBitmapFont fonts[8];
    PharaohImageGlyphDrawBinding glyph;
    PharaohCityChromeDrawContext chrome;
    PharaohCityTopbar topbar;
    PharaohMenuBarFocusRecord game_menu[4],editor_menu[4];
    PharaohCityInputProgramData input_program;
    PharaohCityIngameButtonTables input_tables;
    PharaohCityInputActionBindings input_actions;
    PharaohEditorCityToolsContext editor_tools; /* 0x00409AC0, 0x00409CF0 */
    PharaohSmallButtonState small_buttons; /* the sidebar ankh, 0x00418390 */
    PharaohImageButtonInputState city_image_input;
    PharaohGenericButtonInputState city_generic_input;
    PharaohCitySidebarActionContext sidebar_action;
    /* Native 406020/406030 sidebar message actions borrow these live owners. */
    PharaohCityPendingMessageContext pending_messages;
    PharaohGameTickGateOperations pending_clock;
    /* Build-category action (native 403D70). The construction input keeps only
       the window and redraw owners; its other members are unbound, so the
       owner runs for categories that need no construction state. */
    PharaohBuildMenuContext *build_menu;
    PharaohConstructionInputContext build_construction;
    PharaohCityBuildSelectionContext build_selection;
    int32_t build_popup_count,build_popup_y_offset,build_popup_width; /* 7056F0/E8/E4 */
    /* The overlay menu cells 0x00409D40 sets beside the popup size. */
    int32_t overlay_7056e0,overlay_submenu_count,overlay_7056d4,overlay_submenu_index,
        overlay_7056cc; /* 7056E0, 7056D8, 7056D4, 7056D0, 7056CC */
    int32_t overlay_submenu_open; /* 7056DC, open submenu id */
    /* Window 8 input (0x004D8C00) and draw (0x005208F0): the row and submenu
       buttons (0x005C2BF0, 0x005C2D08), their layout results 7056C8/7056C4,
       the submenu id 7056DC the draw reads and the focus tick 605790. */
    PharaohGenericButton overlay_rows[10],overlay_sub_rows[10];
    PharaohGenericButtonInputState overlay_input;
    int32_t overlay_focus,overlay_sub_focus,overlay_submenu,overlay_focus_tick,overlay_ready;
    PharaohPanelExtensions overlay_draw;
    /* Popup drawing (native 520000). Unbound members stay NULL and are skipped. */
    PharaohCityBuildPopupDrawContext build_popup;
    /* Build popup item input (native 403E00). */
    PharaohCityBuildMenuInputContext build_menu_input;
    PharaohGenericButtonFocusState build_focus;
    int32_t build_focused_button;
    uint32_t build_skip_reasons,build_logged_reasons; /* PHARAOH_POPUP_SKIP_* */
    /* Label strip renderer for the popup: the shared native label setup
       (block 16, opening 5, growing 15, blocks offset 13, three pieces per style,
       panel group 284). animations[6] = 100 is the fully open state. */
    PharaohLabelRenderer build_labels;
    /* 0x00F53F10: the label strip counters by label id. The option windows
       use ids 2 (display, 0x00F53F18), 3 (sound), 4 (speed) and 15 (game,
       0x00F53F4C): their openers clear the counter and their draws set it
       to 50, so the strips open on the next frame. */
    int32_t label_animations[16];
    int32_t build_label_cells[3]; /* draw x, draw y and image of the label strip */
    /* 0x004E2720: the tutorial hint strip and the five city warnings. */
    PharaohWindowDrawOperations warning_draw_ops;
    PharaohWindowGlobals warning_globals;
    PharaohCityWarningClearContext warning_clear;
    PharaohCityWarningPositions warning_positions; /* 0x005E44A8 */
    PharaohWarningDrawLive warning_draw;
    const PharaohBriefingHintContext *warning_hint;
    uint32_t *warning_state; /* 0x00F53F34, label counters 9..13 */
    const uint8_t *game_paused;     /* 0x00E38E60, the mission runtime's P-key byte */
    const uint8_t *royal_tomb_tool; /* 0x006DE514 */
    /* 0x0051F790, the mission status lines after the minimap. 0x00F53F70 has
       no writer in the pinned executable, so its -debug lines stay off. */
    PharaohCityMissionStatusContext mission_status;
    int32_t mission_debug_stats;
    uint8_t mission_status_unbound_logged;
    uint8_t warning_unbound_logged;
    PharaohSoundEffectRequestState sidebar_sound;
    PharaohDigitalSoundDeviceContext sidebar_sound_device;
    PharaohCityViewContext sidebar_view;
    PharaohSidebarClipPositions sidebar_positions;
    PharaohSidebarContent content;
    PharaohSidebarBackgroundState sidebar;
    PharaohSidebarBackgroundOperations sidebar_ops;
    /* 0x004DDDC0, the city repaint. Its context lives in the mission runtime,
       so the runtime binds it on the frame it owns; NULL outside a mission. */
    void (*city_render)(void *user_data);
    void *city_render_user;
    PharaohImageButtonDrawState button_draw;
    PharaohGraphicsPrimitives graphics;
    uint32_t pixel_read_scratch; /* 605B70, written by each masked pixel read */
    PharaohMinimap minimap;
    PharaohMinimapImage minimap_images;
    PharaohMinimapBuilding minimap_buildings;
    PharaohMinimapNativeMetrics minimap_native;
    PharaohOverlayMetricContext minimap_tiles;
    PharaohMinimapMetricBindings minimap_metrics;
    PharaohMinimapWalkers minimap_walkers;
    PharaohWalkerOverlayContext walker_overlay;
    PharaohWindowsStartupHost *host;
    PharaohMissionScene *scene;
    PharaohImageDrawContext *images;
    const PharaohCityViewContext *view;
    int32_t collapsed,previous_caption,minimap_dirty,editor_dirty,editor_view;
    int32_t command_a,command_b,previous_message_count;
    uint8_t ui_redraw,show_all;
    /* These process globals have pinned initial value0; no saved copies. */
    int32_t previous_month,previous_treasury,previous_population;
    int32_t redraw_mode;
    int32_t window_seven_key;
    uint32_t selected_menu;
    int32_t navigation_hover,navigation_x,navigation_y;
    int32_t sidebar_slide_step;
    /* Native E38E2C/E38E28 hit coordinates and 7056B8 focused id, written by the
       image tooltip (425BC0) and read by the dispatcher prefix. */
    PharaohButtonHitState city_tooltip;
    /* Mouse help 0x004C8750/0x004CABD0: D3A6C8 last time, D3A6E4 text, D3A6C0
       kind, D3A6C4 window, D3A6B8/D3A6B4/D3A6BC panel, D3A6E0 reset. The commit
       0x004CA930 copies the panel to D3B13C/D3B138/D3B130, which native shares
       with the dialog scroll cells; the host keeps the tooltip copy apart. */
    int32_t tip_last_ms,tip_text,tip_kind,tip_window,tip_x,tip_y,tip_aux,tip_reset;
    int32_t tip_anchor_x,tip_anchor_y,tip_anchor_aux,tip_box_x,tip_box_y,tip_box_width,
        tip_box_height,tip_zero_cell,tip_tile; /* tip_tile: D3A6DC */
    uint16_t tip_color;
    char tip_integer_text[256]; /* E34238 */
    char tip_composed[512]; /* D3A4C0, up to the panel cells at D3A6B4 */
    int32_t keyboard_field,arrow_focus,menu_focus;
    int32_t mouse_drag_state;
    int32_t city_transient,top_info_focus; /* native E94E14 and 70569C */
    /* Native menu-bar globals, from Pharaoh.exe 0x00426030 (menu select):
       return window 705728, hovered item 70572C, active header 705724,
       refresh mode F53F74 (the top bar's redraw_mode). Hovered and selected
       header are menu_focus 7056A8 and selected_menu 705730. */
    uint32_t menu_return_window,menu_hovered_item;
    const PharaohMenuBarFocusRecord *menu_active_header;
    PharaohMenuBarState menu_bar_state;
    /* Native 0051F0A0 writes DAT_00F53DC4/C0/BC (left edges of the top info
       cells) from the screen width: 640 -> F2,16F,1E5; 800 -> 152,1CA,28C;
       1024 -> 1ED,27D,375. Other widths leave them unchanged. Kept in native
       memory order from F53DBC, as 0x00406250 reads the block. */
    int32_t top_info_edges[3];
    uint32_t rotate_selected_mode; /* native 705698, written by pharaoh_city_rotate_button_input 0x00425840 */
    PharaohCityRotateInputContext rotate_input;
    const PharaohMenuDropdownRow *menu_current_item; /* native 705720 */
    uint32_t menu_keep_open; /* native 70571C */
    PharaohMenuDropdownFocusContext menu_focus_context;
    PharaohMenuDropdownInputContext menu_dropdown;
    int16_t menu_scratch_height,menu_scratch_width; /* D3B5BC/D3B5BE */
    struct PharaohRichTextState *text_metrics; /* shared E207xx metrics */
    PharaohWindowsMenuState menu_state; /* File/Options/Help/Overseers owners */
    PharaohOptionsWindowState options;
    int32_t options_focus;
    PharaohSquareButtonRecord options_difficulty_arrows[2];
    /* Native option-window input tables, live copies of the pinned data:
       0x56 at 0x005C2EB0 (14 rows), 0x0c at 0x005C3038 (2), 0x0b at
       0x005C3070 (6); the arrow squares 0x005C8DF8 (8) and 0x005C8D98 (4). */
    PharaohGenericButton options_game_buttons[14],options_sound_buttons[6],
        options_speed_buttons[2];
    PharaohGenericButton options_display_buttons[5]; /* 0x005C2E20 */
    PharaohSquareButtonRecord options_sound_arrows[8],options_speed_arrows[4];
    PharaohGenericButtonInputState options_input;
    /* The editor map dialog (0x00605A38 above 0): live copies of the generic
       rows 0x005763D8 and of the briefing image arrows 0x005C8EB8. */
    PharaohGenericButton editor_dialog_buttons[EditorDialogButtonCount];
    PharaohSquareButtonRecord editor_dialog_arrows[2];
    PharaohGenericButtonInputState editor_dialog_input;
    int32_t editor_dialog_focus; /* 0x007056C8 */
    uint8_t editor_dialog_ready;
    uint8_t editor_window_logged[256],editor_select_logged;
    /* The select list: its focus 0x007056C8, input state and the footer
       button 0x005C5E78 (drawn only with 0x00605A58 set). */
    int32_t editor_select_focus;
    PharaohGenericButtonInputState editor_select_input;
    PharaohGenericButton editor_select_footer;
    /* The editor windows' generic buttons, the event list arrows 0x005D9A48
       and the numeric dialog 0x00403790 (window 0x0E). */
    PharaohGenericButton editor_panel_buttons[258]; /* EditorPanelRowCount */
    PharaohGenericButtonInputState editor_panel_input;
    int32_t editor_panel_focus; /* 0x007056C8 */
    uint8_t editor_panels_ready,editor_panel_logged;
    PharaohImageButtonRecord editor_event_arrows[2];
    PharaohImageButtonInputState editor_event_arrow_input;
    int32_t editor_event_previous; /* 0x00785D6C */
    char editor_event_summary[64]; /* 0x00785C40 */
    PharaohEditorNumericDialog editor_numeric;
    const int32_t *editor_flag; /* live E38xx editor flag of the current frame */
    PharaohMinimapClickContext minimap_click; /* minimap owner for the dispatcher */
    uint32_t modal_active,modal_return_window;
    uint8_t *current_window;
    uint8_t menu_flag_de0,menu_flag_de1;
    /* The Kingdom button 0x0040B590's cells, from the advisors' world map. */
    const PharaohEditorCityRouteLiveContext *editor_route;
    /* 0x004264D0 for the editor windows' messages, from the advisors. */
    void (*editor_popup)(void *owner,int32_t message);
    void *editor_popup_owner;
    /* Building info buttons 0x0040AA50/0x0040AD30/0x004E2360: the advisors'
       popup (0x004264D0), message dialog close (0x004C7F30), the queue and
       the advisor panel origin 0x00F53F0C/0x00F53F08. The 0x004CF1F0 cells
       0x00E38DFC/E38E02/E38DF6 are kept here; no host input reads them. */
    PharaohPopupWindowState *info_popup;
    const PharaohMessageDialogLiveCloseContext *info_dialog_close;
    const PharaohCityMessageQueueContext *info_messages;
    /* The queue and dialog the info actions open messages through (the help
       button 0x00511C50): the shared ones with the window byte 0x00E38DDA and
       redraw 0x00E38DCA of the info window, as the native has one of each. */
    PharaohCityMessageQueueContext info_message_queue;
    PharaohMessageDialogOpenState info_message_dialog;
    int32_t *info_panel_x,*info_panel_y;
    PharaohInputTransientResetState info_input_transient;
    /* The event window's edit cells (0x0078A636 the value, the field and the
       phrase) its buttons and their list and keypad completions share. */
    PharaohEventEditorContext editor_event_edit;
};

static void options_tables_initialize(struct PharaohWindowsCityUi *u);

/* Pinned DWORD table at5F8260, including its final zero sentinel. */
static const int32_t sidebar_slide_offsets[48]={
    1,2,3,4,5,6,7,8,10,12,14,16,18,21,24,27,30,33,37,41,45,49,
    54,59,64,70,76,83,91,99,106,113,119,125,130,135,139,143,146,
    149,152,154,156,158,160,162,165,0};

static struct PharaohWindowsCityUi *open_ui(PharaohWindowsStartupHost *h)
{
    if(h->city_ui!=NULL) return h->city_ui;
    struct PharaohWindowsCityUi *const u=calloc(1,sizeof(*u));
    if(u==NULL) return NULL;
    memcpy(u->game_menu,native_game_menu,sizeof(u->game_menu));
    memcpy(u->editor_menu,native_editor_menu,sizeof(u->editor_menu));
    /* Pinned5C8D38 two mutable tax-arrow rows (also finance page 12); tokens are never executed
     * as process addresses. */
    const PharaohSquareButtonRecord tax[2]={{180,70,18,24,0x0040a260,0,0,0,4,1,0},
        {204,70,16,24,0x0040a260,0,0,0,4,0,0}};
    memcpy(u->info_tax_arrows,tax,sizeof(tax));
    options_tables_initialize(u);
    if(pharaoh_city_input_program_data_initialize_once(&u->input_program,
        pharaoh_city_input_action_bindings_resolve_compiled,&u->input_actions)!=
        PHARAOH_CITY_INPUT_PROGRAM_READY){free(u);return NULL;}
    pharaoh_city_input_program_data_bind_tables(&u->input_program,&u->input_tables);
    pharaoh_ui_layout_bind_stdio(&u->io);
    /* Native label words are the text_entry fields of the mutable game rows:
       Help items 1/2 (5C9022, 5C9032), Options items 4/6/7 (5C8FD2, 5C8FF2,
       5C9002). The secondary tooltip word 5C9062 is unresolved. */
    const PharaohWindowsMenuLabels labels={
        .tooltips_primary=(uint16_t *)(void *)&game_rows_2[1].text_entry,
        .warnings=(uint16_t *)(void *)&game_rows_2[2].text_entry,
        .autosave=(uint16_t *)(void *)&game_rows_1[6].text_entry,
        .pyramid_speedup=(uint16_t *)(void *)&game_rows_1[7].text_entry,
        .classical_names=(uint16_t *)(void *)&game_rows_1[4].text_entry};
    pharaoh_windows_menu_state_initialize(&u->menu_state,h,&labels);
    /* Counts match the row tables by construction; a NULL invoke skips. */
    (void)pharaoh_windows_menu_state_fill_row_actions(&u->menu_state,0,game_actions_0,ROW_COUNT(game_rows_0));
    (void)pharaoh_windows_menu_state_fill_row_actions(&u->menu_state,1,game_actions_1,ROW_COUNT(game_rows_1));
    (void)pharaoh_windows_menu_state_fill_row_actions(&u->menu_state,2,game_actions_2,ROW_COUNT(game_rows_2));
    (void)pharaoh_windows_menu_state_fill_row_actions(&u->menu_state,3,game_actions_3,ROW_COUNT(game_rows_3));
    (void)pharaoh_windows_menu_state_fill_editor_row_actions(&u->menu_state,0,editor_actions_0,ROW_COUNT(editor_rows_0));
    (void)pharaoh_windows_menu_state_fill_editor_row_actions(&u->menu_state,1,editor_actions_1,ROW_COUNT(editor_rows_1));
    (void)pharaoh_windows_menu_state_fill_editor_row_actions(&u->menu_state,2,editor_actions_2,ROW_COUNT(editor_rows_2));
    (void)pharaoh_windows_menu_state_fill_editor_row_actions(&u->menu_state,3,editor_actions_3,ROW_COUNT(editor_rows_3));
    h->city_ui=u;
    return u;
}

static struct PharaohWindowsCityUi *bind_frame(PharaohWindowsStartupHost *h,
    PharaohImageDrawContext *images,const PharaohWindowsCityUiScene *scene,
    uint8_t *window,const int32_t *groups)
{
    const PharaohSavedSceneStorage *const saved=scene->saved;
    const int32_t *const editor_active=scene->view->event_54_suppress_flood;
    if(h->game_frame_locked==0 || h->native_force_refresh==NULL || editor_active==NULL) return NULL;
    struct PharaohWindowsCityUi *const u=open_ui(h);
    if(u==NULL || scene->text_metrics==NULL) return NULL;
    pharaoh_windows_menu_state_bind_map_points(&u->menu_state,saved!=NULL?
        (PharaohScenarioMetadata *)(void *)saved->view.metadata:NULL);
    for(int32_t i=0;i<8;++i) {
        const PharaohBitmapFont *const f=pharaoh_windows_startup_host_native_font(h,634+i);
        if(f==NULL || f->first_image==0) return NULL;
        u->fonts[i]=*f;
        u->glyph=(PharaohImageGlyphDrawBinding){images,h->text_input.drawing.color};
        pharaoh_image_bind_bitmap_font(&u->fonts[i],&u->glyph);
    }
    u->layout_text=(PharaohUiLayoutTextContext){&h->text_selection,&u->fonts[1],
        pharaoh_bitmap_native_glyph_map(),&h->bitmap_current_glyph,&h->text_selection.current};
    u->layout_context=(PharaohUiLayoutContext){&u->layout,&u->layout_text,
        u->label_buttons,&u->io};
    pharaoh_ui_layout_bind_highlight(&u->highlight,&u->highlight_drawing,images,
        &groups[401],&groups[443],&h->bitmap_current_glyph,
        &images->clip->draw_x,&images->clip->draw_y);
    u->text=(PharaohUiTextLayoutContext){&u->layout_context,&u->highlight,
        window,&u->window_seven_key,&h->text_selection,&h->text_input.drawing,
        pharaoh_bitmap_native_glyph_map(),&h->text_selection.current,
        &h->bitmap_center_offset,h->text_input.drawing.reset_flag,h->bitmap_text_buffers};
    u->chrome=(PharaohCityChromeDrawContext){
        .images=images,.text=&u->text,.fonts=u->fonts,.font_count=8,
        .screen_width=&h->graphics.render_width,.header_image_base=&groups[390],
        .sprite_group_bases=(const int32_t *)(const void *)&h->sprite_tags[0].image_index,
        .game_menu=u->game_menu,.editor_menu=u->editor_menu,
        .selected_menu=&u->selected_menu,.menu_flag_de0=&u->menu_flag_de0,
        .menu_flag_de1=&u->menu_flag_de1,.force_refresh=h->native_force_refresh,
        .menu_button=u->input_program.compass,.draw_x=&images->clip->draw_x,
        .draw_y=&images->clip->draw_y,.active_image=&h->bitmap_current_glyph};
    u->topbar=(PharaohCityTopbar){
        .window_id=window,.editor_active=editor_active,.screen_width=&h->graphics.render_width,
        .current_player=saved->view.current_player,.players=saved->view.players,
        .month=saved->destinations[36],.year=saved->destinations[37],
        .body_font=(const int32_t *)(const void *)&h->sprite_tags[635].image_index,
        .negative_font=(const int32_t *)(const void *)&h->sprite_tags[638].image_index,
        .heading_font=(const int32_t *)(const void *)&h->sprite_tags[637].image_index,
        .origin_x=&h->graphics.ui_origin_x,.origin_y=&h->graphics.ui_origin_y,.scenario_name=saved->destinations[129],
        .previous_population=&u->previous_population,.previous_treasury=&u->previous_treasury,
        .previous_month=&u->previous_month,.redraw_mode=&u->redraw_mode,
        /* F53DC4, F53DC0 and F53DBC: the same cells the top-info hover reads. */
        .treasury_x=&u->top_info_edges[2],.population_x=&u->top_info_edges[1],
        .date_x=&u->top_info_edges[0]};
    pharaoh_city_topbar_bind_drawing(&u->topbar,&u->chrome);
    u->host=h;u->images=images;u->scene=scene->scene;u->current_window=window;
    u->sidebar_view=*scene->view;u->view=&u->sidebar_view;
    u->game_paused=scene->game_paused;u->royal_tomb_tool=scene->royal_tomb_tool;
    return u;
}


static const PharaohBitmapFont *font(struct PharaohWindowsCityUi *u,int32_t id)
{
    for(int32_t i=0;i<8;++i) if(u->fonts[i].first_image==(uint32_t)id) return &u->fonts[i];
    return NULL; /* Native callers require a valid loaded font ID. */
}
static void sprite(void *data,int32_t image,int32_t x,int32_t y)
{
    struct PharaohWindowsCityUi *u=data;
    u->host->bitmap_current_glyph=(uint32_t)image;
    u->images->clip->draw_x=x;u->images->clip->draw_y=y;
    (void)pharaoh_image_draw(u->images,image,x,y);
}
static PharaohGraphicsPrimitives *target(struct PharaohWindowsCityUi *u)
{
    const PharaohSpriteClipState *c=u->images->clip;
    u->graphics.clip_x0=c->clip_x_min;u->graphics.clip_x1=c->clip_x_max;
    u->graphics.clip_y0=c->clip_y_min;u->graphics.clip_y1=c->clip_y_max;
    return &u->graphics;
}
static void fill(void *p,int32_t x,int32_t y,int32_t w,int32_t h,int32_t color)
{pharaoh_graphics_fill_rect(target(p),x,y,w,h,color);}
static void mask(void *p,int32_t x,int32_t y,int32_t w,int32_t h,int32_t color)
{pharaoh_graphics_and_rect(target(p),x,y,w,h,(uint16_t)color);}
/* 0x004DDDC0 as the sidebar/dialog background sees it. The renderer's context
   belongs to the mission runtime, so the call is forwarded to whatever the
   runtime bound for this mission; outside a mission there is nothing to repaint. */
static void sidebar_city_render(void *p)
{
    struct PharaohWindowsCityUi *const u=p;
    if(u==NULL||u->city_render==NULL) return;
    u->city_render(u->city_render_user);
}
static void line(void *p,int32_t x,int32_t y,int32_t x1,int32_t y1,int32_t color)
{pharaoh_graphics_draw_line(target(p),x,y,x1,y1,color);}
static void view_rect(void *p,int32_t x,int32_t y,int32_t w,int32_t h,uint32_t color)
{pharaoh_graphics_draw_rect(target(p),x,y,w,h,(int32_t)color);}
static void image_buttons(void *p,int32_t x,int32_t y,PharaohImageButtonRecord *b,int32_t n)
{struct PharaohWindowsCityUi *u=p;pharaoh_image_buttons_draw(x,y,b,n,&u->button_draw);}
/* 0x00425730 over the editor sidebar's fifteen tool buttons 0x005C7760. */
static void sidebar_editor_buttons(void *p,int32_t x,int32_t y,int32_t n)
{struct PharaohWindowsCityUi *u=p;image_buttons(p,x,y,u->input_program.editor_full,n);}
static void window_text(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t id,uint16_t color,int32_t ox,int32_t oy);
static void window_number(void *p,int32_t value,char prefix,const char *suffix,
    int32_t x,int32_t y,int32_t id,uint16_t color,int32_t ox,int32_t oy);
static void status_fill(void *p,int32_t x,int32_t y,int32_t w,int32_t h,uint16_t color)
{fill(p,x,y,w,h,color);}
/* 0x0044BD00 on the scenario event object 0x00785D70. */
static int32_t status_earthquakes(void *p)
{
    struct PharaohWindowsCityUi *const u=p;
    const PharaohScenarioEventObject *const events=u->scene!=NULL?
        pharaoh_saved_scene_native_symbol(pharaoh_mission_scene_storage(u->scene),
            PHARAOH_SCENE_NATIVE_EVENT_MANAGER,sizeof(PharaohScenarioEventManager)):NULL;
    if(events==NULL||events->table.count<0) return 0;
    return pharaoh_scenario_count_earthquake_events(events->table.events,
        (size_t)events->table.count);
}
static void status_noop(void *p) {(void)p;pharaoh_actor_walking_no_operation();}
/* 0x004D62F0 for the editor sidebar's caption row. */
static void sidebar_language(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t font,int32_t color,int32_t ox,int32_t oy)
{window_text(p,group,entry,x,y,font,(uint16_t)color,ox,oy);}
/* 0x00533E70, the editor sidebar's tool, brush, climate and map point lines. */
static void sidebar_editor_status(void *p)
{
    struct PharaohWindowsCityUi *const u=p;
    PharaohWindowsStartupHost *const h=u->host;
    const PharaohSavedSceneStorage *const saved=u->scene!=NULL?pharaoh_mission_scene_storage(u->scene):NULL;
    const PharaohScenarioMetadata *const m=saved!=NULL?
        (const PharaohScenarioMetadata *)(const void *)saved->view.metadata:NULL;
    const PharaohWindowsEditorCells *const e=pharaoh_windows_editor_cells();
    if(m==NULL) return;
    const PharaohEditorStatusDrawContext c={.panel_x=u->content.sidebar_x,
        .tool=&e->tool,.brush=&e->brush_size,
        .font=(const int32_t *)(const void *)&h->sprite_tags[634].image_index, /* F56F84 */
        .origin_x=&h->graphics.ui_origin_x,.origin_y=&h->graphics.ui_origin_y,
        .scenario_mode=(const uint16_t *)(const void *)&m->predator_variant,
        .scenario_kind=&m->difficulty_level,.event_points=&m->land_entry_x,
        .herd_x=(const int16_t *)(const void *)m->invasion_point_x,
        .herd_y=(const int16_t *)(const void *)m->invasion_point_y,
        .entry_exit_points=&m->river_entry_x,.text_width=h->text_input.drawing.cursor_x,
        .suffix="",.user_data=u,.fill=status_fill,.language=window_text,
        .number=window_number,.earthquake_count=status_earthquakes,.noop=status_noop};
    pharaoh_ui_editor_status_draw_live(&c);
}
static void centered(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t id,int32_t color,int32_t ox,int32_t oy)
{
    struct PharaohWindowsCityUi *u=p;
    pharaoh_ui_text_draw_centered_language(&u->text,font(u,id),group,entry,x,y,width,id,
        (uint16_t)color,ox,oy);
}
static void number_centered(void *p,int32_t value,int32_t prefix,int32_t x,
    int32_t y,int32_t width,int32_t id,int32_t color)
{
    struct PharaohWindowsCityUi *u=p;
    const PharaohBitmapTextCenteredNativeContext c={font(u,id),u->text.drawing,
        u->text.glyph_map,u->text.center_offset};
    pharaoh_bitmap_text_draw_number_centered_native(&c,u->text.number_text,value,
        (char)prefix," ",x,y,width,id,(uint16_t)color);
}

static uint32_t info_clock(void *data)
{(void)data;return pharaoh_windows_time_ms();}
/* Byte window actually indexed at5C9268+repeat8..47, not a guessed DWORD
 * global type. Leading8 bytes are retained from pinned Ghidra, not used. */
static const uint8_t info_repeat_schedule[48]={144,145,92,0,6,0,0,0,1,0,0,0,0,0,1,0,0,0,0,1,0,0,0,1,0,0,1,0,0,1,0,0,1,0,1,0,1,0,0,1,1,1,1,1,1,1,1,0};

static void info_layout_panel(void *data,int32_t x,int32_t y,int32_t width,int32_t height)
{
    struct PharaohWindowsCityUi *const u=data;
    pharaoh_panel_frame_draw_native(&u->info_outer,x,y,width,height);
}
static void info_layout_border(void *data,int32_t style,int32_t x,int32_t y,
    int32_t width,int32_t height,uint32_t color)
{
    struct PharaohWindowsCityUi *const u=data;
    pharaoh_button_border_draw(&u->highlight_drawing.border,style,x,y,width,height,color);
}

/* Genuine shared layout/text/image owners for4F8E60/4F94A0 children.
 * Program callbacks and full window dispatch are installed separately only
 * after every reached provider has its real world/platform context. */
/* Walker information. 0x006012EC: portrait codes by walker type (the last
   entry is the first word of the following table, as the native reads it). */
static const int32_t info_portrait_codes[111]={
    -1, 202, 203, 204, 222, 213, -1, 245, 243, 222, 242, -1, -1, -1, -1, 226,
    227, 228, 229, 225, 224, 225, -1, 205, 248, 211, 220, -3, -1, 235, 236, 238,
    239, 241, 240, 212, -1, -1, 222, 219, 207, -1, 252, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, 221, -1, -1, -1, -1, -1, -1, -2, -1, 214, -1, 250, 249, 216,
    217, 218, -1, -1, -1, 212, -1, 237, 244, 246, 215, -4, -1, -1, -1, -1,
    212, -1, 206, -1, -1, -1, -1, -1, -1, 309, -1, -1, 247, -1, 0};
/* 0x005E4C20..0x005E4DCF: the nine 48-byte herd rows the portrait code
   indexes by the low byte of 0x00784CB0. */
static const uint32_t info_portrait_scripts[108]={
    68, 262144, 7, 0, 4, 8, 5, 0, 0, 0, 0, 9,
    70, 0, 7, 0, 4, 8, 10, 0, 0, 0, 0, 9,
    69, 0, 7, 0, 4, 8, 8, 0, 0, 0, 0, 9,
    84, 262148, 3, 0, 16, 0, 0, 1, 90, 4, 10, 9,
    102, 0, 6, 0, 16, 30, 2, 0, 30, 6, 0, 9,
    82, 262148, 1, 0, 32, 0, 0, 1, 50, 2, 0, 9,
    103, 0, 4, 1, 12, 18, 10, 0, 18, 14, 0, 9,
    83, 33554432, 7, 1, 8, 16, 10, 0, 16, 10, 0, 9,
    104, 0, 2, 0, 20, 20, 7, 0, 20, 6, 0, 9};
_Static_assert(sizeof(PharaohClimatePreyRecord)==48,"native 48-byte herd rows");
/* 0x005F76E8: byte offsets of the seven captured walker pictures. */
static const uint32_t info_picture_offsets[7]={0,5000,10000,15000,20000,25000,30000};

static void bind_info_drawing(struct PharaohWindowsCityUi *u,
    const PharaohWindowsCityUiScene *scene,const int32_t *groups)
{
    PharaohWindowsStartupHost *const h=u->host;
    PharaohImageDrawContext *const im=u->images;
    PharaohBuildingInfoLiveContext *const info=&u->info;
    info->display_mode=&h->settings.display_mode;
    info->text_width=h->text_input.drawing.cursor_x;
    info->button_parameter=&h->button_parameter;
    info->focus_primary=&u->info_focus_primary;
    info->focus_secondary=&u->info_focus_secondary;
    info->focus_building=&u->info_focus_building;
    /* Native tag baseF55BB4,stride8. These are loaded SG3 values. */
    info->resource_images=&groups[713];info->panel_button_images=&groups[284];
    info->font_black=&groups[635];info->font_green=&groups[636];
    info->font_white=&groups[637];info->font_red=&groups[638];info->font_title=&groups[640];
    if(h->game_input!=NULL) {
        info->right_released=&h->game_input->mouse.right_button_released;
        if(h->game_input->files_initialized)
            info->sound_channels=(const int32_t *)(const void *)&h->game_input->building_sounds[0].roam;
    }
    info->sound_enabled=&h->settings.sound_effects_enabled;
    info->sound_volume=&h->settings.sound_effects_volume;
    u->info_inner=(PharaohPanelFrameNativeContext){im,&groups[402],&h->bitmap_current_glyph,&im->clip->draw_x,&im->clip->draw_y};
    u->info_outer=(PharaohPanelFrameNativeContext){im,&groups[401],&h->bitmap_current_glyph,&im->clip->draw_x,&im->clip->draw_y};
    u->info_layout=(PharaohInfoLayoutDrawContext){&u->layout_context,u->text.window_id,
        &u->window_seven_key,&u->highlight,&u->highlight_drawing.border,&u->info_inner,&u->info_outer};
    /* These are actual SG3 globals, also required when a diagnostic or a
     * previous zero-line briefing did not invoke rich-text drawing. */
    u->text_metrics=scene->text_metrics;
    scene->text_metrics->images=h->sprite_images;
    scene->text_metrics->image_count=h->loaded_libraries->next_image;
    scene->text_metrics->large_font=(uint32_t)groups[634]; /* nativeF56F84 */
    scene->text_metrics->borrowed_line_buffer=(uint8_t *)(void *)(h->bitmap_text_buffers+356);
    u->info_wrapped=(PharaohBitmapWrappedNativeContext){&u->fonts[1],&h->text_input.drawing,
        scene->text_metrics,(uint8_t *)(void *)(h->bitmap_text_buffers+356),
        &scene->text_metrics->maximum_line_width};
    u->info_catalog=(PharaohBitmapTextCatalogWrappedNativeContext){&h->text_selection,
        &u->info_wrapped,&h->text_selection.current};
    const PharaohScenarioPlayerRuntime *const player=
        &scene->saved->view.players[*scene->saved->view.current_player];
    u->info_drawing=(PharaohStorageInfoDrawContext){.ui=info,.layout=&u->info_layout,
        .text=&u->text,.wrapped=&u->info_catalog,.font_black=&u->fonts[1],
        .font_green=&u->fonts[2],.font_white=&u->fonts[3],.font_red=&u->fonts[4],.font_title=&u->fonts[6],
        .models=u->info_initialize.models,.labor=player->labor_categories,
        .city_population=&player->population,
        .kingdom_supplies_grain=u->info_initialize.editor_active,.context_icons=&groups[403],
        .number_suffix="",.employee_suffix=" "}; /* pinned7027D4/57C048 */
    u->info_previews.ui=info;
    u->info_content=(PharaohInfoContentDrawContext){&u->info_drawing,
        pharaoh_mission_scene_occupancy(scene->scene),&u->info_previews};
    {
        PharaohMissionScene *const s=scene->scene;
        PharaohMapSurfaceContext *const surface=pharaoh_mission_scene_surface(s);
        u->info_previews.view=(PharaohCityViewContext *)(uintptr_t)pharaoh_mission_scene_view(s);
        u->info_previews.grid_origin=(const int32_t *)(const void *)&surface->map->origin; /* 0x00BCA2D8 */
        u->info_previews.panel_position_mode=&u->collapsed;
        u->info_previews.projected_x=&u->info_projected_x;u->info_previews.projected_y=&u->info_projected_y;
        u->info_previews.images=h->sprite_images;
        u->info_previews.image_count=(const int32_t *)(const void *)&h->loaded_libraries->next_image;
        u->info_previews.menu_bar_images=&groups[390]; /* 0x00F567E4 */
        u->info_previews.capture_x=scene->selected_walker_x;u->info_previews.capture_y=scene->selected_walker_y;
        u->info_previews.draw_x=&u->info_picture_x;u->info_previews.draw_y=&u->info_picture_y;
        u->info_previews.draw_width=&u->info_picture_width;u->info_previews.draw_height=&u->info_picture_height;
        u->info_previews.surface_pixels=im->surface_pixels;u->info_previews.surface_pitch=&im->pitch_bytes;
        u->info_previews.preview_base=u->info_pictures;u->info_previews.preview_offsets=info_picture_offsets;
        u->info_portrait_codes=(PharaohInfoWalkerPortraitCodeContext){.walkers=info->walkers,
            .buildings=info->buildings,.portrait_codes=info_portrait_codes,
            .scripts=(const PharaohInfoPortraitScript *)(const void *)info_portrait_scripts,
            .selected_scenario=(const uint32_t *)pharaoh_saved_scene_native_symbol(scene->saved,
                PHARAOH_SCENE_NATIVE_SAVED_DIFFICULTY,4)}; /* 0x00784CB0 */
        /* 0x00F55C7C/84/8C and 0x00F571EC. */
        u->info_portrait_images=(PharaohWalkerPortraitImages){groups[25],groups[26],groups[27],groups[711]};
        u->info_walkers=(PharaohInfoWalkerContentContext){.content=&u->info_content,
            .portrait_codes=&u->info_portrait_codes,
            .portrait_scripts=(const PharaohClimatePreyRecord *)(const void *)info_portrait_scripts,
            .portrait_images=&u->info_portrait_images,.font_name=&u->fonts[7],
            .font_name_id=&groups[641], /* 0x00F56FBC */
            .supply=pharaoh_mission_scene_resource_availability(s)->supply,
            .traders=(const PharaohTraderRecord *)pharaoh_saved_scene_native_symbol(scene->saved,
                PHARAOH_SCENE_NATIVE_TRADERS,(uint32_t)sizeof(PharaohTraderRecord)),
            .classical_names=&h->settings.classical_names, /* 0x00E39088 */
            .image_buttons=&u->button_draw};
        /* 0x0053D0B0: the selected walker's sound and speech. */
        u->info_voice_stream=(PharaohInfoVoiceStreamContext){.enabled=&h->sound.ready, /* 0x00F55B88 */
            .volume=&h->settings.sound_speech_volume, /* 0x00E38ECC */
            .voice_enabled=&h->settings.sound_speech_enabled, /* 0x00E38E65 */
            .prefix=pharaoh_walker_voice_prefix,.filename_scratch=u->info_voice_filename,
            .device=&h->sound.state,.operations=&h->sound.stream_operations};
        u->info_voice=(PharaohInfoWalkerVoiceContext){&u->info_voice_stream,
            pharaoh_walker_voice_names,pharaoh_walker_special_voice_names};
        u->info_selection_voice=(PharaohInfoWalkerSelectionVoiceContext){info,
            &u->info_portrait_codes,u->info_walker_sound,&u->info_voice};
    }
    u->info_terrain=(PharaohInfoTerrainContentContext){&u->info_walkers,
        u->info_walker_sound!=NULL?&u->info_selection_voice:NULL};
    u->industry.content=&u->info_content;u->industry.percent_suffix="%";
    u->info_square_drawing=(PharaohInfoSquareDrawContext){im,&h->bitmap_current_glyph,
        &im->clip->draw_x,&im->clip->draw_y,&u->ui_redraw};
    u->services=(PharaohInfoServicesLiveContext){.drawing=&u->info_drawing,
        .players=(const PharaohInfoServicesPlayerRecord *)(const void *)scene->saved->view.players,
        .current_player=(const uint32_t *)(const void *)scene->saved->view.current_player,
        .month=scene->saved->destinations[36],.square_buttons=&u->info_square_drawing,
        .tax_arrows=u->info_tax_arrows,.space_suffix=" ",.percent_suffix="%"};
    u->info_button_layout.actual_entries_by_key=u->layout.entries;
    u->info_button_layout.window_key=*info->current_window;
    u->info_button_layout.window_seven_layout_base=u->window_seven_key;
    u->info_button_layout.highlight_mode=u->highlight.edit_mode;
    u->info_button_layout_operations=(PharaohButtonLayoutOperations){u,info_layout_panel,info_layout_border};
    u->info_borrowed=(PharaohInfoProgramBorrowed){.display_mode=info->display_mode,
        .focus_primary=info->focus_primary,.focus_secondary=info->focus_secondary,.focus_building=info->focus_building,
        .button_parameter=info->button_parameter,.button_secondary_parameter=&h->button_secondary_parameter,
        .text_width=info->text_width,.resource_images=info->resource_images,.panel_button_images=info->panel_button_images,
        .font_black=info->font_black,.font_green=info->font_green,.font_white=info->font_white,
        .font_red=info->font_red,.font_title=info->font_title,.tutorial_flags=info->tutorial_flags,
        .phrase_counts=info->phrase_counts,.sound_channels=info->sound_channels,
        .sound_volume=info->sound_volume,.sound_enabled=info->sound_enabled,.square_input=&u->info_square_input,
        .image_input=&u->info_image_input,.image_focus=&u->info_image_focus,.generic_input=&u->info_generic_input,
        .generic_focus=&u->info_generic_focus,.button_layout=&u->info_button_layout,
        .button_layout_operations=&u->info_button_layout_operations};
}

/* The sidebar build button 0x00403D70 reads the houses-frozen cell
   0x00978D70, not the custom-scenario flag 0x00E38EBC. */
static const int32_t *houses_frozen_cell(const PharaohWindowsCityUiScene *scene)
{
    static const int32_t thawed = 0;
    const int32_t *const cell = (const int32_t *)pharaoh_saved_scene_native_symbol(
        scene->saved, PHARAOH_SCENE_NATIVE_HOUSES_FROZEN, 4);
    return cell != NULL ? cell : &thawed;
}

/* The original raises the IDIV fault of 0x004CDE60 here. */
static _Noreturn void info_divide_fault(void *data,uint32_t entry,
    enum PharaohBuildingInfoInitDivideFault kind)
{
    volatile int32_t zero=0,one=1;
    (void)data;(void)entry;(void)kind;
    one=one/zero;
    abort();
}

/* The legion 0x005101B0, transport 0x0050F320 and warship 0x0050FCA0 panels. */
static void bind_info_unit_panel(struct PharaohWindowsCityUi *u,
    const PharaohWindowsCityUiScene *scene)
{
    const PharaohBuildingInfoLiveContext *const i=&u->info;
    const PharaohSpriteTagRecord *const tags=u->host->sprite_tags;
    const PharaohStorageInfoDrawContext *const d=&u->info_drawing;
#define IMAGE_BASE(group) (const int32_t *)(const void *)&tags[group].image_index
    u->info_pixel_format=u->host->graphics.surface_context.pixel_format==1?0x565u:0x555u;
    u->info_unit_panel=(PharaohUnitPanelLiveContext){.window=i->window,.buildings=i->buildings,
        .walkers=i->walkers,.formations=i->formations,.layout=&u->info_layout,.text=&u->text,
        .wrapped=&u->info_catalog,.images=u->images,.pixels=target(u),
        .pixel_format=&u->info_pixel_format,.pixel_read_scratch=&u->pixel_read_scratch,
        .text_width=i->text_width,.focus_primary=i->focus_primary,
        .focus_secondary=i->focus_secondary,
        .transport_button_base=IMAGE_BASE(38),.warship_button_base=IMAGE_BASE(37),
        .experience_icon_base=IMAGE_BASE(271),
        .normal={d->font_black,i->font_black},.title={d->font_title,i->font_title},
        .heading={d->font_white,i->font_white},.description={d->font_green,i->font_green},
        .legion_badge_base=IMAGE_BASE(396),.legion_type_base=IMAGE_BASE(395),
        .legion_morale_base=IMAGE_BASE(323),.legion_experience_base=IMAGE_BASE(493),
        .charioteer_button_base=IMAGE_BASE(36),.archer_button_base=IMAGE_BASE(35),
        .infantry_button_base=IMAGE_BASE(34),
        .map_orientation=(const int32_t *)(const void *)scene->saved->view.city_orientation,
        .native_7058b8=(const int32_t *)(const void *)
            &pharaoh_mission_scene_counts(scene->scene)->active[BuildingRecruiter]};
#undef IMAGE_BASE
}

static int32_t bind_info_inputs(struct PharaohWindowsCityUi *u,const PharaohWindowsCityUiScene *scene)
{
    PharaohBuildingInfoLiveContext *const i=&u->info;
    PharaohWindowsStartupHost *const h=u->host;
    if(h->game_input==NULL)return 0;
    if(u->info_square_input.clock==NULL)u->info_square_input.clock=info_clock;
    u->info_square_input.repeat_schedule=info_repeat_schedule;
    bind_info_unit_panel(u,scene);
    (void)pharaoh_windows_city_keys_unit_commands(h,&u->info_orders,&u->info_shore,&u->info_units);
    u->info_orders.redraw_units=i->current_window;u->info_orders.redraw_city=i->redraw_requested;
    u->info_units.orders=&u->info_orders;u->info_units.orders_open=(uint32_t *)(void *)&i->window->orders_shown;
    u->info_units.panel_mode=(const uint32_t *)(const void *)&i->window->mode;
    u->info_action_world=(PharaohBuildingInfoActionsLiveContext){.window=i->window,.walkers=i->walkers,
        .players=(const PharaohBuildingInfoActionPlayer *)(const void *)scene->saved->view.players,
        .current_player=(const uint32_t *)(const void *)scene->saved->view.current_player,
        .button_parameter=(const uint32_t *)(const void *)i->button_parameter,
        .current_window=i->current_window,.redraw=i->redraw_requested,
        .selection_voice=u->info_walker_sound!=NULL?&u->info_selection_voice:NULL, /* 0x00406700 */
        .popup=u->info_popup,
        .origin_x=&h->graphics.ui_origin_x,.origin_y=&h->graphics.ui_origin_y, /* E38DA8/E38DA4 */
        .native_e38da8=(const uint32_t *)(const void *)&h->graphics.ui_origin_x,
        .native_e38da4=(const uint32_t *)(const void *)&h->graphics.ui_origin_y,
        .native_f53f0c=(uint32_t *)(void *)u->info_panel_x,
        .native_f53f08=(uint32_t *)(void *)u->info_panel_y,
        .input_transient=&u->info_input_transient,
        .dialog_close=u->info_dialog_close,.messages=u->info_messages,
        .phrase_bank=pharaoh_mission_scene_info_phrase_bank(scene->scene)};
    const PharaohBuildingInfoActionProviders p={.ui=i,.live=&u->info_borrowed,
        .actions=&u->info_action_world,.units=&u->info_units,
        .current_player=u->info_action_world.current_player,
        .players=scene->saved->view.players,.divide_fault=info_divide_fault};
    if(pharaoh_building_info_action_bindings_bind(&u->info_actions,&p).support!=PHARAOH_INFO_ACTION_READY)return 0;
    if(u->info_program.initialized==0&&pharaoh_building_info_program_data_initialize_once(&u->info_program,
        pharaoh_building_info_action_bindings_resolve_compiled,NULL).support!=PHARAOH_INFO_PROGRAM_READY)return 0;
    return pharaoh_building_info_program_data_bind(&u->info_program,i,&u->info_borrowed).support==PHARAOH_INFO_PROGRAM_READY;
}

static void primitive_pixel(void *data,int32_t x,int32_t y,int32_t color)
{pharaoh_graphics_set_pixel_raw(data,x,y,(uint16_t)color);}

/* The overlay heights of the minimap 0x00439980: the service modes read the
   active-building counters 0x0070573C of their building kinds. */
static const int32_t minimap_listed_types[] = {40,44,45,54,55,56,57,58,59,172,173,168,169,
    170,171,200,201,202,94,185,186,95,181,182,0}; /* 0x005D2540 */

static void bind_minimap_metrics(struct PharaohWindowsCityUi *u,PharaohWindowsStartupHost *h,
    const PharaohWindowsCityUiScene *scene)
{
    static const struct { uint8_t mode; uint8_t kinds[3]; } service_kinds[] = {
        {12,{31,36,0}},{13,{30,34,36}},{14,{33,34,35}},{15,{32,37,0}},{16,{32,37,0}},
        {17,{51,53,0}},{18,{51,0,0}},{19,{53,0,0}},{21,{49,0,0}},{22,{206,0,0}},
        {23,{46,0,0}},{24,{47,0,0}},{45,{180,0,0}},{50,{184,0,0}}};
    const PharaohSavedSceneStorage *const saved=scene->saved;
    const PharaohCityBuildingCounts *const counts=pharaoh_mission_scene_counts(scene->scene);
    const int32_t *active;
    if(counts==NULL) return;
    active=(const int32_t *)(const void *)counts->active;
    u->minimap_native=(PharaohMinimapNativeMetrics){.buildings=saved->view.buildings,
        .walkers=saved->view.walkers,.map_edge=saved->view.edges,
        .map_image=(const int32_t *)(const void *)saved->view.images,
        .active_sprite_image=(int32_t *)(void *)&h->bitmap_current_glyph,
        .current_map_cell=(const int32_t *)(const void *)&u->minimap.tile,
        .view_orientation=saved->view.city_orientation,
        .active_tax_building_counts=&active[187],   /* 0x00705A28 */
        .active_tax_building_counts_2=&active[86],  /* 0x00705894 */
        .stock_values_799a2e=&saved->view.buildings[0].granary_food_56[0],
        .house_stock_values_799a2c=&saved->view.buildings[0].house_food_54[0]};
    u->minimap_tiles=(PharaohOverlayMetricContext){.soil_fertility=saved->view.fertility,
        .desirability=(const int8_t *)pharaoh_saved_scene_native_symbol(saved,
            PHARAOH_SCENE_NATIVE_DESIRABILITY_GRID,228u*228u),
        .terrain=saved->view.terrain,.terrain_building_flag=8u,.oracle_total=0,
        .active_building_counts=active};
    memset(&u->minimap_metrics,0,sizeof u->minimap_metrics);
    u->minimap_metrics.native=&u->minimap_native;
    u->minimap_metrics.tile_metrics=&u->minimap_tiles;
    u->minimap_metrics.damage_terrain=(const int16_t *)(const void *)saved->view.heat_grid;
    u->minimap_metrics.house_models=(const PharaohHouseModel *)(const void *)h->house_models;
    u->minimap_metrics.food_supply_available=&active[70]; /* 0x00705854 */
    u->minimap_metrics.active_counts=counts->active;
    u->minimap_metrics.overlay_type_list=minimap_listed_types;
    for(uint32_t i=0;i<sizeof service_kinds/sizeof service_kinds[0];++i)
        for(uint32_t k=0;k<3;++k)
            u->minimap_metrics.service_enabled[service_kinds[i].mode][k]=
                service_kinds[i].kinds[k]!=0?&active[service_kinds[i].kinds[k]]:NULL;
    pharaoh_minimap_bind_native_metrics(&u->minimap_buildings,&u->minimap_metrics);
}

int32_t pharaoh_windows_city_ui_begin_frame(PharaohWindowsStartupHost *h,
    PharaohImageDrawContext *images,const PharaohWindowsCityUiScene *scene,
    uint8_t *window,const int32_t *groups)
{
    struct PharaohWindowsCityUi *const u=bind_frame(h,images,scene,window,groups);
    if(u!=NULL)u->view=scene->view;
    if(u==NULL) return 0;
    const PharaohSavedSceneStorage *const saved=scene->saved;
    const int32_t *const editor=scene->view->event_54_suppress_flood;
    u->editor_flag=editor;
    /* 0x004023A0 reads the editor flag 0x00605A3C and clears 0x00BC9694. */
    u->menu_state.restart_cells.editor_mode=editor;
    u->menu_state.restart_cells.building_tool_pending=&u->command_b;
    u->options=(PharaohOptionsWindowState){
        .origin_x=&h->graphics.ui_origin_x,.origin_y=&h->graphics.ui_origin_y,
        .focus=&u->options_focus,
        /* 0x00F56FB4, 0x00F56F8C and 0x00F56FA4. */
        .font_title=(const int32_t *)(const void *)&h->sprite_tags[640].image_index,
        .font_normal=(const int32_t *)(const void *)&h->sprite_tags[635].image_index,
        .font_highlight=(const int32_t *)(const void *)&h->sprite_tags[638].image_index,
        .fullscreen=&h->settings.fullscreen,
        .game_option_flags=&u->menu_state.settings.option_flags,
        .game_speed=&h->settings.game_speed,.scroll_speed=&h->settings.scroll_speed,
        .music_on=&h->settings.sound_music_enabled,.speech_on=&h->settings.sound_speech_enabled,
        .effects_on=&h->settings.sound_effects_enabled,.city_sounds_on=&h->settings.sound_city_enabled,
        .music_volume=&h->settings.sound_music_volume,.speech_volume=&h->settings.sound_speech_volume,
        .effects_volume=&h->settings.sound_effects_volume,.city_volume=&h->settings.sound_city_volume,
        .difficulty=&h->settings.difficulty,.percent_suffix=" %",
        .difficulty_arrows=u->options_difficulty_arrows,
        .display_redraw=&u->label_animations[2],
        .game_redraw=&u->label_animations[15],
        .speed_redraw=&u->label_animations[4],
        .sound_redraw=&u->label_animations[3]};
    u->menu_state.label_animations=u->label_animations;
    u->info.window=&u->info_state;
    pharaoh_mission_scene_bind_building_info_world(scene->scene,&u->info,&u->info_initialize);
    pharaoh_mission_scene_bind_info_industry_world(scene->scene,&u->industry,&u->info_food,&u->info_water);
    bind_info_drawing(u,scene,groups);
    pharaoh_sidebar_init_positions((uint32_t)h->graphics.render_width,&u->sidebar_positions);
    /* Build-menu views start at enabled(+18h), not at the image record.
       Read each live value; retain the renderer's own other mutable fields.
       Their byte +3 is the image record's animation byte +1Bh: 0x00417AA0
       sets it when a tutorial unlock adds items, the image-button draw
       then flashes the button and a click clears it. The renderer owns the
       byte, so a set flag moves into it once. */
    for(int32_t i=0;i<12;++i) {
        PharaohSidebarBuildButton *const expanded=&scene->build_menu->sidebar_buttons[0][i];
        PharaohSidebarBuildButton *const collapsed=&scene->build_menu->sidebar_buttons[1][i];
        u->input_program.expanded_build[i].enabled=expanded->enabled;
        u->input_program.collapsed_build[i].enabled=collapsed->enabled;
        if(expanded->items_added!=0) {
            u->input_program.expanded_build[i].animation=expanded->items_added;
            expanded->items_added=0;
        }
        if(collapsed->items_added!=0) {
            u->input_program.collapsed_build[i].animation=collapsed->items_added;
            collapsed->items_added=0;
        }
    }
    u->graphics=(PharaohGraphicsPrimitives){.display_width=h->graphics.render_width,
        .screen_height=h->graphics.render_height,.clip_screen_width=h->graphics.render_width,
        .clip_screen_height=h->graphics.render_height,.rgb565_pixels=(uint16_t *)(void *)images->surface_pixels,
        .rgb565_pitch_bytes=images->pitch_bytes,.write_pixel=primitive_pixel,.user_data=&u->graphics};
    _Static_assert(sizeof(PharaohSpriteTagRecord)==8,"native tag stride");
    u->button_draw=(PharaohImageButtonDrawState){
        .sprite_group_bases=(const int32_t *)(const void *)&h->sprite_tags[0].image_index,
        .draw_x=&images->clip->draw_x,.draw_y=&images->clip->draw_y,
        .active_sprite_image=(int32_t *)(void *)&h->bitmap_current_glyph,
        .ui_redraw=&u->ui_redraw,.window_redraw_requested=&h->graphics.redraw_requested,
        .force_refresh=h->native_force_refresh,.draw_sprite=sprite,.user_data=u};
    if(!bind_info_inputs(u,scene))return 0;
    u->content=(PharaohSidebarContent){
        .collapsed=&u->collapsed,.sidebar_x=(const int32_t *)(const void *)&u->sidebar_positions.selector_other_right_edge,
        .collapsed_x=(const int32_t *)(const void *)&u->sidebar_positions.selector_one_right_edge,
        .category=scene->build_menu->selected_category,.category_image_base=&groups[386],
        /* 0x0051ED30 captions the current overlay E94E0C (0 is "Overlays"). */
        .caption=scene->overlay,.body_font=u->topbar.body_font,.origin_x=u->topbar.origin_x,.origin_y=u->topbar.origin_y,
        .previous_caption=&u->previous_caption,.ui_redraw=&u->ui_redraw,
        .command_a=&u->command_a,.command_b=&u->command_b,.command_button=&u->input_program.expanded_build[12],
        .expanded_controls=u->input_program.expanded_extra,.expanded_buildings=u->input_program.expanded_build,
        .expanded_extra=u->input_program.expanded_top,.collapsed_control=u->input_program.collapsed_expand,
        .collapsed_buildings=u->input_program.collapsed_build,
        .editor_active=editor,.editor_dirty=&u->editor_dirty,.map_dirty=&h->city_scroll_requested,
        /* F53FD0 is the cell simulation ticks 3 and 30 set (0x00451C50). */
        .minimap_dirty=scene->minimap_dirty!=NULL?scene->minimap_dirty:&u->minimap_dirty,.user_data=u,.draw_buttons=image_buttons,.draw_sprite=sprite,
        .draw_centered_language=centered,.draw_line=line,.window_id=window,.message_count=scene->message_count,
        .problem_count=scene->problem_count,.scenario_mode=&scene->build_menu->settings->is_custom_scenario,
        .small_font=(const int32_t *)(const void *)&h->sprite_tags[634].image_index,
        .previous_message_count=&u->previous_message_count,.message_button=&u->input_program.expanded_build[13],
        .problem_button=&u->input_program.expanded_build[14],.scenario_button=&u->input_program.expanded_build[15],
        .draw_number_centered=number_centered};
    const PharaohMinimap previous_minimap=u->minimap;
    u->minimap=(PharaohMinimap){.view=scene->view->state,.projection=scene->view->projection,.clip=images->clip,
        .terrain=saved->view.terrain,.buildings=saved->view.building_ids,.walkers=saved->view.walker_ids,
        .edges=saved->view.edges,.random=saved->view.random,.extra=saved->destinations[14],
        .pixel_mode=images->pixel_mode,.overlay=scene->overlay,.editor_active=editor,
        .editor_view=pharaoh_mission_scene_extra_camera_bounds(scene->scene), /* 6FDC50 */
        .color_variant=pharaoh_saved_scene_native_symbol(saved,
            PHARAOH_SCENE_NATIVE_SAVED_DIFFICULTY,1),.show_all=&u->show_all,
        .screen_width=images->screen_width,.screen_height=images->screen_height,
        .land=&groups[410],.rock=&groups[411],.trees=&groups[412],.water=&groups[414],.road=&groups[415],
        .building=&groups[416],.overlay_image=&groups[418],.garden=&groups[420],.black=&groups[421],
        .special=&groups[492],.terrain_02000000_image=&groups[480],.user_data=u,.draw_view_rect=view_rect};
    /* 43EF10 and406190 borrow the persistent draw scratch, just as native. */
    u->minimap.origin_x=previous_minimap.origin_x;u->minimap.origin_y=previous_minimap.origin_y;
    u->minimap.scan_x=previous_minimap.scan_x;u->minimap.scan_y=previous_minimap.scan_y;
    u->minimap.left=previous_minimap.left;u->minimap.right=previous_minimap.right;
    u->minimap.top=previous_minimap.top;u->minimap.bottom=previous_minimap.bottom;
    u->minimap.tile=previous_minimap.tile;u->minimap.pixel_x=previous_minimap.pixel_x;u->minimap.pixel_y=previous_minimap.pixel_y;
    u->minimap_images=(PharaohMinimapImage){images->image_pixels,images->image_count,
        &images->state->source.pixels,&images->clip->draw_x,&images->clip->draw_y,&u->graphics};
    u->minimap_buildings=(PharaohMinimapBuilding){.buildings=saved->view.buildings,
        .footprints=saved->view.properties,.type_image_ids=native_minimap_type_images,
        .house_image=&groups[417],.overlay_image=&groups[418],.garden_image=&groups[420],
        .special_image=&groups[492],.building_image=&groups[416],.tint=scene->tint,
        .user_data=u,.draw_sprite=sprite};
    u->minimap_walkers=(PharaohMinimapWalkers){.walkers=saved->view.walkers,
        .formations=pharaoh_saved_scene_native_symbol(saved,
            PHARAOH_SCENE_NATIVE_FORMATIONS,
            PHARAOH_ARMY_FORMATION_COUNT*sizeof(PharaohArmyFormation)),
        .overlay=scene->overlay};
    u->walker_overlay=(PharaohWalkerOverlayContext){scene->overlay,saved->view.current_player,
        saved->view.walkers,saved->view.buildings,saved->view.players};
    pharaoh_minimap_bind_walker_overlay(&u->minimap_walkers,&u->walker_overlay);
    pharaoh_minimap_bind_walkers(&u->minimap,&u->minimap_walkers);
    pharaoh_minimap_bind_images(&u->minimap,&u->minimap_images);
    bind_minimap_metrics(u,h,scene);
    pharaoh_minimap_bind_buildings(&u->minimap,&u->minimap_buildings);
    pharaoh_minimap_bind_pixel_pair(&u->minimap,&u->graphics);
    pharaoh_sidebar_bind_minimap(&u->content,&u->minimap);
    u->sidebar=(PharaohSidebarBackgroundState){.screen_width=images->screen_width,.screen_height=images->screen_height,
        .hit_height=&h->graphics.hit_height,.sidebar_x=u->content.sidebar_x,.collapsed_x=u->content.collapsed_x,
        .collapsed=&u->collapsed,.editor_active=editor,.game_image_base=&groups[390],.editor_image_base=&groups[22],
        .body_font=u->topbar.body_font,.origin_x=u->topbar.origin_x,.origin_y=u->topbar.origin_y,.ui_redraw=&u->ui_redraw};
    /* The editor arm draws 0x00533E70 and the editor tool buttons 0x005C7760. */
    u->sidebar_ops=(PharaohSidebarBackgroundOperations){.user_data=u,.draw_sprite=sprite,
        .fill_bottom=fill,.fill_editor=mask,.draw_city=sidebar_city_render,
        .draw_editor=sidebar_editor_status,.draw_editor_buttons=sidebar_editor_buttons,
        .draw_language=sidebar_language};
    pharaoh_sidebar_bind_content(&u->sidebar_ops,&u->content);
    pharaoh_sidebar_bind_topbar(&u->sidebar_ops,&u->topbar);
    pharaoh_windows_game_input_bind_sound(h->game_input,h,&u->sidebar_sound,
        &u->sidebar_sound_device);
    u->sidebar_action=(PharaohCitySidebarActionContext){.current_window=window,
        .redraw=&h->graphics.redraw_requested,.slide_step=&u->sidebar_slide_step,
        .view=&u->sidebar_view,.sound=&u->sidebar_sound,
        .sound_device=&u->sidebar_sound_device,.popup_count=&u->build_popup_count,
        .popup_y_offset=&u->build_popup_y_offset,.popup_width=&u->build_popup_width,
        .native_7056e0=&u->overlay_7056e0,.overlay_submenu_open=&u->overlay_submenu_open,
        .overlay_submenu_count=&u->overlay_submenu_count,.native_7056d4=&u->overlay_7056d4,
        .overlay_submenu_index=&u->overlay_submenu_index,.native_7056cc=&u->overlay_7056cc};
    {
        u->build_menu=(PharaohBuildMenuContext *)(void *)scene->build_menu;
        /* Tags 635/636 are the normal and focused popup fonts (fonts[1], fonts[2]). */
        const int32_t popup_fonts=(int32_t)u->chrome.font_count;
        u->build_menu_input=(PharaohCityBuildMenuInputContext){.selection=&u->build_selection,
            .expanded_x=u->content.sidebar_x,.collapsed_x=u->content.collapsed_x,
            .sidebar_collapsed=&u->collapsed,.label_width=&u->layout.label_width,
            .rectangles=build_popup_rects,.focus=&u->build_focus,
            .focused_button=&u->build_focused_button};
        u->label_animations[6]=100;
        u->build_labels=(PharaohLabelRenderer){.opening_frames=pharaoh_label_opening_frames,
            .draw_x=&u->build_label_cells[0],.draw_y=&u->build_label_cells[1],
            .current_image=&u->build_label_cells[2],
            .panel_button_images=h->loaded_libraries->next_tag>284?
                (int32_t)h->sprite_tags[284].image_index:0,
            .animations=u->label_animations,.draw_image=sprite,.user_data=u};
        u->build_popup=(PharaohCityBuildPopupDrawContext){
            .menu=u->build_menu,.expanded_x=u->content.sidebar_x,
            .collapsed_x=u->content.collapsed_x,.collapsed=&u->collapsed,
            .count=&u->build_popup_count,.y_offset=&u->build_popup_y_offset,
            .focused_button=&u->build_focused_button,
            .normal_font_id=popup_fonts>1?(const int32_t *)(const void *)&u->chrome.fonts[1].first_image:NULL,
            .focused_font_id=popup_fonts>2?(const int32_t *)(const void *)&u->chrome.fonts[2].first_image:NULL,
            .normal_font=popup_fonts>1?&u->chrome.fonts[1]:NULL,
            .focused_font=popup_fonts>2?&u->chrome.fonts[2]:NULL,
            .text=&u->text,.origin_x=u->topbar.origin_x,.origin_y=u->topbar.origin_y,
            .window_id=window,.window_seven_layout_base=&u->window_seven_key,
            .menu_animation=&u->label_animations[8], /* F53F30 */
            /* Saved difficulty byte (784CB0, read as DWORD by native) and goal ids (784DE0). */
            .climate=(const int32_t *)pharaoh_saved_scene_native_symbol(saved,
                PHARAOH_SCENE_NATIVE_SAVED_DIFFICULTY,4),
            .goal_definition_ids=(const int16_t *)pharaoh_saved_scene_native_symbol(saved,
                PHARAOH_SCENE_NATIVE_GOAL_DEFINITIONS,6),
            .models=h->building_models,.labels=&u->build_labels,
            .money_postfix=build_popup_money_postfix,
            .skip_reasons=&u->build_skip_reasons};
        {
            static int32_t popup_reported=0;
            if(popup_reported==0) {
                popup_reported=1;
                pharaoh_windows_diagnostic_log(
                    "LostTomb: build popup draw skips unbound members: none (postfix, labels, models, fonts bound)\n");
            }
        }
        u->build_construction=(PharaohConstructionInputContext){
            .current_window=window,.redraw=&h->graphics.redraw_requested};
        u->build_selection=(PharaohCityBuildSelectionContext){.menu=u->build_menu,
            .construction=&u->build_construction,
            .button_parameter=(uint32_t *)(void *)&h->button_parameter,
            .popup_sizes=build_popup_sizes,.popup_count=&u->build_popup_count,
            .popup_y_offset=&u->build_popup_y_offset,.popup_width=&u->build_popup_width,
            .houses_frozen=houses_frozen_cell(scene)};
        const PharaohCityInputActionProviders providers={.sidebar=&u->sidebar_action,
            .build=&u->build_selection,
            .button_parameter=(uint32_t *)(void *)&h->button_parameter,
            .button_secondary_parameter=(uint32_t *)(void *)&h->button_secondary_parameter,
            .image_input=&u->city_image_input,.generic_input=&u->city_generic_input};
        if(pharaoh_city_input_action_bindings_bind(&u->input_actions,&providers)!=
            PHARAOH_CITY_INPUT_ACTION_READY)return 0;
    }
    if(h->graphics.redraw_requested!=0) {
        /* 0x004D71C0 draws no sidebar for the keypad 0x0E and the select
           lists 0x0F/0x48 (the list draws itself), nor for the trade windows
           0x24/0x4E: they stay over the frozen frame of the window that
           opened them, such as the empire editor. */
        const uint8_t w=u->current_window!=NULL?*u->current_window:WindowCity;
        if(w!=WindowNumericInput&&w!=WindowSelectList&&w!=WindowSelectListAlt&&
           w!=WindowEditorTradeAmounts&&w!=WindowEditorTradePrices)
            pharaoh_sidebar_draw_background(&u->sidebar,&u->sidebar_ops);
        h->graphics.redraw_requested=0; /* native004D71C0 state1 */
    }
    return 1;
}

static void draw_options_window(struct PharaohWindowsCityUi *u);
static void editor_dialog_focus(struct PharaohWindowsCityUi *u,int32_t count);
static int32_t editor_dialog_input(struct PharaohWindowsCityUi *u,int32_t mouse_x,int32_t mouse_y);
static void draw_editor_dialog(struct PharaohWindowsCityUi *u);
static void draw_editor_select_list(struct PharaohWindowsCityUi *u);
static void draw_editor_panel(struct PharaohWindowsCityUi *u);
static int32_t editor_panel_frame_input(struct PharaohWindowsCityUi *u);
static uint8_t editor_panel_back(struct PharaohWindowsCityUi *u,uint8_t window);
static void draw_overlay_menu(struct PharaohWindowsCityUi *u);

/* Diagnostic only: LOSTTOMB_DIAGNOSTIC_MENU_ROW="header,row[,frames]" runs
   that top-menu row once after the given number of input frames (30), as a
   click on it does (the dropdown input publishes the row's parameter in
   0x00D3B198 first), so the window it opens can be captured. */
static void diagnostic_menu_row(uint32_t *button_parameter)
{
    static int32_t loaded,header=-1,row=-1;
    static uint32_t wait=30;
    if(!loaded) {
        const char *const text=getenv("LOSTTOMB_DIAGNOSTIC_MENU_ROW");
        loaded=1;
        if(text!=NULL) {
            char *end=NULL;
            header=(int32_t)strtol(text,&end,0);
            if(end!=NULL&&*end==',') {
                row=(int32_t)strtol(end+1,&end,0);
                if(end!=NULL&&*end==',') wait=(uint32_t)strtoul(end+1,NULL,0);
            } else header=-1;
        }
    }
    if(header<0||header>3||row<0||row>=*game_header_data[header].count) return;
    if(wait>0) {--wait;return;}
    const PharaohMenuDropdownAction *const action=&game_header_data[header].actions[row];
    char line[96];
    (void)snprintf(line,sizeof(line),"LostTomb: diagnostic menu row %d,%d\n",
        (int)header,(int)row);
    pharaoh_windows_diagnostic_log(line);
    memcpy(button_parameter,(*game_header_data[header].items)[row].reserved_04+8,
        sizeof(*button_parameter));
    header=-1;
    if(action->invoke!=NULL) action->invoke(action->user_data);
}

/* Native 0x0051F790 over the live mission: the time-left or survival line,
   the -debug lines and the centred pause panel (text group 13 entry 2). */
static void draw_mission_status(struct PharaohWindowsCityUi *u)
{
    PharaohWindowsStartupHost *const h=u->host;
    const PharaohSavedSceneStorage *const saved=u->scene!=NULL?
        pharaoh_mission_scene_storage(u->scene):NULL;
    const PharaohScenarioMetadata *const scenario=saved!=NULL?
        (const PharaohScenarioMetadata *)(const void *)saved->view.metadata:NULL;
    const int32_t *const small_id=(const int32_t *)(const void *)&h->sprite_tags[634].image_index; /* F56F84 */
    const int32_t *const normal_id=(const int32_t *)(const void *)&h->sprite_tags[635].image_index; /* F56F8C */
    const PharaohWindowsCheatDebugCells debug=pharaoh_windows_cheats_debug_cells();
    u->mission_status=(PharaohCityMissionStatusContext){.text=&u->text,
        .small_font=font(u,*small_id),.normal_font=font(u,*normal_id),
        .small_font_id=small_id,.normal_font_id=normal_id,.graphics=&u->graphics,
        .panel=&u->info_outer,.view=u->view!=NULL?u->view->state:NULL,
        .players=saved!=NULL?saved->view.players:NULL,
        .current_player=saved!=NULL?saved->view.current_player:NULL,
        .origin_x=&h->graphics.ui_origin_x,.origin_y=&h->graphics.ui_origin_y,
        .royal_tomb_tool=u->royal_tomb_tool,.game_paused=u->game_paused,
        .kingdom_fixed=scenario!=NULL?&scenario->kingdom_fixed:NULL,
        .pixel_mode=u->images!=NULL?u->images->pixel_mode:NULL,
        .time_limit=scenario!=NULL?&scenario->survival_mode:NULL,
        .survival_limit=scenario!=NULL?&scenario->deadline_mode:NULL,
        .deadline_year=saved!=NULL?pharaoh_saved_scene_native_symbol(saved,
            PHARAOH_SCENE_NATIVE_DEADLINE_YEAR,4):NULL,
        .current_year=saved!=NULL?pharaoh_saved_scene_native_symbol(saved,
            PHARAOH_SCENE_NATIVE_CURRENT_YEAR,4):NULL,
        .current_month=saved!=NULL?pharaoh_saved_scene_native_symbol(saved,
            PHARAOH_SCENE_NATIVE_CURRENT_MONTH,4):NULL,
        .allow_all=u->scene!=NULL?pharaoh_mission_scene_cheat_allow_all(u->scene):NULL,
        .debug_stats=&u->mission_debug_stats,.debug_effect=debug.effect,
        .debug_argument=debug.argument,.debug_god=debug.god};
    const PharaohCityMissionStatusContext *const c=&u->mission_status;
    if(c->small_font==NULL||c->normal_font==NULL||c->view==NULL||c->players==NULL||
       c->current_player==NULL||c->royal_tomb_tool==NULL||c->game_paused==NULL||
       c->kingdom_fixed==NULL||c->pixel_mode==NULL||c->deadline_year==NULL||
       c->current_year==NULL||c->current_month==NULL||c->allow_all==NULL||
       c->panel->image_base==NULL) {
        if(u->mission_status_unbound_logged==0) {
            u->mission_status_unbound_logged=1;
            pharaoh_windows_diagnostic_log("LostTomb: mission status 0x0051F790 unbound\n");
        }
        return;
    }
    pharaoh_city_draw_mission_status(c);
}

void pharaoh_windows_city_ui_draw_foreground(PharaohWindowsStartupHost *h)
{
    struct PharaohWindowsCityUi *const u=h->city_ui;
    /* 0x004D75D0 windows 0x0F/0x48: the select list 0x00530D70 over the
       frozen frame. */
    if(u->current_window!=NULL&&u->editor_flag!=NULL&&*u->editor_flag!=0&&
       (*u->current_window==WindowSelectList||*u->current_window==WindowSelectListAlt)) {
        draw_editor_select_list(u);
        return;
    }
    /* 0x004D75D0 windows 0x0E, 0x16, 0x19, 0x1B, 0x1C, 0x25, 0x27, 0x46 and
       0x4B: the window's panel over the frozen city. */
    if(u->current_window!=NULL&&u->editor_flag!=NULL&&*u->editor_flag!=0&&
       pharaoh_windows_city_ui_owns_editor_window(*u->current_window)) {
        draw_editor_panel(u);
        return;
    }
    /* 0x004D75D0 window 1 with the editor flag: the minimap, then the editor
       sidebar lines 0x00533E70 (the -debug building panel is off). */
    if(u->current_window!=NULL&&*u->current_window==WindowCity&&
       u->editor_flag!=NULL&&*u->editor_flag!=0) {
        /* 0x00605A38 above 0: the dialog 0x004138D0 and its arrows 0x004256A0
           replace the city render 0x004DDDC0. */
        if(pharaoh_windows_editor_cells()->preview!=0) draw_editor_dialog(u);
        pharaoh_sidebar_draw_minimap(&u->content,0);
        sidebar_editor_status(u);
        u->ui_redraw=0;
        pharaoh_city_draw_topbar(&u->topbar,0);
        pharaoh_sidebar_draw_message_count(&u->content,1);
        return;
    }
    /* The game sidebar's buttons and caption are not part of the editor's
       sidebar (0x0051E990 draws the editor tool buttons instead). */
    if(u->editor_flag==NULL||*u->editor_flag==0) {
        pharaoh_sidebar_draw_buttons(&u->content);
        pharaoh_sidebar_draw_caption(&u->content,0,*u->content.sidebar_x+11);
    }
    pharaoh_sidebar_draw_minimap(&u->content,0);
    /* 0x004D75D0 draws 0x0051F790 after the minimap for the city (editor off)
       and the four unit command windows. */
    if(u->current_window!=NULL&&u->editor_flag!=NULL&&
       ((*u->current_window==WindowCity&&*u->editor_flag==0)||
        *u->current_window==WindowLegionCommand||*u->current_window==WindowFortLegionCommand||
        *u->current_window==WindowTransportCommand||*u->current_window==WindowWarshipCommand))
        draw_mission_status(u);
    u->ui_redraw=0; /* native004D75D0 finish, after the selected foreground children */
    if(u->current_window!=NULL&&*u->current_window==WindowCityBuildMenu) {
        const int32_t rows=pharaoh_city_build_popup_draw_foreground(&u->build_popup);
        static int32_t rows_reported=0;
        if(rows_reported==0||(rows>0&&rows_reported==1)) {
            char line[120];
            rows_reported=rows>0?2:1;
            (void)snprintf(line,sizeof(line),"LostTomb: build popup foreground drew %d rows\n",rows);
            pharaoh_windows_diagnostic_log(line);
        }
        /* Each skip reason is logged once, the first frame it appears. */
        const uint32_t fresh=u->build_skip_reasons&~u->build_logged_reasons;
        if(fresh!=0) {
            static const struct {uint32_t bit; const char *name;} reasons[]={
                {PHARAOH_POPUP_SKIP_FONT,"font"},{PHARAOH_POPUP_SKIP_CLIMATE,"climate 784CB0"},
                {PHARAOH_POPUP_SKIP_GOALS,"goal ids 784DE0"},{PHARAOH_POPUP_SKIP_SUPPLY,"supply/monuments (category 36)"},
                {PHARAOH_POPUP_SKIP_MODELS,"building models"},{PHARAOH_POPUP_SKIP_POSTFIX,"money postfix"},
                {PHARAOH_POPUP_SKIP_LABEL,"label renderer"},{PHARAOH_POPUP_SKIP_SHARED,"shared member"}};
            char line[400]="LostTomb: build popup skipped:";
            for(size_t i=0;i<sizeof(reasons)/sizeof(reasons[0]);++i)
                if((fresh&reasons[i].bit)!=0) {
                    const size_t used=strlen(line);
                    (void)snprintf(line+used,sizeof(line)-used," %s",reasons[i].name);
                }
            const size_t end=strlen(line);
            (void)snprintf(line+end,sizeof(line)-end,"\n");
            pharaoh_windows_diagnostic_log(line);
            u->build_logged_reasons|=fresh;
        }
    }
    if(u->current_window!=NULL&&*u->current_window==WindowCityOverlayMenu)
        draw_overlay_menu(u);
    if(u->current_window!=NULL) draw_options_window(u);
    /* The editor windows the dialog opens draw nothing here yet (their 0x004D75D0
       cases have C owners but no host binding); the frozen city stays. */
    /* Native 425430 for window 3; items and count are the active header's +8/+12. */
    const int32_t editor_header=u->menu_active_header>=u->editor_menu&&
        u->menu_active_header<u->editor_menu+4;
    if(u->current_window!=NULL&&*u->current_window==WindowCityTopMenu&&(editor_header||
       (u->menu_active_header>=u->game_menu&&u->menu_active_header<u->game_menu+4))) {
        const PharaohMenuDropdownHeaderData *const header=editor_header?
            &editor_header_data[u->menu_active_header-u->editor_menu]:
            &game_header_data[u->menu_active_header-u->game_menu];
        const PharaohMenuDropdownDrawContext dropdown={.menu=&u->menu_bar_state,
            .header_items=header->items,.header_count=header->count,
            .current_item=&u->menu_current_item,.menu_widths=u->layout.column_widths,
            .scratch_height=&u->menu_scratch_height,.scratch_width=&u->menu_scratch_width,
            .panel=&u->info_outer,.normal_font=&u->fonts[1],.highlight_font=&u->fonts[4],
            .drawing=u->text.drawing,.selection=u->text.selection};
        pharaoh_menu_dropdown_draw(&dropdown);
    }
    pharaoh_city_draw_topbar(&u->topbar,0);
    pharaoh_sidebar_draw_message_count(&u->content,1);
}

uint8_t pharaoh_windows_city_ui_sidebar_slide(PharaohWindowsStartupHost *h,
    PharaohCityRenderContext *city)
{
    struct PharaohWindowsCityUi *const u=h->city_ui;
    if(u==NULL||u->current_window==NULL||h->platform_combined_elapsed_ms==NULL)
        return 0;
    const PharaohCityPendingBackgroundContext background={.sidebar=&u->sidebar,
        .sidebar_operations=&u->sidebar_ops,.city=city,.popup=NULL,
        .current_window=u->current_window,.redraw=&h->graphics.redraw_requested,
        .modal_active=&u->modal_active,.modal_return_window=&u->modal_return_window};
    const PharaohCitySidebarSlideContext slide={
        .frame_duration=(const int32_t *)(const void *)h->platform_combined_elapsed_ms,
        .screen_width=&h->graphics.render_width,
        .step=(uint32_t *)(void *)&u->sidebar_slide_step,.collapsed=&u->collapsed,
        .offsets=sidebar_slide_offsets,.collapsed_x=u->content.collapsed_x,
        .expanded_x=u->content.sidebar_x,.game_image_base=u->sidebar.game_image_base,
        .current_window=u->current_window,.ui_redraw=&u->ui_redraw,
        .view=&u->sidebar_view,.city=city,.images=u->images,
        .button_draw=&u->button_draw,.content=&u->content,.graphics=&u->graphics,
        .buttons=&u->input_tables,.background=&background};
    return pharaoh_city_sidebar_slide(&slide);
}

void pharaoh_windows_city_ui_sidebar_slide_input(PharaohWindowsStartupHost *h,
    int32_t mouse_x,int32_t mouse_y,const PharaohCameraScrollInput *scroll_input,
    const PharaohCameraScrollContext *scroll)
{
    struct PharaohWindowsCityUi *const u=h->city_ui;
    if(u==NULL||u->current_window==NULL||h->game_input==NULL)return;
    const PharaohMouseUpdateState *const mouse=&h->game_input->mouse;
    const PharaohCityIngameFrame frame={&mouse_x,&mouse_y,
        &mouse->left_button_pressed,&mouse->left_button_down,
        &mouse->left_button_released,&mouse->right_button_pressed,
        &mouse->right_button_released};
    const PharaohCityIngameDispatchContext context={.frame=&frame,
        .current_window=u->current_window,.redraw=&h->graphics.redraw_requested,
        .ui_redraw=&u->ui_redraw,.keyboard_field=&u->keyboard_field,
        .image_focus=&u->city_tooltip.focused_id,.arrow_focus=&u->arrow_focus,
        .menu_focus=&u->menu_focus,.ui_mouse_x=&u->city_tooltip.hit_mouse_x,
        .ui_mouse_y=&u->city_tooltip.hit_mouse_y,.mouse_drag_state=&u->mouse_drag_state,
        .scroll_input=scroll_input,.scroll=scroll};
    pharaoh_city_sidebar_slide_input(&context);
}

static void append_gap(char *text,size_t size,const char *name,int32_t *count)
{
    const size_t used=strlen(text);
    (void)snprintf(text+used,size-used,"%s%s",*count>0?", ":"",name);
    ++*count;
}

/* Host owner of native 4D8310 for windows 1,3,6. Only members with a real
   owner in this host are filled. Any other member stays NULL and the
   dispatcher skips it (no invented owner); the missing names are logged once.
   Returns 1 only when the dispatcher handled the frame; 0 keeps the legacy
   navigation path. */
/* 0x0041AA20 for the ankh: window 4 waits a second, then opens the mission
   review 0x3B. */
static void small_timer_start(void *data,int32_t first,int32_t mode,int32_t duration)
{
    PharaohWindowsStartupHost *const h=data;
    pharaoh_windows_timed_window_start(&h->current_window_id,&h->graphics.redraw_requested,
        (uint32_t)first,(uint8_t)mode,duration);
}
/* 0x004D8310 window 1 with the editor flag, after the dispatcher's shared
   top-menu, tutorial and scroll steps: the tool tooltips, the minimap, the
   rotate buttons and the fifteen sidebar tool buttons 0x005C7760. With
   0x00605A38 above 0 the map dialog takes the focus first, then its text
   field 5, rows 0x005763D8 and arrows 0x005C8EB8 before the two sidebar
   buttons. Then the map arm 0x004D8A44. Returns 0 only when a right release
   reached no construction to cancel: the mission frame then opens the
   tile's information (0x004F7E50). */
static int32_t editor_city_input(struct PharaohWindowsCityUi *u,
    const PharaohCityIngameDispatchContext *c,PharaohWindowsSimulation *simulation,
    PharaohWindowsCityConstruction *construction)
{
    PharaohWindowsEditorCells *const e=pharaoh_windows_editor_cells();
    const PharaohCityInputImageTable *const tools=&c->buttons->editor_full;
    const PharaohCityIngameFrame *const f=c->frame;
    const int32_t x=*c->expanded_x;
    if(e->preview>0) editor_dialog_focus(u,EditorDialogFocusCount);
    else
        pharaoh_image_buttons_set_tooltip(x,30,tools->records,15,1,*f->mouse_x,*f->mouse_y,c->tooltip);
    {
        const PharaohMinimap *const minimap=c->minimap->minimap;
        PharaohMinimapClickContext click=*c->minimap;
        pharaoh_build_sidebar_hover_update(*f->mouse_x,*f->mouse_y,minimap->left,minimap->top,
            minimap->right,minimap->bottom,c->minimap_hover);
        click.mouse_x=f->mouse_x;click.mouse_y=f->mouse_y;click.hovered=c->minimap_hover;
        click.left_down=f->left_pressed;click.right_went_down=f->right_pressed;
        if(pharaoh_minimap_sidebar_click(&click)!=0) return 1;
    }
    if(pharaoh_city_rotate_button_input(c->rotate)!=0) return 1;
    int32_t count=15;
    if(e->preview!=0) {
        if(*f->right_pressed!=0) {e->preview=0;*c->redraw=1;return 1;}
        if(editor_dialog_input(u,*f->mouse_x,*f->mouse_y)!=0) return 1;
        count=2;
    }
    c->image_input->cursor_x=*f->mouse_x;c->image_input->cursor_y=*f->mouse_y;
    c->image_input->left_pressed=*f->left_pressed;c->image_input->right_pressed=*f->right_released;
    c->image_input->left_down=*f->left_down;
    if(pharaoh_image_buttons_handle_mouse(x,24,tools->records,count,*tools->trailing_trigger,
        c->image_input)!=0) {*c->ui_redraw=1;return 1;}
    if(e->preview==1) return 1;
    /* 0x004D8A44: the cursor tile, then the construction input; the drag of
       the terrain tools paints (0x00405D90 calls 0x00478440). */
    pharaoh_city_view_mouse_select(c->map);
    *c->construction_place_ok=0; /* 0x00605994 */
    if(c->selection==NULL||c->construction==NULL||c->drag==NULL||c->finish==NULL) return 1;
    if(*c->selection->selected_grid==0) return 1;
    if(*f->left_pressed!=0) {
        if(pharaoh_city_select_legion(c->selection)!=0||
           pharaoh_city_select_transport_live(c->selection)!=0||
           pharaoh_city_select_warship_live(c->selection)!=0) return 1;
        pharaoh_construction_begin(c->construction); /* 0x00405C20 */
        return 1;
    }
    if(*f->left_down!=0) {
        if(pharaoh_city_construction_drag(c->drag).disposition==
           PHARAOH_CITY_INPUT_EDITOR_PAINT_REQUIRED) {
            const PharaohWindowsEditorPaintInputs paint={.host=u->host,.scene=u->scene,
                .simulation=simulation,
                .terrain_refresh=pharaoh_windows_city_construction_editor_terrain(construction),
                .tool=c->construction->tool,.anchor_tile=c->drag->selected_cell};
            /* The drag's current cell: 0x006059DC/0x006059D4. */
            (void)pharaoh_windows_editor_paint(&paint,*c->construction->start_x,
                *c->construction->start_y);
        }
        return 1;
    }
    if(*f->left_released!=0) {
        (void)pharaoh_construction_finish(c->finish); /* 0x00405E90 */
        return 1;
    }
    if(*f->right_released==0) return 1;
    return pharaoh_construction_cancel_live(c->construction)!=0; /* 0x00405BA0 */
}

int32_t pharaoh_windows_city_ui_ingame_dispatch(PharaohWindowsStartupHost *h,
    int32_t mouse_x,int32_t mouse_y,const PharaohCameraScrollInput *scroll_input,
    const PharaohCameraScrollContext *scroll,const PharaohCityMapInputContext *map,
    int32_t *construction_place_ok,const PharaohWindowsSimulation *simulation,
    PharaohWindowsCityConstruction *construction)
{
    struct PharaohWindowsCityUi *const u=h->city_ui;
    if(u==NULL||u->current_window==NULL||u->editor_flag==NULL||h->game_input==NULL)
        return 0;
    const uint8_t window=*u->current_window;
    if(window!=WindowCity&&window!=WindowCityTopMenu&&window!=WindowCityBuildMenu) return 0;
    const PharaohMouseUpdateState *const mouse=&h->game_input->mouse;
    const PharaohCityIngameFrame frame={&mouse_x,&mouse_y,
        &mouse->left_button_pressed,&mouse->left_button_down,
        &mouse->left_button_released,&mouse->right_button_pressed,
        &mouse->right_button_released};
    u->menu_bar_state=(PharaohMenuBarState){.left_pressed=&mouse->left_button_pressed,
        .hovered_header=&u->menu_focus,.current_window=u->current_window,
        .flag_de0=&u->menu_flag_de0,.flag_de1=&u->menu_flag_de1,
        .redraw_requested=&h->graphics.redraw_requested,
        .return_window=&u->menu_return_window,.selected_header=&u->selected_menu,
        .hovered_item=&u->menu_hovered_item,.active_header=&u->menu_active_header,
        .refresh_mode=&u->redraw_mode};
    u->minimap_click=(PharaohMinimapClickContext){.minimap=&u->minimap,
        .view=&u->sidebar_view,.mouse_x=&mouse_x,.mouse_y=&mouse_y,
        .hovered=&u->navigation_hover,.sidebar_x=u->content.sidebar_x,
        .left_down=&mouse->left_button_pressed,.right_went_down=&mouse->right_button_pressed,
        .editor_active=(const uint32_t *)(const void *)u->editor_flag,
        .focus_x=&u->navigation_x,.focus_y=&u->navigation_y};
    /* Native 425F20 owners: the layout's six column cells (E945D0..), the
       current row 705720, the keep-open flag 70571C, and the selected header
       705730. The editor header set is chosen by the live editor flag. */
    if(u->layout.initialized==0) pharaoh_ui_layout_initialize(&u->layout_context);
    u->rotate_input=(PharaohCityRotateInputContext){.chrome=&u->chrome,
        .input=&u->city_image_input,.trailing_trigger=&u->input_program.compass_trailing,
        .tooltip=(uint32_t *)(void *)&u->city_tooltip.focused_id,
        .selected_mode=&u->rotate_selected_mode,.redraw=&u->ui_redraw};
    const int32_t editor_mode=*u->editor_flag==1;
    u->build_menu_input.mouse_x=&mouse_x;
    u->build_menu_input.mouse_y=&mouse_y;
    u->build_menu_input.left_pressed=&mouse->left_button_pressed;
    u->menu_focus_context=(PharaohMenuDropdownFocusContext){.cursor_x=&mouse->logical_x,
        .cursor_y=&mouse->logical_y,.selected_header=&u->selected_menu,
        .column_widths=u->layout.column_widths};
    pharaoh_windows_menu_state_bind_frame(&u->menu_state,u->current_window,&u->menu_keep_open);
    diagnostic_menu_row((uint32_t *)(void *)&h->button_parameter);
    u->menu_dropdown=(PharaohMenuDropdownInputContext){.menu=&u->menu_bar_state,
        .focus=&u->menu_focus_context,
        .header_storage=editor_mode?u->editor_menu:u->game_menu,
        .header_data=editor_mode?editor_header_data:game_header_data,
        .current_item=&u->menu_current_item,
        .button_parameter=(uint32_t *)(void *)&h->button_parameter,
        .keep_open=&u->menu_keep_open};
    /* Map construction owners (selection/begin/drag/finish) come from the
       construction host; set_type in the build popup uses the same cells. */
    pharaoh_windows_city_construction_bind_selection(construction,&u->build_selection);
    {
        const PharaohCityMessageQueueContext *const queue=
            pharaoh_windows_simulation_message_queue(simulation);
        PharaohWindowsCityMessages *const message_ui=
            pharaoh_windows_simulation_city_messages((PharaohWindowsSimulation *)simulation);
        const PharaohCityMessageScenarioReset *const message_state=u->scene!=NULL?
            pharaoh_mission_scene_messages(u->scene):NULL;
        const PharaohSavedSceneStorage *const saved=u->scene!=NULL?
            pharaoh_mission_scene_storage(u->scene):NULL;
        const PharaohSavedGameGeometry *const geometry=u->scene!=NULL?
            pharaoh_mission_scene_geometry(u->scene):NULL;
        PharaohMenuMessageRecord *const message_swap=u->scene!=NULL?
            pharaoh_mission_scene_message_swap(u->scene):NULL;
        const int32_t *const year=pharaoh_windows_simulation_current_year(simulation);
        const int complete=queue!=NULL&&message_ui!=NULL&&message_state!=NULL&&
            saved!=NULL&&geometry!=NULL&&year!=NULL&&message_state->messages!=NULL&&
            message_state->current_id!=NULL&&message_state->shown_index!=NULL&&
            message_state->messages_used!=NULL&&
            message_swap!=NULL&&queue->layouts!=NULL&&saved->destinations[24]!=NULL;
        pharaoh_windows_menu_state_bind_messages(&u->menu_state, queue);
        if(complete) {
            u->pending_clock=(PharaohGameTickGateOperations){NULL,pending_problem_clock};
            u->pending_messages=(PharaohCityPendingMessageContext){
                .messages=message_state->messages,.swap=message_swap,
                .selected_message=message_state->shown_index, /* E951E4 */
                .message_count=message_state->messages_used,
                .scroll_limit=message_state->scroll_position,
                .scroll_index=message_state->list_scroll,.layouts=queue->layouts,
                .formations=(const PharaohCityProblemFormation *)(const void *)saved->destinations[24],
                .grid_origin=&geometry->grid_start,.current_year=year,
                .problem_index=&message_ui->problem_index,
                .problem_count=&message_ui->special_present,
                .last_problem_clock=&message_ui->problem_last_clock,
                .button_parameter=(const uint32_t *)(const void *)&h->button_parameter,
                .clock=&u->pending_clock,.view=&u->sidebar_view,
                .focus_x=&u->navigation_x,.focus_y=&u->navigation_y,
                .current_window=u->current_window,.redraw=&h->graphics.redraw_requested};
        }
        const PharaohCityInputActionProviders providers={.sidebar=&u->sidebar_action,
            .build=&u->build_selection,.pending_messages=complete?&u->pending_messages:NULL,
            .message_help=complete?queue:NULL,
            .button_parameter=(uint32_t *)(void *)&h->button_parameter,
            .button_secondary_parameter=(uint32_t *)(void *)&h->button_secondary_parameter,
            .image_input=&u->city_image_input,.generic_input=&u->city_generic_input,
            .timer=&u->small_buttons,.editor_tools=&u->editor_tools,
            .editor_route=u->editor_route,
            .rotation=pharaoh_windows_simulation_city_rotation(
                (PharaohWindowsSimulation *)simulation),
            /* Sidebar undo button 0x00406010. */
            .undo=pharaoh_windows_simulation_undo_live((PharaohWindowsSimulation *)simulation)};
        u->editor_tools=(PharaohEditorCityToolsContext){
            .construction=u->build_selection.construction,.menu=u->build_menu,
            .button_parameter=(uint32_t *)(void *)&h->button_parameter,
            .preview_mode=(uint32_t *)(void *)&pharaoh_windows_editor_cells()->preview,
            .editor_category=&pharaoh_windows_editor_cells()->tool,
            .popup_sizes=build_popup_sizes,.popup_count=&u->build_popup_count,
            .popup_y_offset=&u->build_popup_y_offset,.popup_width=&u->build_popup_width,
            .routing=u->scene!=NULL?pharaoh_mission_scene_routing(u->scene):NULL};
        u->small_buttons.custom_scenario=(int32_t)h->settings.is_custom_scenario;
        u->small_buttons.start_timer=small_timer_start;u->small_buttons.user_data=h;
        if(pharaoh_city_input_action_bindings_bind(&u->input_actions,&providers)!=
            PHARAOH_CITY_INPUT_ACTION_READY)return 0;
    }
    PharaohCityIngameDispatchContext context={.frame=&frame,
        .current_window=u->current_window,.redraw=&h->graphics.redraw_requested,
        .ui_redraw=&u->ui_redraw,.keyboard_field=&u->keyboard_field,
        .image_focus=&u->city_tooltip.focused_id,.arrow_focus=&u->arrow_focus,
        .menu_focus=&u->menu_focus,.ui_mouse_x=&u->city_tooltip.hit_mouse_x,
        .ui_mouse_y=&u->city_tooltip.hit_mouse_y,.mouse_drag_state=&u->mouse_drag_state,
        .city_transient=&u->city_transient,.editor_active=u->editor_flag,
        .sidebar_collapsed=&u->collapsed,.expanded_x=u->content.sidebar_x,
        .collapsed_x=u->content.collapsed_x,.game_headers=u->game_menu,
        .editor_headers=u->editor_menu,.minimap=&u->minimap_click,
        .minimap_hover=&u->navigation_hover,.top_info_focus=&u->top_info_focus,
        .menu_bar=&u->menu_bar_state,.dropdown=&u->menu_dropdown,.tooltip=&u->city_tooltip,
        .rotate=&u->rotate_input,
        .top_info_left_edges=u->top_info_edges,
        .editor_map_preview=&pharaoh_windows_editor_cells()->preview,
        .map=map,.construction_place_ok=(uint32_t *)(void *)construction_place_ok,
        .build_menu=&u->build_menu_input,
        .image_input=&u->city_image_input,.generic_input=&u->city_generic_input,
        .buttons=&u->input_tables,.scroll_input=scroll_input,.scroll=scroll,
        .tutorial=pharaoh_windows_simulation_tutorial_messages(simulation),
        /* Simulation-owned city message queue (windows_simulation.c accessor). */
        .messages=pharaoh_windows_simulation_message_queue(simulation)};
    (void)pharaoh_windows_city_construction_bind_dispatch(construction,&context);
    const PharaohCityIngameDispatchContext *const c=&context;
    pharaoh_windows_city_construction_report(construction);
    char gap[1024]="";
    int32_t missing=0;
#define NOTE_GAP(member) do{if(c->member==NULL)append_gap(gap,sizeof(gap),#member,&missing);}while(0)
    NOTE_GAP(tutorial);
    NOTE_GAP(messages);
    NOTE_GAP(selection); NOTE_GAP(construction); NOTE_GAP(drag); NOTE_GAP(finish);
#undef NOTE_GAP
    /* The dispatcher is NULL-safe per member: unowned members are skipped
       (map input falls back to the legacy path). Log the gap once. */
    if(missing!=0) {
        static int32_t reported=0;
        if(reported==0) {
            char line[1200];
            reported=1;
            (void)snprintf(line,sizeof(line),
                "LostTomb: city ingame dispatch runs; skipped unowned members: %s\n",gap);
            pharaoh_windows_diagnostic_log(line);
        }
    }
    static int32_t click_reported=0;
    const int32_t press=mouse->left_button_pressed!=0&&click_reported<3;
    if(press) {
        char line[400];
        ++click_reported;
        (void)snprintf(line,sizeof(line),
            "LostTomb: menu probe before dispatch mouse %d,%d logical %d,%d window %u selected %u focus %d keep %u hovered %u\n",
            mouse_x,mouse_y,(int)mouse->logical_x,(int)mouse->logical_y,(unsigned)window,u->selected_menu,u->menu_focus,
            u->menu_keep_open,u->menu_hovered_item);
        pharaoh_windows_diagnostic_log(line);
        (void)snprintf(line,sizeof(line),
            "LostTomb: menu probe mouse scale %d,%d viewport %d,%d,%d,%d\n",
            (int)mouse->cursor_scale_x,(int)mouse->cursor_scale_y,
            (int)mouse->viewport_left,(int)mouse->viewport_top,
            (int)mouse->viewport_right,(int)mouse->viewport_bottom);
        pharaoh_windows_diagnostic_log(line);
        for(int32_t i=0;i<4;++i) {
            (void)snprintf(line,sizeof(line),
                "LostTomb: menu header %d game left %d right %d top %d\n",i,
                u->game_menu[i].left,u->game_menu[i].right,u->game_menu[i].top);
            pharaoh_windows_diagnostic_log(line);
        }
        for(int32_t i=0;i<16;i+=5) {
            const PharaohImageButtonRecord *b=&u->input_program.expanded_build[i];
            (void)snprintf(line,sizeof(line),
                "LostTomb: build button %d x %d y %d w %d h %d enabled %u\n",i,
                b->x,b->y,b->width,b->height,(unsigned)b->enabled);
            pharaoh_windows_diagnostic_log(line);
        }
        (void)snprintf(line,sizeof(line),
            "LostTomb: sidebar expanded_x %d collapsed flag %d\n",
            (int)*u->content.sidebar_x,(int)u->collapsed);
        pharaoh_windows_diagnostic_log(line);
    }
    /* The host keeps a second copy of the native window byte E38DDA: the
       message dialog 0x004C5BF0 (top-info help 0x004072C0, tutorial messages
       0x00417AE0) writes that copy, so publish the byte before dispatch and
       take back a window the copy changed to. */
    const uint8_t window_before=*u->current_window;
    h->current_window_id=window_before;
    const PharaohCityIngameResult result=pharaoh_city_ingame_dispatch(c);
    int32_t editor_handled=0;
    if(result.disposition==PHARAOH_CITY_INPUT_EDITOR_DISPATCH_REQUIRED)
        editor_handled=editor_city_input(u,c,(PharaohWindowsSimulation *)simulation,construction);
    if(h->current_window_id!=window_before)
        *u->current_window=(uint8_t)h->current_window_id;
    if(window_before!=4&&h->current_window_id==4&&c->messages!=NULL) {
        /* 0x00418390 clears 0x00D3B130/0x00D3B138 (message dialog cells) and the
           tooltip 0x00D3A6E4; 0x00D3B128 has no host owner yet. */
        *c->messages->dialog->dialog_state_b130=0;*c->messages->dialog->dialog_state_b138=0;
        *c->messages->tooltip_id=0;
    }
    if(window==WindowCityBuildMenu) {
        /* The popup stores the chosen item in the button parameter (native D3B198). */
        static int32_t last_item=0;
        if(h->button_parameter!=last_item) {
            char line[120];
            last_item=h->button_parameter;
            (void)snprintf(line,sizeof(line),
                "LostTomb: build popup selected item %d category %d\n",
                (int)h->button_parameter,(int)u->build_menu->selected_category[0]);
            pharaoh_windows_diagnostic_log(line);
        }
    }
    if(press) {
        char line[400];
        (void)snprintf(line,sizeof(line),
            "LostTomb: menu probe after dispatch disposition %d window %u selected %u focus %d keep %u hovered %u flag %u\n",
            (int)result.disposition,(unsigned)*u->current_window,u->selected_menu,
            u->menu_focus,u->menu_keep_open,u->menu_hovered_item,u->redraw_mode);
        pharaoh_windows_diagnostic_log(line);
        (void)snprintf(line,sizeof(line),
            "LostTomb: build button 0 after pressed %u activation %u animation %u ui_redraw %u build popup window %u count %d y %d width %d\n",
            (unsigned)u->input_program.expanded_build[0].pressed,
            (unsigned)u->input_program.expanded_build[0].activation_ticks,
            (unsigned)u->input_program.expanded_build[0].animation,(unsigned)u->ui_redraw,
            (unsigned)*u->current_window,u->build_popup_count,
            u->build_popup_y_offset,u->build_popup_width);
        pharaoh_windows_diagnostic_log(line);
    }
    /* The editor arm owns the map input of window 1 (0x004D8A44); only its
       uncancelled right release leaves the terrain information to the frame. */
    return result.disposition==PHARAOH_CITY_INPUT_HANDLED||editor_handled!=0;
}

int32_t pharaoh_windows_city_ui_open_empty_terrain(PharaohWindowsStartupHost *h,
    PharaohMissionScene *scene,PharaohWindowsSimulation *simulation,
    PharaohWindowsCityConstruction *construction,const int32_t *tile_x,const int32_t *tile_y)
{
    struct PharaohWindowsCityUi *const u=h->city_ui;
    if(!u||!h->game_input)return -1;
    u->info_initialize.cursor_tile_x=tile_x;u->info_initialize.cursor_tile_y=tile_y;
    u->info_walker_sound=pharaoh_windows_simulation_walker_sound(simulation);
    u->info_initialize.display_height=&h->graphics.screen_height; /*actualE38DAC, distinct from E38D98*/
    u->info_initialize.mouse_y=&h->game_input->mouse.logical_y;
    u->info_initialize.panel_position_mode=&u->collapsed;
    PharaohBuildingInfoInitProviders p={.initializer=&u->info_initialize};
    pharaoh_mission_scene_bind_info_init_resources(scene,&p);
    pharaoh_building_info_init_bindings_bind(&u->info_init_bindings,&p);
    PharaohMapSurfaceContext *const surface=pharaoh_mission_scene_surface(scene);
    const PharaohBuildingInfoEmptyTerrainInitDomain d={surface->map,surface->geometry};
    PharaohBuildingInfoInitResult r=pharaoh_building_info_init_bindings_initialize_empty_terrain(&u->info_init_bindings,&d);
    if(r.support==PHARAOH_INFO_INIT_OUTSIDE_EMPTY_TERRAIN_DOMAIN) {
        /* 0x004F7E50 on a building or a tile with walkers: the whole
           initializer with every world owner it reaches. */
        if(u->info_world==NULL) u->info_world=pharaoh_windows_building_info_world_create();
        if(!pharaoh_windows_building_info_world_bind(u->info_world,h,scene,simulation,
            construction,&u->info,&p)) {
            pharaoh_windows_diagnostic_log("LostTomb: building information world owners unbound\n");
            return -1;
        }
        pharaoh_building_info_init_bindings_bind(&u->info_init_bindings,&p);
        r=pharaoh_building_info_init_bindings_initialize(&u->info_init_bindings);
    }
    if(r.support!=PHARAOH_INFO_INIT_READY) {
        char line[200];
        (void)snprintf(line,sizeof(line),"LostTomb: building information open %d at 0x%08X: %s\n",
            (int)r.support,(unsigned)r.native_entry,r.field!=NULL?r.field:"");
        pharaoh_windows_diagnostic_log(line);
        return -1;
    }
    return r.opened;
}

int32_t pharaoh_windows_city_ui_empty_info_input(PharaohWindowsStartupHost *h)
{
    struct PharaohWindowsCityUi *const u=h->city_ui;
    if(!u||!h->game_input||u->info.operations==NULL)return 0;
    if(u->info.operations->advisor_input==NULL||u->info.operations->storage_scrollbar==NULL) return 0;
    const PharaohMouseUpdateState *const m=&h->game_input->mouse;
    PharaohGenericButtonInputState *const g=&u->info_generic_input;
    g->cursor_x=m->logical_x;g->cursor_y=m->logical_y;
    g->left_down=m->left_button_down;g->left_pressed=m->left_button_pressed;g->left_released=m->left_button_released;
    g->right_down=m->right_button_down;g->right_pressed=m->right_button_pressed;g->right_released=m->right_button_released;
    PharaohImageButtonInputState *const i=&u->info_image_input;
    i->cursor_x=m->logical_x;i->cursor_y=m->logical_y;i->left_pressed=m->left_button_pressed;
    i->right_pressed=m->right_button_pressed;i->left_down=m->left_button_down;
    PharaohSquareButtonInputState *const s=&u->info_square_input;
    s->cursor_x=m->logical_x;s->cursor_y=m->logical_y;s->current_window_id=*u->info.current_window;
    s->left_went_down=m->left_button_pressed;s->left_clicked=0; /* E38E02 double-click latch: no CS_DBLCLKS */s->left_down=m->left_button_down;
    i->redraw_requested=0;
    u->info_image_focus.focused_id=u->info_focus_building;
    u->info_button_layout.window_key=*u->info.current_window;
    pharaoh_building_info_live_handle_input(&u->info);
    if(i->redraw_requested)*u->info.redraw_requested=1;
    u->info_focus_building=u->info_image_focus.focused_id;
    if(u->info_actions.last_result.support!=PHARAOH_INFO_ACTION_READY) {
        OutputDebugStringA("LostTomb: information action has an unbound real provider\n");
        return 0;
    }
    return 1;
}

/* 0x00515C60: the advisor buttons' tooltips and clicks. Each single-record
   list of 0x005F78F0 is followed by its trailing trigger. */
static const PharaohBuildingInfoLiveImageRow *info_advisor_rows;
static const int16_t *info_advisor_trigger(const PharaohImageButtonRecord *button)
{
    for(int32_t i=0;i<15;++i)
        if(info_advisor_rows[i].buttons==button) return &info_advisor_rows[i].trailing_trigger;
    return NULL;
}
static struct PharaohWindowsCityUi *info_owner(void *data)
{
    return (struct PharaohWindowsCityUi *)(void *)((uint8_t *)data-
        offsetof(struct PharaohWindowsCityUi,info_draw_bindings));
}
static void info_advisor_input(void *data)
{
    struct PharaohWindowsCityUi *const u=info_owner(data);
    const PharaohBuildingInfoLiveState *const w=u->info.window;
    PharaohImageButtonRecord *buttons[15];
    for(int32_t i=0;i<15;++i) buttons[i]=u->info.tutorial_buttons[i].buttons;
    info_advisor_rows=u->info.tutorial_buttons;
    const PharaohSidebarTooltipsLive c={.rows=&w->height_blocks,.x=&w->x,.y=&w->y,
        .available=(const int32_t *)(const void *)w->advisor_buttons,
        .enabled=u->info.tutorial_flags,.buttons=buttons,.trailing_trigger=info_advisor_trigger,
        .active=&u->ui_redraw,.hover=&u->info_advisor_hover,
        .cursor_x=&u->info_image_input.cursor_x,.cursor_y=&u->info_image_input.cursor_y,
        .hit=&u->info_image_focus,.input=&u->info_image_input};
    pharaoh_sidebar_tooltips_live(&c);
}
/* 0x0040D1B0: the storage yard orders' scroll bar. */
static int32_t info_storage_scrollbar(void *data)
{
    struct PharaohWindowsCityUi *const u=info_owner(data);
    return pharaoh_info_storage_scrollbar(&u->info,u->info_generic_input.left_down,
        u->info_generic_input.cursor_x,u->info_generic_input.cursor_y);
}

/* 0x00504630: the tax arrows' focus and input; 0x0040A260 is their action. */
static void info_palace_foreground(void *data)
{
    struct PharaohWindowsCityUi *const u=info_owner(data);
    const int32_t x=u->info.window->x+226,y=u->info.window->y-37;
    pharaoh_windows_city_ui_square_focus(u->host,x,y,u->info_tax_arrows,2,10);
    (void)pharaoh_windows_city_ui_square_input(u->host,x,y,u->info_tax_arrows,2,
        pharaoh_windows_advisors_change_tax,u->menu_state.open_advisor_user);
}

/* 0x00406720 on the right click that leaves the legion panel. */
static void info_legion_order(void *data)
{
    const struct PharaohWindowsCityUi *const u=info_owner(data);
    if(u->info_orders.formations!=NULL) pharaoh_unit_legion_order_button(&u->info_units);
}

/* 0x00516020: the border of the festival button while none is planned. */
static void info_festival_border(void *data)
{
    struct PharaohWindowsCityUi *const u=info_owner(data);
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(u->scene);
    const PharaohAdditionalBorderBindings c={
        .players=(const uint8_t *)(const void *)saved->view.players,
        .current_player=saved->view.current_player,.flag=u->info.focus_primary,
        .x_a=&u->info.window->x,.y_a=&u->info.window->y,.border=&u->info_layout};
    pharaoh_info_draw_primary_border(&c);
}

/* 0x004D75D0 case 9: the background 0x004F8E60, the foreground 0x004F94A0
   and the window buttons. */
int32_t pharaoh_windows_city_ui_draw_empty_info(PharaohWindowsStartupHost *h,
    PharaohCityRenderContext *city)
{
    struct PharaohWindowsCityUi *const u=h->city_ui;
    if(!u||u->info.window==NULL)return 0;
    const PharaohBuildingInfoDrawProviders p={.ui=&u->info,.storage=&u->info_drawing,
        .content=&u->info_content,.walkers=&u->info_walkers,.terrain=&u->info_terrain,
        .house=pharaoh_windows_building_info_world_house(u->info_world,h,u->scene,&u->info_walkers),
        .units=&u->info_unit_panel,
        .square_buttons=&u->info_square_drawing,.image_buttons=&u->button_draw,.city=city,
        .sample_sound=&u->sidebar_sound_device,
        .monuments=pharaoh_windows_building_info_world_monuments(u->info_world,u->scene,
            &u->info_drawing,&u->services,&u->industry),
        .industry=&u->industry,.services=&u->services};
    u->info_previews.render=city; /* the city pass the selected-walker previews reuse */
    pharaoh_building_info_draw_bindings_initialize(&u->info_draw_bindings,&p);
    u->info_draw_bindings.operations.advisor_input=info_advisor_input;
    u->info_draw_bindings.operations.storage_scrollbar=info_storage_scrollbar;
    u->info_draw_bindings.operations.festival_input=info_festival_border;
    u->info_draw_bindings.operations.palace_foreground=info_palace_foreground;
    u->info_draw_bindings.operations.legion_order=info_legion_order;
    const PharaohBuildingInfoDrawResult background=
        pharaoh_building_info_draw_bindings_background(&u->info_draw_bindings);
    const PharaohBuildingInfoDrawResult foreground=background.support!=PHARAOH_INFO_DRAW_READY?
        background:pharaoh_building_info_draw_bindings_foreground(&u->info_draw_bindings);
    if(foreground.support!=PHARAOH_INFO_DRAW_READY) {
        char line[160];
        (void)snprintf(line,sizeof(line),
            "LostTomb: building information draw %d (mode %d type %d)\n",(int)foreground.support,
            (int)u->info_state.mode,(int)u->info.buildings[u->info_state.building_id].building_type);
        pharaoh_windows_diagnostic_log(line);
        return 0;
    }
    const PharaohBuildingInfoLiveState *const w=u->info.window;
    /* The host redraws the panel after the input drew this border. */
    if(w->mode==BuildingInfoModeBuilding&&
       u->info.buildings[w->building_id].building_type==BuildingFestivalSquare)
        info_festival_border(&u->info_draw_bindings);
    if(u->info.help_close.buttons==NULL) return 1;
    if(w->orders_shown==0) {
        image_buttons(u,w->x,w->y+w->height_blocks*16-40,u->info.help_close.buttons,2);
        if(w->mode==2) /* 0x00515BF0 */ {
            PharaohImageButtonRecord *buttons[15];
            for(int32_t i=0;i<15;++i) buttons[i]=u->info.tutorial_buttons[i].buttons;
            pharaoh_building_info_draw_advisor_buttons(w->x,w->y,w->height_blocks,
                (const int32_t *)(const void *)w->advisor_buttons,u->info.tutorial_flags+40,
                buttons,&u->button_draw);
            u->info_advisor_hover=0; /* 0x00E38DC8 */
        }
        return 1;
    }
    /* With the orders shown the buttons follow the order rows. */
    const int32_t type=u->info.buildings[w->building_id].building_type;
    int32_t rows=*u->info.food_count;
    if(type==72||type==193) {
        const PharaohStorageVisibleContext visible={.buildings=u->info.buildings,
            .selected_building=&w->building_id,.display_mode=u->info.display_mode,
            .resource_count=u->info.resource_count,
            .resources=(const uint32_t *)(const void *)u->info.resources,
            .other_count=u->info.food_count};
        rows=pharaoh_storage_visible_resource_count(&visible); /* 0x005027B0 */
    } else if(type==70||type==190) {
        rows=0;
        for(int32_t i=0;i<36;++i)
            if(pharaoh_native_type_is_supported_005013a0((uint32_t)u->info.resources[i]))++rows;
    }
    image_buttons(u,w->x,rows==0?432:
        (pharaoh_int32_divide_round_up(rows*4,3)+7)*16-8,u->info.help_close.buttons,2);
    return 1;
}

int32_t pharaoh_windows_city_ui_sidebar(PharaohWindowsStartupHost *h,
    const PharaohSidebarBackgroundState **state,
    const PharaohSidebarBackgroundOperations **operations)
{
    struct PharaohWindowsCityUi *const u=h->city_ui;
    if(u==NULL||u->sidebar.screen_width==NULL) return 0;
    *state=&u->sidebar;*operations=&u->sidebar_ops;
    return 1;
}

void pharaoh_windows_city_ui_release(PharaohWindowsStartupHost *h)
{
    struct PharaohWindowsCityUi *const u=h->city_ui;
    if(u==NULL) return;
    for(int32_t i=0;i<120;++i) for(int32_t list=0;list<3;++list) {
        PharaohUiLayoutNode *node=u->layout.entries[i].lists[list];
        while(node!=NULL) {
            PharaohUiLayoutNode *const next=node->next;
            u->io.release(u->io.user_data,node);
            node=next;
        }
    }
    pharaoh_windows_building_info_world_destroy(u->info_world);
    free(u);h->city_ui=NULL;
}

int32_t pharaoh_windows_city_ui_minimap_input(PharaohWindowsStartupHost *h,
    int32_t mouse_x,int32_t mouse_y,uint8_t left_down,uint8_t right_went_down)
{
    struct PharaohWindowsCityUi *u=h->city_ui;
    if(u==NULL||u->collapsed!=0)return 0; /* F53F78 */
    pharaoh_build_sidebar_hover_update(mouse_x,mouse_y,u->minimap.left,u->minimap.top,
        u->minimap.right,u->minimap.bottom,&u->navigation_hover);
    PharaohCityViewContext view=*u->view;
    const PharaohMinimapClickContext click={&u->minimap,&view,&mouse_x,&mouse_y,
        &u->navigation_hover,u->content.sidebar_x,&left_down,&right_went_down,
        (const uint32_t *)(const void *)u->minimap.editor_active,&u->navigation_x,&u->navigation_y};
    return pharaoh_minimap_sidebar_click(&click)!=0;
}

int32_t pharaoh_windows_city_ui_navigation(PharaohWindowsStartupHost *h,
    int32_t mouse_x,int32_t mouse_y,uint8_t left_down,uint8_t right_went_down)
{
    struct PharaohWindowsCityUi *u=h->city_ui;
    if(u==NULL)return 0;
    if(pharaoh_windows_city_ui_minimap_input(h,mouse_x,mouse_y,left_down,right_went_down))return 1;
    PharaohImageButtonInputState *const input=&u->city_image_input;
    const PharaohMouseUpdateState *const mouse=&h->game_input->mouse;
    input->cursor_x=mouse_x;input->cursor_y=mouse_y;
    input->left_pressed=mouse->left_button_pressed;
    input->right_pressed=mouse->right_button_released;
    input->left_down=mouse->left_button_down;input->redraw_requested=0;
    const PharaohCityInputImageTable *const table=u->collapsed==0?
        &u->input_tables.expanded_extra:&u->input_tables.collapsed_expand;
    const int32_t x=u->collapsed==0?*u->content.sidebar_x:*u->content.collapsed_x;
    const int32_t y=u->collapsed==0?30:24;
    /* Only the complete409D10 row is activated here. The adjacent overlay
       row keeps its exact data but remains outside this partial host route. */
    const int32_t handled=pharaoh_image_buttons_handle_mouse(x,y,table->records,
        1,*table->trailing_trigger,input);
    if(input->redraw_requested!=0)u->ui_redraw=1;
    return handled;
}

/* Shared window draw leaves (0x00536820, 0x004D6250/62F0/6860, 0x004D63D0/65B0,
   0x0053E590, 0x004CD9D0/D510/D680, 0x004D6380, 0x00425730) over the city UI's
   live text, layout, panel and image-button owners. */
static void window_panel(void *p,int32_t x,int32_t y,int32_t w,int32_t h)
{pharaoh_panel_frame_draw_native(&((struct PharaohWindowsCityUi *)p)->info_outer,x,y,w,h);}
static void window_centered(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t id,uint16_t color,int32_t ox,int32_t oy)
{centered(p,group,entry,x,y,width,id,color,ox,oy);}
static void window_text(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t id,uint16_t color,int32_t ox,int32_t oy)
{
    struct PharaohWindowsCityUi *u=p;
    pharaoh_ui_text_draw_language(&u->text,font(u,id),group,entry,x,y,id,color,ox,oy);
}
static void window_number(void *p,int32_t value,char prefix,const char *suffix,
    int32_t x,int32_t y,int32_t id,uint16_t color,int32_t ox,int32_t oy)
{
    struct PharaohWindowsCityUi *u=p;
    pharaoh_ui_text_draw_number(&u->text,font(u,id),value,prefix,suffix,x,y,id,color,ox,oy);
}
static void window_border(void *p,int32_t style,int32_t x,int32_t y,int32_t w,int32_t h,
    int32_t flags,int32_t ox,int32_t oy)
{pharaoh_info_layout_draw_border(&((struct PharaohWindowsCityUi *)p)->info_layout,style,x,y,w,h,flags,ox,oy);}
static void window_inner(void *p,int32_t x,int32_t y,int32_t w,int32_t h,int32_t ox,int32_t oy)
{pharaoh_info_layout_draw_inner_panel(&((struct PharaohWindowsCityUi *)p)->info_layout,x,y,w,h,ox,oy);}
static void window_fill(void *p,int32_t x,int32_t y,int32_t w,int32_t h,uint16_t color)
{fill(p,x,y,w,h,color);}
static void window_line(void *p,int32_t x,int32_t y,int32_t x1,int32_t y1,uint16_t color)
{line(p,x,y,x1,y1,color);}
static void window_rect(void *p,int32_t x,int32_t y,int32_t w,int32_t h,int32_t color)
{view_rect(p,x,y,w,h,(uint32_t)color);}
/* 0x004CF090 over the drawing target. The native DWORD E3914C is the display
   format 0x565/0x555 chosen at startup from the surface context. */
static void window_grey_rect(void *p,int32_t x,int32_t y,int32_t w,int32_t h,int32_t mode)
{
    struct PharaohWindowsCityUi *u=p;
    const uint32_t format=u->host->graphics.surface_context.pixel_format==1?0x565u:0x555u;
    const PharaohUnitPanelLiveContext c={.pixels=target(u),.pixel_format=&format,
        .pixel_read_scratch=&u->pixel_read_scratch};
    pharaoh_unit_panel_grey_rect(&c,x,y,w,h,(uint32_t)mode);
}
static void window_centered_rect(void *p,int32_t group,int32_t entry,const int16_t *rect,
    int32_t id,uint16_t color,int32_t px,int32_t py,int32_t ox,int32_t oy)
{
    struct PharaohWindowsCityUi *u=p;
    pharaoh_ui_text_draw_centered_in_rect(&u->text,font(u,id),group,entry,rect,id,color,px,py,ox,oy);
}

/* Native 0x004D6200: 0x004D62F0 at rect left/top + E38DA8/E38DA4 + (dx, dy). */
static void window_text_rect(void *p,int32_t group,int32_t index,const int16_t *rect,
    int32_t id,int32_t color,int32_t dx,int32_t dy,int32_t ox,int32_t oy)
{
    struct PharaohWindowsCityUi *u=p;
    const PharaohWindowsStartupHost *const h=u->host;
    window_text(p,group,index,rect[0]+h->graphics.ui_origin_x+dx,
        rect[1]+h->graphics.ui_origin_y+dy,id,(uint16_t)color,ox,oy);
}
/* Native 0x004CD1A0: 0x00536C30(style, left + E38DA8 + dx, top + E38DA4 + dy,
   right - left, bottom - top, selected). */
static void window_border_rect(void *p,int32_t style,const int16_t *rect,int32_t selected,
    int32_t dx,int32_t dy)
{
    struct PharaohWindowsCityUi *u=p;
    const PharaohWindowsStartupHost *const h=u->host;
    pharaoh_button_border_draw(&u->highlight_drawing.border,style,
        rect[0]+h->graphics.ui_origin_x+dx,rect[1]+h->graphics.ui_origin_y+dy,
        (int32_t)rect[2]-rect[0],(int32_t)rect[3]-rect[1],(uint32_t)selected);
}
/* Native 0x004CC770: the font id argument is stored in E20784 before drawing. */
static void window_string(void *p,const uint8_t *text,int32_t x,int32_t y,int32_t id,
    uint16_t color)
{
    struct PharaohWindowsCityUi *u=p;
    const PharaohBitmapFont *const f=font(u,id);
    if(f==NULL||text==NULL) return;
    pharaoh_bitmap_text_draw_native(f,u->text.drawing,text,x,y,id,color);
}
/* Native 0x004D6480 over the build popup's layout context (the same native
   layout, highlight and label strip globals). */
static void window_label(void *p,int32_t id,int32_t x,int32_t y,int32_t width_blocks,
    int32_t force,int32_t type,int32_t ox,int32_t oy)
{
    struct PharaohWindowsCityUi *u=p;
    if(u->build_popup.text==NULL||u->build_popup.labels==NULL) return;
    pharaoh_city_label_draw_animated_ui(&u->build_popup,id,x,y,width_blocks,force,type,ox,oy);
}

static void options_square_buttons(void *p,int32_t x,int32_t y,
    PharaohSquareButtonRecord *buttons,int32_t count)
{ struct PharaohWindowsCityUi *u=p; pharaoh_info_square_buttons_draw(&u->info_square_drawing,x,y,buttons,count); }
static void options_reset_clip(void *p) {(void)p;}

static void draw_options_window(struct PharaohWindowsCityUi *u)
{
    const PharaohOptionsWindowOperations o={
        .user_data=u,.panel=window_panel,.label=window_label,.centered=window_centered,
        .text=window_text,.number=window_number,.square_buttons=options_square_buttons,
        .reset_clip=options_reset_clip};
    switch(*u->current_window) {
    case WindowDisplayOptions: pharaoh_display_options_draw(&u->options,&o); break;
    case WindowGameOptions: pharaoh_game_options_draw(&u->options,&o); break;
    case WindowDifficultyOptions: pharaoh_difficulty_options_draw(&u->options,&o); break;
    case WindowSoundOptions:
        pharaoh_sound_options_draw(&u->options,&o);
        /* 0x00531EF0 draws no arrows; the native foreground case runs
           0x004256A0 over 0x005C8DF8 at the input's own origin. */
        options_square_buttons(u,*u->options.origin_x+208,
            *u->options.origin_y+60,u->options_sound_arrows,8);
        break;
    case WindowSpeedOptions:
        pharaoh_speed_options_draw(&u->options,&o);
        options_square_buttons(u,*u->options.origin_x+128,
            *u->options.origin_y+40,u->options_speed_arrows,4);
        break;
    default: break;
    }
}

/* Members without a host owner here stay NULL: display clear 4CF1C0, clip reset 5370D0 and text cursor reset 4CC540. */
int32_t pharaoh_windows_city_ui_bind_window_draw(PharaohWindowsStartupHost *h,
    PharaohWindowDrawOperations *o)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||u->images==NULL||o==NULL) return 0;
    *o=(PharaohWindowDrawOperations){.user_data=u,.panel=window_panel,
        .label=window_label,
        .centered=window_centered,.text=window_text,.number=window_number,
        .border=window_border,.inner_panel=window_inner,.sprite=sprite,
        .fill_rect=window_fill,.line=window_line,.rect=window_rect,.grey_rect=window_grey_rect,
        .text_rect=window_text_rect,.centered_rect=window_centered_rect,
        .border_rect=window_border_rect,.image_buttons=image_buttons,
        .string=window_string};
    return 1;
}

/* Children of 0x004E2720. */
static void warning_clear(void *data) /* 0x004E2AB0 */
{
    struct PharaohWindowsCityUi *const u=data;
    pharaoh_city_warning_clear_all(&u->warning_clear);
}
static uint8_t warning_hint(void *data) /* 0x004E2530 */
{
    const struct PharaohWindowsCityUi *const u=data;
    return pharaoh_briefing_select_tutorial_hint(u->warning_hint);
}
/* 0x00537000 reads the shared label counters F53F10; ids 9..13 are the
   warning counters F53F34, which the warnings own. */
static void warning_label(void *data,int32_t id,int32_t x,int32_t y,
    int32_t width,int32_t force,int32_t type)
{
    struct PharaohWindowsCityUi *const u=data;
    if(id>=9&&id<9+PHARAOH_CITY_WARNING_COUNT)
        u->label_animations[id]=(int32_t)u->warning_state[id-9];
    pharaoh_label_draw_animated(&u->build_labels,id,x,y,width,force,type);
}
/* 0x00536710 over the shared label counters F53F10. */
void pharaoh_windows_city_ui_draw_large_label(PharaohWindowsStartupHost *h,int32_t id,
    int32_t x,int32_t y,int32_t width_blocks,int32_t type)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||u->build_labels.panel_button_images==0) return;
    pharaoh_large_label_draw_animated(&u->build_labels,id,x,y,width_blocks,type);
}
static int32_t warning_click(void *data,int32_t id) /* 0x00536FD0 */
{
    struct PharaohWindowsCityUi *const u=data;
    return pharaoh_label_animation_click(u->label_animations,id);
}
static void warning_text(void *data,const uint8_t *text,int32_t x,int32_t y,
    int32_t width,int32_t id,uint16_t color) /* 0x004CC720 */
{
    struct PharaohWindowsCityUi *const u=data;
    const PharaohBitmapTextCenteredNativeContext c={font(u,id),u->text.drawing,
        u->text.glyph_map,u->text.center_offset};
    if(c.font!=NULL) pharaoh_bitmap_text_draw_centered_native(&c,text,x,y,width,id,color);
}

/* Native 0x004E2720, after the top bar and the sidebar of each game frame:
   the current tutorial hint strip, then the five city warnings. */
void pharaoh_windows_city_ui_draw_warnings(PharaohWindowsStartupHost *h,
    struct PharaohWindowsSimulation *simulation,const uint8_t *window,
    const PharaohBriefingHintContext *hint)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    PharaohWindowsCityMessages *const m=simulation!=NULL?
        pharaoh_windows_simulation_city_messages(simulation):NULL;
    int32_t *const count=u!=NULL&&u->scene!=NULL?
        pharaoh_mission_scene_warning_count(u->scene):NULL;
    if(u==NULL||m==NULL||count==NULL||hint==NULL||window==NULL||u->game_paused==NULL||
       h->native_force_refresh==NULL||u->build_labels.panel_button_images==0||
       !pharaoh_windows_city_ui_bind_window_draw(h,&u->warning_draw_ops)) {
        if(u!=NULL&&u->warning_unbound_logged==0) {
            u->warning_unbound_logged=1;
            pharaoh_windows_diagnostic_log("LostTomb: city warnings 0x004E2720 unbound\n");
        }
        return;
    }
    if(u->warning_state==NULL) {
        /* 0x005E44A8: the five warning rows, 25 pixels apart. */
        for(int32_t i=0;i<PHARAOH_CITY_WARNING_COUNT;++i) {
            u->warning_positions[i][0]=300;
            u->warning_positions[i][1]=30+25*i;
        }
    }
    u->warning_state=m->warning_state;
    u->warning_hint=hint;
    u->warning_clear=(PharaohCityWarningClearContext){
        .screen_width=h->graphics.screen_width,                  /* 0x00E38DB0 */
        .warning_state=(int32_t *)(void *)m->warning_state,      /* 0x00F53F34 */
        .warning_positions=&u->warning_positions,                /* 0x005E44A8 */
        .warnings=&m->warning_slots};                            /* 0x00E94E28 */
    u->warning_globals=(PharaohWindowGlobals){
        .fonts=(const int32_t *)(const void *)&h->sprite_tags[635].image_index}; /* F56F8C */
    u->warning_draw=(PharaohWarningDrawLive){.warnings=&m->warning_slots,
        .animations=(int32_t *)(void *)m->warning_state,.window_id=window,
        .extra_offset=u->game_paused,.refresh=h->native_force_refresh,
        .active_count=count,
        .clock=(const int32_t *)(const void *)&h->game_input->mouse.current_time,
        .warning_image=(const int32_t *)(const void *)&h->sprite_tags[403].image_index, /* F5684C */
        .window=&u->warning_globals,.draw=&u->warning_draw_ops,.hint=hint->selection,
        .clear=warning_clear,.select_hint=warning_hint,.animated=warning_label,
        .click=warning_click,.raw_centered=warning_text};
    u->warning_draw_ops.user_data=u;
    pharaoh_warning_draw_live(&u->warning_draw);
}

static void popup_catalog_centered(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t id,uint16_t color)
{
    struct PharaohWindowsCityUi *const u=p;
    const PharaohBitmapFont *const f=font(u,id);
    if(f==NULL) return;
    PharaohWindowsStartupHost *const h=u->host;
    const PharaohBitmapTextCenteredNativeContext drawing={f,&h->text_input.drawing,
        u->text.glyph_map,&h->bitmap_center_offset};
    const PharaohBitmapTextCatalogCenteredNativeContext catalog={&h->text_selection,&drawing,
        &h->text_selection.current,h->text_input.drawing.reset_flag};
    pharaoh_bitmap_text_draw_catalog_centered_native(&catalog,group,entry,x,y,width,id,color);
}
static void popup_catalog_wrapped(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t id,uint16_t color)
{
    struct PharaohWindowsCityUi *const u=p;
    const PharaohBitmapFont *const f=font(u,id);
    if(f==NULL) return;
    PharaohBitmapWrappedNativeContext drawing=u->info_wrapped;
    drawing.font=f;
    const PharaohBitmapTextCatalogWrappedNativeContext catalog={&u->host->text_selection,
        &drawing,&u->host->text_selection.current};
    pharaoh_bitmap_text_draw_catalog_wrapped_native(&catalog,group,entry,x,y,width,id,color);
}
static int32_t popup_entry_width(void *p,int32_t group,int32_t entry,int32_t id)
{
    struct PharaohWindowsCityUi *const u=p;
    const PharaohBitmapFont *const f=font(u,id);
    if(f==NULL) return 0;
    return pharaoh_bitmap_text_entry_width_native(f,&u->host->text_selection,group,entry,
        u->text.glyph_map,&u->host->bitmap_current_glyph);
}
int32_t pharaoh_windows_city_ui_bind_popup_message(PharaohWindowsStartupHost *h,
    PharaohPopupMessageOperations *o)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||u->images==NULL||o==NULL) return 0;
    o->user_data=u;o->panel=window_panel;o->centered=popup_catalog_centered;o->wrapped=popup_catalog_wrapped;
    o->text_width=popup_entry_width;o->buttons_draw=image_buttons;
    return 1;
}

/* Population-advisor graph leaves 0x00527360/710/8e0 share the city UI's
 * exact primitive, image and bitmap state; their live player/calendar inputs
 * remain owned by the advisor host. */
int32_t pharaoh_windows_city_ui_bind_advisor_graphs(PharaohWindowsStartupHost *h,
    PharaohAdvisorGraphsLive *graphs,PharaohBitmapTextCenteredNativeContext *number)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||u->images==NULL||graphs==NULL||number==NULL||graphs->font_id==NULL)
        return 0;
    const PharaohBitmapFont *const f=font(u,*graphs->font_id);
    if(f==NULL) return 0;
    *number=(PharaohBitmapTextCenteredNativeContext){f,u->text.drawing,u->text.glyph_map,
        u->text.center_offset};
    graphs->graphics=&u->graphics;graphs->drawing=u->images;graphs->number=number;
    graphs->scratch=u->text.number_text;graphs->text=&u->text;graphs->font=f;
    return 1;
}

void pharaoh_windows_city_ui_draw_year(PharaohWindowsStartupHost *h,int32_t mode,
    int32_t year,int32_t x,int32_t y,int32_t font_id,uint16_t color)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    const PharaohBitmapFont *const f=u!=NULL?font(u,font_id):NULL;
    if(f==NULL) return;
    pharaoh_bitmap_text_draw_year_native(f,u->text.drawing,u->text.selection,
        u->text.number_text,mode,year,x,y,font_id,color);
}

int32_t pharaoh_windows_city_ui_bind_ratings_advisor(PharaohWindowsStartupHost *h,
    PharaohRatingsAdvisorLive *ratings,PharaohTabStripContext *tabs,
    PharaohSpriteColumnContext *columns)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||u->images==NULL||ratings==NULL||tabs==NULL||columns==NULL||ratings->g==NULL)
        return 0;
    const PharaohWindowGlobals *const g=ratings->g;
    *tabs=(PharaohTabStripContext){&u->info_layout,g->focus,g->panel_x,g->panel_y,
        g->open_ticks,g->origin_x,g->origin_y};
    *columns=(PharaohSpriteColumnContext){u->images,
        (const int32_t *)(const void *)&h->sprite_tags[458].image_index}; /* F56A04 */
    ratings->tabs=tabs;ratings->columns=columns;
    return 1;
}

/* Native 0x004CCC30 (number, then the singular/plural entry; suffix 7027D4 ""). */
void pharaoh_windows_city_ui_draw_amount(PharaohWindowsStartupHost *h,int32_t group,
    int32_t entry,int32_t value,int32_t x,int32_t y,int32_t font_id,uint16_t color)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    const PharaohBitmapFont *const f=u!=NULL?font(u,font_id):NULL;
    if(f==NULL) return;
    pharaoh_info_text_draw_amount(&u->text,f,"",group,entry,value,x,y,font_id,color);
}
/* World map drawing services over the city UI's primitive and text owners. */
void pharaoh_windows_city_ui_draw_inset_rect(PharaohWindowsStartupHost *h,int32_t x,int32_t y,
    int32_t width,int32_t height) /* 0x004CD890 */
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u!=NULL) pharaoh_graphics_draw_inset_rect(target(u),x,y,width,height);
}
void pharaoh_windows_city_ui_dash_blink(PharaohWindowsStartupHost *h) /* 0x004CD810 */
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u!=NULL) pharaoh_graphics_dash_blink(target(u));
}
void pharaoh_windows_city_ui_draw_dashed_rect(PharaohWindowsStartupHost *h,int32_t x,int32_t y,
    int32_t width,int32_t height) /* 0x004CD710 */
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u!=NULL) pharaoh_graphics_draw_dashed_rect(target(u),x,y,width,height);
}
int32_t pharaoh_windows_city_ui_entry_width(PharaohWindowsStartupHost *h,int32_t group,
    int32_t entry,int32_t font_id) /* 0x004CC6C0 */
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    return u!=NULL?popup_entry_width(u,group,entry,font_id):0;
}
static const PharaohBitmapFont *coverage_font(void *data,int32_t id)
{return font(data,id);}
/* Fill the city UI owners of PharaohCoverageAdvisorLive (0x00528360/0x00528950):
   rect 0x004CD680, panel 0x00536820, image 0x0053E590, text, layout and wrapped text. */
int32_t pharaoh_windows_city_ui_bind_coverage_advisor(PharaohWindowsStartupHost *h,
    PharaohCoverageAdvisorLive *c)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||u->images==NULL||c==NULL||c->small_font==NULL) return 0;
    u->coverage_number=(PharaohBitmapTextCenteredNativeContext){font(u,*c->small_font),
        u->text.drawing,u->text.glyph_map,u->text.center_offset};
    if(u->coverage_number.font==NULL) return 0;
    c->scratch_text=u->text.number_text;c->graphics=&u->graphics;c->images=u->images;
    c->panel=&u->info_outer;c->text=&u->text;c->layout=&u->info_layout;
    c->number=&u->coverage_number;c->wrapped=&u->info_catalog;
    c->font_by_id=coverage_font;c->user=u;
    return 1;
}
/* Native 0x00536BA0 (strip of group F56844 pieces) over the same tile cells as the
   panel and border leaves (D3B5E0/DC = clip draw x/y, D3B5C0 = current image). */
void pharaoh_windows_city_ui_draw_strip(PharaohWindowsStartupHost *h,int32_t x,int32_t y,
    int32_t count)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||u->images==NULL) return;
    const PharaohStripDrawBindings b={u->images,&u->images->clip->draw_x,
        &u->images->clip->draw_y,(int32_t *)(void *)&h->bitmap_current_glyph,
        (const int32_t *)(const void *)&h->sprite_tags[402].image_index};
    pharaoh_ui_draw_horizontal_strip(&b,x,y,count);
}
/* Native 0x004CCE90 (number centered in width). */
void pharaoh_windows_city_ui_draw_number_centered(PharaohWindowsStartupHost *h,int32_t value,
    char prefix,const char *suffix,int32_t x,int32_t y,int32_t width,int32_t font_id,
    uint16_t color)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    const PharaohBitmapFont *const f=u!=NULL?font(u,font_id):NULL;
    if(f==NULL) return;
    const PharaohBitmapTextCenteredNativeContext c={f,u->text.drawing,u->text.glyph_map,
        u->text.center_offset};
    pharaoh_bitmap_text_draw_number_centered_native(&c,u->text.number_text,value,prefix,suffix,
        x,y,width,font_id,color);
}
/* Native 0x004D6160 (wrapped language text) over the info layout owners. */
void pharaoh_windows_city_ui_draw_multiline(PharaohWindowsStartupHost *h,int32_t group,
    int32_t entry,int32_t x,int32_t y,int32_t width,int32_t font_id,uint16_t color,
    int32_t ox,int32_t oy)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    const PharaohBitmapFont *const f=u!=NULL?font(u,font_id):NULL;
    if(f==NULL) return;
    pharaoh_info_ui_draw_multiline(&u->info_layout,&u->info_catalog,f,group,entry,x,y,width,
        font_id,color,ox,oy);
}
/* Window 0x26 background 0x00525B90 over the city UI's panel and text owners. */
void pharaoh_windows_city_ui_draw_trade_route_opened(PharaohWindowsStartupHost *h,
    const PharaohEmpireCityRecord *cities,const int32_t *city_index)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||cities==NULL||city_index==NULL) return;
    const int32_t *const groups=(const int32_t *)(const void *)&h->sprite_tags[0].image_index;
    const int32_t *const normal=groups+(0x00f56f8cu-0x00f55bb4u)/4u;
    const int32_t *const title=groups+(0x00f56fb4u-0x00f55bb4u)/4u;
    const PharaohBitmapFont *const normal_view=font(u,*normal),*const title_view=font(u,*title);
    if(normal_view==NULL||title_view==NULL) return;
    const PharaohLiveMenuPanels c={&h->graphics.ui_origin_x,&h->graphics.ui_origin_y,
        normal,title,normal_view,title_view,&u->info_outer,&u->text,&u->info_layout,
        &u->info_catalog};
    pharaoh_ui_trade_route_panel_draw(&c,cities,city_index);
}

void pharaoh_windows_city_ui_bind_editor_route(PharaohWindowsStartupHost *h,
    const PharaohEditorCityRouteLiveContext *route)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u!=NULL) u->editor_route=route;
}
void pharaoh_windows_city_ui_bind_empire_load(PharaohWindowsStartupHost *h,
    void (*load)(void *owner,int32_t slot),void *owner)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u!=NULL) {u->editor_numeric.confirm_empire_city=load;u->editor_numeric.user_data=owner;}
}
void pharaoh_windows_city_ui_bind_editor_popup(PharaohWindowsStartupHost *h,
    void (*open)(void *owner,int32_t message),void *owner)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u!=NULL) {u->editor_popup=open;u->editor_popup_owner=owner;}
}
void pharaoh_windows_city_ui_bind_info_dialogs(PharaohWindowsStartupHost *h,
    PharaohPopupWindowState *popup,const PharaohMessageDialogLiveCloseContext *dialog_close,
    const PharaohCityMessageQueueContext *messages,int32_t *panel_x,int32_t *panel_y)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL) return;
    if(messages!=NULL&&messages->dialog!=NULL&&u->info.current_window!=NULL&&
       u->info.redraw_requested!=NULL) {
        u->info_message_dialog=*messages->dialog;
        u->info_message_dialog.current_window_id=u->info.current_window;
        u->info_message_dialog.redraw_requested=u->info.redraw_requested;
        u->info_message_queue=*messages;
        u->info_message_queue.dialog=&u->info_message_dialog;
        messages=&u->info_message_queue;
    }
    u->info_popup=popup;u->info_dialog_close=dialog_close;u->info_messages=messages;
    u->info_action_world.popup=popup;u->info_action_world.dialog_close=dialog_close;
    u->info_action_world.messages=messages;
    u->info_panel_x=panel_x;u->info_panel_y=panel_y;
    u->info_action_world.native_f53f0c=(uint32_t *)(void *)panel_x;
    u->info_action_world.native_f53f08=(uint32_t *)(void *)panel_y;
}
void pharaoh_windows_city_ui_bind_advisor_hook(PharaohWindowsStartupHost *h,
    void (*open_advisor)(void *user_data),void *user_data)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL) return;
    u->menu_state.open_advisor=open_advisor;
    u->menu_state.open_advisor_user=user_data;
}

struct PharaohRichTextState *pharaoh_windows_city_ui_rich_text(
    PharaohWindowsStartupHost *h)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    return u!=NULL?u->text_metrics:NULL;
}

int16_t *pharaoh_windows_city_ui_image_height_cell(PharaohWindowsStartupHost *h)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    return u!=NULL?&u->menu_scratch_height:NULL;
}

void pharaoh_windows_city_ui_draw_centered_string(PharaohWindowsStartupHost *h,
    const uint8_t *text,int32_t x,int32_t y,int32_t width,int32_t font_id,uint16_t color)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    const PharaohBitmapFont *const f=u!=NULL?font(u,font_id):NULL;
    if(f==NULL||text==NULL) return;
    pharaoh_bitmap_text_draw_centered(f,text,x,y,width,color);
}

/* 0x00536990, the panel interior texture. Native reads its first image from
   0x00F5683C, the outer panel group, which is this context's image base. */
void pharaoh_windows_city_ui_draw_panel_pattern(PharaohWindowsStartupHost *h,
    int32_t x,int32_t y,int32_t width,int32_t height)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||u->info_outer.drawing==NULL||u->info_outer.image_base==NULL) return;
    pharaoh_panel_pattern_fill_native(&u->info_outer,x,y,width,height);
}

/* Live leaves the window 5 controls need: the UI redraw byte 0x00E38DC9, the
   shared image-button draw state and a font by its native id. */
uint8_t *pharaoh_windows_city_ui_redraw_cell(PharaohWindowsStartupHost *h)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    return u!=NULL?&u->ui_redraw:NULL;
}
/* 0x007056B8, the hovered image-button id. The city tooltip owns it while a
   game is up; without a city UI the caller keeps its own cell. */
int32_t *pharaoh_windows_city_ui_tooltip_focus_cell(PharaohWindowsStartupHost *h)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    return u!=NULL?&u->city_tooltip.focused_id:NULL;
}
const PharaohCityPendingMessageContext *pharaoh_windows_city_ui_pending_messages(
    PharaohWindowsStartupHost *h)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    return u!=NULL&&u->pending_messages.messages!=NULL?&u->pending_messages:NULL;
}
PharaohImageButtonDrawState *pharaoh_windows_city_ui_image_button_draw(
    PharaohWindowsStartupHost *h)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    return u!=NULL?&u->button_draw:NULL;
}
const PharaohBitmapFont *pharaoh_windows_city_ui_font(PharaohWindowsStartupHost *h,
    int32_t font_id)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    return u!=NULL?font(u,font_id):NULL;
}

void pharaoh_windows_city_ui_draw_wrapped_string(PharaohWindowsStartupHost *h,
    const uint8_t *text,int32_t x,int32_t y,int32_t width,int32_t font_id,uint16_t color)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    const PharaohBitmapFont *const f=u!=NULL?font(u,font_id):NULL;
    if(f==NULL||text==NULL) return;
    /* 0x004CD010 advances E20774 by each line it draws; 0x004C5E60 reads it
       to move the body below a wrapped subtitle (About, Help). */
    if(u->info_wrapped.word_metrics==NULL) {
        pharaoh_bitmap_text_draw_wrapped(f,text,x,y,width,color);
        return;
    }
    PharaohBitmapWrappedNativeContext drawing=u->info_wrapped;
    drawing.font=f;
    pharaoh_bitmap_text_draw_wrapped_native(&drawing,text,x,y,width,font_id,color);
}

void pharaoh_windows_city_ui_bind_file_dialog_hook(PharaohWindowsStartupHost *h,
    void (*open_file_dialog)(void *user_data,int32_t mode),void *user_data)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL) return;
    u->menu_state.open_file_dialog=open_file_dialog;
    u->menu_state.open_file_dialog_user=user_data;
}
void pharaoh_windows_city_ui_bind_replay_hook(PharaohWindowsStartupHost *h,
    void (*mission_replay)(void *user_data),void *user_data)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL) return;
    u->menu_state.mission_replay=mission_replay;
    u->menu_state.mission_replay_user=user_data;
}
void pharaoh_windows_city_ui_bind_city_render(PharaohWindowsStartupHost *h,
    void (*city_render)(void *user_data),void *user_data)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL) return;
    u->city_render=city_render;
    u->city_render_user=user_data;
}
/* Advisor page 6 (background 0x00559E10, foreground 0x0055A0E0). */
static const PharaohBitmapFont *extension_font(void *data,int32_t id)
{return font(data,id);}
int32_t pharaoh_windows_city_ui_bind_panel_extensions(PharaohWindowsStartupHost *h,
    PharaohPanelExtensions *p,PharaohWindowExtensionsLive *c)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||u->images==NULL||p==NULL||c==NULL) return 0;
    p->layout=&u->info_layout;p->text=&u->text;p->panel=&u->info_outer;
    p->wrapped=&u->info_catalog;p->image=u->images;p->resolve_font=extension_font;
    p->font_context=u;c->panel=p;c->graphics=&u->graphics;
    return 1;
}
static void resource_square_focus(void *data,int32_t x,int32_t y,
    const PharaohSquareButtonRecord *buttons,int32_t count,int32_t first) /* 0x00425E80 */
{
    struct PharaohWindowsCityUi *const u=data;
    const PharaohMouseUpdateState *const m=&u->host->game_input->mouse;
    /* E38E2C/E38E28 are shared with the image tooltip; the id cell is 7056B0. */
    PharaohButtonHitState hit={u->city_tooltip.hit_mouse_x,u->city_tooltip.hit_mouse_y,
        u->square_focus};
    pharaoh_square_buttons_get_focus(x,y,buttons,count,first,m->logical_x,m->logical_y,&hit);
    u->city_tooltip.hit_mouse_x=hit.hit_mouse_x;u->city_tooltip.hit_mouse_y=hit.hit_mouse_y;
    u->square_focus=hit.focused_id;
}
/* 0x0040C760 over the resource list's first visible row of the player. */
static void trade_advisor_scroll(struct PharaohWindowsCityUi *u,uint32_t direction)
{
    PharaohWindowsStartupHost *const h=u->host;
    if(u->resource_scroll==NULL) return;
    const PharaohPlayerListScroll *const r=u->resource_scroll;
    PharaohScenarioPlayerRuntime *const player=
        (PharaohScenarioPlayerRuntime *)(void *)r->players+*r->current_player;
    pharaoh_trade_advisor_scroll(direction,*r->input.count,&player->resource_scroll, /* EA60A4 */
        &h->graphics.redraw_requested);
}
static void resource_square_dispatch(void *data,uint32_t token)
{
    struct PharaohWindowsCityUi *const u=data;
    PharaohWindowsStartupHost *const h=u->host;
    const PharaohSquareButtonInputState *const s=&u->resource_square_input;
    h->button_parameter=(int32_t)s->primary_parameter; /* D3B198 */
    if(token!=0x0040c760u) {
        if(u->square_action!=NULL) u->square_action(u->square_action_data,token);
        return;
    }
    trade_advisor_scroll(u,s->primary_parameter);
}
void pharaoh_windows_city_ui_trade_advisor_scroll(PharaohWindowsStartupHost *h)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u!=NULL) trade_advisor_scroll(u,(uint32_t)h->button_parameter);
}
static int32_t resource_square_input_handled(void *data,int32_t x,int32_t y,
    PharaohSquareButtonRecord *buttons,int32_t count) /* 0x00425C40 */
{
    struct PharaohWindowsCityUi *const u=data;
    const PharaohMouseUpdateState *const m=&u->host->game_input->mouse;
    PharaohSquareButtonInputState *const s=&u->resource_square_input;
    s->cursor_x=m->logical_x;s->cursor_y=m->logical_y;s->current_window_id=*u->info.current_window;
    /* 425C40 reads E38E03 (press) and the E38E02 double-click latch; this host
       window produces no double clicks, so the latch stays clear. */
    s->left_went_down=m->left_button_pressed;s->left_clicked=0;
    s->left_down=m->left_button_down;
    if(s->clock==NULL) s->clock=info_clock;
    s->repeat_schedule=info_repeat_schedule;s->dispatch=resource_square_dispatch;s->user_data=u;
    return pharaoh_square_buttons_handle_mouse(x,y,buttons,count,s);
}
static void resource_square_input(void *data,int32_t x,int32_t y,
    PharaohSquareButtonRecord *buttons,int32_t count)
{(void)resource_square_input_handled(data,x,y,buttons,count);}
static void resource_square_draw(void *data,int32_t x,int32_t y,
    const PharaohSquareButtonRecord *buttons,int32_t count) /* 0x004256A0 */
{
    struct PharaohWindowsCityUi *const u=data;
    pharaoh_info_square_buttons_draw(&u->info_square_drawing,x,y,buttons,count);
}
void pharaoh_windows_city_ui_square_focus(PharaohWindowsStartupHost *h,int32_t x,int32_t y,
    const PharaohSquareButtonRecord *buttons,int32_t count,int32_t first)
{
    if(h!=NULL&&h->city_ui!=NULL&&h->game_input!=NULL)
        resource_square_focus(h->city_ui,x,y,buttons,count,first);
}
const int32_t *pharaoh_windows_city_ui_square_focus_id(const PharaohWindowsStartupHost *h)
{
    return h!=NULL&&h->city_ui!=NULL?&h->city_ui->square_focus:NULL;
}
int32_t pharaoh_windows_city_ui_square_input(PharaohWindowsStartupHost *h,int32_t x,int32_t y,
    PharaohSquareButtonRecord *buttons,int32_t count,void (*action)(void *,uint32_t),void *user_data)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||h->game_input==NULL) return 0;
    u->square_action=action;u->square_action_data=user_data;
    return resource_square_input_handled(u,x,y,buttons,count);
}
PharaohSquareButtonRecord *pharaoh_windows_city_ui_tax_arrows(PharaohWindowsStartupHost *h)
{
    return h!=NULL&&h->city_ui!=NULL?h->city_ui->info_tax_arrows:NULL;
}
void pharaoh_windows_city_ui_square_draw(PharaohWindowsStartupHost *h,int32_t x,int32_t y,
    const PharaohSquareButtonRecord *buttons,int32_t count)
{
    if(h!=NULL&&h->city_ui!=NULL) resource_square_draw(h->city_ui,x,y,buttons,count);
}
/* 0x00426450 then 0x004D6740 over the shared focus and layout cells. */
void pharaoh_windows_city_ui_two_button_focus(PharaohWindowsStartupHost *h,const int32_t *focus,
    int32_t *previous_focus,const int32_t *panel_x,const int32_t *panel_y) /* 0x005271F0 */
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL) return;
    const PharaohLiveTwoButtonFocus c={focus,previous_focus,panel_x,panel_y,
        &h->graphics.ui_origin_x,&h->graphics.ui_origin_y,&u->info_layout};
    pharaoh_ui_two_button_focus_refresh(&c);
}
PharaohWindowsMenuRestartCells *pharaoh_windows_city_ui_restart_cells(PharaohWindowsStartupHost *h)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    return u!=NULL?&u->menu_state.restart_cells:NULL;
}
int32_t pharaoh_windows_city_ui_generic_focus(PharaohWindowsStartupHost *h,int32_t x,int32_t y,
    PharaohGenericButton *buttons,int32_t count,uint8_t window_key)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||h->game_input==NULL) return 0;
    const PharaohMouseUpdateState *const m=&h->game_input->mouse;
    const int32_t hit=pharaoh_generic_buttons_get_focus(x,y,buttons,count,
        m->logical_x,m->logical_y,&u->info_generic_focus);
    u->info_button_layout.window_key=window_key;
    u->info_button_layout.window_seven_layout_base=u->window_seven_key;
    u->info_button_layout.highlight_mode=u->highlight.edit_mode;
    return pharaoh_ui_layout_buttons(&u->info_button_layout,&u->info_button_layout_operations,
        x,y,buttons,count,hit);
}
/* ---- Mouse help -------------------------------------------------------- */
void pharaoh_windows_city_ui_tooltip_input_prefix(PharaohWindowsStartupHost *h)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||h->game_input==NULL) return;
    u->city_tooltip.focused_id=0;u->square_focus=0; /* 7056B8, 7056B0 */
    u->city_tooltip.hit_mouse_x=h->game_input->mouse.logical_x; /* E38E2C */
    u->city_tooltip.hit_mouse_y=h->game_input->mouse.logical_y; /* E38E28 */
}
void pharaoh_windows_city_ui_image_tooltip(PharaohWindowsStartupHost *h,int32_t x,int32_t y,
    const PharaohImageButtonRecord *buttons,int32_t count,int32_t first)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||h->game_input==NULL) return;
    pharaoh_image_buttons_set_tooltip(x,y,buttons,count,first,h->game_input->mouse.logical_x,
        h->game_input->mouse.logical_y,&u->city_tooltip); /* 0x00425BC0 */
}
static int32_t tip_empire_resource(void *data,uint8_t *bought) /* 0x004C9340 */
{
    const PharaohWindowsTooltipOwner *const o=data;
    return o->trade!=NULL?pharaoh_empire_trade_tooltip_resource(o->trade,bought):0;
}
static int32_t tip_no_resource(void *data,uint8_t *bought) {(void)data;(void)bought;return 0;}
static int32_t tip_no_briefing(void *data) {(void)data;return 0;}
/* The overlay help callbacks over the owner's buildings and the shared text. */
typedef struct TipOverlayUser { PharaohWindowsStartupHost *h; const PharaohWindowsTooltipOwner *o; } TipOverlayUser;
static void tip_goods(void *data,int32_t building,int32_t resource,int32_t index,int32_t *len) /* 0x004CA3D0 */
{
    const TipOverlayUser *const t=data;struct PharaohWindowsCityUi *const u=t->h->city_ui;
    PharaohResourceQuantityLive q={t->o->buildings,u->tip_integer_text,u->tip_composed,&t->h->text_selection};
    pharaoh_ui_resource_quantity_text(&q,building,resource,index,len);
}
static void tip_disease(void *data,int32_t building) /* 0x004CA6D0 */
{
    const TipOverlayUser *const t=data;
    const PharaohBuildingCaptionBindings c={(const uint8_t *)(const void *)t->o->buildings,&t->h->text_selection};
    pharaoh_building_select_value_caption(&c,building);
}
static void tip_malaria(void *data,int32_t building) /* 0x004CA600 */
{
    const TipOverlayUser *const t=data;
    const PharaohBuildingCaptionBindings c={(const uint8_t *)(const void *)t->o->buildings,&t->h->text_selection};
    pharaoh_building_select_percentage_caption(&c,building);
}
static uint8_t tip_problems(void *data,int32_t building) /* 0x004CA770 */
{
    const TipOverlayUser *const t=data;
    const PharaohBuildingWarningContext c={t->o->buildings,&t->h->text_selection,t->h->city_ui->tip_composed};
    return (uint8_t)pharaoh_building_warning_live(&c,building);
}
void pharaoh_windows_city_ui_tooltip_frame(PharaohWindowsStartupHost *h,
    const PharaohWindowsTooltipOwner *o)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||h->game_input==NULL||o==NULL||u->current_window==NULL||u->text_metrics==NULL)
        return;
    PharaohMouseUpdateState *const m=&h->game_input->mouse;
    int32_t *const zero=&u->tip_zero_cell;
    static const uint16_t no_gods[5]={0};
    /* The 0x004D8310 input prefix copies the cursor to E38E2C/E38E28 in every
       window before this draw; not every host window runs that prefix. */
    u->city_tooltip.hit_mouse_x=m->logical_x;u->city_tooltip.hit_mouse_y=m->logical_y;
    *zero=0;
    /* The hover reads only the cells of the current window. The building info
       (window 9) reads the panel's own focus cells 7056C8/7056B8 and its
       kind EADD50 and building EADD6C. */
    const int info=*u->current_window==WindowBuildingInfo;
    if(info&&(u->info.window==NULL||u->info.focus_primary==NULL||
        u->info.focus_building==NULL||o->buildings==NULL)) return;
    if(*u->current_window==WindowCity&&(o->hover_tile==NULL||o->overlay==NULL||
        o->walker_grid==NULL||o->building_grid==NULL||o->terrain_grid==NULL||
        o->walkers==NULL||o->buildings==NULL)) return;
    PharaohTooltipHoverLive hover={.redraw=&h->graphics.redraw_requested,
        .window=u->current_window,.mode=&h->settings.tooltips,
        .clock_ms=(int32_t *)(void *)&m->current_time,.last_ms=&u->tip_last_ms,
        .text_id=&u->tip_text,.panel_kind=&u->tip_kind,.panel_window=&u->tip_window,
        .panel_x=&u->tip_x,.panel_y=&u->tip_y,.panel_aux=&u->tip_aux,
        .panel_reset=&u->tip_reset,.anchor_x=&u->tip_anchor_x,.anchor_y=&u->tip_anchor_y,
        .anchor_aux=&u->tip_anchor_aux,
        .focus=info?u->info.focus_primary:o->focus!=NULL?o->focus:zero,
        .image_focus=info?u->info.focus_building:&u->city_tooltip.focused_id,
        .arrow_focus=&u->square_focus,
        .submenu_focus=(const int32_t *)(const void *)&u->rotate_selected_mode, /* 705698 */
        .focus_a0=&u->navigation_hover,.focus_a8=&u->menu_focus,.focus_9c=&u->top_info_focus,
        .flood_suppressed=o->editor_active!=NULL?o->editor_active:zero,
        .flood_focus_available=o->editor_preview!=NULL?o->editor_preview:zero,
        .city_panel_mode=&u->collapsed, /* F53F78 */
        .suppress_image_45=o->scenario_mode!=NULL?o->scenario_mode:zero,
        .hover_tile=o->hover_tile!=NULL?o->hover_tile:zero,
        .overlay=o->overlay!=NULL?o->overlay:zero,.walker_grid=o->walker_grid,
        .building_grid=o->building_grid,.terrain_grid=o->terrain_grid,.walkers=o->walkers,
        .buildings=o->buildings,
        .advisor=o->advisor!=NULL?o->advisor:zero,
        .current_player=o->current_player!=NULL?o->current_player:zero,
        .player_records=o->players,.festival_counts=o->gods!=NULL?o->gods:no_gods,
        .building_info_kind=info?&u->info.window->mode:zero,
        .building_info_id=info?&u->info.window->building_id:zero,
        .building_button_text=pharaoh_tooltip_building_button_text,.message_first=zero,
        .message_selected=zero,.message_count=zero,.menu_record_id=zero,
        .empire_resource=o->trade!=NULL?tip_empire_resource:tip_no_resource,
        .editor_resource=tip_no_resource,.briefing_resource=tip_no_briefing,
        .user=(void *)(uintptr_t)o};
    (void)pharaoh_tooltip_handle_hover_live(&hover); /* 0x004C8750 */
    /* 0x004C9750 acts on window 1 only; it reads the cells only there. */
    if(*u->current_window==WindowCity&&o->fertility!=NULL&&o->desirability!=NULL&&o->supply!=NULL) {
        TipOverlayUser user={h,o};
        const PharaohTooltipOverlayLive overlay={.mode=&h->settings.tooltips,
            .suppress_flood=o->editor_active,.selected_tile=o->hover_tile,.overlay=o->overlay,
            .right_down=&m->right_button_down,.window=u->current_window,.terrain=o->terrain_grid,
            .building_grid=o->building_grid,.buildings=o->buildings,
            .rules=pharaoh_tooltip_overlay_rules,.fertility=o->fertility,
            .desirability=o->desirability,.house_models=h->house_models,.supply=o->supply,
            .cities=o->supply->cities,.limits=o->supply->route_limits,.players=o->players,
            .current_player=o->current_player!=NULL?o->current_player:zero,
            .selection=&h->text_selection,.integer_text=u->tip_integer_text,
            .composed=u->tip_composed,.anchor_x=&u->tip_anchor_x,.anchor_y=&u->tip_anchor_y,
            .anchor_aux=&u->tip_anchor_aux,.panel_x=&u->tip_x,.panel_y=&u->tip_y,
            .panel_aux=&u->tip_aux,.panel_reset=&u->tip_reset,.panel_tile=&u->tip_tile,
            .panel_window=&u->tip_window,.text_id=&u->tip_text,.panel_kind=&u->tip_kind,
            .redraw=&h->graphics.redraw_requested,.user_data=&user,.goods=tip_goods,
            .disease=tip_disease,.malaria=tip_malaria,.problems=tip_problems};
        (void)pharaoh_tooltip_handle_overlay_live(&overlay); /* 0x004C9750 */
    }
    if(u->tip_text!=0) {
        const uint32_t small_font=h->sprite_tags[634].image_index; /* F56F84 */
        PharaohRichTextOperations rich_ops;
        pharaoh_windows_startup_host_rich_text_operations(h,u->text_metrics,&rich_ops);
        /* 0x004CAF10 and the panels draw with the small font F56F84 through the
           shared text cursor; without that font the box cannot be drawn. */
        const PharaohBitmapFont *const tip_font=font(u,(int32_t)small_font);
        if(tip_font==NULL||u->text.drawing==NULL) return;
        const PharaohTooltipGoodsDrawing drawing={.graphics=target(u),
            .font=tip_font,.text_state=u->text.drawing,
            .text_selection=&h->text_selection,
            .pixel_mode=(const int32_t *)(const void *)&h->sprite_pixels.pixel_mode,
            .mouse_x=&m->logical_x,.mouse_y=&m->logical_y,.box_x=&u->tip_box_x,
            .box_y=&u->tip_box_y,.box_width=&u->tip_box_width,.box_height=&u->tip_box_height,
            .draw_color=&u->tip_color,
            .font_id=(const int32_t *)(const void *)&small_font}; /* 0x004CAF10 reads F56F84 */
        const PharaohComposedTooltipContext composed={&drawing,u->text_metrics,&rich_ops,
            (const uint8_t *)u->tip_composed};
        PharaohActiveTooltipLive active={.drawing=&drawing,.rich=u->text_metrics,
            .composed=&composed,
            .rich_ops=&rich_ops,.trade=o->trade,
            .hit_objects=(const PharaohEmpireHitObject *)o->empire_objects,
            .resource_text=pharaoh_empire_luxury_goods_text,.kind=&u->tip_kind,
            .text_id=&u->tip_text,.selected_object=o->selected_object!=NULL?o->selected_object:zero,
            .editor_object=o->editor_object!=NULL?o->editor_object:zero,
            .sold_rows=o->editor_sold_rows,.trade_rows=o->editor_trade_rows,
            .small_font=&small_font,.window=u->current_window,
            .origin_x=o->origin_x!=NULL?o->origin_x:zero,.origin_y=o->origin_y!=NULL?o->origin_y:zero,
            .empire_mode=o->advisor!=NULL?o->advisor:zero,
            .hit_mouse_x=&u->city_tooltip.hit_mouse_x,.hit_mouse_y=&u->city_tooltip.hit_mouse_y};
        /* Panel 2 (0x004CB0B0): the current player's record 0x00EA1870 + 0x49D8 *
           [0x00EAAC28], unemployment +0x2BFC, ratings +0x42CC..+0x42D8, tax +0x8. */
        static const uint8_t no_city_record[sizeof(PharaohScenarioPlayerRuntime)]={0};
        const PharaohSenateTooltipContext senate={.drawing=&drawing,
            .city_records=o->players!=NULL&&o->current_player!=NULL?o->players:no_city_record,
            .player_index=o->players!=NULL&&o->current_player!=NULL?o->current_player:zero,
            .number_scratch=u->tip_integer_text,
            .percent_suffix="%",.empty_suffix=" "}; /* 0x005E03FC, 0x0057C048 */
        active.senate=&senate;
        /* Panel 4 (0x004CA9A0): the walkers on the hover tile 0x00BCA2C4. */
        const PharaohWalkerGoodsTooltipContext walker_goods={.drawing=&drawing,
            .tile_walker_ids=o->walker_grid,.selected_tile=o->hover_tile!=NULL?o->hover_tile:zero,
            .walkers=o->walkers};
        active.walker=&walker_goods;
        /* Panel 3 (0x004CB300): the advisors' luxury goods, comma 0x005E0400. */
        const PharaohLuxuryGoodsTooltipContext luxury={.drawing=&drawing,
            .luxury_goods=o->luxury,.comma_text=(const uint8_t *)","};
        active.luxury=&luxury;
        if((u->tip_kind!=3||o->luxury!=NULL)&&(u->tip_kind!=4||o->walker_grid!=NULL&&o->walkers!=NULL))
            pharaoh_tooltip_draw_active_live(&active); /* 0x004CABD0 */
        /* Kind 0x23 also calls 0x00405F80, which no hover case here produces. */
        const PharaohPendingUiState commit={&u->tip_text,&u->tip_aux,&u->tip_x,&u->tip_y,
            &u->tip_anchor_aux,&u->tip_anchor_x,&u->tip_anchor_y,&h->graphics.redraw_requested};
        (void)pharaoh_pending_ui_state_commit(&commit); /* 0x004CA930 */
    }
}
/* ---- Option windows 0x56 (game), 0x0b (sound) and 0x0c (speed) -----------
   Native 0x004D8310 input, as translated in game/ui/input_dispatch_partial.c:
   window 0x56 is its generic branch {0x56, 14 rows, right byte 0x00E38DF8,
   back to window 1}; 0x0b and 0x0c close on the same byte and, when no
   generic row was activated, run the arrow squares at origin + (208, 60) and
   origin + (128, 40).  The rows and arrows below are the pinned tables; every
   native left callback is replaced by the C owner of that address, and the
   right callback 0x0051F780 is the proven empty native RET. */
static void options_noop(void *data) /* 0x0051F780 */
{(void)data;}
static void options_invoke(void *data,uint32_t token,uint32_t parameter)
{
    struct PharaohWindowsCityUi *const u=data;
    (void)pharaoh_windows_menu_state_invoke_option(&u->menu_state,token,parameter,
        u->editor_flag!=NULL?(uint32_t)*u->editor_flag:0u); /* 605A3C */
}
static void options_row_invoke(void *data,uint32_t token)
{
    struct PharaohWindowsCityUi *const u=data;
    /* 0x004261D0 selected the row and published its parameter. */
    options_invoke(u,token,(uint32_t)u->options_input.selected_primary_parameter);
}
static void options_row_option_toggle(void *data) /* 0x00402CC0 */
{options_row_invoke(data,0x00402cc0u);}
static void options_row_accept(void *data) /* 0x004EA760 */
{options_row_invoke(data,0x004ea760u);}
static void options_row_sound_toggle(void *data) /* 0x00403060 */
{options_row_invoke(data,0x00403060u);}
static void options_row_sound_cancel(void *data) /* 0x00402F70 */
{options_row_invoke(data,0x00402f70u);}
static void options_row_speed_cancel(void *data) /* 0x004032F0 */
{options_row_invoke(data,0x004032f0u);}
static void options_row_fullscreen(void *data) /* 0x00402C10 */
{options_row_invoke(data,0x00402c10u);}
static void options_row_display_mode(void *data) /* 0x00402C40 */
{options_row_invoke(data,0x00402c40u);}
/* The Difficulty window's arrows run 0x00402E50 on the city scene. */
static void options_difficulty_action(void *data,uint32_t token)
{
    struct PharaohWindowsCityUi *const u=data;
    if(token!=0x00402e50u||u->scene==NULL) return;
    pharaoh_windows_adjust_difficulty(u->host,u->scene,*u->current_window,
        (uint32_t)u->host->button_parameter);
}
static void options_square_action(void *data,uint32_t token)
{
    struct PharaohWindowsCityUi *const u=data;
    /* resource_square_dispatch already wrote the record's parameter to the
       host's 0x00D3B198 cell. */
    options_invoke(u,token,(uint32_t)u->host->button_parameter);
}
static void options_row(PharaohGenericButton *b,int16_t left,int16_t top,
    int16_t right,int16_t bottom,PharaohGenericButtonAction action,int32_t parameter)
{
    *b=(PharaohGenericButton){.bounds={left,top,right,bottom},.left_action=action,.right_action=options_noop,.activated=0,
        .trigger=PHARAOH_GENERIC_BUTTON_TRIGGER_PRESS,.primary_parameter=parameter,.secondary_parameter=0};
}
static void options_tables_initialize(struct PharaohWindowsCityUi *u)
{
    /* 0x005C2EB0: twelve rows at y 116 + 24*i, row 13 at 428 and the accept
       row at 452; each is 144..336 wide with parameter i + 1. */
    for(int32_t i=0;i<12;++i)
        options_row(&u->options_game_buttons[i],144,(int16_t)(116+i*24),336,
            (int16_t)(136+i*24),options_row_option_toggle,i+1);
    options_row(&u->options_game_buttons[12],144,428,336,448,
        options_row_option_toggle,13);
    options_row(&u->options_game_buttons[13],144,452,336,472,options_row_accept,14);
    /* 0x005C3070: four channel rows at y 162 + 30*i, accept, then cancel. */
    for(int32_t i=0;i<4;++i)
        options_row(&u->options_sound_buttons[i],64,(int16_t)(162+i*30),288,
            (int16_t)(182+i*30),options_row_sound_toggle,i+1);
    options_row(&u->options_sound_buttons[4],144,296,336,316,options_row_accept,1);
    options_row(&u->options_sound_buttons[5],144,326,336,346,
        options_row_sound_cancel,1);
    /* 0x005C3038 */
    options_row(&u->options_speed_buttons[0],144,232,336,252,options_row_accept,1);
    options_row(&u->options_speed_buttons[1],144,262,336,282,
        options_row_speed_cancel,1);
    /* 0x005C2E20: fullscreen, the three display modes, then accept. */
    options_row(&u->options_display_buttons[0],144,136,336,156,options_row_fullscreen,1);
    for(int32_t i=1;i<4;++i)
        options_row(&u->options_display_buttons[i],144,(int16_t)(136+i*24),336,
            (int16_t)(156+i*24),options_row_display_mode,i);
    options_row(&u->options_display_buttons[4],144,232,336,252,options_row_accept,1);
    /* 0x005C8DF8: per value the down arrow (image 18, parameter 1) at x 112
       and the up arrow (image 16, parameter 0) at x 136. */
    static const uint32_t sound_tokens[4]={0x00403130u,0x004031a0u,0x00403210u,
        0x00403270u};
    for(int32_t i=0;i<4;++i) {
        const int16_t y=(int16_t)(100+i*30);
        const PharaohSquareButtonRecord down={112,y,18,24,sound_tokens[i],0,0,0,4,1,0};
        const PharaohSquareButtonRecord up={136,y,16,24,sound_tokens[i],0,0,0,4,0,0};
        u->options_sound_arrows[i*2]=down;
        u->options_sound_arrows[i*2+1]=up;
    }
    /* 0x005C8D98 */
    const PharaohSquareButtonRecord speed[4]={
        {112,100,18,24,0x00403320u,0,0,0,4,1,0},
        {136,100,16,24,0x00403320u,0,0,0,4,0,0},
        {112,136,18,24,0x00403390u,0,0,0,4,1,0},
        {136,136,16,24,0x00403390u,0,0,0,4,0,0}};
    memcpy(u->options_speed_arrows,speed,sizeof(speed));
    /* 0x005C8EE8, drawn by 0x00531BE0 and read by the window's input at
       origin + (0x120, 0x70). */
    const PharaohSquareButtonRecord difficulty[2]={
        {0,54,16,24,0x00402e50u,0,0,0,4,0,0},
        {24,54,18,24,0x00402e50u,0,0,0,4,1,0}};
    memcpy(u->options_difficulty_arrows,difficulty,sizeof(difficulty));
}
int32_t pharaoh_windows_city_ui_owns_option_window(uint8_t w)
{
    return w==WindowDisplayOptions||w==WindowGameOptions||
        w==WindowDifficultyOptions||w==WindowSoundOptions||w==WindowSpeedOptions;
}
int32_t pharaoh_windows_city_ui_options_input(PharaohWindowsStartupHost *h,
    int32_t mouse_x,int32_t mouse_y)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||h->game_input==NULL||u->current_window==NULL) return 0;
    const uint8_t w=*u->current_window;
    PharaohGenericButton *rows;int32_t count;
    if(w==WindowDisplayOptions) {rows=u->options_display_buttons;count=5;}
    else if(w==WindowGameOptions) {rows=u->options_game_buttons;count=14;}
    else if(w==WindowSoundOptions) {rows=u->options_sound_buttons;count=6;}
    else if(w==WindowSpeedOptions) {rows=u->options_speed_buttons;count=2;}
    else if(w==WindowDifficultyOptions) {rows=NULL;count=0;}
    else return 0;
    const PharaohMouseUpdateState *const m=&h->game_input->mouse;
    if(m->right_button_released!=0) { /* E38DF8 */
        *u->current_window=WindowCity;
        /* The host keeps a second copy of the native window byte. */
        h->current_window_id=WindowCity;
        h->graphics.redraw_requested=1;
        /* 0x004D8FC9: closing the Difficulty window caps the player's
           difficulty at the selected one (0x00E39080). */
        if(w==WindowDifficultyOptions&&u->scene!=NULL) {
            const PharaohSavedSceneStorage *s=pharaoh_mission_scene_storage(u->scene);
            PharaohScenarioPlayerRuntime *p=&s->view.players[*s->view.current_player];
            if(p->difficulty>h->settings.difficulty) p->difficulty=h->settings.difficulty;
        }
        return 1;
    }
    if(w==WindowDifficultyOptions) {
        /* 0x004D9007: only the two arrows, no generic rows. */
        (void)pharaoh_windows_city_ui_square_input(h,h->graphics.ui_origin_x+0x120,
            h->graphics.ui_origin_y+0x70,u->options_difficulty_arrows,2,
            options_difficulty_action,u);
        return 1;
    }
    /* 0x00426450 then 0x004D6740; the dispatcher stores the layout result in
       0x007056C8, which the option draws read to colour the focused row. */
    u->options_focus=pharaoh_windows_city_ui_generic_focus(h,h->graphics.ui_origin_x,
        h->graphics.ui_origin_y,rows,count,w);
    u->options_input=(PharaohGenericButtonInputState){
        .origin_x=h->graphics.ui_origin_x,.origin_y=h->graphics.ui_origin_y,
        .cursor_x=mouse_x,.cursor_y=mouse_y,
        .left_down=m->left_button_down,.left_pressed=m->left_button_pressed,
        .left_released=m->left_button_released,.right_down=m->right_button_down,
        .right_pressed=m->right_button_pressed,
        .right_released=m->right_button_released,.action_context=u};
    const int32_t row=pharaoh_generic_buttons_handle_mouse(&u->options_input,rows,count);
    int32_t arrow=0;
    if(row==0&&(w==WindowSoundOptions||w==WindowSpeedOptions))
        arrow=pharaoh_windows_city_ui_square_input(h,
            h->graphics.ui_origin_x+(w==WindowSoundOptions?208:128),
            h->graphics.ui_origin_y+(w==WindowSoundOptions?60:40),
            w==WindowSoundOptions?u->options_sound_arrows:u->options_speed_arrows,
            w==WindowSoundOptions?8:4,options_square_action,u);
    /* A press inside an option window that reached no control is the symptom
       of a wrong table or origin; report it with the live geometry. */
    if(m->left_button_pressed!=0&&row==0&&arrow==0) {
        char line[160];
        (void)snprintf(line,sizeof(line),
            "LostTomb: option window %u press at %d,%d hit no control (origin %d,%d)\n",
            (unsigned)w,(int)mouse_x,(int)mouse_y,(int)h->graphics.ui_origin_x,
            (int)h->graphics.ui_origin_y);
        pharaoh_windows_diagnostic_log(line);
    }
    return 1;
}
/* ---- Editor map dialog (0x00605A38 above 0) ---------------------------- */
static PharaohScenarioMetadata *editor_metadata(struct PharaohWindowsCityUi *u)
{
    /* view.metadata is chunk 75's bytes, the 0x007848D8 metadata. */
    return u->scene!=NULL?(PharaohScenarioMetadata *)(void *)
        pharaoh_mission_scene_storage(u->scene)->view.metadata:NULL;
}
/* 0x004261D0 stores the row's parameters in D3B198/D3B194 before its action. */
static void editor_dialog_select(struct PharaohWindowsCityUi *u)
{
    u->host->button_parameter=u->editor_dialog_input.selected_primary_parameter;
    u->host->button_secondary_parameter=u->editor_dialog_input.selected_secondary_parameter;
}
/* The host keeps a second copy of the native window byte E38DDA. */
static void editor_dialog_window_changed(struct PharaohWindowsCityUi *u)
{
    u->host->current_window_id=*u->current_window;
}
static void editor_dialog_navigate(struct PharaohWindowsCityUi *u,
    void (*owner)(PharaohEditorNavigationState *))
{
    PharaohScenarioMetadata *const m=editor_metadata(u);
    if(m==NULL) return;
    PharaohEditorNavigationState s={.button_parameter=u->host->button_parameter,
        .milestones=m->rating_milestone_years,.current_screen=u->current_window,
        .redraw_requested=&u->host->graphics.redraw_requested,
        .start_year=&m->start_year,.brief_image=&m->brief_image};
    owner(&s);
    editor_dialog_window_changed(u);
}
static void editor_dialog_small(struct PharaohWindowsCityUi *u,
    void (*owner)(PharaohSmallButtonState *))
{
    PharaohSmallButtonState s;
    memset(&s,0,sizeof(s));
    s.current_window=*u->current_window;
    s.redraw_requested=u->host->graphics.redraw_requested;
    owner(&s);
    *u->current_window=s.current_window;
    u->host->graphics.redraw_requested=s.redraw_requested;
    editor_dialog_window_changed(u);
}
/* The modal actions read and write the climate 0x00784CB0, the open-play
   byte 0x00784CBD, the enemy 0x007848FC and the revalidation flag 0x00BCA30C
   through a value copy; the refreshes run on the published values. */
typedef struct EditorModalCall {
    struct PharaohWindowsCityUi *u;
    PharaohScenarioMetadata *metadata;
    PharaohMapSurfaceContext *surface;
    PharaohEditorModalState state;
} EditorModalCall;
static void editor_modal_publish(EditorModalCall *c)
{
    c->metadata->difficulty_level=c->state.palette;
    c->metadata->open_play=c->state.option_enabled;
    c->metadata->enemy_kind=c->state.word_choice;
    if(c->surface->water_revalidation_pending!=NULL)
        *c->surface->water_revalidation_pending=c->state.flag_bca30c;
    c->u->host->graphics.redraw_requested=c->state.redraw_requested;
}
static void editor_modal_water(void *data) /* 0x00486E70 */
{
    EditorModalCall *const c=data;
    editor_modal_publish(c);
    pharaoh_map_revalidate_water_images(c->surface);
}
static void editor_modal_tiles(void *data) /* 0x004DEA50 */
{
    EditorModalCall *const c=data;
    editor_modal_publish(c);
    pharaoh_map_refresh_all_tiles(c->surface);
}
/* 0x00403C00: the request's word target is the enemy 0x007848FC, which the
   modal state carries as a value copy. */
static void editor_modal_selection(void *data,PharaohSelectionPopupRequest request)
{
    EditorModalCall *const c=data;
    if(request.word_destination==&c->state.word_choice)
        request.word_destination=&c->metadata->enemy_kind;
    pharaoh_windows_editor_select_list_open(c->u->current_window,&request);
    c->u->host->current_window_id=*c->u->current_window;
}
static void editor_dialog_modal(struct PharaohWindowsCityUi *u,
    void (*owner)(PharaohEditorModalState *))
{
    EditorModalCall c={.u=u,.metadata=editor_metadata(u),
        .surface=u->scene!=NULL?pharaoh_mission_scene_surface(u->scene):NULL};
    if(c.metadata==NULL||c.surface==NULL) return;
    c.state=(PharaohEditorModalState){.word_choice=c.metadata->enemy_kind,
        .palette=c.metadata->difficulty_level,
        .flag_bca30c=c.surface->water_revalidation_pending!=NULL?
            *c.surface->water_revalidation_pending:0,
        .option_enabled=c.metadata->open_play,
        .redraw_requested=u->host->graphics.redraw_requested,
        .open_selection=editor_modal_selection,.refresh_486e70=editor_modal_water,
        .refresh_4dea50=editor_modal_tiles,.user_data=&c};
    owner(&c.state);
    editor_modal_publish(&c);
}
static void editor_dialog_settings(void *data) /* 0x00409390 */
{struct PharaohWindowsCityUi *u=data;editor_dialog_select(u);editor_dialog_navigate(u,pharaoh_editor_open_settings);}
static void editor_dialog_climate(void *data) /* 0x00408BC0 */
{struct PharaohWindowsCityUi *u=data;editor_dialog_select(u);editor_dialog_modal(u,pharaoh_editor_cycle_palette);}
static void editor_dialog_events(void *data) /* 0x00409130 */
{struct PharaohWindowsCityUi *u=data;editor_dialog_select(u);editor_dialog_small(u,pharaoh_small_button_open_editor_event_list);}
static void editor_dialog_enemy(void *data) /* 0x00408B80 */
{struct PharaohWindowsCityUi *u=data;editor_dialog_select(u);editor_dialog_modal(u,pharaoh_editor_open_word_selection);}
static void editor_dialog_gods(void *data) /* 0x00409140 */
{struct PharaohWindowsCityUi *u=data;editor_dialog_select(u);editor_dialog_small(u,pharaoh_small_button_open_editor_gods);}
static void editor_dialog_buildings(void *data) /* 0x00408CD0 */
{struct PharaohWindowsCityUi *u=data;editor_dialog_select(u);editor_dialog_navigate(u,pharaoh_editor_open_allowed_buildings);}
static void editor_dialog_goals(void *data) /* 0x00408F00 */
{struct PharaohWindowsCityUi *u=data;editor_dialog_select(u);editor_dialog_navigate(u,pharaoh_editor_open_win_criteria);}
static void editor_dialog_flood(void *data) /* 0x00408C20 */
{struct PharaohWindowsCityUi *u=data;editor_dialog_select(u);editor_dialog_navigate(u,pharaoh_editor_open_flood);}
static void editor_dialog_open_play(void *data) /* 0x00408C00 */
{struct PharaohWindowsCityUi *u=data;editor_dialog_select(u);editor_dialog_modal(u,pharaoh_editor_toggle_option);}
/* Both arrows of 0x005C8EB8 run 0x00409430; the square input already wrote
   the record's parameter (1 back, 0 forward) to D3B198. */
static void editor_dialog_arrow(void *data,uint32_t token)
{
    (void)token;
    editor_dialog_navigate(data,pharaoh_editor_brief_image_cycle);
}
static void editor_dialog_tables_initialize(struct PharaohWindowsCityUi *u)
{
    /* 0x005763D8: eight 250 x 30 rows at x 200, y 36 + 40 * i, then the
       open-play row at 5,156..180,186; all release-triggered (3) with the
       empty right action 0x0051F780. Rows 0 and 1 carry parameter 1, the
       others 3. */
    static const PharaohGenericButtonAction rows[9]={editor_dialog_settings,
        editor_dialog_climate,editor_dialog_events,editor_dialog_enemy,editor_dialog_gods,
        editor_dialog_buildings,editor_dialog_goals,editor_dialog_flood,editor_dialog_open_play};
    for(int32_t i=0;i<9;++i) {
        const PharaohMenuRect bounds=i<8?(PharaohMenuRect){200,(int16_t)(36+40*i),450,
            (int16_t)(66+40*i)}:(PharaohMenuRect){5,156,180,186};
        u->editor_dialog_buttons[i]=(PharaohGenericButton){.bounds=bounds,
            .left_action=rows[i],.right_action=options_noop,
            .trigger=PHARAOH_GENERIC_BUTTON_TRIGGER_RELEASE,
            .primary_parameter=i<2?1:3,.secondary_parameter=0};
    }
    u->editor_dialog_buttons[9]=(PharaohGenericButton){.bounds={0,0,26704,29281},
        .left_action=options_noop,.right_action=options_noop,.trigger=0};
    /* 0x005C8EB8: images 19 and 21 at 8,344 and 32,344, size 24, trigger 4. */
    u->editor_dialog_arrows[0]=(PharaohSquareButtonRecord){8,344,19,24,0x00409430u,0,0,0,4,1u,0u};
    u->editor_dialog_arrows[1]=(PharaohSquareButtonRecord){32,344,21,24,0x00409430u,0,0,0,4,0u,0u};
    u->editor_dialog_ready=1;
}
/* 0x00426450 and 0x004D6740 over the rows at E38DA8 + 12, E38DA4 + 40;
   the result is 0x007056C8. */
static void editor_dialog_focus(struct PharaohWindowsCityUi *u,int32_t count)
{
    PharaohWindowsStartupHost *const h=u->host;
    if(!u->editor_dialog_ready) editor_dialog_tables_initialize(u);
    u->editor_dialog_focus=pharaoh_windows_city_ui_generic_focus(h,h->graphics.ui_origin_x+12,
        h->graphics.ui_origin_y+40,u->editor_dialog_buttons,count,WindowCity);
}
/* 0x004D87A9..0x004D884C: text field 5, the ten rows, then the arrows. */
static int32_t editor_dialog_input(struct PharaohWindowsCityUi *u,int32_t mouse_x,int32_t mouse_y)
{
    PharaohWindowsStartupHost *const h=u->host;
    const PharaohMouseUpdateState *const m=&h->game_input->mouse;
    pharaoh_text_input_activate(&h->text_input,EditorScenarioNameField); /* 0x004CC500 */
    editor_dialog_focus(u,EditorDialogButtonCount);
    const int32_t x=h->graphics.ui_origin_x+12,y=h->graphics.ui_origin_y+40;
    u->editor_dialog_input=(PharaohGenericButtonInputState){.origin_x=x,.origin_y=y,
        .cursor_x=mouse_x,.cursor_y=mouse_y,
        .left_down=m->left_button_down,.left_pressed=m->left_button_pressed,
        .left_released=m->left_button_released,.right_down=m->right_button_down,
        .right_pressed=m->right_button_pressed,.right_released=m->right_button_released,
        .action_context=u};
    if(pharaoh_generic_buttons_handle_mouse(&u->editor_dialog_input,u->editor_dialog_buttons,
           EditorDialogButtonCount)!=0) return 1;
    return pharaoh_windows_city_ui_square_input(h,x,y,u->editor_dialog_arrows,2,
        editor_dialog_arrow,u)!=0;
}
/* The leaves of 0x004138D0. The layout-aware 0x004D6250/0x004D62F0/
   0x004D63D0/0x004D65B0 take the UI origin, which places them at the plain
   0x004CCB30/0x004CCBB0/0x00536C30/0x00536A30 points. */
static void editor_settings_inner(void *p,int32_t x,int32_t y,int32_t w,int32_t h)
{
    struct PharaohWindowsCityUi *const u=p;
    window_inner(p,x,y,w,h,u->host->graphics.ui_origin_x,u->host->graphics.ui_origin_y);
}
static void editor_settings_cursor_reset(void *p) /* 0x004CC540 */
{
    struct PharaohWindowsCityUi *const u=p;
    pharaoh_text_cursor_reset(&u->host->text_input);
}
static void editor_settings_raw(void *p,const char *text,int32_t x,int32_t y,int32_t width,
    int32_t id,uint16_t color) /* 0x004CC720 */
{warning_text(p,(const uint8_t *)text,x,y,width,id,color);}
static void editor_settings_cursor(void *p,int32_t x,int32_t y,int32_t color) /* 0x00537140 */
{
    struct PharaohWindowsCityUi *const u=p;
    pharaoh_windows_startup_host_draw_text_caret(u->host,x,y,(uint16_t)color);
}
static void editor_settings_border(void *p,int32_t style,int32_t x,int32_t y,int32_t w,
    int32_t h,uint32_t focused)
{
    struct PharaohWindowsCityUi *const u=p;
    window_border(p,style,x,y,w,h,(int32_t)focused,u->host->graphics.ui_origin_x,
        u->host->graphics.ui_origin_y);
}
static void editor_settings_centered(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t id,uint16_t color)
{
    struct PharaohWindowsCityUi *const u=p;
    centered(p,group,entry,x,y,width,id,color,u->host->graphics.ui_origin_x,
        u->host->graphics.ui_origin_y);
}
static void editor_settings_text(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t id,uint16_t color)
{
    struct PharaohWindowsCityUi *const u=p;
    window_text(p,group,entry,x,y,id,color,u->host->graphics.ui_origin_x,
        u->host->graphics.ui_origin_y);
}
static void draw_editor_dialog(struct PharaohWindowsCityUi *u)
{
    PharaohWindowsStartupHost *const h=u->host;
    PharaohScenarioMetadata *const m=editor_metadata(u);
    if(m==NULL) return;
    if(!u->editor_dialog_ready) editor_dialog_tables_initialize(u);
    const PharaohScenarioSettingsState s={&h->graphics.ui_origin_x,&h->graphics.ui_origin_y,
        m->title,&h->bitmap_center_offset,&u->editor_dialog_focus,
        (const uint32_t *)(const void *)&m->saved_difficulty,&m->open_play,&m->enemy_kind,
        &m->brief_image,
        (const int32_t *)(const void *)&h->sprite_tags[BriefImageTag].image_index,
        (const int32_t *)(const void *)&h->sprite_tags[BriefImageLateTag].image_index,
        (const int32_t *)(const void *)&h->sprite_tags[NormalFontTag].image_index,
        (const int32_t *)(const void *)&h->sprite_tags[InputFontTag].image_index};
    const PharaohScenarioSettingsOperations o={.user_data=u,.panel=window_panel,
        .inner_panel=editor_settings_inner,.cursor_reset=editor_settings_cursor_reset,
        .raw_centered=editor_settings_raw,.cursor=editor_settings_cursor,
        .border=editor_settings_border,.centered=editor_settings_centered,
        .text=editor_settings_text,.image=sprite};
    pharaoh_scenario_settings_draw(&s,&o); /* 0x004138D0 */
    options_square_buttons(u,h->graphics.ui_origin_x+12,h->graphics.ui_origin_y+40,
        u->editor_dialog_arrows,2); /* 0x004256A0 over 0x005C8EB8 */
}
/* ---- The select list (windows 0x0F and 0x48) ---------------------------- */
enum { SelectNormalFontTag=635, SelectTitleFontTag=640, SelectSmallFontTag=634,
       SelectTargetByte=1, SelectUseNewMap=2, SelectLargestMapSize=5 };
static void editor_select_unbound(struct PharaohWindowsCityUi *u,const char *what)
{
    if(u->editor_select_logged!=0) return;
    u->editor_select_logged=1;
    char line[128];
    (void)snprintf(line,sizeof(line),"LostTomb: select list choose skips: %s unbound\n",what);
    pharaoh_windows_diagnostic_log(line);
}
static int32_t editor_select_food_kinds(void *data) /* 0x00443710 */
{
    struct PharaohWindowsCityUi *const u=data;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(u->scene);
    return pharaoh_empire_count_food_kinds(
        (const PharaohEmpireObjectRecord *)(const void *)saved->view.empire_objects);
}
/* 0x004DE430 with, for the editor flag 1, 0x00444B10 and 0x004BB090: the
   custom-scenario host runs the three in that order. */
static void editor_select_map_reset(void *data,int32_t size)
{
    struct PharaohWindowsCityUi *const u=data;
    (void)pharaoh_windows_editor_new_map(size,u->host->editor_flag_605a3c==1);
    u->host->graphics.redraw_requested=1;
}
static void editor_select_ran_with_reset(void *data){(void)data;}
static uint8_t editor_resource_available(void *data,int32_t resource); /* 0x00442870 */
static void editor_warning(void *data,int32_t text); /* 0x005344C0 */
/* The left action 0x00403950 of every list button; 0x004261D0 published the
   button's parameter first. The empire editor's food rows (window 0x48)
   check the food rules against the selected object 0x0077591C. */
static void editor_select_choose(void *data)
{
    struct PharaohWindowsCityUi *const u=data;
    PharaohWindowsStartupHost *const h=u->host;
    PharaohWindowsEditorSelectList *const l=pharaoh_windows_editor_select_list();
    h->button_parameter=u->editor_select_input.selected_primary_parameter;
    h->button_secondary_parameter=u->editor_select_input.selected_secondary_parameter;
    if(l->use==SelectUseNewMap&&
       !pharaoh_windows_editor_new_map_bound()) {
        editor_select_unbound(u,"the new map reset 0x004DE430");
        return;
    }
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(u->scene);
    if(saved==NULL) return;
    const PharaohEditorSelectChooseState s={.heading=&l->heading,
        .button_parameter=&h->button_parameter,.rows=&l->rows,.has_footer=&l->has_footer,
        .target_kind=&l->target_kind,.current_window=u->current_window,
        .selected_object=&pharaoh_windows_editor_cells()->empire_object,
        .objects=(PharaohEmpireObjectRecord *)(void *)saved->view.empire_objects,
        .items=l->items,.target8=&l->target8,.target16=&l->target16,.target32=&l->target32,
        .text_base=&l->text_base,.use=&l->use,.new_map_size=&l->new_map_size,
        .editor_flag=(const int32_t *)(const void *)&h->editor_flag_605a3c,
        .previous_window=&l->previous_window,
        .window_refresh_interval=&l->window_refresh_interval,
        .redraw=&h->graphics.redraw_requested,.on_choose=&l->on_choose};
    const PharaohEditorSelectChooseOperations o={.user_data=u,
        .count_food_kinds=editor_select_food_kinds,.resource_available=editor_resource_available,
        .warning=editor_warning,.map_reset=editor_select_map_reset,
        .record_pool_clear=editor_select_ran_with_reset,
        .walkers_reset=editor_select_ran_with_reset};
    pharaoh_editor_select_list_choose(&s,&o);
    h->current_window_id=*u->current_window;
}
static void editor_select_none(void *data){(void)data;} /* 0x0051F780 */
/* The draw 0x00530D70's footer leaves: 0x00426450, 0x004D6740, 0x004261D0. */
static int32_t editor_select_focus_button(void *p,int32_t x,int32_t y,PharaohGenericButton *b,
    int32_t count,int32_t ox,int32_t oy)
{
    struct PharaohWindowsCityUi *const u=p;
    const PharaohMouseUpdateState *const m=&u->host->game_input->mouse;
    (void)ox;(void)oy;
    return pharaoh_generic_buttons_get_focus(x,y,b,count,m->logical_x,m->logical_y,
        &u->info_generic_focus);
}
static int32_t editor_select_layout_button(void *p,int32_t x,int32_t y,PharaohGenericButton *b,
    int32_t count,int32_t hit)
{
    struct PharaohWindowsCityUi *const u=p;
    u->info_button_layout.window_key=*u->current_window;
    u->info_button_layout.window_seven_layout_base=u->window_seven_key;
    u->info_button_layout.highlight_mode=u->highlight.edit_mode;
    return pharaoh_ui_layout_buttons(&u->info_button_layout,&u->info_button_layout_operations,
        x,y,b,count,hit);
}
static PharaohGenericButtonInputState editor_select_mouse(struct PharaohWindowsCityUi *u,
    int32_t x,int32_t y)
{
    const PharaohMouseUpdateState *const m=&u->host->game_input->mouse;
    return (PharaohGenericButtonInputState){.origin_x=x,.origin_y=y,
        .cursor_x=m->logical_x,.cursor_y=m->logical_y,
        .left_down=m->left_button_down,.left_pressed=m->left_button_pressed,
        .left_released=m->left_button_released,.right_down=m->right_button_down,
        .right_pressed=m->right_button_pressed,.right_released=m->right_button_released,
        .action_context=u};
}
static int32_t editor_select_handle_button(void *p,int32_t x,int32_t y,PharaohGenericButton *b,
    int32_t count)
{
    struct PharaohWindowsCityUi *const u=p;
    PharaohGenericButtonInputState input=editor_select_mouse(u,x,y);
    return pharaoh_generic_buttons_handle_mouse(&input,b,count);
}
/* 0x00530D70 at the list's 0x00605954/0x0060594C, split at 0x00605950. */
static void draw_editor_select_list(struct PharaohWindowsCityUi *u)
{
    PharaohWindowsStartupHost *const h=u->host;
    PharaohWindowsEditorSelectList *const l=pharaoh_windows_editor_select_list();
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(u->scene);
    if(saved==NULL) return;
    const PharaohSelectionListLive c={
        .draw={.origin_x=&h->graphics.ui_origin_x,.origin_y=&h->graphics.ui_origin_y,
            .focus=&u->editor_select_focus,
            .normal_font=(const int32_t *)(const void *)&h->sprite_tags[SelectNormalFontTag].image_index,
            .title_font=(const int32_t *)(const void *)&h->sprite_tags[SelectTitleFontTag].image_index,
            .small_font=(const int32_t *)(const void *)&h->sprite_tags[SelectSmallFontTag].image_index,
            .user=u,.panel=window_panel,.language=window_text,.centered=window_centered},
        .count=&l->count,.columns=&l->columns,.has_footer=&l->has_footer,
        .footer_entry=&l->footer_entry,.group=&l->language_group,.base_entry=&l->text_base,
        .special_mode=(const int32_t *)(const void *)&h->editor_flag_605a3c,
        .empire_index=&pharaoh_windows_editor_cells()->empire_object,
        .suppress_highlight=&l->heading,.entries=l->items,
        .entry_buttons=l->buttons.generic,.footer_button=&u->editor_select_footer,
        .empire_objects=(const PharaohEmpireHitObject *)(const void *)saved->view.empire_objects,
        .special_entries=(const int32_t (*)[2])(const void *)pharaoh_empire_luxury_goods_text,
        .focus_button=editor_select_focus_button,.layout_button=editor_select_layout_button,
        .handle_button=editor_select_handle_button,.border=window_border,
        .centered_rect=window_centered_rect};
    pharaoh_ui_selection_list_live(&c,l->x,l->y,l->rows);
}
/* 0x004D8310 windows 0x0F/0x48: a right press returns to 0x00605958 and
   clears 0x00605A58; otherwise the generic buttons at the list origin. */
static int32_t editor_select_list_input(struct PharaohWindowsCityUi *u)
{
    PharaohWindowsStartupHost *const h=u->host;
    PharaohWindowsEditorSelectList *const l=pharaoh_windows_editor_select_list();
    if(h->game_input->mouse.right_button_pressed!=0) {
        const uint8_t next=(uint8_t)l->previous_window;
        l->has_footer=0;
        *u->current_window=next;
        h->current_window_id=next;
        h->graphics.redraw_requested=1;
        return 1;
    }
    for(int32_t i=0;i<l->count&&i<PHARAOH_EDITOR_SELECT_LIST_CAPACITY;++i) {
        l->buttons.generic[i].left_action=editor_select_choose;  /* 0x00403950 */
        l->buttons.generic[i].right_action=editor_select_none;   /* 0x0051F780 */
    }
    const int32_t hit=editor_select_focus_button(u,l->x,l->y,l->buttons.generic,l->count,0,0);
    u->editor_select_focus=editor_select_layout_button(u,l->x,l->y,l->buttons.generic,
        l->count,hit);
    u->editor_select_input=editor_select_mouse(u,l->x,l->y);
    (void)pharaoh_generic_buttons_handle_mouse(&u->editor_select_input,l->buttons.generic,
        l->count);
    return 1;
}
/* The editor windows and their native right-press return of 0x004D8310
   (flag E38DF7). The event window 0x18 (draw 0x0044AAF0) has no host draw;
   its return 0x00448CF0 goes to the window the list stored. */
static int32_t editor_window_back(uint8_t window,uint8_t *back)
{
    switch(window) {
    case WindowEditorStartYear: *back=WindowEditorSettings; return 1;
    case WindowEditorMonuments: *back=WindowEditorWinCriteria; return 1;
    case WindowEditorFlood: case WindowEditorAllowedBuildings: case WindowEditorWinCriteria:
    case WindowEditorSettings: case WindowEditorGods: case WindowEditorEventList:
        *back=WindowCity; return 1;
    case WindowEditorEvent: case WindowNumericInput:
        *back=WindowCity; return 1;
    case WindowEditorTradeAmounts: case WindowEditorTradePrices:
        *back=WindowEditorEmpireMap; return 1;
    case WindowSelectList: case WindowSelectListAlt: /* back to 0x00605958 */
        *back=(uint8_t)pharaoh_windows_editor_select_list()->previous_window; return 1;
    default: return 0;
    }
}
int32_t pharaoh_windows_city_ui_owns_editor_window(uint8_t window)
{
    uint8_t back;
    return editor_window_back(window,&back);
}
int32_t pharaoh_windows_city_ui_editor_window_input(PharaohWindowsStartupHost *h)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    uint8_t back=WindowCity;
    if(u==NULL||h->game_input==NULL||u->current_window==NULL||u->editor_flag==NULL||
       *u->editor_flag==0||!editor_window_back(*u->current_window,&back)) return 0;
    const uint8_t w=*u->current_window;
    if(w==WindowSelectList||w==WindowSelectListAlt) return editor_select_list_input(u);
    if(h->game_input->mouse.right_button_pressed!=0) {
        back=editor_panel_back(u,w);
        *u->current_window=back;
        h->current_window_id=back;
        h->graphics.redraw_requested=1;
        return 1;
    }
    if(editor_panel_frame_input(u)!=0) return 1;
    if(u->editor_window_logged[w]==0) {
        char line[128];
        u->editor_window_logged[w]=1;
        (void)snprintf(line,sizeof(line),
            "LostTomb: editor window %u has no host draw or buttons yet\n",(unsigned)w);
        pharaoh_windows_diagnostic_log(line);
    }
    return 1;
}
/* ---- Overlay menu (window 8) ------------------------------------------- */
/* 0x00576180 maps the focused row to its submenu id; 0x00405170 counts the
   id's row of 0x005CF75C. Row 0 is unused (373) and ids 0 hold no entries. */
static const int32_t overlay_submenu_ids[11]={373,0,0,0,1,2,3,4,5,0,0};
static void overlay_menu_select(struct PharaohWindowsCityUi *u,int32_t submenu)
{
    PharaohWindowsStartupHost *const h=u->host;
    /* 0x004261D0 published the row's parameter in D3B198 before the action. */
    h->button_parameter=u->overlay_input.selected_primary_parameter;
    /* Both actions end with the tomb refresh 0x00547A60 of the city. */
    const PharaohOverlayMenuSelectContext c={&h->button_parameter,&u->overlay_submenu,
        pharaoh_mission_scene_current_overlay(u->scene),
        pharaoh_mission_scene_previous_overlay(u->scene),u->current_window,
        &h->graphics.redraw_requested,pharaoh_windows_city_keys_tomb_overlay()};
    if(submenu) pharaoh_overlay_menu_select_submenu_row(&c);
    else pharaoh_overlay_menu_select_row(&c);
    h->current_window_id=*u->current_window;
}
static void overlay_row_action(void *data) /* 0x00409DA0 */
{overlay_menu_select(data,0);}
static void overlay_submenu_row_action(void *data) /* 0x00409E00 */
{overlay_menu_select(data,1);}
static void overlay_menu_tables_initialize(struct PharaohWindowsCityUi *u)
{
    for(int16_t i=0;i<10;++i) {
        options_row(&u->overlay_rows[i],0,(int16_t)(i*24),160,(int16_t)(i*24+24),
            overlay_row_action,i);
        options_row(&u->overlay_sub_rows[i],0,(int16_t)(i*24),160,(int16_t)(i*24+24),
            overlay_submenu_row_action,i);
    }
    u->overlay_ready=1;
}
static int32_t overlay_menu_buttons(struct PharaohWindowsCityUi *u,int32_t x,int32_t y,
    PharaohGenericButton *rows,int32_t count,int32_t mouse_x,int32_t mouse_y)
{
    const PharaohMouseUpdateState *const m=&u->host->game_input->mouse;
    u->overlay_input=(PharaohGenericButtonInputState){.origin_x=x,.origin_y=y,
        .cursor_x=mouse_x,.cursor_y=mouse_y,
        .left_down=m->left_button_down,.left_pressed=m->left_button_pressed,
        .left_released=m->left_button_released,.right_down=m->right_button_down,
        .right_pressed=m->right_button_pressed,
        .right_released=m->right_button_released,.action_context=u};
    return pharaoh_generic_buttons_handle_mouse(&u->overlay_input,rows,count);
}
/* Native 0x004D8C00, the window 8 case of the city input dispatcher. */
int32_t pharaoh_windows_city_ui_overlay_menu_input(PharaohWindowsStartupHost *h,
    int32_t mouse_x,int32_t mouse_y)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||h->game_input==NULL||u->current_window==NULL||
       *u->current_window!=WindowCityOverlayMenu) return 0;
    if(!u->overlay_ready) overlay_menu_tables_initialize(u);
    const PharaohMouseUpdateState *const m=&h->game_input->mouse;
    if(m->right_button_pressed!=0) { /* E38DF7 */
        *u->current_window=WindowCity;
        h->current_window_id=WindowCity;
        h->graphics.redraw_requested=1;
        return 1;
    }
    const int32_t x=*u->content.sidebar_x-170,y=u->build_popup_y_offset+32; /* F53F64, 7056E8 */
    u->overlay_focus=pharaoh_windows_city_ui_generic_focus(h,x,y,u->overlay_rows,10,
        WindowCityOverlayMenu);
    if(overlay_menu_buttons(u,x,y,u->overlay_rows,10,mouse_x,mouse_y)!=0) return 1;
    PharaohOverlaySubmenuState s={u->overlay_focus,u->overlay_sub_focus,
        (int32_t)m->current_time,u->overlay_focus_tick,overlay_submenu_ids,
        pharaoh_overlay_menu_submenus,u->overlay_submenu_index,
        u->overlay_submenu_open,u->overlay_submenu_count};
    (void)pharaoh_overlay_menu_handle_submenu(&s); /* 0x00409E40 */
    u->overlay_focus_tick=s.last_focus_tick;u->overlay_submenu_index=s.submenu_index;
    u->overlay_submenu_open=s.submenu_open;u->overlay_submenu_count=s.submenu_count;
    u->overlay_submenu=s.submenu_open;
    if(u->overlay_submenu!=0) {
        const int32_t sx=*u->content.sidebar_x-348,sy=y+u->overlay_submenu_index*24;
        u->overlay_sub_focus=pharaoh_windows_city_ui_generic_focus(h,sx,sy,
            u->overlay_sub_rows,u->overlay_submenu_count,WindowCityOverlayMenu);
        (void)overlay_menu_buttons(u,sx,sy,u->overlay_sub_rows,u->overlay_submenu_count,
            mouse_x,mouse_y);
    }
    return 1;
}
/* Native 0x005208F0 over the build popup's label renderer. */
static void draw_overlay_menu(struct PharaohWindowsCityUi *u)
{
    PharaohWindowsStartupHost *const h=u->host;
    PharaohPanelExtensions *const p=&u->overlay_draw;
    *p=(PharaohPanelExtensions){.text=&u->text,.popup=&u->build_popup,.image=u->images,
        .resolve_font=extension_font,.font_context=u,
        .origin_x=u->topbar.origin_x,.origin_y=u->topbar.origin_y,
        .focused=&u->overlay_focus,
        .font_normal=(const int32_t *)(const void *)&h->sprite_tags[635].image_index, /* F56F8C */
        .popup_right=u->content.sidebar_x,.popup_left=u->content.collapsed_x,
        .popup_side=&u->collapsed,.popup_y=&u->build_popup_y_offset,
        .submenu=&u->overlay_submenu,.submenu_row=&u->overlay_submenu_index,
        .submenu_count=&u->overlay_submenu_count,.submenu_focus=&u->overlay_sub_focus,
        .popup_labels=pharaoh_overlay_menu_rows,
        .submenu_labels=pharaoh_overlay_menu_submenus[0],
        .submenu_arrow=(const int32_t *)(const void *)&h->sprite_tags[427].image_index}; /* F5690C */
    pharaoh_ui_build_menu_labels(p);
}
static void resource_number_centered(void *data,int32_t value,char prefix,const char *suffix,
    int32_t x,int32_t y,int32_t width,int32_t font_id,uint16_t color) /* 0x004CCE90 */
{
    struct PharaohWindowsCityUi *const u=data;
    pharaoh_windows_city_ui_draw_number_centered(u->host,value,prefix,suffix,x,y,width,font_id,
        color);
}
static void resource_amount(void *data,int32_t group,int32_t entry,int32_t value,int32_t x,
    int32_t y,int32_t font_id,uint16_t color) /* 0x004CCC30 */
{
    struct PharaohWindowsCityUi *const u=data;
    pharaoh_windows_city_ui_draw_amount(u->host,group,entry,value,x,y,font_id,color);
}
static void resource_scroll_draw(void *data) /* 0x0055A060 */
{
    struct PharaohWindowsCityUi *const u=data;
    if(u->resource_scroll!=NULL) pharaoh_ui_player_list_scroll_draw(u->resource_scroll);
}
int32_t pharaoh_windows_city_ui_bind_resource_list(PharaohWindowsStartupHost *h,
    PharaohResourceListLive *c,PharaohPlayerListScroll *scroll)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||u->images==NULL||h->game_input==NULL||c==NULL||scroll==NULL) return 0;
    scroll->drawing=u->images;u->resource_scroll=scroll;
    c->square_focus=resource_square_focus;c->square_input=resource_square_input;
    c->square_draw=resource_square_draw;c->number_centered=resource_number_centered;
    c->amount=resource_amount;c->finish=resource_scroll_draw;
    return 1;
}

/* Advisor page 11 footer 0x00528F10: text owners and the border 0x005292B0. */
static void festival_multiline(void *data,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font_id,uint16_t color,int32_t origin_x,int32_t origin_y) /* 0x004D6160 */
{
    struct PharaohWindowsCityUi *const u=data;
    pharaoh_windows_city_ui_draw_multiline(u->host,group,entry,x,y,width,font_id,color,origin_x,
        origin_y);
}
static void festival_tail(void *data) /* 0x005292B0 */
{
    struct PharaohWindowsCityUi *const u=data;
    if(u->festival_border!=NULL) pharaoh_info_draw_secondary_border(u->festival_border);
}
int32_t pharaoh_windows_city_ui_bind_festival(PharaohWindowsStartupHost *h,
    PharaohAdvisorFestivalLive *festival,PharaohAdditionalBorderBindings *border)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||u->images==NULL||festival==NULL||border==NULL) return 0;
    border->border=&u->info_layout;u->festival_border=border;
    festival->amount=resource_amount;festival->multiline=festival_multiline;
    festival->festival_tail=festival_tail;
    return 1;
}

void pharaoh_windows_city_ui_draw_god_help(PharaohWindowsStartupHost *h,
    const int32_t *button_parameter,const int32_t *panel_x,const int32_t *panel_y)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||u->images==NULL) return;
    const int32_t *const font_id=(const int32_t *)(const void *)&h->sprite_tags[635].image_index; /* F56F8C */
    const PharaohBitmapFont *const f=font(u,*font_id);
    if(f==NULL) return;
    const uint32_t format=h->graphics.surface_context.pixel_format==1?0x565u:0x555u;
    const PharaohUnitPanelLiveContext unit={.pixels=target(u),.pixel_format=&format,
        .pixel_read_scratch=&u->pixel_read_scratch};
    const PharaohHelpPanelLive c={.button_parameter=button_parameter,.panel_x=panel_x,
        .panel_y=panel_y,.origin_x=&h->graphics.ui_origin_x,.origin_y=&h->graphics.ui_origin_y,
        .font_id=font_id,.font=f,.unit_panel=&unit,.frame=&u->info_outer,.layout=&u->info_layout,
        .wrapped=&u->info_catalog,.text=&u->text};
    pharaoh_help_panel_draw_live(&c);
}

/* Advisor page 13 (0x0052C570): number in a rect 0x004CD290 and the IDIV fault. */
static void summary_number_rect(void *data,int32_t value,int32_t prefix,const char *suffix,
    const int16_t *rect,int32_t font_id,int32_t color,int32_t dx,int32_t dy) /* 0x004CD290 */
{
    struct PharaohWindowsCityUi *const u=data;
    const PharaohWindowsStartupHost *const h=u->host;
    window_number(u,value,(char)prefix,suffix,rect[0]+h->graphics.ui_origin_x+dx,
        rect[1]+h->graphics.ui_origin_y+dy,font_id,(uint16_t)color,h->graphics.ui_origin_x,
        h->graphics.ui_origin_y);
}
static void summary_divide_fault(void *data)
{
    struct PharaohWindowsCityUi *const u=data;
    if(u->summary_fault_reported) return;
    u->summary_fault_reported=1;
    OutputDebugStringA("LostTomb: city summary page hit the native IDIV fault; drawing stopped\n");
}
int32_t pharaoh_windows_city_ui_bind_summary(PharaohWindowsStartupHost *h,
    PharaohCitySummaryLive *summary)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||u->images==NULL||summary==NULL) return 0;
    summary->number_rect=summary_number_rect;summary->divide_fault=summary_divide_fault;
    summary->multiline=festival_multiline; /* 0x004D6160 */
    return 1;
}

/* Advisor page 14 background 0x0052B520: panel, layout, text and its three fonts. */
int32_t pharaoh_windows_city_ui_bind_advisor_panel(PharaohWindowsStartupHost *h,
    PharaohAdvisorPanelLive *c)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||u->images==NULL||c==NULL||c->font_title_id==NULL||c->font_small_id==NULL||
        c->font_body_id==NULL) return 0;
    c->font_title=font(u,*c->font_title_id);c->font_small=font(u,*c->font_small_id);
    c->font_body=font(u,*c->font_body_id);
    if(c->font_title==NULL||c->font_small==NULL||c->font_body==NULL) return 0;
    c->graphics=&u->graphics;c->drawing=u->images;c->panel=&u->info_outer;
    c->layout=&u->info_layout;c->text=&u->text;
    return 1;
}

uint8_t *pharaoh_windows_city_ui_show_all_cell(PharaohWindowsStartupHost *h)
{
    struct PharaohWindowsCityUi *const u = h != NULL ? h->city_ui : NULL;
    return u != NULL ? &u->show_all : NULL;
}

const int32_t *pharaoh_windows_city_ui_collapsed_cell(PharaohWindowsStartupHost *h)
{
    const struct PharaohWindowsCityUi *const u = h != NULL ? h->city_ui : NULL;
    return u != NULL ? &u->collapsed : NULL;
}

PharaohBuildingInfoLiveState *pharaoh_windows_city_ui_info_state(PharaohWindowsStartupHost *h)
{
    struct PharaohWindowsCityUi *const u = h != NULL ? h->city_ui : NULL;
    return u != NULL ? &u->info_state : NULL;
}

/* The text owners of the debug panels 0x00534610/0x00534DF0/0x00535080/
   0x00536120: the city UI text layout, the centered drawing over the small
   font 0x00F56F84 and the label blocks over the panel images 0x00F56494. */
int32_t pharaoh_windows_city_ui_bind_debug_text(PharaohWindowsStartupHost *h,
    PharaohDebugInfoText *text,PharaohBitmapTextCenteredNativeContext *centered,
    PharaohPanelBlocksContext *panel)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||u->images==NULL||text==NULL||centered==NULL||panel==NULL) return 0;
    const PharaohBitmapFont *const small=font(u,(int32_t)h->sprite_tags[634].image_index);
    if(small==NULL) return 0;
    *centered=(PharaohBitmapTextCenteredNativeContext){small,u->text.drawing,
        u->text.glyph_map,u->text.center_offset};
    *panel=(PharaohPanelBlocksContext){.animations=u->label_animations,
        .image_base=(const int32_t *)(const void *)&h->sprite_tags[284].image_index,
        .opening_frames=pharaoh_label_opening_frames,.draw_x=&u->build_label_cells[0],
        .draw_y=&u->build_label_cells[1],
        .current_image=(uint32_t *)(void *)&u->build_label_cells[2],.drawing=u->images};
    *text=(PharaohDebugInfoText){.ui=&u->text,.centered=centered,.small_font=small,
        .small_image=(const int32_t *)(const void *)&h->sprite_tags[634].image_index,
        .normal_image=(const int32_t *)(const void *)&h->sprite_tags[635].image_index,
        .origin_x=&h->graphics.ui_origin_x,.origin_y=&h->graphics.ui_origin_y,.panel=panel};
    return 1;
}

void pharaoh_windows_city_ui_clear_warnings(PharaohWindowsStartupHost *h) /* 0x004E2AB0 */
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||u->warning_clear.warnings==NULL||u->warning_clear.warning_state==NULL||
       u->warning_clear.warning_positions==NULL) return;
    /* 0x004E2AB0 reads 0x00E38DB0 live: a display mode change precedes it. */
    u->warning_clear.screen_width=h->graphics.screen_width;
    pharaoh_city_warning_clear_all(&u->warning_clear);
}
void pharaoh_windows_city_ui_run_info_action(PharaohWindowsStartupHost *h,uint32_t native_token)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u!=NULL) pharaoh_building_info_action_bindings_run_keyed(&u->info_actions,native_token);
}
/* ---- Editor windows 0x0E/0x16/0x19/0x1B/0x1C/0x25/0x27/0x46/0x4B ----------
   0x004D75D0 draws each window's panel over the frozen city (background case
   1); 0x004D8310 returns on a right press and otherwise runs the window's
   generic buttons at the UI origin plus the window's offset. */
/* The event window's buttons 0x005D9E20 by their left action. */
#define EDITOR_EVENT_BUTTONS(X) \
    X(PanelEventType,pharaoh_editor_event_type_button)                       /* 0x004498F0 */ \
    X(PanelEventMonth,pharaoh_editor_event_month_button)                     /* 0x00449C20 */ \
    X(PanelEventYear,pharaoh_editor_event_year_button)                       /* 0x00449DE0 */ \
    X(PanelEventItem,pharaoh_editor_event_item_button)                       /* 0x0044AA30 */ \
    X(PanelEventAmount,pharaoh_editor_event_amount_button)                   /* 0x00449F90 */ \
    X(PanelEventRoute,pharaoh_editor_event_route_button)                     /* 0x0044A2F0 */ \
    X(PanelEventLink,pharaoh_editor_event_link_button)                       /* 0x0044A3D0 */ \
    X(PanelEventTrigger,pharaoh_editor_event_trigger_button)                 /* 0x0044A470 */ \
    X(PanelEventMonths,pharaoh_editor_event_months_button)                   /* 0x0044A560 */ \
    X(PanelEventAttackTarget,pharaoh_editor_event_attack_target_button)      /* 0x0044A670 */ \
    X(PanelEventSender,pharaoh_editor_event_sender_button)                   /* 0x0044A4F0 */ \
    X(PanelEventInvader,pharaoh_editor_event_invader_button)                 /* 0x0044A140 */ \
    X(PanelEventSubtype,pharaoh_editor_event_subtype_button)                 /* 0x00449B60 */ \
    X(PanelEventPhrase,pharaoh_editor_event_phrase_button)                   /* 0x0044A5E0 */ \
    X(PanelEventReasonCompleted,pharaoh_editor_event_reason_completed_button) /* 0x0044A6F0 */ \
    X(PanelEventReasonRefused,pharaoh_editor_event_reason_refused_button)    /* 0x0044A790 */ \
    X(PanelEventReasonTooLate,pharaoh_editor_event_reason_too_late_button)   /* 0x0044A830 */ \
    X(PanelEventReasonDefeat,pharaoh_editor_event_reason_defeat_button)      /* 0x0044A8D0 */
#define EDITOR_EVENT_ENUM(kind,run) kind,
typedef enum EditorPanelAction {
    PanelNone,PanelStartYearEra,PanelStartYearInput,PanelFloodSeason,PanelFloodDuration,
    PanelFloodQuality,PanelPermission,PanelGodStatus,PanelTempleComplex,PanelSelectMonument,
    PanelBurialProvision,PanelMonumentEra,PanelEventSelect,PanelEventCreate,PanelEventDelete,
    PanelRatingToggle,PanelRatingEdit,PanelOpenMonuments,PanelSurvivalToggle,PanelSurvivalEdit,
    PanelDeadlineToggle,PanelDeadlineEdit,PanelPopulationToggle,PanelPopulationEdit,
    PanelOpenPlayToggle,PanelOpenPlayEdit,PanelHouseGoalEdit,PanelHouseLevelChoose,
    PanelSettingsStartYear,PanelInitialFunds,PanelPharaohGift,PanelMilestone,PanelInitialRank,
    PanelInterestRate,PanelCurrentPharaoh,PanelPharaohNumeral,PanelKeypadDigit,
    PanelKeypadConfirm,PanelKeypadCancel,PanelTradeAmount,PanelTradePrice,PanelTradePricesReset,
    EDITOR_EVENT_BUTTONS(EDITOR_EVENT_ENUM)
    PanelActionCount
} EditorPanelAction;
typedef struct EditorPanelRow {
    int16_t left,top,right,bottom;
    uint8_t action,trigger;
    int16_t primary,secondary;
} EditorPanelRow;
typedef struct EditorPanelWindow {
    uint8_t window,back;
    int16_t dx,dy; /* the buttons' offset from E38DA8/E38DA4 */
    uint8_t first,count;
} EditorPanelWindow;
enum { EditorPanelPress=PHARAOH_GENERIC_BUTTON_TRIGGER_PRESS,
       EditorPanelRelease=PHARAOH_GENERIC_BUTTON_TRIGGER_RELEASE,
       EditorPermissionRows=47,EditorPanelRowCount=258,EditorEventRows=30,EditorTradeAmountRows=16,EditorTradePriceRows=67,EditorNumericWindow=WindowNumericInput,
       EditorPanelEventRows=12,EditorPanelEventArrows=2,
       PanelTitleFontTag=640,PanelAltFontTag=636,PanelLabelFontTag=637,
       PanelHighlightFontTag=638,PanelResourceImageTag=713,PanelScrollImageTag=284,
       PanelSmallFontTag=634 };
/* 0x005C3368 (two of three rows used), 0x005C5E20, 0x005C5EB0, 0x005C6CD8,
   0x005C6F08, 0x005D9A90, 0x005C63D8, 0x005C5CD0 (ten of twelve rows set)
   and the keypad 0x005C4208; the right actions are all 0x0051F780. */
static EditorPanelRow editor_panel_rows[EditorPanelRowCount];
static const EditorPanelWindow editor_panel_windows[]={
    {WindowEditorStartYear,WindowEditorSettings,160,44,0,2},
    {WindowEditorFlood,WindowCity,0,80,2,3},
    {WindowEditorAllowedBuildings,WindowCity,16,32,5,EditorPermissionRows},
    {WindowEditorGods,WindowCity,0,0,52,20},
    {WindowEditorMonuments,WindowEditorWinCriteria,0,0,72,19},
    {WindowEditorEventList,WindowCity,0,0,91,14},
    {WindowEditorWinCriteria,WindowCity,16,32,105,18},
    {WindowEditorSettings,WindowCity,12,12,123,10},
    {EditorNumericWindow,0,0,0,133,12},
    /* 0x005C3488 and 0x005C3648. The native count of the prices is 69: its
       last two records are the bytes of the next table (a button 0,0-50,68
       whose action 0x005B01C2 is no function, and an empty one), unbound. */
    {WindowEditorTradeAmounts,WindowEditorEmpireMap,16,32,145,EditorTradeAmountRows},
    {WindowEditorTradePrices,WindowEditorEmpireMap,16,0,161,EditorTradePriceRows},
    /* 0x004D94C0: 0x005D9E20 at the UI origin; the right press runs 0x00448CF0. */
    {WindowEditorEvent,WindowCity,0,0,228,EditorEventRows}};
static void editor_panel_row(int32_t i,int32_t left,int32_t top,int32_t right,int32_t bottom,
    EditorPanelAction action,int32_t trigger,int32_t primary,int32_t secondary)
{
    editor_panel_rows[i]=(EditorPanelRow){(int16_t)left,(int16_t)top,(int16_t)right,
        (int16_t)bottom,(uint8_t)action,(uint8_t)trigger,(int16_t)primary,(int16_t)secondary};
}
static void editor_panel_rows_initialize(void)
{
    static const int16_t burial_resources[15]={1,8,10,13,15,17,18,19,20,23,24,25,26,28,30};
    static const uint8_t criteria[18]={PanelRatingToggle,PanelRatingEdit,PanelRatingToggle,
        PanelRatingEdit,PanelRatingToggle,PanelOpenMonuments,PanelRatingToggle,PanelRatingEdit,
        PanelSurvivalToggle,PanelSurvivalEdit,PanelDeadlineToggle,PanelDeadlineEdit,
        PanelPopulationToggle,PanelPopulationEdit,PanelOpenPlayToggle,PanelOpenPlayEdit,
        PanelHouseGoalEdit,PanelHouseLevelChoose};
    static const uint8_t settings[10]={PanelSettingsStartYear,PanelInitialFunds,
        PanelPharaohGift,PanelMilestone,PanelMilestone,PanelMilestone,PanelInitialRank,
        PanelInterestRate,PanelCurrentPharaoh,PanelPharaohNumeral};
    static const int16_t settings_top[10]={80,120,160,200,240,280,40,320,360,400};
    static const int16_t settings_primary[10]={1,1,1,0,1,2,1,1,1,1};
    editor_panel_row(0,30,56,130,86,PanelStartYearEra,EditorPanelPress,0,0);
    editor_panel_row(1,150,56,270,86,PanelStartYearInput,EditorPanelPress,0,0);
    for(int32_t i=0;i<3;++i)
        editor_panel_row(2+i,220,75+55*i,420,105+55*i,PanelFloodSeason+i,EditorPanelPress,1,0);
    /* The first column's rows 1..15 start 20 pixels above their drawn row. */
    for(int32_t i=0;i<EditorPermissionRows;++i) {
        const int32_t column=i<16?0:i<32?1:2,j=i-16*column,left=9+199*column;
        const int32_t top=column==0&&i>0?30+20*i:50+20*j;
        editor_panel_row(5+i,left,top,left+190,68+20*j,PanelPermission,EditorPanelPress,i+2,0);
    }
    for(int32_t i=0;i<10;++i) {
        editor_panel_row(52+i,100,70+24*i,200,90+24*i,PanelGodStatus,EditorPanelPress,i,i);
        editor_panel_row(62+i,205,70+24*i,300,90+24*i,PanelTempleComplex,EditorPanelPress,i,0);
    }
    for(int32_t i=0;i<3;++i)
        editor_panel_row(72+i,10,70+24*i,280,90+24*i,PanelSelectMonument,EditorPanelRelease,i,i);
    for(int32_t i=0;i<15;++i)
        editor_panel_row(75+i,375,25+25*i,600,50+25*i,PanelBurialProvision,EditorPanelRelease,
            burial_resources[i],2);
    editor_panel_row(90,10,22,280,42,PanelMonumentEra,EditorPanelRelease,0,0);
    for(int32_t i=0;i<EditorPanelEventRows;++i)
        editor_panel_row(91+i,32,46+24*i,500,66+24*i,PanelEventSelect,EditorPanelRelease,i,0);
    editor_panel_row(103,100,358,250,378,PanelEventCreate,EditorPanelPress,1,0);
    editor_panel_row(104,260,358,410,378,PanelEventDelete,EditorPanelPress,1,0);
    for(int32_t i=0;i<18;++i) {
        const int32_t top=i<14?140+40*(i/2):60+40*((i-14)/2);
        editor_panel_row(105+i,i&1?400:300,top,i&1?580:380,top+30,criteria[i],
            EditorPanelRelease,i<8?i/2:0,0);
    }
    for(int32_t i=0;i<10;++i)
        editor_panel_row(123+i,250,settings_top[i],450,settings_top[i]+30,settings[i],
            EditorPanelRelease,settings_primary[i],0);
    for(int32_t i=0;i<9;++i)
        editor_panel_row(133+i,5+30*(i%3),35+30*(i/3),30+30*(i%3),60+30*(i/3),
            PanelKeypadDigit,EditorPanelRelease,i+1,0);
    editor_panel_row(142,5,125,30,150,PanelKeypadDigit,EditorPanelRelease,0,0);
    editor_panel_row(143,35,125,90,150,PanelKeypadConfirm,EditorPanelRelease,1,0);
    editor_panel_row(144,5,155,120,180,PanelKeypadCancel,EditorPanelRelease,1,0);
    /* The amounts 0x00408290: two rows of eight 50-pixel cells. */
    for(int32_t i=0;i<EditorTradeAmountRows;++i) {
        const int32_t left=25+50*(i%8),top=i<8?90:150;
        editor_panel_row(145+i,left,top,left+50,top+22,PanelTradeAmount,EditorPanelPress,i,0);
    }
    /* The prices 0x0040CE70 (buy row 0, sell row 1; the resource row as the
       secondary parameter) in two bands, then the defaults 0x0040CEF0. */
    for(int32_t i=0;i<EditorTradePriceRows-1;++i) {
        const int32_t band=i<34?0:1,column=(i-34*band)/2;
        const int32_t left=34+35*column,top=80+75*band+25*(i&1);
        editor_panel_row(161+i,left,top,left+35,top+20,PanelTradePrice,EditorPanelPress,i&1,1+i/2);
    }
    editor_panel_row(227,450,205,570,240,PanelTradePricesReset,EditorPanelPress,0,0);
    /* The event window 0x005D9E20 (secondary parameters all 0). */
    static const struct {int16_t left,top,right,bottom;uint8_t action,trigger;int16_t primary;}
        event_rows[EditorEventRows]={
    {258,20,428,45,PanelEventType,EditorPanelPress,0},
    {64,60,114,85,PanelEventMonth,EditorPanelRelease,0},
    {40,125,140,167,PanelEventYear,EditorPanelRelease,0},
    {40,195,140,237,PanelEventYear,EditorPanelRelease,1},
    {180,72,310,97,PanelEventItem,EditorPanelRelease,0},
    {320,72,450,97,PanelEventItem,EditorPanelRelease,1},
    {460,72,590,97,PanelEventItem,EditorPanelRelease,2},
    {412,142,482,167,PanelEventAmount,EditorPanelRelease,0},
    {522,142,592,167,PanelEventAmount,EditorPanelRelease,1},
    {632,142,702,167,PanelEventAmount,EditorPanelRelease,2},
    {270,100,370,125,PanelEventRoute,EditorPanelRelease,0},
    {420,100,520,125,PanelEventRoute,EditorPanelRelease,1},
    {580,100,680,125,PanelEventRoute,EditorPanelRelease,2},
    {290,244,330,269,PanelEventLink,EditorPanelRelease,0},
    {290,276,330,301,PanelEventLink,EditorPanelRelease,1},
    {290,308,330,333,PanelEventLink,EditorPanelRelease,2},
    {290,340,330,365,PanelEventLink,EditorPanelRelease,3},
    {430,20,590,45,PanelEventTrigger,EditorPanelPress,0},
    {170,180,270,205,PanelEventMonths,EditorPanelRelease,0},
    {170,212,370,237,PanelEventAttackTarget,EditorPanelPress,0},
    {166,20,258,45,PanelEventSender,EditorPanelPress,0},
    {412,180,482,205,PanelEventInvader,EditorPanelRelease,0},
    {522,180,592,205,PanelEventInvader,EditorPanelRelease,1},
    {632,180,702,205,PanelEventInvader,EditorPanelRelease,2},
    {188,46,428,71,PanelEventSubtype,EditorPanelRelease,0},
    {472,212,592,237,PanelEventPhrase,EditorPanelRelease,0},
    {340,244,400,269,PanelEventReasonCompleted,EditorPanelRelease,0},
    {340,276,400,301,PanelEventReasonRefused,EditorPanelRelease,0},
    {340,308,400,333,PanelEventReasonTooLate,EditorPanelRelease,0},
    {340,340,400,365,PanelEventReasonDefeat,EditorPanelRelease,0},
    };
    for(int32_t i=0;i<EditorEventRows;++i)
        editor_panel_row(228+i,event_rows[i].left,event_rows[i].top,event_rows[i].right,
            event_rows[i].bottom,event_rows[i].action,event_rows[i].trigger,event_rows[i].primary,0);
}
static const EditorPanelWindow *editor_panel_window(uint8_t window)
{
    for(size_t i=0;i<sizeof(editor_panel_windows)/sizeof(editor_panel_windows[0]);++i)
        if(editor_panel_windows[i].window==window) return &editor_panel_windows[i];
    return NULL;
}
static PharaohSavedSceneStorage *editor_storage(struct PharaohWindowsCityUi *u)
{
    return u->scene!=NULL?(PharaohSavedSceneStorage *)(void *)
        pharaoh_mission_scene_storage(u->scene):NULL;
}
static void *editor_native(struct PharaohWindowsCityUi *u,PharaohSavedSceneNativeSymbol symbol,
    uint32_t bytes)
{
    PharaohSavedSceneStorage *const s=editor_storage(u);
    return s!=NULL?pharaoh_saved_scene_native_symbol(s,symbol,bytes):NULL;
}
static void editor_panel_log(struct PharaohWindowsCityUi *u,const char *what)
{
    if(u->editor_panel_logged!=0) return;
    u->editor_panel_logged=1;
    char line[160];
    (void)snprintf(line,sizeof(line),"LostTomb: editor window %u: %s unhosted\n",
        (unsigned)*u->current_window,what);
    pharaoh_windows_diagnostic_log(line);
}
/* 0x004264D0 with the callback 0x0051F780 and mode 1: the popup window
   returns to the editor window. */
static void editor_panel_popup(void *data,int32_t message)
{
    struct PharaohWindowsCityUi *const u=data;
    if(u->editor_popup!=NULL) {
        u->editor_popup(u->editor_popup_owner,message);
        u->host->current_window_id=*u->current_window;
        return;
    }
    char line[96];
    (void)snprintf(line,sizeof(line),"LostTomb: editor popup message %d not shown\n",
        (int)message);
    pharaoh_windows_diagnostic_log(line);
    (void)u;
}
/* 0x00442870 over the empire objects and the metadata permissions
   0x00784D32/0x00784D34. */
static uint32_t editor_sells(void *data,int32_t resource) /* 0x00443A80 */
{
    PharaohSavedSceneStorage *const s=editor_storage(data);
    return pharaoh_empire_any_city_sells_resource(
        (const PharaohEmpireObjectRecord *)(const void *)s->view.empire_objects,(uint32_t)resource);
}
static uint32_t editor_can_get(void *data,int32_t resource) /* 0x00443820 */
{
    PharaohSavedSceneStorage *const s=editor_storage(data);
    return pharaoh_empire_our_city_can_get_resource(
        (const PharaohEmpireObjectRecord *)(const void *)s->view.empire_objects,(uint32_t)resource);
}
static uint8_t editor_resource_available(void *data,int32_t resource)
{
    struct PharaohWindowsCityUi *const u=data;
    const PharaohScenarioMetadata *const m=editor_metadata(u);
    if(m==NULL||editor_storage(u)==NULL) return 0;
    const PharaohResourceAvailableContext c={.user_data=u,.sells=editor_sells,
        .can_get=editor_can_get,
        .allow_resource_0a=(const int16_t *)(const void *)&m->allowed_buildings[41],
        .allow_resource_1c=(const int16_t *)(const void *)&m->allowed_buildings[42]};
    return pharaoh_resource_available(&c,resource);
}
static int32_t editor_resource_available_int(void *data,int32_t resource)
{return editor_resource_available(data,resource);}
static uint8_t editor_monument_goods(void *data,int32_t definition) /* 0x0040C8B0 */
{
    const PharaohBuildingRequirementContext c={
        .rows=(const PharaohBuildingRequirementRow *)(const void *)pharaoh_monument_definitions,
        .user_data=data,.available=editor_resource_available};
    return pharaoh_building_requirements_met(&c,definition);
}
/* 0x005344C0 resolves its fonts without an owner argument. */
static struct PharaohWindowsCityUi *editor_warning_owner;
static const PharaohBitmapFont *editor_warning_font(int32_t id)
{return font(editor_warning_owner,id);}
/* 0x005344C0: the empire editor's warning header; its caller has switched
   to window 0x47, which a right click leaves. */
static void editor_warning(void *data,int32_t text)
{
    struct PharaohWindowsCityUi *const u=data;
    PharaohWindowsStartupHost *const h=u->host;
    editor_warning_owner=u;
    const PharaohDialogPanelBindings c={.origin_x=&h->graphics.ui_origin_x,
        .origin_y=&h->graphics.ui_origin_y,
        .title_font=(const int32_t *)(const void *)&h->sprite_tags[SelectSmallFontTag].image_index,
        .body_font=(const int32_t *)(const void *)&h->sprite_tags[SelectNormalFontTag].image_index,
        .panel=&u->info_outer,.text=&u->text,.font=editor_warning_font};
    pharaoh_ui_draw_dialog_header(&c,text);
}
/* 0x004F78A0 over the scene's monument progress owners. */
static long double editor_monument_sqrt(long double value) {return sqrtl(value);}
static double editor_monument_rating(void *data,int32_t maximum)
{
    struct PharaohWindowsCityUi *const u=data;
    PharaohSavedSceneStorage *const s=editor_storage(u);
    if(s==NULL||s->view.players==NULL) return 0.0;
    PharaohScenarioMetadata *const m=editor_metadata(u);
    PharaohMonumentGoalScoreLive c={.goal_text_ids=m->goal_definition_ids,
        .resource_goals=m->monument_required_amounts,
        .resource_delivered=m->monument_stored_amounts,
        .current_player=s->view.current_player,
        .slots=(const PharaohPlayerGoalSlotsLive *)(const void *)
            s->view.players->monument_definition_ids,
        .population=(const PharaohPlayerGoalPopulationLive *)(const void *)
            &s->view.players->sphinx_stage,
        .definitions=(const PharaohGoalDefinitionLive *)(const void *)pharaoh_monument_definitions,
        .sqrt_extended=editor_monument_sqrt};
    pharaoh_mission_scene_monument_goal_owners(u->scene,&c);
    return (double)pharaoh_monument_goal_score_live(&c,(uint8_t)maximum);
}
/* The window byte, the redraw byte and the numeric dialog's value copies. */
static void editor_numeric_enter(struct PharaohWindowsCityUi *u)
{
    PharaohEditorNumericDialog *const n=&u->editor_numeric;
    n->current_window=*u->current_window;
    n->redraw_requested=u->host->graphics.redraw_requested;
}
static void editor_numeric_leave(struct PharaohWindowsCityUi *u,uint8_t entry_window)
{
    PharaohEditorNumericDialog *const n=&u->editor_numeric;
    if(n->current_window!=entry_window) *u->current_window=n->current_window;
    if(n->redraw_requested!=0) u->host->graphics.redraw_requested=1;
    u->host->current_window_id=*u->current_window;
}
/* 0x00403790 for the owners that pass a value copy's field: the target is
   the matching metadata field. */
static void editor_numeric_show(struct PharaohWindowsCityUi *u,int32_t x,int32_t y,int32_t width,
    uint8_t *target8,int16_t *target16,int32_t *target32)
{
    const uint8_t entry=*u->current_window;
    editor_numeric_enter(u);
    pharaoh_editor_numeric_show(&u->editor_numeric,x,y,width,target8,target16,target32,
        PHARAOH_EDITOR_NUMERIC_PLAIN);
    editor_numeric_leave(u,entry);
}
static void editor_selection_open(struct PharaohWindowsCityUi *u,
    const PharaohSelectionPopupRequest *request)
{
    pharaoh_windows_editor_select_list_open(u->current_window,request);
    u->host->current_window_id=*u->current_window;
}
static PharaohScenarioMetadata *editor_panel_select(struct PharaohWindowsCityUi *u)
{
    u->host->button_parameter=u->editor_panel_input.selected_primary_parameter;
    u->host->button_secondary_parameter=u->editor_panel_input.selected_secondary_parameter;
    return editor_metadata(u);
}
/* Navigation owners with the numeric dialog and the flood settings. */
static void editor_panel_navigate(struct PharaohWindowsCityUi *u,
    void (*owner)(PharaohEditorNavigationState *))
{
    PharaohScenarioMetadata *const m=editor_panel_select(u);
    PharaohSavedSceneStorage *const s=editor_storage(u);
    if(m==NULL||s==NULL) return;
    const uint8_t entry=*u->current_window;
    editor_numeric_enter(u);
    PharaohEditorNavigationState n={.button_parameter=u->host->button_parameter,
        .milestones=m->rating_milestone_years,.current_screen=&u->editor_numeric.current_window,
        .redraw_requested=&u->editor_numeric.redraw_requested,
        .numeric_dialog=&u->editor_numeric,.flood=s->view.floodplain_settings,
        .start_year=&m->start_year,.brief_image=&m->brief_image};
    owner(&n);
    u->host->graphics.redraw_requested=1;
    editor_numeric_leave(u,entry);
}
/* The modal number owners write 0x007848F8, 0x00784C94 and 0x00784DDC
   through value copies. */
typedef struct EditorPanelModal {
    struct PharaohWindowsCityUi *u;
    PharaohScenarioMetadata *m;
    PharaohEditorModalState state;
} EditorPanelModal;
static void editor_panel_modal_number(void *data,int32_t x,int32_t y,int32_t width,
    uint8_t *target8,int16_t *target16,int32_t *target32,int32_t mode)
{
    EditorPanelModal *const c=data;
    (void)mode;
    if(target32==&c->state.first_number) target32=&c->m->initial_funds;
    else if(target32==&c->state.second_number) target32=&c->m->bailout_amount;
    else if(target32==&c->state.third_number) target32=&c->m->debt_interest_rate;
    editor_numeric_show(c->u,x,y,width,target8,target16,target32);
}
static void editor_panel_modal(struct PharaohWindowsCityUi *u,
    void (*owner)(PharaohEditorModalState *))
{
    EditorPanelModal c={.u=u,.m=editor_panel_select(u)};
    if(c.m==NULL) return;
    c.state=(PharaohEditorModalState){
        .window_x=(uint32_t)u->host->graphics.ui_origin_x,
        .window_y=(uint32_t)u->host->graphics.ui_origin_y,
        .first_number=c.m->initial_funds,.second_number=c.m->bailout_amount,
        .third_number=c.m->debt_interest_rate,.word_choice=c.m->enemy_kind,
        .palette=c.m->difficulty_level,.option_enabled=c.m->open_play,
        .redraw_requested=u->host->graphics.redraw_requested,
        .open_number=editor_panel_modal_number,.user_data=&c};
    owner(&c.state);
    if(c.state.redraw_requested!=0) u->host->graphics.redraw_requested=1;
}
/* The popup choice owners: the rank 0x00784B62 and the pharaoh name/numeral
   0x00784F08/0x00784F0C through value copies. */
typedef struct EditorPanelPopup {
    struct PharaohWindowsCityUi *u;
    PharaohScenarioMetadata *m;
    int32_t *pharaoh,*numeral;
    PharaohEditorPopupState state;
} EditorPanelPopup;
static void editor_panel_popup_selection(void *data,PharaohSelectionPopupRequest request)
{
    EditorPanelPopup *const c=data;
    if(request.word_destination==&c->state.word_choice)
        request.word_destination=&c->m->initial_rank;
    if(request.dword_destination==&c->state.alternate_choice)
        request.dword_destination=c->pharaoh;
    else if(request.dword_destination==&c->state.category_choice)
        request.dword_destination=c->numeral;
    PharaohWindowsEditorSelectList *const l=pharaoh_windows_editor_select_list();
    l->has_footer=(int32_t)c->state.selection_active;
    l->footer_entry=(int32_t)c->state.alternate_mode;
    editor_selection_open(c->u,&request);
}
static void editor_panel_choice(struct PharaohWindowsCityUi *u,
    void (*owner)(PharaohEditorPopupState *))
{
    EditorPanelPopup c={.u=u,.m=editor_panel_select(u)};
    if(c.m==NULL) return;
    c.pharaoh=&c.m->current_pharaoh;c.numeral=&c.m->player_title;
    PharaohWindowsEditorSelectList *const l=pharaoh_windows_editor_select_list();
    c.state=(PharaohEditorPopupState){.alternate_mode=(uint32_t)l->footer_entry,
        .selection_active=(uint32_t)l->has_footer,.word_choice=c.m->initial_rank,
        .alternate_choice=*c.pharaoh,.category_choice=*c.numeral,
        .redraw_requested=u->host->graphics.redraw_requested,
        .current_window=*u->current_window,.open_selection=editor_panel_popup_selection,
        .user_data=&c};
    owner(&c.state);
    u->host->graphics.redraw_requested=1;
}
/* The win criteria owners 0x00408F10..0x00409100 over value copies of the
   metadata goals. */
typedef struct EditorPanelOption {
    struct PharaohWindowsCityUi *u;
    PharaohScenarioMetadata *m;
    PharaohEditorOptionState state;
} EditorPanelOption;
static void editor_panel_option_selection(void *data,PharaohSelectionPopupRequest request)
{
    EditorPanelOption *const c=data;
    if(request.dword_destination==&c->state.selection_value)
        request.dword_destination=&c->m->house_level;
    editor_selection_open(c->u,&request);
}
static int32_t *editor_option_target(EditorPanelOption *c,int32_t *target)
{
    PharaohEditorOptionState *const s=&c->state;
    PharaohScenarioMetadata *const m=c->m;
    if(target==&s->dword_value) return &m->house_goal;
    if(target==&s->exclusive_first_value) return &m->survival_years;
    if(target==&s->exclusive_second_value) return &m->deadline_years;
    if(target==&s->enabled_value) return &m->population_goal;
    return target;
}
static void editor_panel_option(struct PharaohWindowsCityUi *u,
    void (*owner)(PharaohEditorOptionState *))
{
    EditorPanelOption c={.u=u,.m=editor_panel_select(u)};
    if(c.m==NULL) return;
    PharaohScenarioMetadata *const m=c.m;
    c.state=(PharaohEditorOptionState){.checkbox=(uint16_t)m->kingdom_fixed,
        .byte_value=m->open_play_scenario_id,.dword_value=m->house_goal,
        .selection_value=m->house_level,.toggle_flags=m->rating_goal_enabled,
        .indexed_values=m->rating_goals,.button_parameter=u->host->button_parameter,
        .exclusive_first=m->survival_mode,.exclusive_first_value=m->survival_years,
        .exclusive_second=m->deadline_mode,.exclusive_second_value=m->deadline_years,
        .enabled=m->population_goal_enabled,.enabled_value=m->population_goal,
        .redraw_requested=u->host->graphics.redraw_requested,
        .numeric_dialog=&u->editor_numeric,.open_selection=editor_panel_option_selection,
        .user_data=&c};
    const uint8_t entry=*u->current_window;
    editor_numeric_enter(u);
    owner(&c.state);
    PharaohEditorNumericDialog *const n=&u->editor_numeric;
    if(n->current_window!=entry) {
        if(n->target8==&c.state.byte_value) n->target8=&m->open_play_scenario_id;
        if(n->target32!=NULL) n->target32=editor_option_target(&c,n->target32);
    }
    editor_numeric_leave(u,entry);
    m->kingdom_fixed=(int16_t)c.state.checkbox;
    m->survival_mode=c.state.exclusive_first;
    m->deadline_mode=c.state.exclusive_second;
    m->population_goal_enabled=c.state.enabled;
    if(c.state.redraw_requested!=0) u->host->graphics.redraw_requested=1;
}
/* 0x00403C00 for the monument and building lists. */
static void editor_panel_list(void *data,int32_t x,int32_t y,int32_t count,int32_t group,
    void *target,enum PharaohEditorListTargetWidth width,int32_t items_prepared,
    int32_t in_editor,int32_t rows)
{
    const PharaohSelectionPopupRequest r={.x=x,.y=y,.count=count,.language_group=group,
        .byte_destination=width==PHARAOH_EDITOR_TARGET_INT8?target:NULL,
        .word_destination=width==PHARAOH_EDITOR_TARGET_INT16?target:NULL,
        .storage_width=(int32_t)width,.preserve_mapping=items_prepared,
        .alternate_mode=in_editor,.rows=rows};
    editor_selection_open(data,&r);
}
static int32_t editor_monument_allowed(void *data,int32_t era,
    const PharaohEditorMonumentDefinition *definition) /* 0x0040CB40 */
{
    (void)data;
    PharaohMonumentMenuOption option;
    memcpy(&option,definition,sizeof(option));
    return pharaoh_monument_menu_option_allowed((uint32_t)era,option);
}
static int32_t editor_monument_goods_int(void *data,int32_t definition)
{return editor_monument_goods(data,definition);}
static int32_t editor_provision_kinds(void *data,int32_t monument) /* 0x0040CC40 */
{
    PharaohScenarioMetadata *const m=editor_metadata(data);
    return m!=NULL?pharaoh_monument_count_provision_kinds(m->monument_required_amounts,monument):0;
}
static void editor_monument_number(void *data,int32_t x,int32_t y,int32_t digits,
    int32_t *target)
{editor_numeric_show(data,x,y,digits,NULL,NULL,target);}
static void editor_panel_monument(struct PharaohWindowsCityUi *u,int32_t action)
{
    PharaohScenarioMetadata *const m=editor_panel_select(u);
    if(m==NULL) return;
    int32_t *const required=m->monument_required_amounts;
    PharaohWindowsEditorSelectList *const l=pharaoh_windows_editor_select_list();
    PharaohEditorMonumentState s={.display_mode=u->host->settings.display_mode,
        .button_parameter=u->host->button_parameter,
        .monument_definition_ids=m->goal_definition_ids,.animation_set=&m->monument_era,
        .definition_count=pharaoh_monument_definition_count(),
        .definitions=pharaoh_monument_definitions,.provisions_needed=required,
        .select_items=l->items,.current_screen=u->current_window,
        .redraw_requested=&u->host->graphics.redraw_requested};
    const PharaohEditorMonumentOperations o={.user_data=u,
        .goods_available=editor_monument_goods_int,.definition_allowed=editor_monument_allowed,
        .open_list=editor_panel_list,.resource_available=editor_resource_available_int,
        .provision_kind_count=editor_provision_kinds,.show_popup=editor_panel_popup,
        .open_numeric_input=editor_monument_number};
    if(action==PanelSelectMonument) pharaoh_editor_select_monument(&s,&o);
    else if(action==PanelBurialProvision) pharaoh_editor_edit_burial_provision(&s,&o);
    else if(action==PanelMonumentEra) pharaoh_editor_set_monument_era(&s,&o);
    else pharaoh_editor_open_monuments(&s);
    u->host->current_window_id=*u->current_window;
}
static void editor_panel_permission(struct PharaohWindowsCityUi *u) /* 0x00408CE0 */
{
    PharaohScenarioMetadata *const m=editor_panel_select(u);
    if(m==NULL) return;
    /* 0x005CF58C: the button parameter's building kind. */
    static const int32_t kinds[49]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,
        20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,
        322,9,306};
    const int32_t parameter=u->host->button_parameter;
    /* The three undrawn rows past 0x00532FE0's 44 (kinds 322, 9 and 306).
       Kinds 322 and 306 index past the metadata's 100 permissions: the
       native toggles a word 44 and 12 bytes into the monument phrase buffer
       0x00784F38 (the "%d %s" text of pharaoh_monument_token_total_secondary,
       0x00448290), not an adjacent field, so the host leaves the rows inert. */
    if(parameter<0||parameter>=49||kinds[parameter]>=100) {
        editor_panel_log(u,"a permission row past the drawn table");
        return;
    }
    PharaohEditorPermissionState s={.button_parameter=parameter,
        .building_kind_by_button=kinds,.allowed_buildings=m->allowed_buildings,
        .redraw_requested=&u->host->graphics.redraw_requested};
    const PharaohEditorPermissionOperations o={.user_data=u,
        .requirement_available=editor_resource_available_int,.show_popup=editor_panel_popup};
    pharaoh_editor_toggle_building_permission(&s,&o);
}
/* ---- The empire editor's resource rows (window 0x15) ------------------- */
enum {
    /* 0x00784CFC, where 0x00442A40's permission slots begin. */
    EditorValidationFirstPermission=14
};
static int32_t editor_object_sells(void *data,int32_t object,int32_t resource) /* 0x00443000 */
{
    PharaohSavedSceneStorage *const s=editor_storage(data);
    return (int32_t)pharaoh_empire_object_city_sells_resource((const PharaohEmpireObjectRecord *)
        (const void *)s->view.empire_objects,object,(uint32_t)resource);
}
static int32_t editor_object_buys(void *data,int32_t object,int32_t resource) /* 0x00443040 */
{
    PharaohSavedSceneStorage *const s=editor_storage(data);
    return (int32_t)pharaoh_empire_object_city_buys_resource((const PharaohEmpireObjectRecord *)
        (const void *)s->view.empire_objects,object,(uint32_t)resource);
}
static int32_t editor_object_trade_amount(void *data,int32_t object,int32_t resource) /* 0x00444A00 */
{
    PharaohSavedSceneStorage *const s=editor_storage(data);
    return pharaoh_empire_object_trade_amount((const PharaohEmpireObjectRecord *)
        (const void *)s->view.empire_objects,object,resource);
}
/* 0x00442A40 after an empire object's resource rows change. */
void pharaoh_windows_city_ui_editor_validate_resources(PharaohWindowsStartupHost *h,int32_t index)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    PharaohScenarioMetadata *const m=u!=NULL?editor_metadata(u):NULL;
    PharaohSavedSceneStorage *const s=u!=NULL?editor_storage(u):NULL;
    if(m==NULL||s==NULL) return;
    const PharaohEmpireValidationContext c={.objects=(uint8_t *)(void *)s->view.empire_objects,
        .allowed=(int16_t *)(void *)&m->allowed_buildings[EditorValidationFirstPermission],
        .requirements=m->goal_definition_ids,.last_warning=u->current_window,
        .redraw=&h->graphics.redraw_requested};
    const PharaohEmpireValidationOperations o={.user_data=u,.object_is=editor_object_sells,
        .resource_available=editor_resource_available,.requirements_met=editor_monument_goods,
        .warning=editor_warning};
    pharaoh_empire_validate_resources(&c,&o,index);
    h->current_window_id=*u->current_window;
}
/* The permission owners read the editor's object 0x0077591C, the list's
   row 0x00605990 and choice 0x00605794 and the mode 0x005D2A2C. */
static struct PharaohWindowsCityUi *editor_resource_owner;
static PharaohEditorPermissionState editor_resource_state(struct PharaohWindowsCityUi *u)
{
    PharaohWindowsEditorCells *const e=pharaoh_windows_editor_cells();
    PharaohSavedSceneStorage *const s=editor_storage(u);
    return (PharaohEditorPermissionState){
        .records=(PharaohEditorPermissionRecord *)(void *)s->view.empire_objects,
        .current_record=e->empire_object,.button_parameter=u->host->button_parameter,
        .selected_slot=&e->empire_list_slot,.previous_choice=&e->empire_list_previous,
        .selection_mode=&e->empire_route_dirty,
        .select_items=pharaoh_windows_editor_select_list()->items,
        .redraw_requested=&u->host->graphics.redraw_requested};
}
static void editor_resource_chosen(int32_t secondary) /* 0x00408820, 0x00408830 */
{
    struct PharaohWindowsCityUi *const u=editor_resource_owner;
    if(u==NULL||editor_storage(u)==NULL) return;
    PharaohEditorPermissionState s=editor_resource_state(u);
    const PharaohEditorPermissionOperations o={.user_data=u,
        .has_special_assignment=editor_object_trade_amount,
        .find_primary_assignment=editor_object_buys,.find_secondary_assignment=editor_object_sells,
        .requirement_available=editor_resource_available_int,.show_popup=editor_panel_popup};
    if(secondary) pharaoh_editor_secondary_permission_selected(&s,&o);
    else pharaoh_editor_primary_permission_selected(&s,&o);
}
static void editor_resource_primary_chosen(void) {editor_resource_chosen(0);}
static void editor_resource_secondary_chosen(void) {editor_resource_chosen(1);}
static void editor_resource_list(void *data,int32_t x,int32_t y,int32_t count,int32_t group,
    uint8_t *target,enum PharaohEditorPermissionCompletion completion,int32_t rows) /* 0x00403C00 */
{
    struct PharaohWindowsCityUi *const u=data;
    const PharaohSelectionPopupRequest r={.x=x,.y=y,.count=count,.language_group=group,
        .byte_destination=target,.storage_width=PHARAOH_EDITOR_TARGET_INT8,.preserve_mapping=1,
        .alternate_mode=1,.rows=rows};
    PharaohEditorSelectAction *const chosen=
        completion==PHARAOH_PERMISSION_COMPLETION_PRIMARY?editor_resource_primary_chosen:
        completion==PHARAOH_PERMISSION_COMPLETION_SECONDARY?editor_resource_secondary_chosen:NULL;
    editor_resource_owner=u;
    pharaoh_windows_editor_select_list_open_action(u->current_window,&r,chosen);
    u->host->current_window_id=*u->current_window;
}
/* 0x00408610, 0x00408840 and 0x00408920: the selected object's sold, bought
   and second resource rows open the resource list (window 0x48). */
void pharaoh_windows_city_ui_editor_resource_row(PharaohWindowsStartupHost *h,
    PharaohWindowsEditorResourceRow row)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||editor_storage(u)==NULL) return;
    PharaohEditorPermissionState s=editor_resource_state(u);
    const PharaohEditorPermissionOperations o={.user_data=u,.open_list=editor_resource_list};
    if(row==EditorResourceRowSold) pharaoh_editor_open_restricted_primary_permission(&s,&o);
    else if(row==EditorResourceRowBought) pharaoh_editor_open_primary_permission(&s,&o);
    else pharaoh_editor_open_secondary_permission(&s,&o);
}
void pharaoh_windows_city_ui_editor_keypad(PharaohWindowsStartupHost *h,int32_t x,int32_t y,
    int32_t width,uint8_t *target8,int16_t *target16,int32_t *target32,
    void (*completion)(void *data),void *completion_data)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||u->current_window==NULL) return;
    PharaohEditorNumericDialog *const n=&u->editor_numeric;
    const uint8_t entry=*u->current_window;
    editor_numeric_enter(u);
    if(completion==NULL)
        pharaoh_editor_numeric_show(n,x,y,width,target8,target16,target32,PHARAOH_EDITOR_NUMERIC_PLAIN);
    else if(width==PHARAOH_EDITOR_NUMERIC_INT8)
        pharaoh_editor_numeric_show_int8(n,x,y,target8,completion,completion_data);
    else if(width==PHARAOH_EDITOR_NUMERIC_INT16)
        pharaoh_editor_numeric_show_int16(n,x,y,target16,completion,completion_data);
    else pharaoh_editor_numeric_show_int32(n,x,y,target32,completion,completion_data);
    editor_numeric_leave(u,entry);
}
static void editor_panel_gods(struct PharaohWindowsCityUi *u,int32_t action)
{
    PharaohScenarioMetadata *const m=editor_panel_select(u);
    if(m==NULL) return;
    PharaohEditorGodState s={.button_parameter=u->host->button_parameter,
        .god_status=m->god_status,.temple_complex=m->temple_complexes,
        .redraw_requested=&u->host->graphics.redraw_requested};
    if(action==PanelGodStatus) pharaoh_editor_next_god_status(&s);
    else pharaoh_editor_toggle_temple_complex(&s);
}
/* The event list owners over a copy of the event object 0x00785D70. */
_Static_assert(offsetof(PharaohEditorEventList,first_visible)==
    offsetof(PharaohScenarioEventObject,list_scroll),"event list prefix");
static void editor_event_capacity(void *data) /* 0x004CE6E0 */
{(void)data;pharaoh_windows_diagnostic_log("LostTomb: editor event list is full\n");}
static void editor_panel_events(struct PharaohWindowsCityUi *u,int32_t action)
{
    static PharaohEditorEventList list;
    PharaohScenarioMetadata *const m=editor_panel_select(u);
    PharaohSavedSceneStorage *const s=editor_storage(u);
    PharaohScenarioEventObject *const o=editor_native(u,PHARAOH_SCENE_NATIVE_EVENT_MANAGER,
        sizeof(PharaohScenarioEventObject));
    const int32_t *const year=editor_native(u,PHARAOH_SCENE_NATIVE_CURRENT_YEAR,4);
    const int32_t *const month=editor_native(u,PHARAOH_SCENE_NATIVE_CURRENT_MONTH,4);
    const PharaohArmyFormation *const formations=editor_native(u,
        PHARAOH_SCENE_NATIVE_FORMATIONS,50u*sizeof(PharaohArmyFormation));
    if(m==NULL||s==NULL||o==NULL||year==NULL||month==NULL||formations==NULL) return;
    memcpy(&list,o,offsetof(PharaohEditorEventList,current_year));
    list.current_year=*year;list.scenario_start_year=m->start_year;list.current_month=*month;
    list.formations=formations;list.walkers=s->view.walkers;
    list.capacity_warning=editor_event_capacity;list.user_data=u;
    const PharaohEditorEventListWindow w={.list=&list,.previous_window=&u->editor_event_previous,
        .current_window=u->current_window,.redraw_requested=&u->host->graphics.redraw_requested,
        .button_parameter=&u->host->button_parameter};
    switch(action) {
    case PanelEventSelect: pharaoh_editor_event_select_visible(&w); break;
    case PanelEventCreate: pharaoh_editor_event_create(&list); break;
    case PanelEventDelete: pharaoh_editor_event_delete_selected(&list); break;
    default: pharaoh_editor_event_list_scroll(&w); break;
    }
    memcpy(o,&list,offsetof(PharaohEditorEventList,current_year));
    u->host->graphics.redraw_requested=1;
    u->host->current_window_id=*u->current_window;
}
static void editor_panel_keypad(struct PharaohWindowsCityUi *u,int32_t action)
{
    (void)editor_panel_select(u);
    const uint8_t entry=*u->current_window;
    editor_numeric_enter(u);
    PharaohEditorNumericDialog *const n=&u->editor_numeric;
    if(action==PanelKeypadDigit) pharaoh_editor_numeric_digit(n,u->host->button_parameter);
    else if(action==PanelKeypadConfirm) pharaoh_editor_numeric_confirm(n);
    else pharaoh_editor_numeric_cancel(n);
    editor_numeric_leave(u,entry);
}
void pharaoh_windows_city_ui_editor_keypad_key(PharaohWindowsStartupHost *h,
    PharaohWindowsKeypadKey key)
{
    struct PharaohWindowsCityUi *const u=h!=NULL?h->city_ui:NULL;
    if(u==NULL||u->current_window==NULL) return;
    /* The key's digit is already in 0x00D3B198; the panel's selected button
       parameter must not replace it. */
    const uint8_t entry=*u->current_window;
    editor_numeric_enter(u);
    PharaohEditorNumericDialog *const n=&u->editor_numeric;
    if(key==WindowsKeypadDigit) pharaoh_editor_numeric_digit(n,h->button_parameter);
    else if(key==WindowsKeypadConfirm) pharaoh_editor_numeric_confirm(n);
    else pharaoh_editor_numeric_cancel(n);
    editor_numeric_leave(u,entry);
}
/* ---- The empire editor's trade windows 0x24 and 0x4E ------------------- */
/* 0x005760BC, the price window's resources (its draw reads them from the
   second entry, 0x005760C0), and the default prices 0x005D2D68, both read
   from the pinned executable. */
static const int32_t editor_price_resources[36]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,
    17,18,19,20,22,23,24,25,26,28,29,30,31,32,33,34,35,-1,0};
static const PharaohTradePricePair editor_default_prices[36]={{0,0},{28,21},
    {47,35},{33,25},{33,25},{33,25},{33,25},{42,33},{44,34},{21,16},{325,275},{38,29},{150,120},{140,105},{48,37},{185,140},{54,42},{210,160},{120,92},{310,150},{225,170},{0,0},{31,23},{200,165},{38,29},{46,35},{60,45},{0,0},{375,315},{240,185},{40,32},{110,85},{40,30},{155,116},{250,190},{72,54}};
static PharaohEmpireObjectRecord *editor_empire_objects(struct PharaohWindowsCityUi *u)
{
    PharaohSavedSceneStorage *const s=editor_storage(u);
    return s!=NULL?(PharaohEmpireObjectRecord *)(void *)s->view.empire_objects:NULL;
}
static int32_t editor_trade_amount(void *data,int32_t city,int32_t resource) /* 0x00444A00 */
{return pharaoh_empire_object_trade_amount(editor_empire_objects(data),city,resource);}
static void editor_trade_permission_set(void *data,int32_t city,int32_t resource,
    int32_t value) /* 0x00444A40 */
{
    PharaohEditorPermissionState s={.records=(PharaohEditorPermissionRecord *)(void *)
        editor_empire_objects(data)};
    pharaoh_editor_permission_set(&s,city,resource,value);
}
static void editor_trade_amount_cycle(struct PharaohWindowsCityUi *u) /* 0x00408290 */
{
    PharaohWindowsEditorCells *const e=pharaoh_windows_editor_cells();
    PharaohEmpireObjectRecord *const objects=editor_empire_objects(u);
    if(objects==NULL) return;
    PharaohEditorCityRouteState s={.cities=objects,.selected_city=e->empire_object,
        .button_parameter=(uint32_t)u->host->button_parameter,
        .permission_kinds=(const int32_t *)(const void *)e->empire_trade_resources,
        .permission_get=editor_trade_amount,.permission_set=editor_trade_permission_set,
        .user_data=u};
    pharaoh_editor_route_cycle_permission(&s);
    if(s.redraw_requested!=0) u->host->graphics.redraw_requested=1;
}
static int32_t editor_any_sells(void *data,int32_t resource) /* 0x00443A80 */
{return (int32_t)pharaoh_empire_any_city_sells_resource(editor_empire_objects(data),(uint32_t)resource);}
static int32_t editor_any_buys(void *data,int32_t resource) /* 0x00443AD0 */
{return (int32_t)pharaoh_empire_any_city_buys_resource(editor_empire_objects(data),(uint32_t)resource);}
static void editor_price_popup(void *data,int32_t key,const void *callback,int32_t mode)
{(void)callback;(void)mode;editor_panel_popup(data,key);} /* 0x004264D0 (0x0051F780, 1) */
static void editor_price_number(void *data,int32_t x,int32_t y,int32_t width,uint8_t *target8,
    int16_t *target16,int32_t *target32,int32_t mode) /* 0x00403790, plain mode */
{(void)mode;editor_numeric_show(data,x,y,width,target8,target16,target32);}
static void editor_trade_price_run(struct PharaohWindowsCityUi *u,int32_t action)
{
    PharaohWindowsStartupHost *const h=u->host;
    int32_t *const prices=editor_native(u,PHARAOH_SCENE_NATIVE_RESOURCE_PRICES,
        36u*sizeof(PharaohTradePricePair));
    if(prices==NULL||editor_empire_objects(u)==NULL) return;
    /* 0x0040CEF0 walks all 36 entries: the entry -1 copies the DWORD pair
       before the defaults (the prices' last pair, already reset) to the
       pair before the prices, a global outside the scene: the scratch's
       first pair stands for both. */
    int32_t scratch[2+72],defaults[2+72];
    memcpy(scratch+2,prices,sizeof(int32_t)*72);
    memcpy(defaults+2,editor_default_prices,sizeof(int32_t)*72);
    defaults[0]=editor_default_prices[35].buy;defaults[1]=editor_default_prices[35].sell;
    const PharaohEditorTradePriceButtons b={.row=&h->button_secondary_parameter,
        .button_parameter=&h->button_parameter,.resources=editor_price_resources,
        .prices=action==PanelTradePricesReset?scratch+2:prices,.default_prices=defaults+2,
        .origin_x=&h->graphics.ui_origin_x,.origin_y=&h->graphics.ui_origin_y,
        .redraw_requested=&h->graphics.redraw_requested,.user_data=u,
        .sells=editor_any_sells,.buys=editor_any_buys,.open_popup=editor_price_popup,
        .numeric_show=editor_price_number};
    if(action==PanelTradePricesReset) {
        pharaoh_editor_trade_prices_reset(&b);
        memcpy(prices,scratch+2,sizeof(int32_t)*72);
    } else pharaoh_editor_trade_price_edit(&b);
    h->current_window_id=*u->current_window;
}
/* ---- The event window 0x18 --------------------------------------------- */
/* The owner the list and keypad completions run on (the native cells are
   globals). */
static struct PharaohWindowsCityUi *editor_event_owner;
static PharaohScenarioEventObject *editor_event_object(struct PharaohWindowsCityUi *u)
{return editor_native(u,PHARAOH_SCENE_NATIVE_EVENT_MANAGER,sizeof(PharaohScenarioEventObject));}
/* The queries the buttons pass the selected event to. The native passes an
   invalid selection's record on; this host has none and answers 0. */
#define EDITOR_EVENT_QUERY(name,query) \
    static int32_t name(void *p,const PharaohScenarioEvent *e) \
    {(void)p;return e!=NULL?(int32_t)query(e):0;}
EDITOR_EVENT_QUERY(editor_event_subtype_count,pharaoh_editor_event_subtype_count)   /* 0x00449B00 */
EDITOR_EVENT_QUERY(editor_event_subtype_group,pharaoh_event_subtype_group)          /* 0x00449B30 */
EDITOR_EVENT_QUERY(editor_event_has_subtype,pharaoh_editor_event_has_subtype)       /* 0x00449640 */
EDITOR_EVENT_QUERY(editor_event_shows_resource,pharaoh_event_type_resource_enabled) /* 0x004493B0 */
EDITOR_EVENT_QUERY(editor_event_resource_min,pharaoh_event_type_resource_minimum)   /* 0x004493D0 */
EDITOR_EVENT_QUERY(editor_event_resource_max,pharaoh_event_type_resource_maximum)   /* 0x004493E0 */
EDITOR_EVENT_QUERY(editor_event_items_group,pharaoh_event_type_resource_group)      /* 0x004495C0 */
EDITOR_EVENT_QUERY(editor_event_chain,pharaoh_scenario_event_has_chain)             /* 0x004495F0 */
EDITOR_EVENT_QUERY(editor_event_followup,pharaoh_event_has_followup)                /* 0x00449600 */
EDITOR_EVENT_QUERY(editor_event_type_chains,pharaoh_event_type_chains)              /* 0x004496B0 */
#undef EDITOR_EVENT_QUERY
static bool editor_event_in_range(void *p,const PharaohScenarioEvent *e,int32_t resource)
{(void)p;return e!=NULL&&pharaoh_event_resource_in_range(e,resource);} /* 0x00449550 */
static int32_t editor_event_resources(void *p,const PharaohScenarioEvent *e,int32_t *items)
{(void)p;return e!=NULL?pharaoh_event_resource_list(e,items):0;} /* 0x004493F0 */
static void editor_event_set_type(void *p,PharaohScenarioEvent *e,int32_t type)
{(void)p;pharaoh_editor_event_set_type(e,type);}
static PharaohEventEditorContext *editor_event_context(struct PharaohWindowsCityUi *u);
static void editor_event_after(void (*run)(PharaohEventEditorContext *))
{
    struct PharaohWindowsCityUi *const u=editor_event_owner;
    if(u==NULL) return;
    PharaohEventEditorContext *const c=editor_event_context(u);
    run(c);
    if(c->redraw_requested) {u->host->graphics.redraw_requested=1;c->redraw_requested=false;}
}
/* The list choices (0x00403950 runs the stored action once). */
#define EDITOR_EVENT_CHOSEN(name,run) static void name(void){editor_event_after(run);}
EDITOR_EVENT_CHOSEN(editor_event_type_chosen,pharaoh_editor_event_type_chosen)          /* 0x00449870 */
EDITOR_EVENT_CHOSEN(editor_event_subtype_chosen,pharaoh_editor_event_subtype_chosen)    /* 0x004499C0 */
EDITOR_EVENT_CHOSEN(editor_event_month_chosen,pharaoh_editor_event_month_chosen)        /* 0x00449BF0 */
EDITOR_EVENT_CHOSEN(editor_event_completed_chosen,pharaoh_editor_event_reason_completed_chosen) /* 0x0044A6C0 */
EDITOR_EVENT_CHOSEN(editor_event_refused_chosen,pharaoh_editor_event_reason_refused_chosen)     /* 0x0044A760 */
EDITOR_EVENT_CHOSEN(editor_event_too_late_chosen,pharaoh_editor_event_reason_too_late_chosen)   /* 0x0044A800 */
EDITOR_EVENT_CHOSEN(editor_event_defeat_chosen,pharaoh_editor_event_reason_defeat_chosen)       /* 0x0044A8A0 */
EDITOR_EVENT_CHOSEN(editor_event_item_chosen,pharaoh_editor_event_item_chosen)          /* 0x0044A940 */
EDITOR_EVENT_CHOSEN(editor_event_phrase_chosen,pharaoh_editor_event_phrase_chosen)      /* 0x004498B0 */
#undef EDITOR_EVENT_CHOSEN
static PharaohEditorSelectAction *const editor_event_chosen[]={
    [PHARAOH_EDITOR_CHOOSE_TYPE]=editor_event_type_chosen,
    [PHARAOH_EDITOR_CHOOSE_SUBTYPE]=editor_event_subtype_chosen,
    [PHARAOH_EDITOR_CHOOSE_MONTH]=editor_event_month_chosen,
    [PHARAOH_EDITOR_CHOOSE_REASON_COMPLETED]=editor_event_completed_chosen,
    [PHARAOH_EDITOR_CHOOSE_REASON_REFUSED]=editor_event_refused_chosen,
    [PHARAOH_EDITOR_CHOOSE_REASON_TOO_LATE]=editor_event_too_late_chosen,
    [PHARAOH_EDITOR_CHOOSE_REASON_DEFEAT]=editor_event_defeat_chosen,
    [PHARAOH_EDITOR_CHOOSE_ITEM]=editor_event_item_chosen,
    [PHARAOH_EDITOR_CHOOSE_PHRASE]=editor_event_phrase_chosen};
/* The keypad completions. */
#define EDITOR_EVENT_DONE(name,run) static void name(void *data){(void)data;editor_event_after(run);}
EDITOR_EVENT_DONE(editor_event_year_done,pharaoh_editor_event_year_completed)       /* 0x00449C90 */
EDITOR_EVENT_DONE(editor_event_amount_done,pharaoh_editor_event_amount_completed)   /* 0x00449E40 */
EDITOR_EVENT_DONE(editor_event_invader_done,pharaoh_editor_event_invader_completed) /* 0x00449FF0 */
EDITOR_EVENT_DONE(editor_event_route_done,pharaoh_editor_event_route_completed)     /* 0x0044A1A0 */
EDITOR_EVENT_DONE(editor_event_link_done,pharaoh_editor_event_link_completed)       /* 0x0044A350 */
EDITOR_EVENT_DONE(editor_event_months_done,pharaoh_editor_event_months_completed)   /* 0x0044A530 */
EDITOR_EVENT_DONE(editor_event_phrase_done,pharaoh_editor_event_phrase_completed)   /* 0x0044A5B0 */
#undef EDITOR_EVENT_DONE
static void (*const editor_event_done[])(void *)={
    [PHARAOH_EDITOR_NUMBER_YEAR]=editor_event_year_done,
    [PHARAOH_EDITOR_NUMBER_AMOUNT]=editor_event_amount_done,
    [PHARAOH_EDITOR_NUMBER_INVADER]=editor_event_invader_done,
    [PHARAOH_EDITOR_NUMBER_ROUTE]=editor_event_route_done,
    [PHARAOH_EDITOR_NUMBER_LINK]=editor_event_link_done,
    [PHARAOH_EDITOR_NUMBER_MONTHS]=editor_event_months_done,
    [PHARAOH_EDITOR_NUMBER_PHRASE]=editor_event_phrase_done};
static void editor_event_list(void *data,int32_t x,int32_t y,int32_t count,int32_t group,
    bool keep,enum PharaohEditorChoiceHandler handler,int32_t rows,int16_t *target) /* 0x00403C00 */
{
    struct PharaohWindowsCityUi *const u=data;
    const PharaohSelectionPopupRequest r={.x=x,.y=y,.count=count,.language_group=group,
        .word_destination=target,.storage_width=PHARAOH_EDITOR_TARGET_INT16,
        .preserve_mapping=keep?1:0,.rows=rows};
    editor_event_owner=u;
    pharaoh_windows_editor_select_list_open_action(u->current_window,&r,editor_event_chosen[handler]);
    u->host->current_window_id=*u->current_window;
}
static void editor_event_phrase_list(void *data,int32_t x,int32_t y,int32_t count,int32_t group,
    uint8_t *target,enum PharaohEditorChoiceHandler handler) /* 0x00403C00, BYTE target */
{
    struct PharaohWindowsCityUi *const u=data;
    const PharaohSelectionPopupRequest r={.x=x,.y=y,.count=count,.language_group=group,
        .byte_destination=target,.storage_width=PHARAOH_EDITOR_TARGET_INT8,.rows=-1};
    editor_event_owner=u;
    pharaoh_windows_editor_select_list_open_action(u->current_window,&r,editor_event_chosen[handler]);
    u->host->current_window_id=*u->current_window;
}
static void editor_event_number(void *data,int32_t x,int32_t y,int16_t *target,
    enum PharaohEditorNumericHandler handler) /* the WORD keypad with its completion */
{
    struct PharaohWindowsCityUi *const u=data;
    editor_event_owner=u;
    pharaoh_windows_city_ui_editor_keypad(u->host,x,y,PHARAOH_EDITOR_NUMERIC_INT16,NULL,target,NULL,
        editor_event_done[handler],u);
}
static PharaohEventEditorContext *editor_event_context(struct PharaohWindowsCityUi *u)
{
    PharaohEventEditorContext *const c=&u->editor_event_edit;
    PharaohScenarioEventObject *const o=editor_event_object(u);
    const uint8_t *const revenge=editor_native(u,PHARAOH_SCENE_NATIVE_CHEAT_REVENGE,1);
    c->selected_event=o!=NULL&&o->selected_event>=0&&o->selected_event<o->table.count?
        &o->table.events[o->selected_event]:NULL;
    c->display_mode=u->host->settings.display_mode;
    c->button_parameter=u->host->button_parameter;
    c->mummy_allowed=revenge!=NULL?*revenge:0;   /* 0x00EA137C */
    c->select_items=pharaoh_windows_editor_select_list()->items;
    c->open_list=editor_event_list;c->set_type=editor_event_set_type;
    c->subtype_count=editor_event_subtype_count;c->subtype_group=editor_event_subtype_group;
    c->has_subtype=editor_event_has_subtype;c->shows_resource=editor_event_shows_resource;
    c->resource_min=editor_event_resource_min;c->resource_max=editor_event_resource_max;
    c->resource_group=editor_event_items_group;c->has_chain=editor_event_chain;
    c->has_followup=editor_event_followup;c->type_chains=editor_event_type_chains;
    c->resource_in_range=editor_event_in_range;c->resource_list=editor_event_resources;
    c->open_numeric_input=editor_event_number;c->open_phrase_list=editor_event_phrase_list;
    c->user_data=u;
    return c;
}
static void editor_event_button(struct PharaohWindowsCityUi *u,int32_t action)
{
#define EDITOR_EVENT_RUN(kind,run) run,
    static void (*const run[])(PharaohEventEditorContext *)={EDITOR_EVENT_BUTTONS(EDITOR_EVENT_RUN)};
#undef EDITOR_EVENT_RUN
    editor_event_owner=u;
    PharaohEventEditorContext *const c=editor_event_context(u);
    run[action-PanelEventType](c);
    if(c->redraw_requested) {u->host->graphics.redraw_requested=1;c->redraw_requested=false;}
    u->host->current_window_id=*u->current_window;
}
static void editor_panel_run(struct PharaohWindowsCityUi *u,int32_t action)
{
    switch(action) {
    case PanelStartYearEra: editor_panel_navigate(u,pharaoh_editor_start_year_toggle_era); break;
    case PanelStartYearInput: editor_panel_navigate(u,pharaoh_editor_start_year_open_input); break;
    case PanelFloodSeason: editor_panel_navigate(u,pharaoh_editor_flood_cycle_season); break;
    case PanelFloodDuration: editor_panel_navigate(u,pharaoh_editor_flood_cycle_duration); break;
    case PanelFloodQuality: editor_panel_navigate(u,pharaoh_editor_flood_cycle_quality); break;
    case PanelSettingsStartYear: editor_panel_navigate(u,pharaoh_editor_settings_start_year); break;
    case PanelMilestone: editor_panel_navigate(u,pharaoh_editor_settings_milestone); break;
    case PanelPermission: editor_panel_permission(u); break;
    case PanelGodStatus: case PanelTempleComplex: editor_panel_gods(u,action); break;
    case PanelSelectMonument: case PanelBurialProvision: case PanelMonumentEra:
    case PanelOpenMonuments: editor_panel_monument(u,action); break;
    case PanelEventSelect: case PanelEventCreate: case PanelEventDelete:
        editor_panel_events(u,action); break;
    case PanelRatingToggle: editor_panel_option(u,pharaoh_editor_option_toggle_indexed); break;
    case PanelRatingEdit: editor_panel_option(u,pharaoh_editor_option_edit_indexed); break;
    case PanelSurvivalToggle: editor_panel_option(u,pharaoh_editor_option_toggle_first); break;
    case PanelSurvivalEdit: editor_panel_option(u,pharaoh_editor_option_edit_first); break;
    case PanelDeadlineToggle: editor_panel_option(u,pharaoh_editor_option_toggle_second); break;
    case PanelDeadlineEdit: editor_panel_option(u,pharaoh_editor_option_edit_second); break;
    case PanelPopulationToggle: editor_panel_option(u,pharaoh_editor_option_toggle_enabled); break;
    case PanelPopulationEdit: editor_panel_option(u,pharaoh_editor_option_edit_enabled); break;
    case PanelOpenPlayToggle: editor_panel_option(u,pharaoh_editor_option_toggle_checkbox); break;
    case PanelOpenPlayEdit: editor_panel_option(u,pharaoh_editor_option_edit_byte); break;
    case PanelHouseGoalEdit: editor_panel_option(u,pharaoh_editor_option_edit_dword); break;
    case PanelHouseLevelChoose: editor_panel_option(u,pharaoh_editor_option_choose_value); break;
    case PanelInitialFunds: editor_panel_modal(u,pharaoh_editor_open_first_number); break;
    case PanelPharaohGift: editor_panel_modal(u,pharaoh_editor_open_second_number); break;
    case PanelInterestRate: editor_panel_modal(u,pharaoh_editor_open_third_number); break;
    case PanelInitialRank: editor_panel_choice(u,pharaoh_editor_open_word_choice); break;
    case PanelCurrentPharaoh: editor_panel_choice(u,pharaoh_editor_open_alternate_choice); break;
    case PanelPharaohNumeral: editor_panel_choice(u,pharaoh_editor_open_category_choice); break;
    case PanelKeypadDigit: case PanelKeypadConfirm: case PanelKeypadCancel:
        editor_panel_keypad(u,action); break;
    /* These owners read the pressed row's parameters 0x00D3B198/0x00D3B19C,
       which the button dispatch stores before its callback. */
    case PanelTradeAmount: (void)editor_panel_select(u); editor_trade_amount_cycle(u); break;
    case PanelTradePrice: case PanelTradePricesReset:
        (void)editor_panel_select(u); editor_trade_price_run(u,action); break;
    default:
        if(action>=PanelEventType&&action<PanelActionCount) {
            (void)editor_panel_select(u);
            editor_event_button(u,action);
        }
        break;
    }
}
/* One left action per table row kind; 0x004261D0 published the row's
   parameters to the input state before the call. */
#define EDITOR_PANEL_ACTION(kind) \
    static void editor_panel_##kind(void *data){editor_panel_run(data,kind);}
EDITOR_PANEL_ACTION(PanelStartYearEra) EDITOR_PANEL_ACTION(PanelStartYearInput)
EDITOR_PANEL_ACTION(PanelFloodSeason) EDITOR_PANEL_ACTION(PanelFloodDuration)
EDITOR_PANEL_ACTION(PanelFloodQuality) EDITOR_PANEL_ACTION(PanelPermission)
EDITOR_PANEL_ACTION(PanelGodStatus) EDITOR_PANEL_ACTION(PanelTempleComplex)
EDITOR_PANEL_ACTION(PanelSelectMonument) EDITOR_PANEL_ACTION(PanelBurialProvision)
EDITOR_PANEL_ACTION(PanelMonumentEra) EDITOR_PANEL_ACTION(PanelEventSelect)
EDITOR_PANEL_ACTION(PanelEventCreate) EDITOR_PANEL_ACTION(PanelEventDelete)
EDITOR_PANEL_ACTION(PanelRatingToggle) EDITOR_PANEL_ACTION(PanelRatingEdit)
EDITOR_PANEL_ACTION(PanelOpenMonuments) EDITOR_PANEL_ACTION(PanelSurvivalToggle)
EDITOR_PANEL_ACTION(PanelSurvivalEdit) EDITOR_PANEL_ACTION(PanelDeadlineToggle)
EDITOR_PANEL_ACTION(PanelDeadlineEdit) EDITOR_PANEL_ACTION(PanelPopulationToggle)
EDITOR_PANEL_ACTION(PanelPopulationEdit) EDITOR_PANEL_ACTION(PanelOpenPlayToggle)
EDITOR_PANEL_ACTION(PanelOpenPlayEdit) EDITOR_PANEL_ACTION(PanelHouseGoalEdit)
EDITOR_PANEL_ACTION(PanelHouseLevelChoose) EDITOR_PANEL_ACTION(PanelSettingsStartYear)
EDITOR_PANEL_ACTION(PanelInitialFunds) EDITOR_PANEL_ACTION(PanelPharaohGift)
EDITOR_PANEL_ACTION(PanelMilestone) EDITOR_PANEL_ACTION(PanelInitialRank)
EDITOR_PANEL_ACTION(PanelInterestRate) EDITOR_PANEL_ACTION(PanelCurrentPharaoh)
EDITOR_PANEL_ACTION(PanelPharaohNumeral) EDITOR_PANEL_ACTION(PanelKeypadDigit)
EDITOR_PANEL_ACTION(PanelKeypadConfirm) EDITOR_PANEL_ACTION(PanelKeypadCancel)
EDITOR_PANEL_ACTION(PanelTradeAmount) EDITOR_PANEL_ACTION(PanelTradePrice)
EDITOR_PANEL_ACTION(PanelTradePricesReset)
#define EDITOR_EVENT_PANEL_ACTION(kind,run) EDITOR_PANEL_ACTION(kind)
EDITOR_EVENT_BUTTONS(EDITOR_EVENT_PANEL_ACTION)
#undef EDITOR_EVENT_PANEL_ACTION
#undef EDITOR_PANEL_ACTION
static const PharaohGenericButtonAction editor_panel_actions[PanelActionCount]={
    [PanelStartYearEra]=editor_panel_PanelStartYearEra,
    [PanelStartYearInput]=editor_panel_PanelStartYearInput,
    [PanelFloodSeason]=editor_panel_PanelFloodSeason,
    [PanelFloodDuration]=editor_panel_PanelFloodDuration,
    [PanelFloodQuality]=editor_panel_PanelFloodQuality,
    [PanelPermission]=editor_panel_PanelPermission,
    [PanelGodStatus]=editor_panel_PanelGodStatus,
    [PanelTempleComplex]=editor_panel_PanelTempleComplex,
    [PanelSelectMonument]=editor_panel_PanelSelectMonument,
    [PanelBurialProvision]=editor_panel_PanelBurialProvision,
    [PanelMonumentEra]=editor_panel_PanelMonumentEra,
    [PanelEventSelect]=editor_panel_PanelEventSelect,
    [PanelEventCreate]=editor_panel_PanelEventCreate,
    [PanelEventDelete]=editor_panel_PanelEventDelete,
    [PanelRatingToggle]=editor_panel_PanelRatingToggle,
    [PanelRatingEdit]=editor_panel_PanelRatingEdit,
    [PanelOpenMonuments]=editor_panel_PanelOpenMonuments,
    [PanelSurvivalToggle]=editor_panel_PanelSurvivalToggle,
    [PanelSurvivalEdit]=editor_panel_PanelSurvivalEdit,
    [PanelDeadlineToggle]=editor_panel_PanelDeadlineToggle,
    [PanelDeadlineEdit]=editor_panel_PanelDeadlineEdit,
    [PanelPopulationToggle]=editor_panel_PanelPopulationToggle,
    [PanelPopulationEdit]=editor_panel_PanelPopulationEdit,
    [PanelOpenPlayToggle]=editor_panel_PanelOpenPlayToggle,
    [PanelOpenPlayEdit]=editor_panel_PanelOpenPlayEdit,
    [PanelHouseGoalEdit]=editor_panel_PanelHouseGoalEdit,
    [PanelHouseLevelChoose]=editor_panel_PanelHouseLevelChoose,
    [PanelSettingsStartYear]=editor_panel_PanelSettingsStartYear,
    [PanelInitialFunds]=editor_panel_PanelInitialFunds,
    [PanelPharaohGift]=editor_panel_PanelPharaohGift,
    [PanelMilestone]=editor_panel_PanelMilestone,
    [PanelInitialRank]=editor_panel_PanelInitialRank,
    [PanelInterestRate]=editor_panel_PanelInterestRate,
    [PanelCurrentPharaoh]=editor_panel_PanelCurrentPharaoh,
    [PanelPharaohNumeral]=editor_panel_PanelPharaohNumeral,
    [PanelKeypadDigit]=editor_panel_PanelKeypadDigit,
    [PanelKeypadConfirm]=editor_panel_PanelKeypadConfirm,
    [PanelKeypadCancel]=editor_panel_PanelKeypadCancel,
    [PanelTradeAmount]=editor_panel_PanelTradeAmount,
    [PanelTradePrice]=editor_panel_PanelTradePrice,
    [PanelTradePricesReset]=editor_panel_PanelTradePricesReset,
#define EDITOR_EVENT_TABLE(kind,run) [kind]=editor_panel_##kind,
    EDITOR_EVENT_BUTTONS(EDITOR_EVENT_TABLE)
#undef EDITOR_EVENT_TABLE
};
static void editor_panels_initialize(struct PharaohWindowsCityUi *u)
{
    editor_panel_rows_initialize();
    for(int32_t i=0;i<EditorPanelRowCount;++i) {
        const EditorPanelRow *const r=&editor_panel_rows[i];
        u->editor_panel_buttons[i]=(PharaohGenericButton){
            .bounds={r->left,r->top,r->right,r->bottom},
            .left_action=r->action!=PanelNone?editor_panel_actions[r->action]:options_noop,
            .right_action=options_noop,.trigger=r->trigger,
            .primary_parameter=r->primary,.secondary_parameter=r->secondary};
    }
    /* 0x005D9A48: the event list arrows 0x00448520, images 365+8 and 365+12
       at 508,46 and 508,300 (34 x 34, trigger 4), parameters 0 and 1. */
    for(int32_t i=0;i<EditorPanelEventArrows;++i)
        u->editor_event_arrows[i]=(PharaohImageButtonRecord){.x=508,.y=(int16_t)(i?300:46),
            .width=34,.height=34,.trigger=4,.image_group=365,.image_offset=(int16_t)(i?12:8),
            .enabled=1};
    u->editor_event_previous=WindowEditorEventList;
    u->editor_panels_ready=1;
}
static int32_t editor_panel_origin_x(struct PharaohWindowsCityUi *u,const EditorPanelWindow *w)
{
    return w->window==EditorNumericWindow?u->editor_numeric.x:
        u->host->graphics.ui_origin_x+w->dx;
}
static int32_t editor_panel_origin_y(struct PharaohWindowsCityUi *u,const EditorPanelWindow *w)
{
    return w->window==EditorNumericWindow?u->editor_numeric.y:
        u->host->graphics.ui_origin_y+w->dy;
}
static void editor_event_arrow_dispatch(void *data,uint32_t token) /* 0x00448520 */
{
    struct PharaohWindowsCityUi *const u=data;
    (void)token;
    u->host->button_parameter=(int32_t)u->editor_event_arrow_input.primary_parameter;
    editor_panel_events(u,PanelNone);
}
/* 0x004483F0: the event list's scroll bar drag. */
static PharaohEventListScrollContext editor_event_scroll(struct PharaohWindowsCityUi *u,
    const PharaohScenarioEventObject *o)
{
    PharaohWindowsStartupHost *const h=u->host;
    const PharaohMouseUpdateState *const m=&h->game_input->mouse;
    return (PharaohEventListScrollContext){.event_count=o->table.count,
        .scroll_position=o->list_scroll,.panel_x=h->graphics.ui_origin_x,
        .panel_y=h->graphics.ui_origin_y,.mouse_x=m->logical_x,.mouse_y=m->logical_y,
        .mouse_left_down=m->left_button_down,.redraw_requested=&h->graphics.redraw_requested,
        .scrollbar_image_base=(int32_t)h->sprite_tags[PanelScrollImageTag].image_index,
        .draw_image=sprite,.user_data=u};
}
static int32_t editor_panel_input(struct PharaohWindowsCityUi *u,const EditorPanelWindow *w)
{
    PharaohWindowsStartupHost *const h=u->host;
    const PharaohMouseUpdateState *const m=&h->game_input->mouse;
    if(!u->editor_panels_ready) editor_panels_initialize(u);
    PharaohGenericButton *const buttons=&u->editor_panel_buttons[w->first];
    const int32_t x=editor_panel_origin_x(u,w),y=editor_panel_origin_y(u,w);
    u->editor_panel_focus=pharaoh_windows_city_ui_generic_focus(h,x,y,buttons,w->count,
        *u->current_window);
    u->editor_panel_input=(PharaohGenericButtonInputState){.origin_x=x,.origin_y=y,
        .cursor_x=m->logical_x,.cursor_y=m->logical_y,
        .left_down=m->left_button_down,.left_pressed=m->left_button_pressed,
        .left_released=m->left_button_released,.right_down=m->right_button_down,
        .right_pressed=m->right_button_pressed,.right_released=m->right_button_released,
        .action_context=u};
    if(pharaoh_generic_buttons_handle_mouse(&u->editor_panel_input,buttons,w->count)!=0||
       w->window!=WindowEditorEventList) return 1;
    /* 0x00425BC0/0x00425990 over the arrows, then the scroll bar 0x004483F0. */
    PharaohImageButtonInputState *const a=&u->editor_event_arrow_input;
    *a=(PharaohImageButtonInputState){.cursor_x=m->logical_x,.cursor_y=m->logical_y,
        .left_pressed=m->left_button_pressed,.right_pressed=m->right_button_pressed,
        .left_down=m->left_button_down,.user_data=u,.dispatch=editor_event_arrow_dispatch};
    if(pharaoh_image_buttons_handle_mouse(h->graphics.ui_origin_x,h->graphics.ui_origin_y,
           u->editor_event_arrows,EditorPanelEventArrows,0,a)!=0) return 1;
    PharaohScenarioEventObject *const o=editor_native(u,PHARAOH_SCENE_NATIVE_EVENT_MANAGER,
        sizeof(PharaohScenarioEventObject));
    if(o==NULL) return 1;
    PharaohEventListScrollContext c=editor_event_scroll(u,o);
    (void)pharaoh_event_list_drag_scrollbar(&c);
    o->list_scroll=c.scroll_position;
    return 1;
}
/* ---- The editor windows' draws ---- */
static const int32_t *editor_font_tag(struct PharaohWindowsCityUi *u,int32_t tag)
{return (const int32_t *)(const void *)&u->host->sprite_tags[tag].image_index;}
static void editor_menu_centered(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t id,int32_t color) /* 0x004CCB30 */
{
    struct PharaohWindowsCityUi *const u=p;
    centered(p,group,entry,x,y,width,id,color,u->host->graphics.ui_origin_x,
        u->host->graphics.ui_origin_y);
}
static void editor_menu_border(void *p,int32_t style,int32_t x,int32_t y,int32_t w,int32_t h,
    int32_t selected) /* 0x00536C30 */
{
    struct PharaohWindowsCityUi *const u=p;
    pharaoh_button_border_draw(&u->highlight_drawing.border,style,x,y,w,h,(uint32_t)selected);
}
static void draw_editor_values_panel(struct PharaohWindowsCityUi *u)
{
    PharaohWindowsStartupHost *const h=u->host;
    PharaohScenarioMetadata *const m=editor_metadata(u);
    PharaohSavedSceneStorage *const s=editor_storage(u);
    if(m==NULL||s==NULL||s->view.floodplain_settings==NULL) return;
    PharaohLabelRenderer labels={0};
    labels.origin_x=h->graphics.ui_origin_x;labels.origin_y=h->graphics.ui_origin_y;
    const PharaohMenuRenderer menu={&labels,u,editor_menu_centered,editor_menu_border};
    const PharaohBitmapTextCenteredNativeContext number={font(u,*editor_font_tag(u,NormalFontTag)),
        u->text.drawing,u->text.glyph_map,u->text.center_offset};
    const PharaohFloodplainSettings *const f=s->view.floodplain_settings;
    const PharaohPanelExtensions p={.layout=&u->info_layout,.text=&u->text,.panel=&u->info_outer,
        .number_draw=&number,.menu=&menu,.image=u->images,.resolve_font=extension_font,
        .font_context=u,.origin_x=&h->graphics.ui_origin_x,.origin_y=&h->graphics.ui_origin_y,
        .focused=&u->editor_panel_focus,.font_normal=editor_font_tag(u,NormalFontTag),
        .font_alt=editor_font_tag(u,PanelAltFontTag),.font_title=editor_font_tag(u,PanelTitleFontTag),
        .text_width=h->text_input.drawing.cursor_x,.number_suffix=" ",
        .number_scratch=u->text.number_text,.scenario_value=&m->start_year,
        .editor_values={&f->initial_season,&f->initial_duration,&f->initial_quality},
        .editor_rects=(const uint8_t *)(const void *)&u->editor_panel_buttons[2]};
    if(*u->current_window==WindowEditorStartYear) pharaoh_ui_editor_signed_value_panel(&p);
    else pharaoh_ui_editor_three_values_panel(&p);
}
static void draw_editor_settings_panel(struct PharaohWindowsCityUi *u) /* 0x00532920 */
{
    PharaohWindowsStartupHost *const h=u->host;
    PharaohScenarioMetadata *const m=editor_metadata(u);
    if(m==NULL) return;
    const int32_t *const pharaoh=&m->current_pharaoh;
    const int32_t *const numeral=&m->player_title;
    const PharaohBitmapTextCenteredNativeContext number={font(u,*editor_font_tag(u,NormalFontTag)),
        u->text.drawing,u->text.glyph_map,u->text.center_offset};
    const PharaohScenarioGeneralPanelLive c={.origin_x=&h->graphics.ui_origin_x,
        .origin_y=&h->graphics.ui_origin_y,.focus=&u->editor_panel_focus,
        .normal_font=editor_font_tag(u,NormalFontTag),.title_font=editor_font_tag(u,PanelTitleFontTag),
        .scenario_kind=&m->initial_rank,.start_year=&m->start_year,
        .initial_funds=&m->initial_funds,.field_784c94=&m->bailout_amount,
        .year_offsets=m->rating_milestone_years,.field_784ddc=&m->debt_interest_rate,
        .field_784f08=pharaoh,.field_784f0c=numeral,.text_width=h->text_input.drawing.cursor_x,
        .number_suffix=" ",.panel=&u->info_outer,.text=&u->text,.border=&u->info_layout,
        .number=&number,.drawing=u->text.drawing,.selection=u->text.selection,
        .scratch_text=u->text.number_text,.font_by_id=extension_font,.user=u};
    pharaoh_scenario_general_panel_live(&c);
}
static void editor_draw_year(void *p,int32_t mode,int32_t year,int32_t x,int32_t y,int32_t id,
    uint16_t color) /* 0x004CCCB0 */
{
    struct PharaohWindowsCityUi *const u=p;
    pharaoh_windows_city_ui_draw_year(u->host,mode,year,x,y,id,color);
}
static int32_t editor_goal_text_count(void *p) /* 0x004F4FF0 */
{
    const PharaohScenarioMetadata *const m=editor_metadata(p);
    return m!=NULL?pharaoh_scenario_goal_text_count(m->goal_definition_ids):0;
}
static void draw_editor_goals_panel(struct PharaohWindowsCityUi *u) /* 0x00533470 */
{
    PharaohWindowsStartupHost *const h=u->host;
    PharaohScenarioMetadata *const m=editor_metadata(u);
    PharaohWindowDrawOperations d;
    if(m==NULL||!pharaoh_windows_city_ui_bind_window_draw(h,&d)) return;
    const PharaohScenarioGoalsLive c={.draw=&d,.origin_x=&h->graphics.ui_origin_x,
        .origin_y=&h->graphics.ui_origin_y,.focus=&u->editor_panel_focus,
        .normal_font=editor_font_tag(u,NormalFontTag),.title_font=editor_font_tag(u,PanelTitleFontTag),
        .scenario_mode=&m->kingdom_fixed,.goal_phase=&m->open_play_scenario_id,
        .goal_count=&m->house_goal,.goal_type=&m->house_level,.goal_flags=m->rating_goal_enabled,
        .goal_population=&m->rating_goals[0],.goal_prosperity=&m->rating_goals[1],
        .goal_rating=&m->rating_goals[3],.date_goal_1_enabled=&m->survival_mode,
        .date_goal_1=&m->survival_years,.date_goal_2_enabled=&m->deadline_mode,
        .date_goal_2=&m->deadline_years,.final_goal_enabled=&m->population_goal_enabled,
        .final_goal=&m->population_goal,.start_year=&m->start_year,
        .text_width=h->text_input.drawing.cursor_x,.suffix=" ",.user=u,
        .number_centered=resource_number_centered,.year=editor_draw_year,
        .goal_text_count=editor_goal_text_count};
    pharaoh_scenario_goals_draw_live(&c);
}
static uint8_t editor_monument_valid(void *p,int32_t definition)
{return editor_monument_goods(p,definition);}
static void draw_editor_monument_panel(struct PharaohWindowsCityUi *u) /* 0x005374A0 */
{
    PharaohWindowsStartupHost *const h=u->host;
    PharaohScenarioMetadata *const m=editor_metadata(u);
    PharaohWindowDrawOperations d;
    if(m==NULL||!pharaoh_windows_city_ui_bind_window_draw(h,&d)) return;
    int32_t *const required=m->monument_required_amounts;
    const uint32_t era=m->monument_era; /* read as a DWORD and masked to its byte */
    const PharaohScenarioMonumentButton *const b=(const PharaohScenarioMonumentButton *)
        (const void *)&u->editor_panel_buttons[72];
    const PharaohScenarioMonumentLive c={.draw=&d,.origin_x=&h->graphics.ui_origin_x,
        .origin_y=&h->graphics.ui_origin_y,.focus=&u->editor_panel_focus,
        .normal_font=editor_font_tag(u,NormalFontTag),.title_font=editor_font_tag(u,PanelTitleFontTag),
        .resource_image=editor_font_tag(u,PanelResourceImageTag),.phase=&era,
        .scenario_mode=&h->button_parameter,.slots=m->goal_definition_ids,
        .options=(const PharaohMonumentMenuOption *)(const void *)pharaoh_monument_definitions,
        .resource_goals=required,.rating_enabled=&m->rating_goal_enabled[2],
        .rating_goal=&m->rating_goals[2],.buttons=b,.phase_button=&b[18],
        .rating_suffix="",.resource_suffix=" ",.user=u,.valid_option=editor_monument_valid,
        .resource_allowed=editor_resource_available,.rating=editor_monument_rating,
        .number_centered=resource_number_centered};
    pharaoh_scenario_monument_draw_live(&c);
}
static void draw_editor_permission_panel(struct PharaohWindowsCityUi *u) /* 0x00532FE0 */
{
    PharaohWindowsStartupHost *const h=u->host;
    PharaohScenarioMetadata *const m=editor_metadata(u);
    if(m==NULL) return;
    static const int32_t display_ids[47]={2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,
        22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,322,9,306};
    PharaohPopupWindowState popup={0};
    popup.current_window=*u->current_window;
    popup.origin_x=h->graphics.ui_origin_x;popup.origin_y=h->graphics.ui_origin_y;
    const PharaohScenarioPermissionPanelLive c={.draw={.origin_x=&h->graphics.ui_origin_x,
            .origin_y=&h->graphics.ui_origin_y,.focus=&u->editor_panel_focus,
            .normal_font=editor_font_tag(u,NormalFontTag),
            .title_font=editor_font_tag(u,PanelTitleFontTag),
            .small_font=editor_font_tag(u,634),
            .disabled_font=editor_font_tag(u,PanelHighlightFontTag), /* F56FA4 */
            .user=u,.panel=window_panel,.language=window_text,.centered=window_centered},
        .allowed=m->allowed_buildings,.display_ids=display_ids,.window=u->current_window,
        .redraw=&h->graphics.redraw_requested,.popup=&popup,.graphics=&u->graphics,
        .prerequisite=editor_resource_available};
    pharaoh_scenario_permission_panel_live(&c);
    /* Its 0x004264D0 (no-op callback, mode 1) opens the shared popup window. */
    if(popup.current_window!=*u->current_window) {
        if(u->editor_popup!=NULL) {
            u->editor_popup(u->editor_popup_owner,(int32_t)popup.key);
            h->current_window_id=*u->current_window;
        } else editor_panel_log(u,"the permission popup");
    }
}
static void editor_gods_border(void *p,int32_t style,const PharaohEditorGodsButton *b,
    int32_t selected,int32_t dx,int32_t dy) /* 0x004CD1A0 */
{window_border_rect(p,style,(const int16_t *)(const void *)b,selected,dx,dy);}
static void editor_gods_text(void *p,int32_t group,int32_t entry,const PharaohEditorGodsButton *b,
    int32_t id,uint16_t color,int32_t px,int32_t py,int32_t ox,int32_t oy) /* 0x004D6380 */
{window_centered_rect(p,group,entry,(const int16_t *)(const void *)b,id,color,px,py,ox,oy);}
static void draw_editor_gods_panel(struct PharaohWindowsCityUi *u) /* 0x00537260 */
{
    PharaohWindowsStartupHost *const h=u->host;
    PharaohScenarioMetadata *const m=editor_metadata(u);
    if(m==NULL) return;
    const PharaohEditorGodsButton *const b=(const PharaohEditorGodsButton *)(const void *)
        &u->editor_panel_buttons[52];
    const PharaohEditorGodsState s={.origin_x=&h->graphics.ui_origin_x,
        .origin_y=&h->graphics.ui_origin_y,.focus=&u->editor_panel_focus,
        .font_title=editor_font_tag(u,PanelTitleFontTag),.font_normal=editor_font_tag(u,NormalFontTag),
        .font_label=editor_font_tag(u,PanelLabelFontTag),
        .gods_enabled=(const int16_t *)(const void *)m->god_status,
        .gods_known=(const int16_t *)(const void *)m->temple_complexes,
        .enabled_buttons=b,.known_buttons=&b[10]};
    const PharaohEditorGodsOperations o={.user_data=u,.panel=window_panel,.text=window_text,
        .centered=window_centered,.border=editor_gods_border,.button_text=editor_gods_text};
    pharaoh_editor_gods_window_draw(&s,&o);
}
static void editor_event_border(void *p,int32_t style,const PharaohEditorButtonRect *b,
    int32_t selected,int32_t dx,int32_t dy)
{window_border_rect(p,style,(const int16_t *)(const void *)b,selected,dx,dy);}
static void editor_event_button_text(void *p,int32_t group,int32_t entry,
    const PharaohEditorButtonRect *b,int32_t id,uint16_t color,int32_t px,int32_t py) /* 0x004CD240 */
{
    struct PharaohWindowsCityUi *const u=p;
    PharaohLabelRenderer labels={0};
    labels.origin_x=u->host->graphics.ui_origin_x;labels.origin_y=u->host->graphics.ui_origin_y;
    const PharaohMenuRenderer menu={&labels,u,editor_menu_centered,editor_menu_border};
    pharaoh_menu_draw_centered_rect(&menu,group,entry,(const PharaohMenuRect *)(const void *)b,
        id,color,px,py);
}
static const char *editor_event_type(void *p,int32_t type) /* 0x00448F20 */
{
    struct PharaohWindowsCityUi *const u=p;
    return pharaoh_editor_event_type_name(&u->host->text_selection,type);
}
static void editor_event_select_text(void *p,int32_t group,int32_t entry) /* 0x004CC110 */
{
    struct PharaohWindowsCityUi *const u=p;
    pharaoh_text_select(&u->host->text_selection,group,entry);
}
static int32_t editor_event_resource_group(void *p,const PharaohScenarioEvent *e)
{(void)p;return (int32_t)pharaoh_event_type_resource_group(e);}
static int32_t editor_event_resource_minimum(void *p,const PharaohScenarioEvent *e)
{(void)p;return pharaoh_event_type_resource_minimum(e);}
static uint8_t editor_event_has_chain(void *p,const PharaohScenarioEvent *e)
{(void)p;return pharaoh_scenario_event_has_chain(e);}
static uint8_t editor_event_chains(void *p,const PharaohScenarioEvent *e)
{(void)p;return pharaoh_event_type_chains(e);}
static uint8_t editor_event_has_followup(void *p,const PharaohScenarioEvent *e)
{(void)p;return pharaoh_event_has_followup(e);}
static uint8_t editor_event_has_amount(void *p,const PharaohScenarioEvent *e)
{(void)p;return pharaoh_event_type_has_amount(e);}
static uint8_t editor_event_resource_enabled(void *p,const PharaohScenarioEvent *e)
{(void)p;return pharaoh_event_type_resource_enabled(e);}
static const char *editor_event_summary(void *p,const PharaohScenarioEvent *e) /* 0x00448F60 */
{
    struct PharaohWindowsCityUi *const u=p;
    const PharaohScenarioEventObject *const o=editor_native(u,PHARAOH_SCENE_NATIVE_EVENT_MANAGER,
        sizeof(PharaohScenarioEventObject));
    const PharaohEventSummaryContext c={.events=o->table.events,.event_count=&o->table.count,
        .current_text=&u->host->text_selection.current,.empty_text="",
        .summary=u->editor_event_summary};
    const PharaohEventSummaryOperations ops={.user_data=u,.select_text=editor_event_select_text,
        .resource_group=editor_event_resource_group,.resource_minimum=editor_event_resource_minimum,
        .has_chain=editor_event_has_chain,.chains=editor_event_chains,
        .has_followup=editor_event_has_followup,.has_amount=editor_event_has_amount,
        .resource_enabled=editor_event_resource_enabled};
    return pharaoh_event_summary_text(&c,&ops,e);
}
static void editor_event_string(void *p,const char *text,int32_t x,int32_t y,int32_t id,
    uint16_t color) /* 0x004CC770 */
{window_string(p,(const uint8_t *)text,x,y,id,color);}
static void editor_event_arrows(void *p,int32_t x,int32_t y,int32_t count) /* 0x00425730 */
{
    struct PharaohWindowsCityUi *const u=p;
    image_buttons(p,x,y,u->editor_event_arrows,count);
}
static void editor_event_dot(void *p) /* 0x004484B0 */
{
    struct PharaohWindowsCityUi *const u=p;
    const PharaohScenarioEventObject *const o=editor_native(u,PHARAOH_SCENE_NATIVE_EVENT_MANAGER,
        sizeof(PharaohScenarioEventObject));
    const PharaohEventListScrollContext c=editor_event_scroll(u,o);
    pharaoh_event_list_draw_scroll_dot(&c);
}
static void draw_editor_event_list(struct PharaohWindowsCityUi *u) /* 0x00448640 */
{
    PharaohWindowsStartupHost *const h=u->host;
    const PharaohScenarioEventObject *const o=editor_native(u,PHARAOH_SCENE_NATIVE_EVENT_MANAGER,
        sizeof(PharaohScenarioEventObject));
    if(o==NULL) return;
    const PharaohEditorButtonRect *const b=(const PharaohEditorButtonRect *)(const void *)
        &u->editor_panel_buttons[91];
    const PharaohEventListWindowState s={.origin_x=&h->graphics.ui_origin_x,
        .origin_y=&h->graphics.ui_origin_y,.mouse_handled=&u->ui_redraw,
        .focus=&u->editor_panel_focus,.new_button=&b[12],.delete_button=&b[13],.rows=b,
        .events=o->table.events,.event_count=&o->table.count,.scroll=&o->list_scroll,
        .selected_id=&o->selected_event,.font_normal=editor_font_tag(u,NormalFontTag),
        .font_dim=editor_font_tag(u,PanelAltFontTag),.font_selected=editor_font_tag(u,PanelLabelFontTag)};
    const PharaohEventListWindowOperations ops={.user_data=u,.panel=window_panel,
        .border=editor_event_border,.button_text=editor_event_button_text,
        .type_name=editor_event_type,.summary=editor_event_summary,.text=editor_event_string,
        .image_buttons=editor_event_arrows,.scroll_dot=editor_event_dot};
    pharaoh_event_list_window_draw(&s,&ops);
}
static void editor_keypad_text(void *p,const char *text,int32_t x,int32_t y,int32_t width,
    int32_t id,uint16_t color) /* 0x004CC720 */
{warning_text(p,(const uint8_t *)text,x,y,width,id,color);}
static void editor_keypad_rect(void *p,int32_t x,int32_t y,int32_t w,int32_t h,uint16_t color)
{view_rect(p,x,y,w,h,color);}
static void draw_editor_keypad(struct PharaohWindowsCityUi *u) /* 0x005309B0 */
{
    PharaohWindowsStartupHost *const h=u->host;
    PharaohEditorNumericDialog *const n=&u->editor_numeric;
    const PharaohKeypadDrawContext c={.active=&n->digits,.value=&n->value,
        .highlight=&u->editor_panel_focus,.font=editor_font_tag(u,PanelTitleFontTag),
        .normal_font=editor_font_tag(u,NormalFontTag),.origin_x=&h->graphics.ui_origin_x,
        .origin_y=&h->graphics.ui_origin_y,
        .labels={"1","2","3","4","5","6","7","8","9","0"},.suffix=" ",.user_data=u,
        .panel=window_panel,.fill=window_fill,.rect=editor_keypad_rect,
        .number=resource_number_centered,.text=editor_keypad_text,.centered=window_centered};
    pharaoh_ui_keypad_draw_live(&c,n->x,n->y);
}
static void draw_editor_trade_amounts(struct PharaohWindowsCityUi *u) /* 0x00534320 */
{
    PharaohWindowsStartupHost *const h=u->host;
    const PharaohEmpireObjectRecord *const objects=editor_empire_objects(u);
    if(objects==NULL) return;
    const PharaohPanelExtensions p={.layout=&u->info_layout,.text=&u->text,.panel=&u->info_outer,
        .image=u->images,.resolve_font=extension_font,.font_context=u,
        .origin_x=&h->graphics.ui_origin_x,.origin_y=&h->graphics.ui_origin_y,
        .focused=&u->editor_panel_focus,.font_normal=editor_font_tag(u,NormalFontTag),
        .font_title=editor_font_tag(u,PanelTitleFontTag),
        .icon_base=editor_font_tag(u,PanelResourceImageTag),
        .trade_resources=(const int32_t *)(const void *)pharaoh_windows_editor_cells()->empire_trade_resources,
        .trade_object=&pharaoh_windows_editor_cells()->empire_object,.empire_objects=objects};
    pharaoh_ui_empire_trade_resource_panel(&p);
}
static void editor_price_border(void *p,int32_t style,int32_t x,int32_t y,int32_t w,int32_t h,
    int32_t flags,int32_t ox,int32_t oy) /* 0x004D63D0 */
{window_border(p,style,x,y,w,h,flags,ox,oy);}
static void draw_editor_trade_prices(struct PharaohWindowsCityUi *u) /* 0x00537CF0 */
{
    PharaohWindowsStartupHost *const h=u->host;
    const PharaohTradePricePair *const prices=editor_native(u,PHARAOH_SCENE_NATIVE_RESOURCE_PRICES,
        36u*sizeof(PharaohTradePricePair));
    if(prices==NULL||editor_empire_objects(u)==NULL) return;
    /* The defaults button's rectangle 0x005C3D80 is that table row. */
    const EditorPanelRow *const finish=&editor_panel_rows[227];
    const PharaohTradePricePanelLive c={.draw={.origin_x=&h->graphics.ui_origin_x,
            .origin_y=&h->graphics.ui_origin_y,.focus=&u->editor_panel_focus,
            .normal_font=editor_font_tag(u,NormalFontTag),
            .title_font=editor_font_tag(u,PanelTitleFontTag),
            .small_font=editor_font_tag(u,PanelSmallFontTag),
            .user=u,.panel=window_panel,.language=window_text,.centered=window_centered},
        .display_ids=editor_price_resources+1,.prices=prices,
        .image_base=editor_font_tag(u,PanelResourceImageTag),.suffix=" ",.sprite=sprite,
        .border=editor_price_border,.any_sells=editor_any_sells,.any_buys=editor_any_buys,
        .number_centered=resource_number_centered,.menu_border=window_border_rect,
        .language_rect=window_text_rect,.finish_rect=&finish->left};
    pharaoh_scenario_trade_price_panel_live(&c);
}
static void editor_event_erase(void *p,int32_t id) /* 0x00448E30 on 0x00785D70 */
{
    static PharaohEditorEventList list;
    PharaohScenarioEventObject *const o=editor_event_object(p);
    if(o==NULL) return;
    memcpy(&list,o,offsetof(PharaohEditorEventList,current_year));
    (void)pharaoh_editor_event_erase(&list,id);
    memcpy(o,&list,offsetof(PharaohEditorEventList,current_year));
}
static void editor_event_close(void *p) /* 0x00448CF0 */
{
    struct PharaohWindowsCityUi *const u=p;
    uint8_t redraw=0;
    pharaoh_event_editor_back((uint8_t)u->editor_event_previous,u->current_window,&redraw);
    if(redraw!=0) u->host->graphics.redraw_requested=1;
    u->host->current_window_id=*u->current_window;
}
static void editor_event_catalog(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t font,int32_t color) /* 0x004CCBB0 */
{window_text(p,group,entry,x,y,font,(uint16_t)color,0,0);}
static void editor_event_number_text(void *p,int32_t value,int32_t padding,const char *suffix,
    int32_t x,int32_t y,int32_t font,int32_t color) /* 0x004CCE00 */
{window_number(p,value,(char)padding,suffix,x,y,font,(uint16_t)color,0,0);}
static const int16_t *editor_event_rect(const PharaohNativeGenericButton *b)
{return &((const PharaohGenericButton *)(const void *)b)->bounds.left;}
static void editor_event_edit_border(void *p,int32_t style,const PharaohNativeGenericButton *b,
    int32_t selected,int32_t dx,int32_t dy) /* 0x004CD1A0 */
{window_border_rect(p,style,editor_event_rect(b),selected,dx,dy);}
static void editor_event_edit_text(void *p,int32_t group,int32_t entry,
    const PharaohNativeGenericButton *b,int32_t font,int32_t color,int32_t dx,int32_t dy) /* 0x004CD240 */
{
    editor_event_button_text(p,group,entry,(const PharaohEditorButtonRect *)(const void *)
        editor_event_rect(b),font,(uint16_t)color,dx,dy);
}
static void editor_event_edit_text_left(void *p,int32_t group,int32_t entry,
    const PharaohNativeGenericButton *b,int32_t font,int32_t color,int32_t dx,int32_t dy) /* 0x004CD1F0 */
{
    const struct PharaohWindowsCityUi *const u=p;
    const int16_t *const r=editor_event_rect(b);
    editor_event_catalog(p,group,entry,r[0]+u->host->graphics.ui_origin_x+dx,
        r[1]+u->host->graphics.ui_origin_y+dy,font,color);
}
static void editor_event_edit_number(void *p,int32_t value,int32_t padding,const char *suffix,
    const PharaohNativeGenericButton *b,int32_t font,int32_t color,int32_t dx,int32_t dy) /* 0x004CD2E0 */
{
    const struct PharaohWindowsCityUi *const u=p;
    const int16_t *const r=editor_event_rect(b);
    resource_number_centered(p,value,(char)padding,suffix,r[0]+u->host->graphics.ui_origin_x+dx,
        r[1]+u->host->graphics.ui_origin_y+dy,(int32_t)r[2]-r[0],font,(uint16_t)color);
}
static void editor_event_edit_number_left(void *p,int32_t value,int32_t padding,const char *suffix,
    const PharaohNativeGenericButton *b,int32_t font,int32_t color,int32_t dx,int32_t dy) /* 0x004CD290 */
{summary_number_rect(p,value,padding,suffix,editor_event_rect(b),font,color,dx,dy);}
static void editor_event_edit_year(void *p,int32_t flag,int32_t year,
    const PharaohNativeGenericButton *b,int32_t font,int32_t color,int32_t dx,int32_t dy) /* 0x004CD340 */
{
    const struct PharaohWindowsCityUi *const u=p;
    const int16_t *const r=editor_event_rect(b);
    editor_draw_year(p,flag,year,r[0]+u->host->graphics.ui_origin_x+dx,
        r[1]+u->host->graphics.ui_origin_y+dy,font,(uint16_t)color);
}
#define EDITOR_EVENT_TEST(name,query) \
    static uint8_t name(void *p,const PharaohScenarioEvent *e){(void)p;return (uint8_t)query(e);}
EDITOR_EVENT_TEST(editor_event_is_festival,pharaoh_editor_event_has_phrase_list)        /* 0x00449690 */
EDITOR_EVENT_TEST(editor_event_request_or_gift,pharaoh_event_type_chains)               /* 0x004496B0 */
EDITOR_EVENT_TEST(editor_event_subtypes,pharaoh_editor_event_has_subtype)               /* 0x00449640 */
EDITOR_EVENT_TEST(editor_event_uses_route,pharaoh_event_type_uses_city)                 /* 0x00449370 */
EDITOR_EVENT_TEST(editor_event_route_kind,pharaoh_event_type_is_invasion)               /* 0x00449380 */
EDITOR_EVENT_TEST(editor_event_amount,pharaoh_event_type_has_amount)                    /* 0x00449620 */
EDITOR_EVENT_TEST(editor_event_invasion,pharaoh_event_is_invasion_kind)                 /* 0x00449630 */
EDITOR_EVENT_TEST(editor_event_uses_resource,pharaoh_event_type_resource_enabled)       /* 0x004493B0 */
EDITOR_EVENT_TEST(editor_event_months,pharaoh_event_has_months)                         /* 0x004495D0 */
EDITOR_EVENT_TEST(editor_event_phrase,pharaoh_editor_event_has_phrase_number)           /* 0x00449660 */
EDITOR_EVENT_TEST(editor_event_chain_test,pharaoh_scenario_event_has_chain)             /* 0x004495F0 */
EDITOR_EVENT_TEST(editor_event_military,pharaoh_event_has_followup)                     /* 0x00449600 */
#undef EDITOR_EVENT_TEST
static int32_t editor_event_group(void *p,const PharaohScenarioEvent *e)
{(void)p;return pharaoh_event_subtype_group(e);} /* 0x00449B30 */
static int32_t editor_event_resources_group(void *p,const PharaohScenarioEvent *e)
{(void)p;return (int32_t)pharaoh_event_type_resource_group(e);} /* 0x004495C0 */
static uint8_t editor_event_resource_test(void *p,const PharaohScenarioEvent *e,int32_t resource)
{(void)p;return (uint8_t)pharaoh_event_resource_in_range(e,resource);} /* 0x00449550 */
static uint8_t editor_event_link_test(void *p,const PharaohScenarioEvent *e,int32_t linked) /* 0x004496D0 */
{
    const PharaohScenarioEventObject *const o=editor_event_object(p);
    return o!=NULL?(uint8_t)pharaoh_event_link_distinct_result(o->table.events,
        (size_t)o->table.count,e,linked):0;
}
static void draw_editor_event_window(struct PharaohWindowsCityUi *u) /* 0x0044AAF0 */
{
    PharaohWindowsStartupHost *const h=u->host;
    PharaohScenarioEventObject *const o=editor_event_object(u);
    const PharaohScenarioMetadata *const m=editor_metadata(u);
    if(o==NULL||m==NULL) return;
    const PharaohEventEditContext c={.events=o->table.events,.event_count=&o->table.count,
        .selected=&o->selected_event,.origin_x=&h->graphics.ui_origin_x,
        .origin_y=&h->graphics.ui_origin_y,.text_width=h->text_input.drawing.cursor_x,
        .focus=&u->editor_panel_focus,
        .buttons=(const PharaohNativeGenericButton *)(const void *)&u->editor_panel_buttons[228],
        .number_suffix=" ",.start_year=&m->start_year,.font=editor_font_tag(u,NormalFontTag),
        .title_font=editor_font_tag(u,PanelTitleFontTag)};
    const PharaohEventEditOperations p={.user_data=u,.delete_event=editor_event_erase,
        .close=editor_event_close,.outer_panel=window_panel,.draw_catalog=editor_event_catalog,
        .draw_number=editor_event_number_text,.draw_catalog_centered=editor_menu_centered,
        .border=editor_event_edit_border,.button_text=editor_event_edit_text,
        .button_text_left=editor_event_edit_text_left,.button_number=editor_event_edit_number,
        .button_number_left=editor_event_edit_number_left,.button_year=editor_event_edit_year,
        .is_festival=editor_event_is_festival,.is_request_or_gift=editor_event_request_or_gift,
        .has_subtypes=editor_event_subtypes,.uses_route=editor_event_uses_route,
        .has_route_kind=editor_event_route_kind,.has_amount=editor_event_amount,
        .is_invasion=editor_event_invasion,.uses_resource=editor_event_uses_resource,
        .is_request_or_invasion=editor_event_months,.has_phrase=editor_event_phrase,
        .has_chain=editor_event_chain_test,.is_military=editor_event_military,
        .subtype_group=editor_event_group,.resource_group=editor_event_resources_group,
        .resource_in_range=editor_event_resource_test,.link_distinct=editor_event_link_test};
    pharaoh_event_edit_window_draw(&c,&p);
}
static void draw_editor_panel(struct PharaohWindowsCityUi *u)
{
    if(!u->editor_panels_ready) editor_panels_initialize(u);
    switch(*u->current_window) {
    case WindowEditorStartYear: case WindowEditorFlood: draw_editor_values_panel(u); break;
    case WindowEditorAllowedBuildings: draw_editor_permission_panel(u); break;
    case WindowEditorGods: draw_editor_gods_panel(u); break;
    case WindowEditorMonuments: draw_editor_monument_panel(u); break;
    case WindowEditorEventList: draw_editor_event_list(u); break;
    case WindowEditorWinCriteria: draw_editor_goals_panel(u); break;
    case WindowEditorSettings: draw_editor_settings_panel(u); break;
    case EditorNumericWindow: draw_editor_keypad(u); break;
    case WindowEditorTradeAmounts: draw_editor_trade_amounts(u); break;
    case WindowEditorTradePrices: draw_editor_trade_prices(u); break;
    case WindowEditorEvent: draw_editor_event_window(u); break;
    default: break;
    }
}
static int32_t editor_panel_frame_input(struct PharaohWindowsCityUi *u)
{
    const EditorPanelWindow *const w=editor_panel_window(*u->current_window);
    return w!=NULL?editor_panel_input(u,w):0;
}
/* The right-press return: the numeric dialog's stored window 0x00605980,
   0x00448CF0 for the event window, otherwise the window's fixed return. */
static uint8_t editor_panel_back(struct PharaohWindowsCityUi *u,uint8_t window)
{
    if(window==EditorNumericWindow) return (uint8_t)u->editor_numeric.return_window;
    if(window==WindowEditorEvent) {
        uint8_t next=window,redraw=0;
        pharaoh_event_editor_back((uint8_t)u->editor_event_previous,&next,&redraw);
        return next;
    }
    const EditorPanelWindow *const w=editor_panel_window(window);
    return w!=NULL?w->back:WindowCity;
}
