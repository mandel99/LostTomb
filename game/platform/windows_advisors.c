/* Host owner of the advisor window (window 7). */
#include "pharaoh/platform/windows_advisors.h"
#include "pharaoh/ui/popup_message.h"
#include "pharaoh/ui/window_state_actions.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "pharaoh/platform/windows_city_ui.h"
#include "pharaoh/ui/panel_and_slider.h"
#include "pharaoh/ui/dialog_controls_live.h"
#include "pharaoh/ui/city_pending_actions.h"
#include "pharaoh/ui/image_button_input.h"
#include "pharaoh/ui/message_actions.h"
#include "pharaoh/platform/windows_city_messages.h"
#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/scenario/saved_scene_native.h"
#include "pharaoh/scenario/scenario_metadata.h"
#include "pharaoh/ui/advisor_open.h"
#include "pharaoh/ui/advisor_windows.h"
#include "pharaoh/ui/image_button_input.h"
#include "pharaoh/ui/military_advisor.h"
#include "pharaoh/ui/military_overseer_actions.h"
#include "pharaoh/military/native_orders.h"
#include "pharaoh/military/army_update.h"
#include "pharaoh/map/ferry_routing.h"
#include "pharaoh/ui/unit_panel_live.h"
#include "pharaoh/building/kingdom_access.h"
#include "pharaoh/ui/finance_advisor_live.h"
#include "pharaoh/ui/health_religion_advisors_live.h"
#include "pharaoh/ui/coverage_advisors_live.h"
#include "pharaoh/scenario/scene_counts.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/core/static_objects.h"
#include "pharaoh/events/event_queries.h"
#include "pharaoh/military/transport_boats.h"
#include "pharaoh/platform/windows_simulation.h"
#include "pharaoh/ui/request_advisor_live.h"
#include "pharaoh/ui/population_advisor_live.h"
#include "pharaoh/ui/advisor_graphs_live.h"
#include "pharaoh/ui/advisor_panels_live.h"
#include "pharaoh/ui/ratings_advisor_live.h"
#include "pharaoh/population/food_supply_query.h"
#include "pharaoh/ui/building_info_industry_live.h"
#include "pharaoh/map/house_water.h"
#include "pharaoh/events/request_due_months.h"
#include "pharaoh/ui/political_actions.h"
#include "pharaoh/runtime/text_loading.h"
#include "pharaoh/scenario/scenario_metadata.h"
#include "pharaoh/ui/window_extensions_live.h"
#include "pharaoh/ui/resource_list_live.h"
#include "pharaoh/ui/list_scroll_live.h"
#include "pharaoh/ui/economy_actions.h"
#include "pharaoh/ui/panel_extensions.h"
#include "pharaoh/city/advisor_finance.h"
#include "pharaoh/ui/advisor_festival_live.h"
#include "pharaoh/ui/additional_draw_leaves.h"
#include "pharaoh/religion/building_types.h"
#include "pharaoh/ui/city_summary_live.h"
#include "pharaoh/ui/monument_provision_live.h"
#include "pharaoh/monuments/build_requirements.h"
#include "pharaoh/monuments/burial_goods.h"
#include "pharaoh/monuments/base_progress.h"
#include "pharaoh/monuments/stages.h"
#include "pharaoh/monuments/royal_tomb_images.h"
#include "pharaoh/scenario/scene_monument_images.h"
#include "pharaoh/ui/monument_tokens.h"
#include "pharaoh/commerce/storage_withdraw.h"
#include "pharaoh/ui/objective_panel_live.h"
#include "pharaoh/ui/unit_command_ui.h"
#include "pharaoh/events/request_status.h"
#include "pharaoh/scenario/request_dispatch.h"
#include "pharaoh/ui/window_state_actions.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/ui/window_ids.h"
#include "pharaoh/ui/resource_settings_live.h"
#include "pharaoh/ui/empire_map_live.h"
#include "pharaoh/ui/empire_window_draw.h"
#include "pharaoh/ui/empire_window_frame.h"
#include "pharaoh/ui/empire_city_trade_live.h"
#include "pharaoh/ui/empire_hit_testing.h"
#include "pharaoh/editor/empire_object_nudge.h"
#include "pharaoh/ui/editor_city_route_actions_live.h"
#include "pharaoh/ui/small_button_callbacks.h"
#include "pharaoh/ui/settings_actions.h"
#include "pharaoh/monuments/progress_reports.h"
#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/assets/sprite_libraries.h"
#include "pharaoh/runtime/camera_scroll.h"
#include "pharaoh/rendering/image_draw.h"
#include "pharaoh/editor/popup_actions.h"
#include "pharaoh/editor/numeric_dialog.h"
#include "pharaoh/editor/permission_buttons.h"
#include "pharaoh/simulation/finance_calendar.h"
#include "pharaoh/ui/build_menu.h"
#include "pharaoh/commerce/trade_mode_live.h"
#include "pharaoh/commerce/resource_supply.h"
#include "pharaoh/scenario/saved_game_initialize.h"
#include "pharaoh/ui/generic_button_input.h"
#include "pharaoh/ui/generic_button_focus.h"
#include "pharaoh/ui/victory_dialog.h"
#include "pharaoh/ui/table_actions.h"
#include "pharaoh/core/static_objects.h"
#include "pharaoh/building/record_leaf_queries.h"
#include "pharaoh/platform/windows_startup_dispatch.h"
#include "pharaoh/platform/windows_timed_window.h"
#include "pharaoh/scenario/city_score.h"
#include "pharaoh/scenario/mission_result_record.h"
#include "pharaoh/ui/high_score_store_live.h"
#include "pharaoh/ui/high_score_update_live.h"
#include "pharaoh/ui/mission_intermezzo.h"
#include "pharaoh/ui/player_selection.h"
#include "pharaoh/ui/token_expansion.h"
#include "pharaoh/ui/message_dialog_draw_live.h"
#include "pharaoh/ui/message_dialog_live.h"
#include "pharaoh/ui/focus_buttons_live.h"
#include "pharaoh/events/gift_buttons.h"
#include "pharaoh/ui/rich_text.h"
#include "pharaoh/platform/windows_event_text.h"
#include "pharaoh/platform/windows_editor.h"
#include "pharaoh/ui/input_dispatch_partial.h"
#include "pharaoh/ui/empire_object_place.h"
#include "pharaoh/ui/file_menu_draw_live.h"
#include "pharaoh/ui/empire_editor_info_live.h"
#include "pharaoh/editor/route_geometry.h"
#include "pharaoh/editor/route_remove_point_live.h"
#include "pharaoh/editor/city_route_buttons.h"
#include "pharaoh/editor/city_detail_buttons.h"
#include "pharaoh/commerce/empire_city_init.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/commerce/empire_images.h"
#include "pharaoh/ui/festival_window.h"

enum { ADVISOR_TABS = 14 };

/* Pinned 0x005F8320: fourteen 36-byte tab records (action 0x0040B4E0, the
   parameter at +0x1C is the advisor; the last tab, parameter 0, returns to
   the city). The trigger after the records is 0. */
static const uint32_t native_tabs[ADVISOR_TABS*9]={
    589836,2097185,28049412,0,4240608,5371776,1,1,0,
    589876,2097191,28049412,4,4240608,5371776,1,2,0,
    589920,2097186,28049412,8,4240608,5371776,1,4,0,
    589959,2097190,28049412,12,4240608,5371776,1,5,0,
    590002,2097198,28049412,16,4240608,5371776,1,6,0,
    590053,2097200,28049412,20,4240608,5371776,1,7,0,
    590106,2097187,28049412,24,4240608,5371776,1,8,0,
    590145,2097190,28049412,28,4240608,5371776,1,9,0,
    590187,2097191,28049412,32,4240608,5371776,1,10,0,
    590230,2097187,28049412,36,4240608,5371776,1,11,0,
    590269,2097192,28049412,40,4240608,5371776,1,12,0,
    590314,2097198,28049412,44,4240608,5371776,1,13,0,
    590366,2097192,28049412,48,4240608,5371776,1,14,0,
    590412,2097194,28049412,52,4240608,5371776,1,0,0};
/* Pinned 0x005C7B80: the help button (action 0x00407290); trailing trigger 4. */
static const uint32_t native_help[9]={0xfff9000bu,1769499,26411012,0,4223632,5371776,1,0,0};
enum { TAB_ACTION = 0x0040b4e0, HELP_ACTION = 0x00407290 };
/* Pinned 0x005C7BC8: festival dialog 0x2B help 0x0040AAC0, back 0x0040AAE0, hold
   0x0040AB00, cancel 0x0040AAE0; trailing trigger 4 (0x005C7C58). */
static const uint32_t native_trade_opened_buttons[18]={
    0x00f8005cu,0x001c001cu,0x01770004u,12,0x0040a0e0u,0x0051f780u,1,6,0, /* commerce overseer */
    0x00fc020au,0x00180018u,0x01930004u,4,0x00409530u,0x0051f780u,1,0,0}; /* back to the map */
static const uint32_t native_world_map_buttons[27]={
    0,0x001b001bu,0x01930004u,0,0x00409510u,0x0051f780u,1,0,0, /* 0x005C7CE8 help */
    0,0x00180018u,0x01930004u,4,0x00409520u,0x0051f780u,1,0,0, /* 0x005C7D10 exit */
    0x0000fffcu,0x001c001cu,0x01770004u,12,0x0040a0e0u,0x0051f780u,1,6,0}; /* 0x005C7D38 commerce */
static const uint32_t native_festival_buttons[36]={
    0x013c003au,0x001b001bu,0x01930004u,0,0x0040aac0u,0x0051f780u,1,0,0,
    0x013f022eu,0x00180018u,0x01930004u,4,0x0040aae0u,0x0051f780u,1,0,0,
    0x013d0190u,0x00220022u,0x016d0004u,0,0x0040ab00u,0x0051f780u,1,1,0,
    0x013d0166u,0x00220022u,0x016d0004u,4,0x0040aae0u,0x0051f780u,1,0,0};
/* Pinned 0x005C7C58: the hold-festival window 0x52's copy of the same four
   buttons, drawn and handled at 30,30. */
static const uint32_t native_hold_festival_buttons[36]={
    0x013c003au,0x001b001bu,0x01930004u,0,0x0040aac0u,0x0051f780u,1,0,0,
    0x013f022eu,0x00180018u,0x01930004u,4,0x0040aae0u,0x0051f780u,1,0,1,
    0x013d0190u,0x00220022u,0x016d0004u,0,0x0040ab00u,0x0051f780u,1,1,1,
    0x013d0166u,0x00220022u,0x016d0004u,4,0x0040aae0u,0x0051f780u,1,0,1};
enum { FESTIVAL_HELP = 0x0040aac0, FESTIVAL_BACK = 0x0040aae0, FESTIVAL_HOLD = 0x0040ab00 };
/* Pinned 0x005C8168: popup accept 0x00426590 at 256,100 and cancel 0x004265B0 at
   192,100; the next record's trigger 4 is the trailing trigger. */
static const uint32_t native_popup_buttons[18]={
    0x00640100u,0x00220022u,0x016d0004u,0,0x00426590u,0x0051f780u,1,1,0,
    0x006400c0u,0x00220022u,0x016d0004u,4,0x004265b0u,0x0051f780u,1,0,0};
enum { POPUP_ACCEPT = 0x00426590, POPUP_CANCEL = 0x004265b0, POPUP_TRAILING_TRIGGER = 4 };
/* Set while a popup opened by an advisor page owns window 0x3F. */
static uint8_t advisor_popup_active;
/* The popup state 0x00705704..0x00705718 the advisors draw; other owners
   (the building info buttons) open it through 0x004264D0 directly. */
static const PharaohPopupWindowState *shared_popup;
/* Window 0x4F advisor buttons (pinned 5F78F0): 0 -> 5C7E48 (message help 0x004E2360),
   1..12 -> 5C7EC0 + 0x28*(i-1) (0x0040A0E0, parameter i); trailing trigger 27. */
static const uint8_t advice_image_offsets[13]={0,0,3,3,6,9,0xc,0xf,0x12,0x15,0x18,0x1b,0x1e};
enum { ADVICE_OPEN = 0x0040a0e0, ADVICE_HELP = 0x004e2360 };
/* Pinned 0x006035E0: resource settings help 0x00559DE0, back 0x00559E00; the adjacent
   storage at 0x603628 gives trailing trigger 0x3634. */
static const uint32_t native_trade_images[18]={
    0x014c001au,0x001b001bu,0x01930004u,0,0x00559de0u,0x0051f780u,1,0,0,
    0x014f024eu,0x00180018u,0x01930004u,4,0x00559e00u,0x0051f780u,1,0,0};
enum { SETTINGS_HELP = 0x00559de0, SETTINGS_BACK = 0x00559e00, SETTINGS_ARROW = 0x00559cd0 };
enum { WORLD_MAP_HELP = 0x00409510, WORLD_MAP_EXIT = 0x00409520, TRADE_OPENED_MAP = 0x00409530 };

/* Number suffixes: 0x0057C048 " ", 0x005F89D4 "%)", 0x005F89D0 " )", 0x005E03EC " Db". */
static const char suffix_space[]=" ",suffix_percent[]="%)",suffix_paren[]=" )",suffix_debens[]=" Db";
/* 0x005E03FC "%", 0x005F89D8 "db" (finance advisor). */
static const char percent_text[]="%",deben_short_text[]="db",suffix_5f89cc[]="Db";
/* 0x005F76C0 "$": the ratings value suffix. */
static const char suffix_dollar[]="$";

/* Pinned rectangles (left, top, right, bottom) of the military footer buttons
   0x005C4EC8 (return) and 0x005C4EE4 (recall). */
static const int16_t military_return_rect[4]={532,347,612,395};
static const int16_t military_recall_rect[4]={545,35,620,70};
enum { FORMATION_RECORDS = 50 };
/* LOSTTOMB_DIAGNOSTIC_ADVISORS=1: every tab drawn and enabled (diagnostics only). */
/* Pinned 0x005C5B90 (up) and 0x005C5B78 (down): square buttons, action 0x0040C760. */
static const uint8_t native_resource_up[24]={24,0,0,0,16,0,24,0,96,199,64,0,0,0,0,4,0,0,0,0,1,0,0,0};
static const uint8_t native_resource_down[24]={0,0,0,0,18,0,24,0,96,199,64,0,0,0,0,4,1,0,0,0,1,0,0,0};
/* Pinned 0x005C59E8: five 28-byte god name button rects (religion page). */
static const uint8_t native_god_buttons[140]={40,0,67,0,56,2,106,0,160,209,64,0,128,247,81,0,0,0,0,1,0,0,0,0,0,0,0,0,40,0,107,0,56,2,146,0,160,209,64,0,128,247,81,0,0,0,0,1,1,0,0,0,0,0,0,0,40,0,147,0,56,2,186,0,160,209,64,0,128,247,81,0,0,0,0,1,2,0,0,0,0,0,0,0,40,0,187,0,56,2,226,0,160,209,64,0,128,247,81,0,0,0,0,1,3,0,0,0,0,0,0,0,40,0,227,0,56,2,10,1,160,209,64,0,128,247,81,0,0,0,0,1,4,0,0,0,0,0,0,0};
/* Pinned 0x005C5878: thirteen 28-byte city summary row rects. */
static const uint8_t native_summary_rows[364]={60,0,66,0,76,2,86,0,48,209,64,0,128,247,81,0,0,0,0,1,0,0,0,0,0,0,0,0,60,0,86,0,76,2,106,0,48,209,64,0,128,247,81,0,0,0,0,1,1,0,0,0,0,0,0,0,60,0,106,0,76,2,126,0,48,209,64,0,128,247,81,0,0,0,0,1,2,0,0,0,0,0,0,0,60,0,126,0,76,2,146,0,48,209,64,0,128,247,81,0,0,0,0,1,3,0,0,0,0,0,0,0,60,0,146,0,76,2,166,0,48,209,64,0,128,247,81,0,0,0,0,1,4,0,0,0,0,0,0,0,60,0,166,0,76,2,186,0,48,209,64,0,128,247,81,0,0,0,0,1,5,0,0,0,0,0,0,0,60,0,186,0,76,2,206,0,48,209,64,0,128,247,81,0,0,0,0,1,6,0,0,0,0,0,0,0,60,0,206,0,76,2,226,0,48,209,64,0,128,247,81,0,0,0,0,1,7,0,0,0,0,0,0,0,60,0,226,0,76,2,246,0,48,209,64,0,128,247,81,0,0,0,0,1,8,0,0,0,0,0,0,0,60,0,246,0,76,2,10,1,48,209,64,0,128,247,81,0,0,0,0,1,9,0,0,0,0,0,0,0,60,0,10,1,76,2,30,1,48,209,64,0,128,247,81,0,0,0,0,1,10,0,0,0,0,0,0,0,60,0,30,1,76,2,50,1,48,209,64,0,128,247,81,0,0,0,0,1,11,0,0,0,0,0,0,0,60,0,50,1,76,2,70,1,48,209,64,0,128,247,81,0,0,0,0,1,11,0,0,0,0,0,0,0};
/* Pinned 0x005C5798: eight 28-byte monument provision row rects. */
static const uint8_t native_provision_buttons[224]={38,0,58,0,86,2,100,0,112,205,64,0,128,247,81,0,0,0,0,1,0,0,0,0,0,0,0,0,38,0,100,0,86,2,142,0,112,205,64,0,128,247,81,0,0,0,0,1,1,0,0,0,0,0,0,0,38,0,142,0,86,2,184,0,112,205,64,0,128,247,81,0,0,0,0,1,2,0,0,0,0,0,0,0,38,0,184,0,86,2,226,0,112,205,64,0,128,247,81,0,0,0,0,1,3,0,0,0,0,0,0,0,38,0,226,0,86,2,12,1,112,205,64,0,128,247,81,0,0,0,0,1,4,0,0,0,0,0,0,0,38,0,22,1,86,2,64,1,32,207,64,0,128,247,81,0,0,0,0,1,0,0,0,0,0,0,0,0,38,0,64,1,86,2,106,1,32,207,64,0,128,247,81,0,0,0,0,1,1,0,0,0,0,0,0,0,38,0,106,1,86,2,148,1,32,207,64,0,128,247,81,0,0,0,0,1,2,0,0,0,0,0,0,0};
static const uint8_t diagnostic_available[15]={1,1,1,1,1,1,1,1,1,1,1,1,1,1,1};

struct PharaohWindowsAdvisors {
    PharaohWindowsStartupHost *host;
    PharaohMissionScene *scene;
    PharaohWindowsSimulation *simulation;
    uint8_t *current_window;
    /* Runtime cells: 605A44 current advisor, F53F48 open step, F53F0C/08/04/00
       panel, D3B56C/74/68/70 view, 605988 labor category, 605984 priority limit,
       7056C8 focus. */
    uint32_t current_advisor;
    int32_t open_ticks,panel_x,panel_y,panel_width,panel_height;
    int32_t view_x,view_width,view_y,view_height;
    int32_t labor_category,priority_limit,focus;
    PharaohImageButtonRecord tabs[ADVISOR_TABS],help[1];
    PharaohAdvisorInitializeContext initialize;
    int32_t initialize_bound;
    PharaohAdvisorOpenContext open;
    PharaohWindowGlobals globals;
    PharaohWindowDrawOperations draw;
    PharaohAdvisorFrameContext frame;
    PharaohLaborAdvisorContext labor;
    /* Runtime cells: F53DD4 formation count, F53DD0 ship count, 5F8518 recall shown. */
    int32_t formation_count,ship_count;
    uint8_t recall_shown;
    int32_t selected_request; /* 0x006057E4 */
    struct {
        PharaohNativeLegionOrderContext orders;
        PharaohRequestTravelContext travel;
        PharaohLegionRequestContext legions;
        PharaohMilitaryRequestDispatchContext military;
        PharaohStorageWithdrawContext storage;
        PharaohRequestDispatchContext dispatch;
    } request_owners; /* 0x0044C1A0 over the live city */
    PharaohRequestListOperations requests;
    PharaohMilitaryAdvisorContext military;
    PharaohFinanceAdvisorLive finance;
    PharaohHealthReligionAdvisorLive health;
    PharaohCoverageAdvisorLive coverage;
    PharaohRequestAdvisorLive request;
    /* Page 4 foreground 0x00524840: the savings, salary and gift controls. */
    PharaohPoliticalPanelLive political;
    PharaohPoliticalPlayerView political_view; /* the current player's fields */
    int32_t political_player; /* always 0: political_view is the current player */
    /* Page 7 graph work cells: F53DCC/F53DC8/D3B550 and EA1800..0C. */
    int32_t graph_scale,graph_shift,graph_clip_bottom;
    PharaohPopulationGraphDates graph_dates;
    PharaohPopulationGraphContext graph_calendar;
    PharaohAdvisorGraphsLive graphs;
    PharaohBitmapTextCenteredNativeContext graph_number;
    const PharaohPopulationHistory *population_histories[2];
    PharaohHistoryGraphLive population_history;
    PharaohFoodSupplyQueryContext population_food;
    PharaohPopulationAdvisorLive population;
    int32_t population_bound;
    PharaohRatingsAdvisorLive ratings;
    PharaohTabStripContext rating_tabs;
    PharaohSpriteColumnContext rating_columns;
    int32_t ratings_bound;
    /* Page 6: 603322/603326 luxury markers, 5C5B90/5C5B78 scroll buttons. */
    PharaohPanelExtensions resource_panel;
    PharaohWindowExtensionsLive resource_page;
    PharaohResourceListLive resource_list;
    PharaohPlayerListScroll resource_scroll;
    PharaohLuxuryGoodsContext luxury;
    PharaohSquareButtonRecord resource_up,resource_down;
    uint16_t luxury_marker_top,luxury_marker_bottom;
    int32_t resources_bound;
    /* Page 11: EADD44 religion detail mode, the footer 0x00528F10 and border 0x005292B0. */
    int32_t religion_mode;
    PharaohAdvisorFestivalLive festival;
    PharaohAdditionalBorderBindings festival_border;
    int32_t religion_bound;
    /* Page 13 (0x0052C570). */
    PharaohCitySummaryLive summary;
    PharaohMessageTokenContext summary_messages;
    int32_t summary_bound;
    /* Page 14: background 0x0052B520 and the provision rows 0x0052B6D0. */
    PharaohAdvisorPanelLive monuments_panel;
    PharaohMonumentProvisionLive provisions;
    int32_t monuments_bound;
    /* 785424: 0x80 bytes up to the next global 7854A4, "%s %s" of the name and title. */
    char player_title_name[0x80];
    int32_t coverage_bound;
    /* Window 5 message dialog: background 0x004C5E60, close 0x004C7F30.
       Native cells: D3B160/D3B15C x/y, D3B144 padding, D3B154/D3B150 body,
       D3B158 subtitle width, D3B138/13C/148/14C/134 body metrics,
       D3B164/D3B168 active fonts, D3B140 background suppression,
       0x00978D7C special image mode, D3B55C/558/554/550 clip and the
       0x005C7E10/0x005C7E38 scroll-button enables. */
    PharaohMessageDialogDrawLive dialog;
    PharaohMessageDialogDrawOperations dialog_ops;
    PharaohMessageDialogLiveCloseContext dialog_close;
    /* The window video 0x00539170 stops when a video message closes. */
    PharaohSmackerWindowVideoState *dialog_video;
    const PharaohSmackerWindowVideoStopOperations *dialog_video_stop;
    /* 0x00409FA0 selects text 5:124 into the secondary cell 0x00E20764. */
    PharaohTextSelection route_secondary_text;
    int32_t dialog_x,dialog_y,dialog_padding,dialog_body_x,dialog_body_y;
    int32_t dialog_subtitle_width,dialog_line_count,dialog_visible_lines;
    int32_t dialog_body_height,dialog_body_width,dialog_scroll;
    int32_t dialog_font_a,dialog_font_b,dialog_suppress,dialog_special_mode;
    int32_t dialog_clip_left,dialog_clip_right,dialog_clip_top,dialog_clip_bottom;
    /* The scroll thumb 0x004C72B0 reads three more cells. Their writer is the
       dialog controls 0x004C7340, which the host does not run yet, so they keep
       the value native leaves on a freshly opened dialog: position at the top
       and no dragged override. */
    int32_t dialog_scroll_position; /* D3B130 */
    int32_t dialog_thumb_override;  /* D3B12C */
    int32_t dialog_thumb_offset;    /* D3B128 */
    PharaohSliderDrawBindings dialog_thumb;
    /* The controls 0x004C7340 (draw) and 0x004C7770 (input): the back, dismiss
       and scroll buttons, the category row and the scrollbar drag. Tables
       transcribed from the pinned image at 0x005C7DA8..0x005C8050. */
    PharaohDialogControlsLive dialog_controls;
    PharaohImageButtonRecord dialog_back[1],dialog_dismiss[1],dialog_up[1];
    PharaohImageButtonRecord dialog_down[1],dialog_extra[1],dialog_category[8][1];
    int32_t dialog_category_id;        /* D3A6E8 */
    /* 0x005E02C0 refuse, 0x005E02DC later and 0x005E02F8 accept. */
    PharaohGenericButton dialog_request[3];
    int32_t dialog_history_count;      /* D3AAE0 */
    int32_t dialog_history_page[199];  /* D3AE04 */
    int32_t dialog_history_scroll[199];/* D3AAE4 */
    PharaohButtonHitState dialog_hit;
    PharaohImageButtonInputState dialog_input;
    uint32_t dialog_controls_reported;
    int32_t dialog_resource,dialog_month,dialog_year_value;
    uint8_t dialog_scroll_up,dialog_scroll_down;
    uint32_t dialog_reported;
    int32_t dialog_bound;
    PharaohImageButtonInputState input;
    uint32_t reported;
    uint32_t shown; /* window 7 was drawn last frame */
    /* Labor page inputs: rows 5C4AB8, priority popup 5C4BB8, wage arrows 5C8D08,
       priority order scratch 605768. */
    PharaohGenericButton labor_rows[9],priority_buttons[10];
    PharaohSquareButtonRecord wage_arrows[2];
    PharaohGenericButton page_buttons[15][20]; /* window 7 rows per advisor (0x004D8310 counts) */
    PharaohGenericButton religion_gods[5]; /* 0x005C59E8 */
    PharaohGenericButton resource_rows[18]; /* 0x006032E8 */
    PharaohGenericButton salary_buttons[12],donate_buttons[7],gift_buttons[5]; /* 5C5468, 5C55B8, 5C5680 */
    PharaohGenericButton festival_rows[8];     /* 5C51A8 */
    PharaohImageButtonRecord festival_buttons[4]; /* 5C7BC8 */
    PharaohGenericButton hold_festival_rows[8];   /* 5C5288, the rows of 5C51A8 */
    PharaohImageButtonRecord hold_festival_buttons[4]; /* 5C7C58 */
    /* Window 0x3F opened by 0x004264D0 from an advisor page: state 705704..705718,
       flag D3B439, image buttons 5C8168 (accept 0x00426590, cancel 0x004265B0). */
    PharaohPopupWindowState popup;
    PharaohImageButtonRecord popup_buttons[2];
    PharaohPopupMessageOperations popup_draw;
    uint8_t popup_mouse_handled; /* E38DC9 */
    PharaohImageButtonRecord advice_buttons[13]; /* table 5F78F0 -> 5C7E48, 5C7EC0..5C8078 */
    /* Window 0x28: resource 60598C, focus cells 7056C4/7056C0, rows 6034E0/603520/
       603540/603560, image buttons 6035E0, arrows 6035B0 (import) / 603580 (export). */
    int32_t settings_resource,trade_focus,stockpile_focus;
    PharaohGenericButton trade_rows[4];
    PharaohImageButtonRecord trade_images[2];
    PharaohSquareButtonRecord trade_arrows[2][2];
    PharaohResourceSettingsLive resource_settings;
    const PharaohEmpireSupplyContext *trade_supply;
    int32_t settings_bound;
    PharaohSquareButtonRecord donate_arrows[2]; /* 0x005C8D68 */
    /* Burial provisions dialog (window 0x4C). */
    PharaohGenericButton burial_buttons[3]; /* 0x005C5710 */
    PharaohSquareButtonRecord burial_arrows[2]; /* 0x005C5768 */
    /* Window 0x43, the first victory dialog. */
    PharaohGenericButton victory_buttons[3]; /* 0x005C65D0 */
    /* 0x005C6628 new game, 0x005C6648 new game and replay, 0x005C6680
       lower the goal, new game and replay. */
    PharaohGenericButton defeat_buttons[3][3];
    int32_t victory_panel_x,victory_panel_y; /* 0x00F53DB8, 0x00F53DB4 */
    uint8_t victory_label_focused;           /* 0x00E2079A */
    uint32_t defeat_selected_value;          /* 0x00E39080 */
    uint8_t *victory_cheated;                /* 0x00E38DD7 */
    int32_t end_transition_flag;             /* 0x007028F4 */
    int32_t high_score_result;               /* 0x00D38700 */
    char previous_family[32];                /* 0x00D386E0 */
    char profile_path[260];                  /* 0x00EADDA0 */
    int32_t *burial_required,*burial_delivered; /* 0x00784DE8, 0x00784E78 */
    /* World map (window 0x14). Cells the original keeps outside the saved game. */
    PharaohImageButtonRecord trade_opened_buttons[2]; /* 0x005C7D60 */
    PharaohImageButtonRecord world_buttons[3]; /* 0x005C7CE8 help, 0x005C7D10 exit, 0x005C7D38 commerce */
    PharaohGenericButton world_open_route; /* 0x005C3DA0 */
    const uint8_t *animation_due; /* 0x00605B38 */
    PharaohImageDrawState *image_state; /* crop: 0x00D3B56C/68 scroll, 0x00D3B574/70 view */
    PharaohSpriteClipState *image_clip; /* 0x00D3B55C/54/58/50 */
    int32_t world_animation,world_route_animation; /* 0x00F53FD8, 0x00F53FE0 */
    int32_t world_selected_route; /* 0x005D2E88 */
    int32_t world_editor_route; /* 0x005D2A30, editor only */
    int32_t world_editor_zero; /* 0x00784CB4/0x0077591C/0x00775928/0x00E38E68, editor only */
    PharaohMessageBoxModalState *message_box;                  /* 0x00538CD0 */
    const PharaohMessageBoxModalOperations *message_box_operations;
    uint32_t world_editor_kind,world_editor_active; /* 0x00775928, 0x00775920 */
    PharaohEmpireEventMarker world_markers[100]; /* 0x00F535D0 */
    int32_t world_marker_count; /* 0x00F53FDC */
    int32_t world_distance_x,world_distance_y; /* hit test scratch of 0x00407A10 */
    int32_t world_route_focus; /* 0x007056C4 */
    int32_t world_selected_city; /* 0x00784F18 when the saved game has no cell */
    int32_t *world_selected_object,*world_selected_city_cell; /* 0x00784F14, 0x00784F18 */
    PharaohWindowDrawOperations world_draw;
    PharaohEmpireScrollBorrowedBounds world_scroll;
    PharaohRequestTravelContext world_travel;
    PharaohRequestStatusContext world_request_status;
    PharaohEmpireMapLive world_map;
    PharaohEmpireWindowState world_state;
    PharaohEmpireWindowOperations world_ops;
    PharaohEmpireCityTradeOperations world_trade_ops;
    PharaohEmpireCityTradeLive world_trade;
    PharaohEmpireTradeTooltipView world_tip; /* 0x004C9340 over the trade rows */
    PharaohEmpireHitTestView world_hit;
    /* The empire editor (window 0x15) over the same owners. */
    PharaohWindowExtensionsLive empire_page; /* 0x0052D4E0 */
    PharaohGenericButton empire_tools[8],empire_prices,empire_route_rows[4],empire_kind_rows[3],
        empire_city_rows[6],empire_sell_rows[14],empire_trade_rows[16],empire_invasion_rows[2],
        empire_label_row;
    PharaohSquareButtonRecord empire_squares[5]; /* 0x005C8C60 */
    int32_t empire_tables_bound;
    uint32_t empire_unhosted_logged;
    PharaohInputDispatchOps empire_ops;
    PharaohInputDispatchPartial empire_input;
    struct { /* the dispatcher's prologue cells this window does not read */
        int32_t pending_mode,input_scratch,hover[3],hit_x,hit_y;
        uint8_t mouse_handled;
    } empire_scratch;
    PharaohEditorCityRouteLiveContext empire_route_entry; /* the Kingdom button */
    int32_t graph_previous_focus; /* 0x005F825C */
    uint32_t unhosted_logged; /* one-time log bits per unhosted action */
    PharaohGenericButtonInputState generic_input;
    PharaohLaborActionOperations labor_actions;
    int32_t labor_order[9];
    uint8_t labor_fault;
    uint32_t diagnostic_override; /* LOSTTOMB_DIAGNOSTIC_ADVISORS=1 unlocks every tab */
    void (*empire_load_slot)(void *owner,int32_t slot); /* 0x00444270 */
    void *empire_load_owner;
};

static int32_t labor_wage_bonus(void *data)
{
    const PharaohWindowsAdvisors *a=data;
    return pharaoh_windows_simulation_wage_bonus(a->simulation);
}
static void draw_labor(void *data)
{
    PharaohWindowsAdvisors *a=data;
    pharaoh_labor_advisor_draw(&a->labor);
}

/* Military advisor (page 2, 0x00521B50) owners. */
static uint8_t *event_manager(const PharaohWindowsAdvisors *a)
{
    return pharaoh_saved_scene_native_symbol(pharaoh_mission_scene_storage(a->scene),
        PHARAOH_SCENE_NATIVE_EVENT_MANAGER,4);
}
static const uint8_t *request_next(void *data,const uint8_t *previous) /* 0x0044BAF0 */
{
    uint8_t *const manager=event_manager(data);
    int32_t count;
    memcpy(&count,manager,sizeof count);
    return (const uint8_t *)pharaoh_scenario_request_next_active(
        (PharaohScenarioEvent *)(void *)(manager+4),count,
        (const PharaohScenarioEvent *)(const void *)previous);
}
static uint8_t request_enabled(void *data,const uint8_t *request) /* 0x0044D4C0 */
{
    (void)data;
    return pharaoh_event_record_is_enabled_0044d4c0(request);
}
static const PharaohArmyFormation *advisor_formation(const PharaohWindowsAdvisors *a,int32_t id)
{
    return (const PharaohArmyFormation *)(const void *)a->military.formations+id;
}
static int32_t military_active_count(void *data) /* 0x004B78F0: records 1..49 */
{
    const PharaohWindowsAdvisors *a=data;
    return pharaoh_native_record90_active_count_004b78f0((const uint8_t *)advisor_formation(a,1),
        FORMATION_RECORDS-1);
}
static int32_t military_nth_active(void *data,int32_t ordinal) /* 0x004B78B0 */
{
    const PharaohWindowsAdvisors *a=data;
    return pharaoh_native_record90_nth_active_004b78b0(a->military.formations,FORMATION_RECORDS,
        ordinal);
}
static int32_t military_on_ship(void *data,int32_t formation) /* 0x0040B5E0 */
{
    const PharaohWindowsAdvisors *a=data;
    int16_t walkers[16];
    memcpy(walkers,advisor_formation(a,formation)->member_ids,sizeof walkers);
    return pharaoh_formation_legion_is_on_ship(walkers,
        pharaoh_mission_scene_storage(a->scene)->view.walkers);
}
static int32_t military_invasion_running(void *data) /* 0x00446610 */
{
    PharaohWindowsAdvisors *a=data;
    const int32_t running=pharaoh_windows_simulation_invasion_running(a->simulation);
    if(running<0&&(a->reported&2u)==0) {
        a->reported|=2u;
        pharaoh_windows_diagnostic_log("LostTomb: military advisor invasion query unbound, using 0\n");
    }
    return running>0;
}
static void military_amount(void *data,int32_t group,int32_t entry,int32_t value,int32_t x,
    int32_t y,int32_t font,uint16_t color) /* 0x004CCC30 */
{
    const PharaohWindowsAdvisors *a=data;
    pharaoh_windows_city_ui_draw_amount(a->host,group,entry,value,x,y,font,color);
}
static void military_multiline(void *data,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font,uint16_t color,int32_t ox,int32_t oy) /* 0x004D6160 */
{
    const PharaohWindowsAdvisors *a=data;
    pharaoh_windows_city_ui_draw_multiline(a->host,group,entry,x,y,width,font,color,ox,oy);
}
/* Finance advisor (page 12, 0x0052A250). */
static int32_t finance_group_index(void *data,int32_t building) /* 0x004C5120 */
{
    const PharaohWindowsAdvisors *a=data;
    return pharaoh_building_group_index(pharaoh_mission_scene_storage(a->scene)->view.buildings,
        building);
}
static void finance_separator(void *data,int32_t x,int32_t y,int32_t width) /* 0x00536BA0 */
{
    const PharaohWindowsAdvisors *a=data;
    pharaoh_windows_city_ui_draw_strip(a->host,x,y,width);
}
static void draw_finance(void *data)
{
    PharaohWindowsAdvisors *a=data;
    if(a->finance.tax_rate==NULL) {
        if((a->reported&8u)==0) {
            a->reported|=8u;
            pharaoh_windows_diagnostic_log("LostTomb: finance advisor skipped (784DDC unbound)\n");
        }
        return;
    }
    pharaoh_finance_advisor_draw_live(&a->finance);
}
/* Health advisor (page 8, 0x00527BF0). */
static void advisor_number_centered(void *data,int32_t value,char prefix,const char *suffix,
    int32_t x,int32_t y,int32_t width,int32_t font,uint16_t color) /* 0x004CCE90 */
{
    const PharaohWindowsAdvisors *a=data;
    pharaoh_windows_city_ui_draw_number_centered(a->host,value,prefix,suffix,x,y,width,font,color);
}
static void draw_health(void *data)
{
    PharaohWindowsAdvisors *a=data;
    if(a->health.service_counts==NULL||a->health.coverage==NULL) return;
    pharaoh_advisor_health_draw_live(&a->health);
}
/* Education (page 9, 0x00528360) and entertainment (page 10, 0x00528950). The
   context's user is the city UI (text owners), so the entertainment page's first two
   calls, 0x004E9890(0) and 0x004550E0, run here in the same order just before it. */
static void coverage_done(void *data,int32_t advance) {(void)data;(void)advance;}
static void coverage_culture_done(void *data) {(void)data;}
static void draw_education(void *data)
{
    PharaohWindowsAdvisors *a=data;
    if(a->coverage_bound&&a->coverage.service_counts!=NULL)
        pharaoh_advisor_education_coverage_live(&a->coverage);
}
static void draw_entertainment(void *data)
{
    PharaohWindowsAdvisors *a=data;
    if(!a->coverage_bound||a->coverage.service_counts==NULL) return;
    pharaoh_windows_simulation_update_god_mood(a->simulation,0);
    pharaoh_windows_simulation_calculate_culture(a->simulation);
    pharaoh_advisor_entertainment_coverage_live(&a->coverage);
}
/* Population advisor (page 7, 0x00525CB0). */
static void population_graph_history(void *data,int32_t large,int32_t x,int32_t y)
{
    PharaohWindowsAdvisors *const a=data;
    pharaoh_advisor_population_history_live(&a->population_history,large,x,y);
}
static void population_graph_age(void *data,int32_t large,int32_t x,int32_t y)
{
    PharaohWindowsAdvisors *const a=data;
    pharaoh_advisor_draw_population_age_graph(&a->graphs,large,x,y);
}
static void population_graph_census(void *data,int32_t large,int32_t x,int32_t y)
{
    PharaohWindowsAdvisors *const a=data;
    pharaoh_advisor_draw_population_age_group_graph(&a->graphs,large,x,y);
}
static void population_year(void *data,int32_t mode,int32_t year,int32_t x,int32_t y,
    int32_t font,uint16_t color)
{
    PharaohWindowsAdvisors *const a=data;
    pharaoh_windows_city_ui_draw_year(a->host,mode,year,x,y,font,color);
}
static _Noreturn void population_divide_fault(void *data)
{
    volatile int32_t zero=0,one=1;
    (void)data;
    one=one/zero;
    abort();
}
static int32_t population_food_supply(void *data)
{
    PharaohWindowsAdvisors *const a=data;
    const PharaohFoodSupplyQueryResult r=pharaoh_city_food_supply_query(&a->population_food);
    if(r.status!=PHARAOH_PERCENTAGE_SCALE_VALUE) population_divide_fault(a);
    return r.value;
}
static void draw_population(void *data)
{
    PharaohWindowsAdvisors *const a=data;
    if(a->population_bound) pharaoh_population_advisor_draw_live(&a->population);
}
static void draw_ratings(void *data)
{
    PharaohWindowsAdvisors *const a=data;
    if(a->ratings_bound) pharaoh_ratings_advisor_draw_live(&a->ratings);
}
/* Request (kingdom) advisor (page 4, 0x00523EA0). */
static void request_gift_costs(void *data) /* 0x004E7DB0 */
{
    const PharaohWindowsAdvisors *a=data;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    PharaohScenarioPlayerRuntime *const p=&saved->view.players[*saved->view.current_player];
    pharaoh_political_update_gift_costs(p->personal_savings,p->gift_cost);
}
static const PharaohScenarioEvent *request_live_next(void *data,const PharaohScenarioEvent *e)
{
    return (const PharaohScenarioEvent *)(const void *)request_next(data,(const uint8_t *)e);
}
static uint8_t request_live_enabled(void *data,const PharaohScenarioEvent *e)
{
    return request_enabled(data,(const uint8_t *)e);
}
static int32_t request_route_city(void *data,int32_t route) /* 0x004449D0 */
{
    const PharaohWindowsAdvisors *a=data;
    return pharaoh_empire_city_for_trade_route(a->request.cities,(uint32_t)route);
}
static int32_t request_months_until_due(void *data,const PharaohScenarioEvent *e) /* 0x0044C9A0 */
{
    const PharaohWindowsAdvisors *a=data;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    const PharaohEventCalendarView calendar={
        pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR,2),
        pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_CURRENT_YEAR,4),
        pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_CURRENT_MONTH,4)};
    const PharaohRequestTravelContext travel={
        (const PharaohEmpireObjectRecord *)(const void *)saved->view.empire_objects,
        a->request.cities,pharaoh_saved_scene_native_symbol(saved,
            PHARAOH_SCENE_NATIVE_EMPIRE_ROUTES,50u*0x144u)};
    return pharaoh_request_months_until_due(e,&calendar,&travel);
}
static int32_t request_months_left(void *data,const PharaohScenarioEvent *e) /* 0x0044C100 */
{
    (void)data;
    return pharaoh_scenario_event_months_left(e);
}
static const uint8_t *request_player_name(void *data) /* 0x00447840 */
{
    PharaohWindowsAdvisors *a=data;
    PharaohWindowsStartupHost *const h=a->host;
    const int32_t *const title=pharaoh_saved_scene_native_symbol(
        pharaoh_mission_scene_storage(a->scene),PHARAOH_SCENE_NATIVE_PLAYER_TITLE,4);
    if(title==NULL||*title==0) return (const uint8_t *)h->settings.player_name; /* E38E74 */
    /* The native keeps the current text selection (E20768) across the lookup. */
    const char *const saved_current=h->text_selection.current;
    pharaoh_text_select(&h->text_selection,0x98,*title);
    (void)snprintf(a->player_title_name,sizeof a->player_title_name,"%s %s",
        h->settings.player_name,h->text_selection.current); /* format 5D9A10 */
    h->text_selection.current=saved_current;
    return (const uint8_t *)a->player_title_name;
}
static void request_draw_name(void *data,const uint8_t *name,int32_t x,int32_t y,int32_t font,
    uint16_t color) /* 0x004CC770 */
{
    const PharaohWindowsAdvisors *a=data;
    a->draw.string(a->draw.user_data,name,x,y,font,color);
}
static void draw_request(void *data)
{
    PharaohWindowsAdvisors *a=data;
    if(a->request.cities==NULL||a->request.route_records==NULL||event_manager(a)==NULL||
            a->draw.string==NULL) {
        if((a->reported&16u)==0) {
            a->reported|=16u;
            pharaoh_windows_diagnostic_log("LostTomb: request advisor skipped (routes, cities, events or string owner unbound)\n");
        }
        return;
    }
    pharaoh_request_advisor_draw_live(&a->request);
}
/* 0x00524840 callbacks: the advisor's draw operations, and 0x0044D500 for the rows. */
static void political_inner(void *d,int32_t x,int32_t y,int32_t w,int32_t h,int32_t ox,int32_t oy)
{const PharaohWindowsAdvisors *a=d;a->draw.inner_panel(a->draw.user_data,x,y,w,h,ox,oy);}
static void political_text(void *d,int32_t group,int32_t entry,int32_t x,int32_t y,int32_t font,
    uint16_t color,int32_t ox,int32_t oy)
{const PharaohWindowsAdvisors *a=d;a->draw.text(a->draw.user_data,group,entry,x,y,font,color,ox,oy);}
static void political_centered(void *d,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font,uint16_t color,int32_t ox,int32_t oy)
{
    const PharaohWindowsAdvisors *a=d;
    a->draw.centered(a->draw.user_data,group,entry,x,y,width,font,color,ox,oy);
}
static void political_number(void *d,int32_t value,char prefix,const char *suffix,int32_t x,
    int32_t y,int32_t font,uint16_t color,int32_t ox,int32_t oy)
{
    const PharaohWindowsAdvisors *a=d;
    a->draw.number(a->draw.user_data,value,prefix,suffix,x,y,font,color,ox,oy);
}
static void political_border(void *d,int32_t style,int32_t x,int32_t y,int32_t w,int32_t h,
    int32_t selected,int32_t ox,int32_t oy)
{const PharaohWindowsAdvisors *a=d;a->draw.border(a->draw.user_data,style,x,y,w,h,selected,ox,oy);}
static int32_t military_request_status(void *data,int32_t row,int32_t *request);
static int32_t political_available(void *d,int32_t row) /* 0x0044D500 */
{
    return military_request_status(d,row,&row);
}
/* Resources (trade) advisor, page 6: 0x00559E10 and the list 0x0055A0E0. */
static void draw_resources(void *data)
{
    PharaohWindowsAdvisors *a=data;
    if(!a->resources_bound) {
        if((a->reported&32u)==0) {
            a->reported|=32u;
            pharaoh_windows_diagnostic_log("LostTomb: resources advisor skipped (owners unbound)\n");
        }
        return;
    }
    pharaoh_ui_resource_availability_panel(&a->resource_page);
}
/* Religion advisor, page 11 (0x005298E0). */
static void religion_select_angriest(void *data) /* 0x004E9F50 */
{
    const PharaohWindowsAdvisors *a=data;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    PharaohScenarioPlayerRuntime *const p=&saved->view.players[*saved->view.current_player];
    int32_t god;
    (void)pharaoh_city_gods_select_angriest(a->health.god_enabled,p->god_wrath_bolts,
        p->god_displayed_moods,&god);
    p->angriest_god=god;
}
static void religion_footer(void *data) /* 0x00528F10 */
{
    const PharaohWindowsAdvisors *a=data;
    pharaoh_advisor_festival_status_live(&a->festival);
}
static void draw_religion(void *data)
{
    PharaohWindowsAdvisors *a=data;
    if(!a->religion_bound) {
        if((a->reported&64u)==0) {
            a->reported|=64u;
            pharaoh_windows_diagnostic_log("LostTomb: religion advisor skipped (owners unbound)\n");
        }
        return;
    }
    pharaoh_advisor_religion_draw_live(&a->health);
}
/* Chief advisor city summary, page 13 (0x0052C570). */
static void draw_summary(void *data)
{
    PharaohWindowsAdvisors *a=data;
    if(!a->summary_bound||!a->population_bound) {
        if((a->reported&128u)==0) {
            a->reported|=128u;
            pharaoh_windows_diagnostic_log("LostTomb: city summary advisor skipped (owners unbound)\n");
        }
        return;
    }
    pharaoh_city_summary_draw_live(&a->summary);
}
/* Monuments advisor, page 14 (0x0052B520). */
static void draw_monuments(void *data)
{
    PharaohWindowsAdvisors *a=data;
    if(!a->monuments_bound) {
        if((a->reported&256u)==0) {
            a->reported|=256u;
            pharaoh_windows_diagnostic_log("LostTomb: monuments advisor skipped (owners unbound)\n");
        }
        return;
    }
    pharaoh_advisor_draw_provision_panel(&a->monuments_panel);
}
static void draw_military(void *data)
{
    PharaohWindowsAdvisors *a=data;
    if(a->military.formations==NULL||a->military.cities==NULL||event_manager(a)==NULL) {
        if((a->reported&4u)==0) {
            a->reported|=4u;
            pharaoh_windows_diagnostic_log("LostTomb: military advisor skipped (formations, routes or events unbound)\n");
        }
        return;
    }
    pharaoh_military_advisor_draw(&a->military);
}
/* Navy advisor (page 3, 0x00522E10) owners. */
static void advisor_unhosted(PharaohWindowsAdvisors *a,uint32_t bit,const char *what);
static void world_map_show(PharaohWindowsAdvisors *a);
static void world_map_hide(PharaohWindowsAdvisors *a);
static void world_map_help(PharaohWindowsAdvisors *a);
static void world_open_route_action(void *d);
static void navy_ship_return(void *data,int32_t walker);
static void navy_recount(void *data);
static int32_t navy_nth_ship(void *data,int32_t ordinal) /* 0x004BC620 */
{
    PharaohWindowsAdvisors *const a=data;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    return pharaoh_walker_nth_active_player_type_78(saved->view.walkers,ordinal,
        (uint8_t)*saved->view.current_player);
}
static int32_t navy_crew_text(void *data,int32_t walker) /* 0x0050FC70 */
{
    PharaohWindowsAdvisors *const a=data;
    const PharaohUnitPanelLiveContext unit={.walkers=pharaoh_mission_scene_storage(a->scene)->view.walkers};
    return pharaoh_unit_panel_crew_text(&unit,walker);
}
static int32_t navy_hull_text(void *data,int32_t walker) /* 0x0050FC10 */
{
    PharaohWindowsAdvisors *const a=data;
    const PharaohUnitPanelLiveContext unit={.walkers=pharaoh_mission_scene_storage(a->scene)->view.walkers};
    const PharaohPercentageScaleResult r=pharaoh_unit_panel_hull_text(&unit,walker);
    if(r.status!=PHARAOH_PERCENTAGE_SCALE_VALUE)
        advisor_unhosted(a,8192u,"0x0050FC10 hull without maximum hit points (native divide fault)");
    return r.value;
}
static void navy_water_tile_next_to(void *data,int32_t x,int32_t y,int32_t size) /* 0x004806C0 */
{
    PharaohWindowsAdvisors *const a=data;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    PharaohMapSurfaceContext *const surface=pharaoh_mission_scene_surface(a->scene);
    const PharaohRoadAccessContext *const road=pharaoh_mission_scene_road_access(a->scene);
    /* Only the origin, terrain, ring tables and the tile/adjacent/result
       scratch cells are read by 0x004806C0. */
    PharaohFerryMapContext map={
        .origin=(const uint32_t *)(const void *)&pharaoh_mission_scene_geometry(a->scene)->grid_start,
        .terrain=saved->view.terrain,.ring_offsets=road->ring_offsets,
        .ring_xy=(const int32_t (*)[2])(const void *)road->ring_xy,
        .current_tile=surface->current_tile,.adjacent_flags=surface->adjacent,
        .result_x=surface->area_x,.result_y=surface->area_y};
    (void)pharaoh_map_water_tile_next_to(&map,x,y,(uint32_t)size);
}
static void draw_navy(void *data)
{
    PharaohWindowsAdvisors *a=data;
    if(a->military.walkers==NULL||a->military.cities==NULL||event_manager(a)==NULL) {
        if((a->reported&4u)==0) {
            a->reported|=4u;
            pharaoh_windows_diagnostic_log("LostTomb: navy advisor skipped (walkers, routes or events unbound)\n");
        }
        return;
    }
    pharaoh_navy_advisor_draw(&a->military);
}

static PharaohScenarioPlayerRuntime *advisor_player(PharaohWindowsAdvisors *a)
{
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    return &saved->view.players[*saved->view.current_player];
}
static uint8_t *labor_player(PharaohWindowsAdvisors *a)
{
    return (uint8_t *)(void *)advisor_player(a);
}
static void labor_estimate_wages(void *data) /* 0x0045A8C0 */
{
    PharaohWindowsAdvisors *const a=data;
    pharaoh_city_finance_estimate_wages(a->initialize.finance);
}
static void labor_finance_totals(void *data) /* 0x0045A990 */
{
    PharaohWindowsAdvisors *const a=data;
    pharaoh_city_finance_calculate_totals(a->initialize.finance);
}
static void labor_finance_tribute(void *data) /* 0x0045A7B0 */
{
    PharaohWindowsAdvisors *const a=data;
    pharaoh_city_finance_calculate_tribute(a->initialize.finance);
}
/* A native IDIV fault would end the process; the C status stops the chain. */
static void labor_allocate(void *data) /* 0x00459400 */
{
    PharaohWindowsAdvisors *const a=data;
    a->labor_fault=(uint8_t)(pharaoh_city_labor_allocate_categories(a->initialize.labor)!=
        PHARAOH_PERCENTAGE_SCALE_VALUE);
    if(a->labor_fault&&(a->reported&512u)==0) {
        a->reported|=512u;
        pharaoh_windows_diagnostic_log("LostTomb: labor allocation divide fault (0x00459400)\n");
    }
}
static void labor_rebuild(void *data) /* 0x004595A0 */
{
    PharaohWindowsAdvisors *const a=data;
    if(!a->labor_fault) pharaoh_city_labor_rebuild_building_shares(a->initialize.labor);
}
static void labor_assign(void *data) /* 0x00459670 */
{
    PharaohWindowsAdvisors *const a=data;
    if(!a->labor_fault) pharaoh_city_labor_assign_buildings(a->initialize.labor,a->initialize.ferry);
}
static void labor_row_action(void *data) /* 0x0040A6C0 */
{
    PharaohWindowsAdvisors *const a=data;
    PharaohWindowsStartupHost *const h=a->host;
    h->button_parameter=a->generic_input.selected_primary_parameter; /* D3B198 */
    pharaoh_labor_advisor_open_priority(&advisor_player(a)->labor_categories[0].priority,
        h->button_parameter,&a->labor_category,&a->priority_limit,a->current_window,
        &h->graphics.redraw_requested);
}
static void labor_priority_action(void *data) /* 0x0040A730 */
{
    PharaohWindowsAdvisors *const a=data;
    PharaohWindowsStartupHost *const h=a->host;
    h->button_parameter=a->generic_input.selected_primary_parameter;
    pharaoh_labor_advisor_set_priority(&advisor_player(a)->labor_categories[0].priority,
        h->button_parameter,a->labor_category,a->labor_order,&a->labor_actions,
        a->current_window,&h->graphics.redraw_requested);
}
static void labor_no_action(void *data) /* 0x0051F780 is a RET */
{
    (void)data;
}
static void labor_wage_action(void *data,uint32_t token) /* 0x0040A1D0 */
{
    PharaohWindowsAdvisors *const a=data;
    if(token!=0x0040a1d0u) return;
    pharaoh_labor_advisor_change_wages(a->host->button_parameter,
        (int32_t *)(void *)&advisor_player(a)->wage_rate,&a->labor_actions,
        &a->host->graphics.redraw_requested);
}
static void finance_estimate_taxes(void *data) /* 0x00459D20 */
{
    PharaohWindowsAdvisors *const a=data;
    pharaoh_city_taxes_estimate(a->initialize.taxes);
}
static void finance_tax_action(void *data,uint32_t token) /* 0x0040A260 */
{
    PharaohWindowsAdvisors *const a=data;
    if(token!=0x0040a260u) return;
    pharaoh_finance_advisor_change_tax(a->host->button_parameter,
        &advisor_player(a)->tax_rate,finance_estimate_taxes,&a->labor_actions,
        &a->host->graphics.redraw_requested);
}
/* Actions whose target window the host does not draw yet: log once and skip. */
static void advisor_unhosted(PharaohWindowsAdvisors *a,uint32_t bit,const char *what)
{
    if(a->unhosted_logged&bit) return;
    a->unhosted_logged|=bit;
    char line[160];
    snprintf(line,sizeof line,"LostTomb: advisor action %s not hosted (see NEXT.md)\n",what);
    pharaoh_windows_diagnostic_log(line);
}
static void population_graph_action(void *data) /* 0x0040A8A0 */
{
    PharaohWindowsAdvisors *const a=data;
    int32_t *const mode=(int32_t *)(void *)a->population.mode;
    a->host->button_parameter=a->generic_input.selected_primary_parameter; /* D3B198 */
    PharaohEconomyState e={0};
    e.trade_direction=(uint32_t)*mode;e.button_parameter=(uint32_t)a->host->button_parameter;
    e.selection_marker=(uint32_t)a->graph_previous_focus;
    pharaoh_economy_trade_direction(&e);
    *mode=(int32_t)e.trade_direction;a->graph_previous_focus=(int32_t)e.selection_marker;
    if(e.redraw_requested) a->host->graphics.redraw_requested=1;
}
static void resource_filter_action(void *data) /* 0x00559860 */
{
    PharaohWindowsAdvisors *const a=data;
    a->host->button_parameter=a->generic_input.selected_primary_parameter; /* D3B198 */
    pharaoh_resource_advisor_toggle_filter(labor_player(a),&a->host->graphics.redraw_requested);
}
static void ratings_choice_action(void *data) /* 0x0040ACE0 */
{
    PharaohWindowsAdvisors *const a=data;
    a->host->button_parameter=a->generic_input.selected_primary_parameter; /* D3B198 */
    pharaoh_ratings_advisor_select(labor_player(a),a->host->button_parameter,
        &a->host->graphics.redraw_requested);
}
/* 0x0040A0E0 from the footers: parameter 3 opens the navy page, 2 the army page. */
static void military_page_action(void *d)
{
    PharaohWindowsAdvisors *const a=d;
    a->host->button_parameter=a->generic_input.selected_primary_parameter; /* D3B198 */
    pharaoh_windows_advisors_open(a);
}
/* Window 0x28 query adapters: 0x00443950/0x004439C0/0x00443B20/0x00443A20 with the
   player's Ra modifiers (+0x4984/+0x4986/+0x4988), 0x00443B90 can produce. */
static void settings_ra(PharaohWindowsAdvisors *a,int16_t ra[3])
{
    const PharaohScenarioPlayerRuntime *const p=advisor_player(a);
    ra[0]=p->ra_trade_bonus_months;ra[1]=p->ra_trade_penalty_months;ra[2]=p->ra_trade_minor_penalty_months;
}
#define SETTINGS_QUERY(name,owner) static uint32_t name(void *data,int32_t resource) \
{ PharaohWindowsAdvisors *const a=data;int16_t ra[3];settings_ra(a,ra); \
  return owner(a->trade_supply->cities,a->trade_supply->route_limits,resource,ra[0],ra[1],ra[2]); }
SETTINGS_QUERY(settings_can_import,pharaoh_empire_can_import_resource)
SETTINGS_QUERY(settings_potential_import,pharaoh_empire_can_import_resource_potentially)
SETTINGS_QUERY(settings_can_export,pharaoh_empire_can_export_resource)
SETTINGS_QUERY(settings_potential_export,pharaoh_empire_can_export_resource_potentially)
#undef SETTINGS_QUERY
static uint32_t settings_can_produce(void *data,int32_t resource)
{PharaohWindowsAdvisors *const a=data;return pharaoh_empire_can_produce_resource(a->trade_supply,resource);}
static void settings_amount(void *data,int32_t group,int32_t entry,int32_t value,int32_t x,
    int32_t y,int32_t font,uint16_t color) /* 0x004CCC30 */
{PharaohWindowsAdvisors *const a=data;a->festival.amount(a->draw.user_data,group,entry,value,x,y,font,color);}
static void settings_export_keep(void *data) /* 0x00443330 */
{PharaohWindowsAdvisors *const a=data;(void)pharaoh_mission_scene_run_init_step(a->scene,PHARAOH_INIT_EXPORT_KEEP);}
/* The trade warning of 0x00559A60/0x00559B50: 0x004CC110 into E20768,
   0x004CC160 into E20764, then the modal box 0x00538CD0. */
static void settings_select_text(void *data,int32_t group,int32_t entry) /* 0x004CC110 */
{PharaohWindowsAdvisors *const a=data;pharaoh_text_select(&a->host->text_selection,group,entry);}
static void settings_select_text_secondary(void *data,int32_t group,int32_t entry) /* 0x004CC160 */
{PharaohWindowsAdvisors *const a=data;pharaoh_text_select_secondary(&a->route_secondary_text,group,entry);}
static int32_t settings_message_box(void *data,const char *title,const char *body,uint32_t type)
{
    PharaohWindowsAdvisors *const a=data;
    if(a->message_box==NULL||a->message_box_operations==NULL) {
        advisor_unhosted(a,65536u,"0x00538CD0 (trade warning box unbound)");
        return 0;
    }
    return pharaoh_message_box_show(a->message_box,a->message_box_operations,title,body,type);
}
static PharaohResourceSettingsActionContext settings_context(PharaohWindowsAdvisors *a)
{
    a->route_secondary_text.catalog=a->host->text_selection.catalog;
    return (PharaohResourceSettingsActionContext){.player=labor_player(a),
        .resource=a->settings_resource,.button_parameter=a->host->button_parameter,
        .industry_total=a->resource_settings.industry_total,
        .export_keep=pharaoh_mission_scene_export_keep(a->scene),
        .redraw_requested=&a->host->graphics.redraw_requested,.user_data=a,
        .can_import=settings_can_import,.potential_import=settings_potential_import,
        .can_export=settings_can_export,.potential_export=settings_potential_export,
        .export_keep_update=settings_export_keep,.select_text=settings_select_text,
        .select_text_secondary=settings_select_text_secondary,.message_box=settings_message_box,
        .current_text=&a->host->text_selection.current,.secondary_text=&a->route_secondary_text.current};
}
#define SETTINGS_ACTION(name,owner) static void name(void *data) \
{ PharaohWindowsAdvisors *const a=data; \
  a->host->button_parameter=a->generic_input.selected_primary_parameter; /* D3B198 */ \
  const PharaohResourceSettingsActionContext c=settings_context(a); owner(&c); }
SETTINGS_ACTION(settings_industry_action,pharaoh_resource_settings_toggle_industry)
SETTINGS_ACTION(settings_import_action,pharaoh_resource_settings_import)
SETTINGS_ACTION(settings_export_action,pharaoh_resource_settings_export)
SETTINGS_ACTION(settings_stockpile_action,pharaoh_resource_settings_stockpile)
#undef SETTINGS_ACTION
static void settings_arrow_action(void *data,uint32_t token) /* square token 0x00559CD0 */
{
    PharaohWindowsAdvisors *const a=data;
    if(token!=SETTINGS_ARROW) return;
    const PharaohResourceSettingsActionContext c=settings_context(a);
    pharaoh_resource_settings_amount(&c);
}
static uint32_t resource_trade_status(void *data,int32_t resource) /* 0x005599C0 */
{
    PharaohWindowsAdvisors *const a=data;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    const PharaohTradeModeContext t={.players=(PharaohTradeModePlayer *)(void *)saved->view.players,
        .current_player=saved->view.current_player,.cities=a->trade_supply->cities,
        .route_limits=a->trade_supply->route_limits};
    return pharaoh_trade_disable_unavailable_mode(&t,resource);
}
static void resource_enter_city(void *data) {world_map_show(data);} /* 0x00409FA0 */
/* F53E6C: the count DWORD, then the 36 listed resources (1-based rows). */
typedef struct ResourceSelectList { int32_t entries[1+36]; } ResourceSelectList;
static PharaohResourceSelectContext resource_select_context(PharaohWindowsAdvisors *a,
    ResourceSelectList *list)
{
    list->entries[0]=*a->resource_list.resource_count;
    memcpy(list->entries+1,a->resource_list.resource_ids,36u*sizeof(int32_t));
    return (PharaohResourceSelectContext){.player=labor_player(a),
        .button_parameter=a->host->button_parameter,.resource_list=list->entries,
        .resource=&a->settings_resource,.current_window=a->current_window,
        .redraw_requested=&a->host->graphics.redraw_requested,.user_data=a,
        .trade_status_update=resource_trade_status,.enter_city=resource_enter_city};
}
static void resource_select_action(void *data) /* 0x00559820 */
{
    PharaohWindowsAdvisors *const a=data;
    a->host->button_parameter=a->generic_input.selected_primary_parameter; /* D3B198 */
    if(!a->settings_bound) {advisor_unhosted(a,2u,"0x00559820 (window 0x28 owners unbound)");return;}
    ResourceSelectList list;
    const PharaohResourceSelectContext c=resource_select_context(a,&list);
    pharaoh_resource_advisor_select(&c);
}
static void resource_back_action(void *data) /* 0x00559890 */
{
    PharaohWindowsAdvisors *const a=data;
    a->host->button_parameter=a->generic_input.selected_primary_parameter; /* D3B198 */
    ResourceSelectList list;
    const PharaohResourceSelectContext c=resource_select_context(a,&list);
    pharaoh_resource_settings_return(&c);
}
/* 0x0051F780: the popup callback that does nothing. */
static void popup_no_operation(void) {}
/* 0x004264D0 over the host cells: the popup returns to the advisor window. */
static void advisor_popup_open(PharaohWindowsAdvisors *a,uint32_t key,void (*callback)(void),
    uint32_t mode)
{
    PharaohWindowsStartupHost *const h=a->host;
    a->popup.current_window=*a->current_window;
    a->popup.origin_x=h->graphics.ui_origin_x;a->popup.origin_y=h->graphics.ui_origin_y;
    pharaoh_popup_window_open(&a->popup,key,callback,mode);
    *a->current_window=a->popup.current_window;
    h->graphics.redraw_requested=1;
    advisor_popup_active=1;a->shown=0;
}
/* Military overseer buttons: per company (table 0x005C4CD0) go to 0x0040A2F0,
   return to fort 0x0040A350 and kingdom service 0x0040A390; footer 0x0040A450. */
static void military_popup(void *data,uint32_t key,uint32_t mode) /* 0x004264D0 */
{
    advisor_popup_open(data,key,popup_no_operation,mode);
}
static void military_focus_tile(void *data,int32_t tile) /* 0x00430CD0 */
{
    PharaohWindowsAdvisors *const a=data;
    PharaohCityViewContext view=*pharaoh_mission_scene_view(a->scene);
    int32_t x,y;
    pharaoh_city_view_focus_tile(&view,tile,&x,&y);
}
static void military_legion_command(void *data,int32_t formation,int32_t command) /* 0x004B6C20 */
{
    PharaohWindowsAdvisors *const a=data;
    PharaohNativeLegionOrderContext orders={0};
    if(!pharaoh_windows_simulation_bind_legion_orders(a->simulation,&orders)) {
        advisor_unhosted(a,256u,"0x004B6C20 (legion order pools unbound)");
        return;
    }
    /* 0x004B6C20 reads no UI cell; the lock, parameter and selection stay unbound. */
    orders.redraw_units=a->current_window;orders.redraw_city=&a->host->graphics.redraw_requested;
    pharaoh_formation_legion_to_standard_native(&orders,formation,command);
}
static void military_requests_present(void *data,uint8_t *land,uint8_t *sea) /* 0x00521A60 */
{
    PharaohWindowsAdvisors *const a=data;
    pharaoh_military_requests_present(&a->requests,a->military.cities,land,sea);
}
static void military_requests_scan(void *data,int32_t *first_land,int32_t *first_sea,
    int32_t *land_count,int32_t *sea_count) /* 0x00521AA0 */
{
    PharaohWindowsAdvisors *const a=data;
    pharaoh_military_requests_scan(&a->requests,a->military.cities,first_land,first_sea,
        land_count,sea_count);
}
static void military_calculate_figures(void *data) /* 0x004B7C80 */
{
    PharaohWindowsAdvisors *const a=data;
    if(a->initialize.formations!=NULL) pharaoh_formation_calculate_figures(a->initialize.formations);
    else advisor_unhosted(a,2048u,"0x004B7C80 (formation count owners unbound)");
}
static void military_show_advisor(void *data) /* 0x0040A0E0 */
{
    pharaoh_windows_advisors_open(data);
}
static int32_t military_request_status(void *data,int32_t row,int32_t *request) /* 0x0044D520 */
{
    PharaohWindowsAdvisors *const a=data;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    uint8_t *const manager=event_manager(a);
    uint8_t *const routes=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_EMPIRE_ROUTES,
        50u*0x144u);
    if(manager==NULL||routes==NULL||a->request.cities==NULL) {
        advisor_unhosted(a,1024u,"0x0044D520 (request status context unbound)");
        return 0;
    }
    const PharaohRequestTravelContext travel={
        (const PharaohEmpireObjectRecord *)(const void *)saved->view.empire_objects,
        a->request.cities,(PharaohEmpireRouteRecord *)(void *)routes};
    const PharaohRequestStatusContext c={
        .events=(PharaohScenarioEvent *)(void *)(manager+4),
        .event_count=(const int32_t *)(const void *)manager,
        .players=(const uint8_t *)(const void *)saved->view.players,
        .current_player=(const uint32_t *)(const void *)saved->view.current_player,
        .route_kinds=&((const PharaohEmpireRouteRecord *)(const void *)routes)->kind, /* 7770F0 */
        .objects=travel.objects,.cities=travel.cities,.routes=travel.routes,.travel=&travel};
    return pharaoh_request_dispatch_status(&c,row,request);
}
const PharaohRequestDispatchContext *pharaoh_windows_advisors_request_dispatch(
    PharaohWindowsAdvisors *a)
{
    if(a==NULL) return NULL;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    uint8_t *const manager=event_manager(a);
    uint8_t *const routes=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_EMPIRE_ROUTES,
        50u*0x144u);
    PharaohMapSurfaceContext *const surface=pharaoh_mission_scene_surface(a->scene);
    const PharaohRandomGeneratorContext *const random=pharaoh_windows_startup_host_game_random(a->host);
    PharaohNativeLegionOrderContext orders={0};
    if(manager==NULL||routes==NULL||saved->view.empire_cities==NULL||surface==NULL||random==NULL||
       !pharaoh_windows_simulation_bind_legion_orders(a->simulation,&orders)) return NULL;
    a->request_owners.orders=orders;
    PharaohScenarioPlayerRuntime *const record=advisor_player(a);
    PharaohScenarioEvent *const events=(PharaohScenarioEvent *)(void *)(manager+4);
    const int32_t *const event_count=(const int32_t *)(const void *)manager;
    a->request_owners.travel=(PharaohRequestTravelContext){
        (const PharaohEmpireObjectRecord *)(const void *)saved->view.empire_objects,
        (const PharaohEmpireCityRecord *)(const void *)saved->view.empire_cities,
        (PharaohEmpireRouteRecord *)(void *)routes};
    a->request_owners.legions=(PharaohLegionRequestContext){.formations=orders.formations,.formation_count=50,
        .walkers=orders.walkers,.walker_count=2000,
        .current_player=(uint8_t)*saved->view.current_player,
        .current_walker_id=(int32_t *)(uintptr_t)orders.current_walker_id, /* D056F8 */
        .force_request_resolution=&record->force_request_resolution, /* EA61FC */
        .request_definitions=(const PharaohTroopRequestDefinition *)(const void *)events,
        .request_definition_count=*event_count};
    a->request_owners.military=(PharaohMilitaryRequestDispatchContext){
        .legions=&a->request_owners.legions,.events=events,
        .event_count=event_count,.routes=a->request_owners.travel.routes,
        .current_player=(const uint32_t *)(const void *)saved->view.current_player,
        .city_x=&record->kingdom_exit_x, /* EA3FF0 */
        .city_y=&record->kingdom_exit_y,.slot_walkers=orders.slot_walkers};
    const uint32_t *const groups=(const uint32_t *)(const void *)&a->host->sprite_tags[0].image_index;
#define GROUP(address) (groups+((address)-0x00f55bb4u)/4u)
    PharaohScenarioPlayerRuntime *const p0=&saved->view.players[0]; /* 0x00EA1870 */
    a->request_owners.storage=(PharaohStorageWithdrawContext){.buildings=saved->view.buildings,
        .withdrawn=p0->resources_withdrawn,.stored=p0->resources_stored,
        .tile_images=surface->image_ids,.pile_image_first=GROUP(0x00f566bcu),
        .extended_pile_image_first=GROUP(0x00f57204u),.empty_image=GROUP(0x00f566b4u),
        .city_cursor=&p0->storage_city_cursor};
#undef GROUP
    a->request_owners.dispatch=(PharaohRequestDispatchContext){.events=events,.event_count=event_count,.random=random,
        .treasury=(uint32_t *)(void *)&record->treasury,.request_expenses=&record->special_expenses_current_year, /* EA187C, EA5FC8 */
        .travel=&a->request_owners.travel,.military=&a->request_owners.military,
        .storage=&a->request_owners.storage,
        .current_player=(const int32_t *)(const void *)saved->view.current_player};
    return &a->request_owners.dispatch;
}
static void military_request_dispatch(void *data,int32_t request) /* 0x0044C1A0 */
{
    PharaohWindowsAdvisors *const a=data;
    const PharaohRequestDispatchContext *const c=pharaoh_windows_advisors_request_dispatch(a);
    if(c==NULL) {
        advisor_unhosted(a,1u<<23,"0x0044C1A0 (request dispatch context unbound)");
        return;
    }
    pharaoh_scenario_request_dispatch(c,request);
}
static int military_actions(PharaohWindowsAdvisors *a,MilitaryOverseerActionContext *c)
{
    if(a->military.formations==NULL||a->military.cities==NULL||event_manager(a)==NULL) {
        advisor_unhosted(a,4096u,"military overseer buttons (formations or requests unbound)");
        return 0;
    }
    a->host->button_parameter=a->generic_input.selected_primary_parameter; /* D3B198 */
    *c=(MilitaryOverseerActionContext){
        .formations=(PharaohNativeLegionRecord *)(void *)a->military.formations,
        .walkers=pharaoh_mission_scene_storage(a->scene)->view.walkers,
        .button_parameter=&a->host->button_parameter,
        .map_grid_start=&pharaoh_mission_scene_geometry(a->scene)->grid_start,
        .current_window=a->current_window,.redraw_requested=&a->host->graphics.redraw_requested,
        .player=labor_player(a),.dispatch_shown=&a->recall_shown,
        .selected_request=&a->selected_request,.user_data=a,
        .nth_active_formation=military_nth_active,.focus_tile=military_focus_tile,
        .legion_command=military_legion_command,.requests_present=military_requests_present,
        .requests_scan=military_requests_scan,.formation_on_ship=military_on_ship,
        .calculate_figures=military_calculate_figures,.popup_open=military_popup,
        .show_advisor=military_show_advisor,.request_status=military_request_status,
        .request_dispatch=military_request_dispatch,.nth_active_ship=navy_nth_ship,
        .ship_return=navy_ship_return,.recount_naval=navy_recount};
    return 1;
}
static void military_goto_action(void *d)
{
    MilitaryOverseerActionContext c;
    if(military_actions(d,&c)) MilitaryOverseerGoToCompany(&c);
}
static void military_return_action(void *d)
{
    MilitaryOverseerActionContext c;
    if(military_actions(d,&c)) MilitaryOverseerReturnCompanyToFort(&c);
}
static void military_service_action(void *d)
{
    MilitaryOverseerActionContext c;
    if(military_actions(d,&c)) MilitaryOverseerToggleKingdomService(&c);
}
static void military_empire_action(void *d)
{
    MilitaryOverseerActionContext c;
    if(military_actions(d,&c)) MilitaryOverseerDispatchKingdomRequests(&c);
}
static void navy_ship_return(void *data,int32_t walker) /* 0x004BC670 */
{
    PharaohWindowsAdvisors *const a=data;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    PharaohMapSurfaceContext *const surface=pharaoh_mission_scene_surface(a->scene);
    const PharaohRoadAccessContext *const road=pharaoh_mission_scene_road_access(a->scene);
    PharaohNativeLegionOrderContext orders={0};
    if(surface==NULL||road==NULL||!pharaoh_windows_simulation_bind_legion_orders(a->simulation,&orders)) {
        advisor_unhosted(a,16384u,"0x004BC670 (warship orders unbound)");
        return;
    }
    /* 0x004806C0 reads the origin, terrain, ring tables and the tile, adjacent
       and result cells; the return restores the result cells afterwards. */
    PharaohFerryMapContext shore={
        .origin=(const uint32_t *)(const void *)&pharaoh_mission_scene_geometry(a->scene)->grid_start,
        .terrain=saved->view.terrain,.ring_offsets=road->ring_offsets,
        .ring_xy=(const int32_t (*)[2])(const void *)road->ring_xy,
        .current_tile=surface->current_tile,.adjacent_flags=surface->adjacent,
        .result_x=surface->area_x,.result_y=surface->area_y};
    const PharaohUnitCommandUiContext c={.orders=&orders,.buildings=saved->view.buildings,.shore=&shore};
    pharaoh_unit_warship_return_to_dock(&c,walker);
}
static void navy_recount(void *data) /* 0x004B8AA0 */
{
    PharaohWindowsAdvisors *const a=data;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    if(a->initialize.naval_77==NULL||a->initialize.naval_78==NULL||a->initialize.naval_flagged_78==NULL) {
        advisor_unhosted(a,32768u,"0x004B8AA0 (player naval counters unbound)");
        return;
    }
    pharaoh_walker_recount_player_naval_types(saved->view.walkers,(uint32_t)*saved->view.current_player,
        a->initialize.naval_77,a->initialize.naval_78,a->initialize.naval_flagged_78);
}
static void navy_goto_action(void *d)
{
    MilitaryOverseerActionContext c;
    if(military_actions(d,&c)) MilitaryOverseerGoToShip(&c);
}
static void navy_return_action(void *d)
{
    MilitaryOverseerActionContext c;
    if(military_actions(d,&c)) MilitaryOverseerReturnShipToDock(&c);
}
static void navy_service_action(void *d)
{
    MilitaryOverseerActionContext c;
    if(military_actions(d,&c)) MilitaryOverseerToggleShipKingdomService(&c);
}
/* 0x0040AA50, as pharaoh_building_info_actions_modal_40aa50; its 0x004264D0 popups
   0x58 (no festival square) and 0x60 (debt) open window 0x3F. */
static void religion_festival_action(void *data)
{
    PharaohWindowsAdvisors *const a=data;
    a->host->button_parameter=a->generic_input.selected_primary_parameter; /* D3B198 */
    const PharaohScenarioPlayerRuntime *const p=advisor_player(a);
    const int32_t busy=p->festival_size,treasury=p->treasury;
    const uint16_t square=(uint16_t)p->festival_square_placed;
    if(busy!=0) return;
    if(square==0&&GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_FESTIVAL",NULL,0)==0) {
        advisor_popup_open(a,0x58,popup_no_operation,0);return;
    }
    if(treasury<=-5000) {advisor_popup_open(a,0x60,popup_no_operation,0);return;}
    a->host->graphics.redraw_requested=1;
    *a->current_window=(uint8_t)(a->host->button_parameter!=0?WindowHoldFestival:WindowFestival);
}
static int32_t burial_withdraw(void *d,int32_t player,int32_t resource,int32_t amount);
/* 0x0040AB00 withdraws the grand festival's beer (0x0F) through 0x0045B4D0
   and drops its result. */
static void festival_withdraw(void *d,int32_t player,int32_t resource,int32_t amount)
{(void)burial_withdraw(d,player,resource,amount);}
static PharaohFestivalDialogContext festival_context(PharaohWindowsAdvisors *a)
{
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    return (PharaohFestivalDialogContext){.player=labor_player(a),
        .current_player=(int32_t)*saved->view.current_player,
        .gods_enabled=pharaoh_mission_scene_gods_enabled(a->scene),
        .festival_cost_step=pharaoh_windows_simulation_cell_775678(a->simulation),
        .current_window=a->current_window,.redraw_requested=&a->host->graphics.redraw_requested,
        .button_parameter=a->host->button_parameter,
        .secondary_parameter=a->host->button_secondary_parameter,.user_data=a,
        .withdraw_city=festival_withdraw};
}
static void festival_god_action(void *data) /* 0x0040AC50 */
{
    PharaohWindowsAdvisors *const a=data;
    a->host->button_parameter=a->generic_input.selected_primary_parameter;
    a->host->button_secondary_parameter=0;
    const PharaohFestivalDialogContext c=festival_context(a);
    if(c.gods_enabled!=NULL) pharaoh_festival_select_god(&c);
}
static void festival_size_action(void *data) /* 0x0040AC80 */
{
    PharaohWindowsAdvisors *const a=data;
    a->host->button_parameter=a->generic_input.selected_primary_parameter;
    a->host->button_secondary_parameter=0;
    const PharaohFestivalDialogContext c=festival_context(a);
    if(c.festival_cost_step==NULL) {advisor_unhosted(a,4096u,"0x0040AC80 (0x00775678 cell)");return;}
    pharaoh_festival_select_size(&c);
}
static PharaohAdvisorWindowButtons advisor_window_buttons(PharaohWindowsAdvisors *a)
{
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    a->host->button_parameter=a->generic_input.selected_primary_parameter; /* D3B198 */
    return (PharaohAdvisorWindowButtons){.button_parameter=&a->host->button_parameter,
        .current_player=saved->view.current_player,
        .players=(const uint8_t *)(const void *)saved->view.players,
        .current_window=a->current_window,.redraw_requested=&a->host->graphics.redraw_requested};
}
static void religion_god_action(void *data) /* 0x0040D1A0 */
{
    const PharaohAdvisorWindowButtons b=advisor_window_buttons(data);
    pharaoh_advisor_open_god_help(&b);
}
static void summary_row_action(void *data) /* 0x0040D130 */
{
    const PharaohAdvisorWindowButtons b=advisor_window_buttons(data);
    pharaoh_advisor_open_summary_advice(&b);
}
/* Burial provisions dialog (window 0x4C), opened from the monuments page. */
static MonumentsOverseerBurialGoodsContext burial_context(PharaohWindowsAdvisors *a)
{
    PharaohWindowsStartupHost *const h=a->host;
    return (MonumentsOverseerBurialGoodsContext){.player=labor_player(a),
        .required=a->burial_required,.delivered=a->burial_delivered,
        .current_window=a->current_window,.redraw_requested=&h->graphics.redraw_requested,
        .left_pressed=&h->game_input->mouse.left_button_pressed, /* E38E03 */
        .button_parameter=h->button_parameter,.user_data=a,.popup_open=military_popup};
}
static void monument_send_action(void *d) /* 0x0040CD70 */
{
    PharaohWindowsAdvisors *const a=d;
    if(a->burial_required==NULL||a->burial_delivered==NULL) {
        advisor_unhosted(a,32u,"0x0040CD70 (provisions unbound)");
        return;
    }
    a->host->button_parameter=a->generic_input.selected_primary_parameter; /* D3B198 */
    const MonumentsOverseerBurialGoodsContext c=burial_context(a);
    {
        /* LOSTTOMB_DIAGNOSTIC_STORED=n stores n units of every resource first
           (diagnostics only), so the dialog opens without a saved city. */
        char text[16];
        const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_STORED",text,sizeof text);
        if(n>0&&n<sizeof text) {
            const int32_t amount=(int32_t)strtol(text,NULL,10);
            for(int32_t r=0;r<BURIAL_GOODS_KIND_COUNT;++r)
                ((PharaohScenarioPlayerRuntime *)(void *)c.player)->resources_stored[r]=(uint32_t)amount;
        }
    }
    MonumentsOverseerBurialGoodsOpen(&c);
}
static void burial_back_action(void *d) /* 0x0040B380 */
{
    PharaohWindowsAdvisors *const a=d;
    a->host->button_parameter=a->generic_input.selected_primary_parameter; /* D3B198 */
    const MonumentsOverseerBurialGoodsContext c=burial_context(d);
    MonumentsOverseerBurialGoodsBack(&c);
}
static void burial_all_action(void *d) /* 0x0040B3B0 */
{
    PharaohWindowsAdvisors *const a=d;
    a->host->button_parameter=a->generic_input.selected_primary_parameter; /* D3B198 */
    const MonumentsOverseerBurialGoodsContext c=burial_context(d);
    MonumentsOverseerBurialGoodsSelectAll(&c);
}
static void burial_arrow_action(void *d,uint32_t token) /* 0x0040B420 / 0x0040B4B0 */
{
    const MonumentsOverseerBurialGoodsContext c=burial_context(d);
    if(token==0x0040b420u) MonumentsOverseerBurialGoodsIncrease(&c);
    else if(token==0x0040b4b0u) MonumentsOverseerBurialGoodsDecrease(&c);
}
static int32_t burial_withdraw(void *d,int32_t player,int32_t resource,int32_t amount) /* 0x0045B4D0 */
{
    PharaohWindowsAdvisors *const a=d;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    PharaohMapSurfaceContext *const surface=pharaoh_mission_scene_surface(a->scene);
    const uint32_t *const groups=(const uint32_t *)(const void *)&a->host->sprite_tags[0].image_index;
    PharaohScenarioPlayerRuntime *const p=&saved->view.players[0]; /* 0x00EA1870 */
    if(surface==NULL) {advisor_unhosted(a,1u<<20,"0x0045B4D0 (storage unbound)");return 0;}
#define GROUP(address) (groups+((address)-0x00f55bb4u)/4u)
    PharaohStorageWithdrawContext c={.buildings=saved->view.buildings,
        .withdrawn=p->resources_withdrawn,.stored=p->resources_stored, /* EA60D0, EA6160 */
        .tile_images=surface->image_ids,.pile_image_first=GROUP(0x00f566bcu),
        .extended_pile_image_first=GROUP(0x00f57204u),.empty_image=GROUP(0x00f566b4u),
        .city_cursor=&p->storage_city_cursor}; /* EA3FC2 */
#undef GROUP
    return pharaoh_storage_withdraw_city(&c,player,resource,amount);
}
static uint8_t burial_resources_complete(void *d) /* 0x004EA930 */
{
    PharaohWindowsAdvisors *const a=d;
    return pharaoh_monument_resources_complete(a->burial_delivered,a->burial_required);
}
static PharaohBaseMonumentProgress *burial_tombs(PharaohWindowsAdvisors *a)
{
    PharaohMonumentBuildRequirements *const req=pharaoh_mission_scene_build_menu_live(a->scene)->monuments;
    return req!=NULL?req->royal_tombs:NULL;
}
static int32_t burial_small_progress(void *d,int32_t b,int32_t *out) /* 0x00545740 */
{return pharaoh_small_royal_tomb_progress(burial_tombs(d),b,out);}
static int32_t burial_medium_progress(void *d,int32_t b,int32_t *out) /* 0x00558BE0 */
{return pharaoh_medium_royal_tomb_progress(burial_tombs(d),b,out);}
static int32_t burial_large_progress(void *d,int32_t b,int32_t *out) /* 0x00555E80 */
{return pharaoh_large_royal_tomb_progress(burial_tombs(d),b,out);}
static int32_t burial_grand_progress(void *d,int32_t b,int32_t *out) /* 0x0054F470 */
{return pharaoh_grand_royal_tomb_progress(burial_tombs(d),b,out);}
/* Special part (+0x50) each tomb object's constructor stores: 0x0054314B,
   0x00556837, 0x0054FF57 and 0x00548147 (vtables 570160/570268/570228/5701E8). */
static const int32_t tomb_last_part[4]={166,10,436,31};
static int burial_tomb_images(void *d,int32_t k,PharaohWindowsTombImages *t)
{
    PharaohWindowsAdvisors *const a=d;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    PharaohMapSurfaceContext *const surface=pharaoh_mission_scene_surface(a->scene);
    const int32_t *const overlay=pharaoh_mission_scene_current_overlay(a->scene);
    if(surface==NULL||overlay==NULL||k<0||k>3) return 0;
    /* The tomb objects' idle words are shared with the loader and the work. */
    uint32_t *const idle=pharaoh_mission_scene_monument_images(a->scene)->tomb_idle;
    t->query=(PharaohRoyalTombImageContext){.surface=surface,.walkers=saved->view.walkers,
        .last_part=&tomb_last_part[k],.idle=&idle[k],
        .stored_resources=a->burial_delivered,.required_resources=a->burial_required};
    t->rock=(PharaohMapRockVariantContext){.adjacent=surface->adjacent,.current_tile=surface->current_tile,
        .terrain=surface->map->terrain,.building_ids=surface->building_ids,
        .buildings=surface->buildings,.random=surface->random};
    t->images=(PharaohMonumentImageContext){.surface=surface,.city_overlay=overlay,
        .last_part=&tomb_last_part[k],.idle=&idle[k],.rock=&t->rock,.user_data=a};
    pharaoh_royal_tomb_bind_image_query(&t->images,(enum PharaohRoyalTombImageClass)k,&t->query);
    return 1;
}
static void burial_tomb_update_map(void *d,int32_t building) /* 0x005468D0 */
{
    PharaohWindowsAdvisors *const a=d;
    PharaohMapSurfaceContext *const surface=pharaoh_mission_scene_surface(a->scene);
    PharaohWindowsTombImages tomb;
    if(surface==NULL||pharaoh_mission_scene_current_overlay(a->scene)==NULL) {
        advisor_unhosted(a,1u<<21,"0x005468D0 (map surface unbound)");return;}
    const int32_t kind=surface->buildings[building].building_type-PHARAOH_MONUMENT_SMALL_ROYAL_TOMB;
    static const int32_t kinds[8]={0,-1,-1,-1,-1,1,2,3}; /* types 229, 234, 235, 236 */
    if(kind<0||kind>=8||kinds[kind]<0) return;
    if(!burial_tomb_images(a,kinds[kind],&tomb)) return;
    pharaoh_royal_tomb_update_map(&tomb.images,building);
}
static void burial_map_refresh(void *d) /* 0x004DEA50 */
{
    PharaohWindowsAdvisors *const a=d;
    PharaohMapSurfaceContext *const surface=pharaoh_mission_scene_surface(a->scene);
    if(surface!=NULL) pharaoh_map_refresh_all_tiles(surface);
}
static void burial_send_action(void *d) /* 0x0040B1F0 */
{
    PharaohWindowsAdvisors *const a=d;
    a->host->button_parameter=a->generic_input.selected_primary_parameter; /* D3B198 */
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    PharaohBuildingAllocationContext *const allocation=pharaoh_windows_simulation_building_allocation(a->simulation);
    if(burial_tombs(a)==NULL||allocation==NULL||allocation->highest_id==NULL) {
        advisor_unhosted(a,1u<<22,"0x0040B1F0 (royal tombs unbound)");
        return;
    }
    const MonumentsOverseerBurialGoodsSendContext c={.dialog=burial_context(a),
        .player_id=*saved->view.current_player,.buildings=saved->view.buildings,
        .building_count=(const int32_t *)(const void *)allocation->highest_id,.user_data=a,.withdraw=burial_withdraw,
        .resources_complete=burial_resources_complete,.small_tomb_progress=burial_small_progress,
        .medium_tomb_progress=burial_medium_progress,.large_tomb_progress=burial_large_progress,
        .grand_tomb_progress=burial_grand_progress,.tomb_update_map=burial_tomb_update_map,
        .map_refresh=burial_map_refresh};
    MonumentsOverseerBurialGoodsConsumeGoods(&c);
}
/* The monument progress queries 0x0040CF20 calls, over the provisions page's
   bound monument contexts (no progress record is requested). */
static void monument_pyramid_report(void *d,int32_t building,uint8_t *report) /* 0x004F1310 */
{
    PharaohWindowsAdvisors *const a=d;
    PharaohPyramidProgressReport r;
    memset(&r,0,sizeof r);
    pharaoh_pyramid_build_progress_report(a->provisions.pyramid,building,&r);
    memcpy(report,&r,sizeof r<0x68u?sizeof r:0x68u);
}
#define MONUMENT_PROGRESS(name,query,source) static int32_t name(void *d,int32_t building,int32_t z) { PharaohWindowsAdvisors *const a=d;(void)z;return query(source,building,NULL); }
MONUMENT_PROGRESS(monument_sun_temple,pharaoh_sun_temple_progress,a->provisions.complex)       /* 0x00542AD0 */
MONUMENT_PROGRESS(monument_mausoleum,pharaoh_mausoleum_progress,a->provisions.complex)         /* 0x004DF040 */
MONUMENT_PROGRESS(monument_library,pharaoh_library_progress,a->provisions.library)             /* 0x0040D940 */
MONUMENT_PROGRESS(monument_caesareum,pharaoh_caesareum_progress,a->provisions.caesareum)       /* 0x00417050 */
MONUMENT_PROGRESS(monument_lighthouse,pharaoh_lighthouse_progress,a->provisions.lighthouse)    /* 0x004E6710 */
MONUMENT_PROGRESS(monument_small_tomb,pharaoh_small_royal_tomb_progress,a->provisions.small_tomb)    /* 0x00545740 */
MONUMENT_PROGRESS(monument_medium_tomb,pharaoh_medium_royal_tomb_progress,a->provisions.medium_tomb) /* 0x00558BE0 */
MONUMENT_PROGRESS(monument_large_tomb,pharaoh_large_royal_tomb_progress,a->provisions.large_tomb)    /* 0x00555E80 */
MONUMENT_PROGRESS(monument_grand_tomb,pharaoh_grand_royal_tomb_progress,a->provisions.grand_tomb)    /* 0x0054F470 */
MONUMENT_PROGRESS(monument_abu_simbel,pharaoh_abu_simbel_progress,
    pharaoh_mission_scene_storage(a->scene)->view.buildings)                                    /* 0x00401540 */
#undef MONUMENT_PROGRESS
static void monument_goto_action(void *d) /* 0x0040CF20 */
{
    PharaohWindowsAdvisors *const a=d;
    a->host->button_parameter=a->generic_input.selected_primary_parameter; /* D3B198 */
    if(!a->monuments_bound) {advisor_unhosted(a,64u,"0x0040CF20 (monument contexts unbound)");return;}
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    const PharaohMonumentGotoContext c={.player=labor_player(a),
        .button_parameter=a->host->button_parameter,
        .buildings=(const uint8_t *)(const void *)saved->view.buildings,
        .current_window=a->current_window,.redraw_requested=&a->host->graphics.redraw_requested,
        .user_data=a,.pyramid_report=monument_pyramid_report,
        .sun_temple_progress=monument_sun_temple,.library_progress=monument_library,
        .caesareum_progress=monument_caesareum,.lighthouse_progress=monument_lighthouse,
        .mausoleum_progress=monument_mausoleum,.small_tomb_progress=monument_small_tomb,
        .medium_tomb_progress=monument_medium_tomb,.large_tomb_progress=monument_large_tomb,
        .grand_tomb_progress=monument_grand_tomb,.abu_simbel_progress=monument_abu_simbel,
        .focus_tile=military_focus_tile};
    pharaoh_monument_advisor_goto(&c);
}
/* Political page request rows (pinned 0x005C53BC, five rows): 0x0040AE10 asks
   0x0044D520 for the row's status, opens the matching popup 0x004264D0 and,
   for a dispatch, accepts through 0x00402340 into 0x0044C1A0. */
static void request_estimate_salary(void *data);
static void request_kingdom_explanation(void *data);
static const PharaohPoliticalRules political_rules={
    .request_none=0,.no_waterborne_companies=-6,.no_waterborne_in_service=-5,
    .no_companies=-4,.no_companies_in_service=-3,.request_troops=-2,.request_short=-1,
    .popup_no_waterborne=0x62,.popup_no_waterborne_in_service=0x64,.popup_no_companies=0x0a,
    .popup_no_companies_in_service=0x0c,.popup_relief_force=0x0e,.popup_not_enough=8,
    .popup_dispatch_goods=6,.gift_sizes=3,.window_set_salary=WindowSalary,
    .window_advisors=WindowAdvisors,.window_building_info=WindowBuildingInfo};
static PharaohPoliticalState political_state(PharaohWindowsAdvisors *a)
{
    return (PharaohPoliticalState){.popup_answer=a->popup.popup_flag, /* D3B439 */
        .current_request=a->selected_request,.button_parameter=a->host->button_parameter,
        .empire_service_legions=advisor_player(a)->military_counts[PHARAOH_PLAYER_COUNT_LEGIONS_READY],
        .window_id=*a->current_window,.redraw_request=a->host->graphics.redraw_requested};
}
static void political_store(PharaohWindowsAdvisors *a,const PharaohPoliticalState *s)
{
    a->selected_request=s->current_request; /* 0x006057E4 */
    advisor_player(a)->military_counts[PHARAOH_PLAYER_COUNT_LEGIONS_READY]=s->empire_service_legions;
    if(s->redraw_request!=0) a->host->graphics.redraw_requested=1;
}
static void political_answer(const void *context);
static void political_popup(void *d,int32_t text,enum PharaohRequestPopupKind kind) /* 0x004264D0 */
{
    PharaohWindowsAdvisors *const a=d;
    PharaohWindowsStartupHost *const h=a->host;
    if(kind==PHARAOH_REQUEST_POPUP_MESSAGE) {advisor_popup_open(a,(uint32_t)text,popup_no_operation,0);return;}
    a->popup.current_window=*a->current_window;
    a->popup.origin_x=h->graphics.ui_origin_x;a->popup.origin_y=h->graphics.ui_origin_y;
    pharaoh_popup_window_open_context(&a->popup,(uint32_t)text,political_answer,a,2);
    *a->current_window=a->popup.current_window;
    h->graphics.redraw_requested=1;
    advisor_popup_active=1;a->shown=0;
}
static PharaohPoliticalContext political_context(PharaohWindowsAdvisors *a,PharaohPoliticalState *s)
{
    return (PharaohPoliticalContext){.state=s,.rules=&political_rules,
        .request_status=military_request_status,.dispatch_request=military_request_dispatch,
        .show_popup=political_popup,.estimate_salary=request_estimate_salary,
        .update_kingdom_explanation=request_kingdom_explanation,.send_gift=NULL,.user_data=a};
}
static void political_answer(const void *context) /* 0x00402340 */
{
    PharaohWindowsAdvisors *const a=(PharaohWindowsAdvisors *)(uintptr_t)context;
    PharaohPoliticalState s=political_state(a);
    PharaohPoliticalContext c=political_context(a,&s);
    pharaoh_political_answer_request(&c);
}
static void request_action(void *d) /* 0x0040AE10 */
{
    PharaohWindowsAdvisors *const a=d;
    a->host->button_parameter=a->generic_input.selected_primary_parameter; /* D3B198 */
    PharaohPoliticalState s=political_state(a);
    PharaohPoliticalContext c=political_context(a,&s);
    pharaoh_political_request_button(&c);
    political_store(a,&s);
}
static const int32_t salary_rates[11]={0,2,5,8,12,20,30,40,60,80,100}; /* pinned 0x005D0320 */
static void request_estimate_salary(void *data) /* 0x0045A970 */
{
    PharaohWindowsAdvisors *const a=data;
    pharaoh_city_finance_estimate_salary(a->initialize.finance);
}
static void request_kingdom_explanation(void *data) /* 0x0046EC70 */
{
    PharaohWindowsAdvisors *const a=data;
    pharaoh_windows_simulation_kingdom_explanation(a->simulation);
}
static PharaohRequestDialogContext request_context(PharaohWindowsAdvisors *a)
{
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    return (PharaohRequestDialogContext){.player=labor_player(a),
        .kingdom_rating=&saved->view.players[*saved->view.current_player].kingdom_rating,
        .current_window=a->current_window,.redraw_requested=&a->host->graphics.redraw_requested,
        .button_parameter=a->host->button_parameter,.rate_values=salary_rates,.user_data=a,
        .finance_totals=labor_finance_totals,.finance_tribute=labor_finance_tribute,
        .estimate_salary=request_estimate_salary,.kingdom_explanation=request_kingdom_explanation,
        .title_panel=NULL};
}
#define REQUEST_ACTION(name,owner) static void name(void *data) \
{ PharaohWindowsAdvisors *const a=data; \
  a->host->button_parameter=a->generic_input.selected_primary_parameter; /* D3B198 */ \
  const PharaohRequestDialogContext c=request_context(a); owner(&c); }
REQUEST_ACTION(request_donate_open,pharaoh_request_open_donate)
REQUEST_ACTION(request_salary_open,pharaoh_request_open_salary)
REQUEST_ACTION(request_gift_open,pharaoh_request_open_gift)
REQUEST_ACTION(salary_back_action,pharaoh_request_salary_back)
REQUEST_ACTION(salary_set_action,pharaoh_request_set_salary)
REQUEST_ACTION(donate_action,pharaoh_request_donate)
REQUEST_ACTION(donate_amount_action,pharaoh_request_donation_amount)
REQUEST_ACTION(gift_select_action,pharaoh_request_select_gift)
REQUEST_ACTION(gift_send_action,pharaoh_request_send_gift)
REQUEST_ACTION(dialog_back_action,pharaoh_request_dialog_back)
#undef REQUEST_ACTION
static void donate_step_action(void *data,uint32_t token) /* square token 0x0040B0B0 */
{
    PharaohWindowsAdvisors *const a=data;
    if(token!=0x0040b0b0u) return;
    const PharaohRequestDialogContext c=request_context(a);
    pharaoh_request_donation_step(&c);
}
/* Generic rows 0x00426450, 0x004D6740 (7056C8) and 0x004261D0 at the panel origin. */
static int32_t labor_generic_at(PharaohWindowsAdvisors *a,int32_t x,int32_t y,
    PharaohGenericButton *buttons,int32_t count)
{
    PharaohWindowsStartupHost *const h=a->host;
    const PharaohMouseUpdateState *const m=&h->game_input->mouse;
    a->focus=pharaoh_windows_city_ui_generic_focus(h,x,y,buttons,count,*a->current_window);
    PharaohGenericButtonInputState *const g=&a->generic_input;
    g->origin_x=x;g->origin_y=y;
    g->cursor_x=m->logical_x;g->cursor_y=m->logical_y;
    g->left_down=m->left_button_down;g->left_pressed=m->left_button_pressed;
    g->left_released=m->left_button_released;g->right_down=m->right_button_down;
    g->right_pressed=m->right_button_pressed;g->right_released=m->right_button_released;
    g->action_context=a;
    return pharaoh_generic_buttons_handle_mouse(g,buttons,count);
}
static int32_t labor_generic(PharaohWindowsAdvisors *a,PharaohGenericButton *buttons,int32_t count)
{
    return labor_generic_at(a,a->panel_x,a->panel_y,buttons,count);
}
static int32_t generic_to(PharaohWindowsAdvisors *a,int32_t *focus,PharaohGenericButton *buttons,
    int32_t count)
{
    const int32_t saved=a->focus;
    const int32_t handled=labor_generic(a,buttons,count);
    *focus=a->focus;
    if(focus!=&a->focus) a->focus=saved;
    return handled;
}
/* 0x004EA760: back to the city; the next outcome pass plays the video. */
static void victory_proceed_action(void *d)
{
    PharaohWindowsAdvisors *const a=d;
    *a->current_window=WindowCity;a->host->graphics.redraw_requested=1;
}
/* 0x004EA770 with the button parameter D3B198: two (1) or five (2) years. */
static void victory_continue_action(void *d)
{
    PharaohWindowsAdvisors *const a=d;
    PharaohWindowsStartupHost *const h=a->host;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    PharaohWindowsSimulationNewGameCells cells;
    pharaoh_windows_simulation_new_game_cells(a->simulation,&cells);
    if(cells.outcome==NULL||cells.force_win==NULL||a->victory_cheated==NULL) {
        advisor_unhosted(d,262144u,"0x004EA770 (continue governing)");
        return;
    }
    h->button_parameter=a->generic_input.selected_primary_parameter;
    const PharaohVictoryContinueState st={.current_player=saved->view.current_player,
        .player_records=(uint8_t *)(void *)&saved->view.players[0].salary, /* 0x00EA4508 */
        .button_parameter=&h->button_parameter,.force_win=cells.force_win,
        .outcome=cells.outcome,.victory_cheated=a->victory_cheated,
        .current_window=a->current_window,.redraw_requested=&h->graphics.redraw_requested,
        .user_data=a,.estimate_salary=request_estimate_salary};
    pharaoh_victory_continue_governing(&st);
}

/* The gift buttons of a request message: 0x00D3B186 is the flag word the
   message open 0x004C5BF0 copies from the shown message. */
static void request_process(void *d,PharaohScenarioEvent *event) /* 0x0044E890 */
{pharaoh_windows_simulation_process_gift(((PharaohWindowsAdvisors *)d)->simulation,event);}
static void request_close(void *d) /* 0x004C7F30 */
{pharaoh_message_dialog_close_live(&((PharaohWindowsAdvisors *)d)->dialog_close);}
static void request_resources(void *d) /* 0x005596D0 */
{
    const PharaohResourceAvailabilityContext *const r=
        pharaoh_mission_scene_resource_availability(((PharaohWindowsAdvisors *)d)->scene);
    if(r!=NULL) pharaoh_city_resource_determine_available(r);
}
static int request_gift(PharaohWindowsAdvisors *a,PharaohGiftButtonContext *c)
{
    PharaohWindowsCityMessages *const m=pharaoh_windows_simulation_city_messages(a->simulation);
    const PharaohCityMessageScenarioReset *const records=pharaoh_mission_scene_messages(a->scene);
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    PharaohScenarioEventManager *const manager=pharaoh_saved_scene_native_symbol(saved,
        PHARAOH_SCENE_NATIVE_EVENT_MANAGER,0x48b6);
    if(m==NULL||records==NULL||records->messages==NULL||manager==NULL) {
        advisor_unhosted(a,16777216u,"0x0044EE30 (gift buttons)");
        return 0;
    }
    *c=(PharaohGiftButtonContext){.manager=manager,
        .dialog_flags=(const uint8_t *)(const void *)&m->phrase_count,
        .shown_message=(const int32_t *)(const void *)records->shown_index,
        .message_payloads=(uint8_t *)(void *)&records->messages[0].template_id, /* 0x00E95238 */
        .players=(uint8_t *)(void *)saved->view.players,
        .current_player=(const uint32_t *)(const void *)saved->view.current_player,.user_data=a,
        .process=request_process,.close_dialog=request_close,
        .determine_resources=request_resources};
    return 1;
}
static void request_accept_action(void *d)
{PharaohGiftButtonContext c;if(request_gift(d,&c))pharaoh_gift_accept(&c);}
static void request_refuse_action(void *d)
{PharaohGiftButtonContext c;if(request_gift(d,&c))pharaoh_gift_refuse(&c);}
static void request_later_action(void *d)
{PharaohGiftButtonContext c;if(request_gift(d,&c))pharaoh_gift_later(&c);}

/* 0x004EA7F0: clear the reign extension and open the main menu. */
static void defeat_show_main_menu(void *d)
{
    PharaohWindowsStartupHost *const h=((PharaohWindowsAdvisors *)d)->host;
    if(h->open_main_menu!=NULL) h->open_main_menu(h->open_main_menu_user);
}
static void defeat_new_game_action(void *d)
{
    PharaohWindowsAdvisors *const a=d;
    PharaohWindowsStartupHost *const h=a->host;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    uint32_t *const undo=pharaoh_mission_scene_undo(a->scene)->available; /* 0x00BC9694 */
    if(undo==NULL||h->open_main_menu==NULL) {
        advisor_unhosted(d,16777216u,"0x004EA7F0 (defeat new game)");
        return;
    }
    const PharaohVictoryContinueState st={.current_player=saved->view.current_player,
        .player_records=(uint8_t *)(void *)&saved->view.players[0].salary, /* 0x00EA4508 */
        .current_window=a->current_window,.redraw_requested=&h->graphics.redraw_requested,
        .simulation_mode=undo,.user_data=a,.show_main_menu=defeat_show_main_menu};
    h->current_window_id=*a->current_window;
    pharaoh_victory_exit_to_menu(&st);
}
/* 0x004EA830 jumps to the mission replay 0x00418510. */
static void defeat_replay_action(void *d)
{
    PharaohWindowsAdvisors *const a=d;
    PharaohWindowsStartupHost *const h=a->host;
    if(h->mission_replay==NULL) {
        advisor_unhosted(d,16777216u,"0x00418510 (defeat replay)");
        return;
    }
    h->current_window_id=*a->current_window;
    h->mission_replay(h->mission_replay_user);
}
/* 0x004EA840: one step lower on the current player's goal 0x00EA6018 (at
   most 1), mirrored in 0x00E39080, and back to the city. */
static void defeat_lower_goal_action(void *d)
{
    PharaohWindowsAdvisors *const a=d;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    PharaohMenuTableState st={.player=(PharaohMenuTablePlayer *)(void *)
        &saved->view.players[*saved->view.current_player].menu_table_value_479c,
        .selected_value=a->defeat_selected_value,.current_screen=*a->current_window,
        .redraw_requested=a->host->graphics.redraw_requested};
    pharaoh_menu_table_decrement(&st);
    a->defeat_selected_value=st.selected_value;
    *a->current_window=st.current_screen;
    a->host->graphics.redraw_requested=st.redraw_requested;
}

static void labor_bind_inputs(PharaohWindowsAdvisors *a)
{
    for(int32_t i=0;i<9;++i) /* 0x005C4AB8: x 40..600, y 77+25i, press, parameter i */
        a->labor_rows[i]=(PharaohGenericButton){.bounds={40,(int16_t)(77+25*i),600,(int16_t)(99+25*i)},
            .left_action=labor_row_action,.right_action=labor_no_action,.activated=0,.trigger=PHARAOH_GENERIC_BUTTON_TRIGGER_PRESS,.primary_parameter=i,.secondary_parameter=0};
    a->priority_buttons[0]=(PharaohGenericButton){.bounds={180,256,460,281},.left_action=labor_priority_action,
        .right_action=labor_no_action,.activated=0,.trigger=PHARAOH_GENERIC_BUTTON_TRIGGER_PRESS,.primary_parameter=0,.secondary_parameter=0}; /* 0x005C4BB8 */
    for(int32_t i=1;i<10;++i)
        a->priority_buttons[i]=(PharaohGenericButton){.bounds={(int16_t)(146+32*i),221,
            (int16_t)(173+32*i),248},.left_action=labor_priority_action,.right_action=labor_no_action,.activated=0,
            .trigger=PHARAOH_GENERIC_BUTTON_TRIGGER_PRESS,.primary_parameter=i,.secondary_parameter=0};
    const PharaohSquareButtonRecord wage[2]={ /* 0x005C8D08 */
        {158,354,18,24,0x0040a1d0u,0,0,0,4,1,0},{182,354,16,24,0x0040a1d0u,0,0,0,4,0,0}};
    memcpy(a->wage_arrows,wage,sizeof wage);
#define ROW(x1,y1,x2,y2,act,p) (PharaohGenericButton){.bounds={x1,y1,x2,y2},.left_action=act,.right_action=labor_no_action,.activated=0,    .trigger=PHARAOH_GENERIC_BUTTON_TRIGGER_PRESS,.primary_parameter=p,.secondary_parameter=0}
    static void (*const company_actions[3])(void *)={military_goto_action,
        military_return_action,military_service_action};
    for(int16_t i=0;i<6;++i) /* 0x005C4CD0: go to, return, kingdom service per company */
        for(int16_t k=0;k<3;++k)
            a->page_buttons[2][3*i+k]=ROW((int16_t)(440+60*k),(int16_t)(83+44*i),(int16_t)(470+60*k),
                (int16_t)(113+44*i),company_actions[k],i+1);
    a->page_buttons[2][18]=ROW(532,347,612,395,military_page_action,3);
    a->page_buttons[2][19]=ROW(545,35,620,70,military_empire_action,0);
    static void (*const ship_actions[3])(void *)={navy_goto_action,navy_return_action,
        navy_service_action};
    for(int16_t i=0;i<6;++i) /* 0x005C4F00: go to, return to dock, kingdom service per warship */
        for(int16_t k=0;k<3;++k)
            a->page_buttons[3][3*i+k]=ROW((int16_t)(440+60*k),(int16_t)(83+44*i),(int16_t)(470+60*k),
                (int16_t)(113+44*i),ship_actions[k],i+1);
    a->page_buttons[3][18]=ROW(532,347,612,395,military_page_action,2); /* 0x005C50F8 */
    a->page_buttons[3][19]=ROW(545,35,620,70,military_empire_action,0); /* 0x005C5114: 0x0040A550 */
    for(int16_t i=0;i<4;++i) /* 0x005F7650 */
        a->page_buttons[5][i]=ROW((int16_t)(80+120*i),286,(int16_t)(200+120*i),352,ratings_choice_action,i+1);
    PharaohGenericButton *const pop=a->page_buttons[7]; /* 0x005C5130 */
    pop[0]=ROW(503,61,607,116,population_graph_action,0);
    pop[1]=ROW(503,161,607,216,population_graph_action,1);
    PharaohGenericButton *const req=a->page_buttons[4]; /* 0x005C5368 */
    req[0]=ROW(320,353,570,373,request_donate_open,0);req[1]=ROW(70,393,570,413,request_salary_open,0);
    req[2]=ROW(320,332,570,352,request_gift_open,0);
    a->salary_buttons[0]=ROW(240,395,400,415,salary_back_action,0); /* 0x005C5468 */
    for(int16_t i=0;i<11;++i)
        a->salary_buttons[1+i]=ROW(144,(int16_t)(85+20*i),432,(int16_t)(105+20*i),salary_set_action,i);
    a->donate_buttons[0]=ROW(336,283,496,303,dialog_back_action,0); /* 0x005C55B8 */
    a->donate_buttons[1]=ROW(144,283,304,303,donate_action,0);
    for(int16_t i=0;i<5;++i)
        a->donate_buttons[2+i]=ROW((int16_t)(128+80*i),216,(int16_t)(192+80*i),236,donate_amount_action,i);
    const PharaohSquareButtonRecord donate_sq[2]={ /* 0x005C8D68 */
        {240,242,18,24,0x0040b0b0u,0,0,0,4,1,0},{264,242,16,24,0x0040b0b0u,0,0,0,4,0,0}};
    memcpy(a->donate_arrows,donate_sq,sizeof donate_sq);
    a->burial_buttons[0]=ROW(328,213,528,233,burial_all_action,1); /* 0x005C5710 */
    a->burial_buttons[1]=ROW(128,336,368,356,burial_send_action,0);
    a->burial_buttons[2]=ROW(400,336,560,356,burial_back_action,0);
    /* 0x005C65D0, read from the pinned EXE: proceed (released), then
       continue governing two and five years (pressed). */
    a->victory_buttons[0]=ROW(32,112,416,132,victory_proceed_action,0);
    a->victory_buttons[0].trigger=PHARAOH_GENERIC_BUTTON_TRIGGER_RELEASE;
    a->victory_buttons[1]=ROW(32,144,416,164,victory_continue_action,1);
    a->victory_buttons[2]=ROW(32,176,416,196,victory_continue_action,2);
    /* 0x005C6628..0x005C66D3, read from the pinned EXE: 0x004EA7F0 new game,
       0x004EA830 replay and 0x004EA840 lower the goal, all pressed. */
    a->defeat_buttons[0][0]=ROW(64,208,480,228,defeat_new_game_action,0);
    a->defeat_buttons[1][0]=ROW(64,208,208,228,defeat_new_game_action,0);
    a->defeat_buttons[1][1]=ROW(352,208,496,228,defeat_replay_action,0);
    a->defeat_buttons[2][0]=ROW(32,208,176,228,defeat_lower_goal_action,0);
    a->defeat_buttons[2][1]=ROW(208,208,352,228,defeat_new_game_action,0);
    a->defeat_buttons[2][2]=ROW(384,208,528,228,defeat_replay_action,0);
    /* 0x005E02C0..0x005E0313, read from the pinned EXE: the gift buttons
       0x0044EEA0, 0x0044EEF0 and 0x0044EE30, pressed. */
    a->dialog_request[0]=ROW(38,280,168,305,request_refuse_action,0);
    a->dialog_request[1]=ROW(172,280,302,305,request_later_action,0);
    a->dialog_request[2]=ROW(306,280,436,305,request_accept_action,0);
    const PharaohSquareButtonRecord burial_sq[2]={ /* 0x005C5768: more, less */
        {0,0,16,24,0x0040b420u,0,0,0,4,0,1},{0,24,18,24,0x0040b4b0u,0,0,0,4,1,1}};
    memcpy(a->burial_arrows,burial_sq,sizeof burial_sq);
    for(int16_t i=0;i<3;++i) /* 0x005C5680 */
        a->gift_buttons[i]=ROW(208,(int16_t)(213+20*i),528,(int16_t)(233+20*i),gift_select_action,i+1);
    a->gift_buttons[3]=ROW(128,336,368,356,gift_send_action,0);
    a->gift_buttons[4]=ROW(400,336,560,356,dialog_back_action,0);
    for(int16_t i=0;i<5;++i) req[3+i]=ROW(38,(int16_t)(96+42*i),598,(int16_t)(136+42*i),request_action,i);
    a->page_buttons[11][0]=ROW(102,348,402,368,religion_festival_action,0); /* 0x005C5168 */
    for(int16_t i=0;i<5;++i) /* 0x005C51A8 */
        a->festival_rows[i]=ROW((int16_t)(70+100*i),96,(int16_t)(150+100*i),186,festival_god_action,i);
    for(int16_t i=0;i<3;++i)
        a->festival_rows[5+i]=ROW(102,(int16_t)(216+30*i),532,(int16_t)(242+30*i),festival_size_action,i+1);
    for(int16_t i=0;i<5;++i) /* 0x005C59E8 */
        a->religion_gods[i]=ROW(40,(int16_t)(67+40*i),568,(int16_t)(106+40*i),religion_god_action,i);
    for(int16_t i=0;i<12;++i) /* 0x005C5878 */
        a->page_buttons[13][i]=ROW(60,(int16_t)(66+20*i),588,(int16_t)(86+20*i),summary_row_action,i);
    for(int16_t i=0;i<5;++i) /* 0x005C5798 */
        a->page_buttons[14][i]=ROW(38,(int16_t)(58+42*i),598,(int16_t)(100+42*i),monument_send_action,i);
    for(int16_t i=0;i<3;++i)
        a->page_buttons[14][5+i]=ROW(38,(int16_t)(278+42*i),598,(int16_t)(320+42*i),monument_goto_action,i);
    a->resource_rows[0]=ROW(400,398,600,421,resource_filter_action,1); /* 0x006032E8 */
    a->resource_rows[1]=ROW(150,398,350,421,resource_back_action,1);
    a->resource_rows[2]=ROW(506,0,606,0,labor_no_action,0);
    for(int16_t i=0;i<15;++i)
        a->resource_rows[3+i]=ROW(26,(int16_t)(56+22*i),506,(int16_t)(76+22*i),resource_select_action,i);
    a->trade_rows[0]=ROW(98,250,530,280,settings_industry_action,0);   /* 0x006034E0 */
    a->trade_rows[1]=ROW(26,212,317,242,settings_import_action,0);     /* 0x00603520 */
    a->trade_rows[2]=ROW(321,212,612,242,settings_export_action,0);    /* 0x00603540 */
    a->trade_rows[3]=ROW(98,288,530,338,settings_stockpile_action,0);  /* 0x00603560 */
    const PharaohSquareButtonRecord trade_sq[2][2]={ /* 0x006035B0 import, 0x00603580 export */
        {{266,215,18,24,SETTINGS_ARROW,0,0,0,4,1,0},{290,215,16,24,SETTINGS_ARROW,0,0,0,4,0,0}},
        {{561,215,18,24,SETTINGS_ARROW,0,0,0,4,1,0},{585,215,16,24,SETTINGS_ARROW,0,0,0,4,0,0}}};
    memcpy(a->trade_arrows,trade_sq,sizeof trade_sq);
#undef ROW
    a->labor_actions=(PharaohLaborActionOperations){a,labor_estimate_wages,labor_finance_totals,
        labor_finance_tribute,labor_allocate,labor_rebuild,labor_assign,labor_no_action};
}

PharaohWindowsAdvisors *pharaoh_windows_advisors_create(PharaohWindowsStartupHost *h,
    PharaohMissionScene *scene,PharaohWindowsSimulation *simulation,uint8_t *current_window)
{
    if(h==NULL||scene==NULL||simulation==NULL||current_window==NULL) return NULL;
    PharaohWindowsCityMessages *const messages=pharaoh_windows_simulation_city_messages(simulation);
    if(messages==NULL) return NULL;
    PharaohWindowsAdvisors *const a=calloc(1,sizeof *a);
    if(a==NULL) return NULL;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(scene);
    a->host=h;a->scene=scene;a->simulation=simulation;a->current_window=current_window;
    memcpy(a->tabs,native_tabs,sizeof a->tabs);
    memcpy(a->help,native_help,sizeof a->help);
    memcpy(a->festival_buttons,native_festival_buttons,sizeof a->festival_buttons);
    memcpy(a->hold_festival_buttons,native_hold_festival_buttons,sizeof a->hold_festival_buttons);
    memcpy(a->hold_festival_rows,a->festival_rows,sizeof a->hold_festival_rows);
    memcpy(a->world_buttons,native_world_map_buttons,sizeof a->world_buttons);
    memcpy(a->trade_opened_buttons,native_trade_opened_buttons,sizeof a->trade_opened_buttons);
    a->world_open_route=(PharaohGenericButton){.bounds={50,68,450,91},.left_action=world_open_route_action,
        .right_action=labor_no_action,.activated=0,.trigger=PHARAOH_GENERIC_BUTTON_TRIGGER_PRESS,.primary_parameter=0,.secondary_parameter=0}; /* 0x005C3DA0 */
    a->world_selected_route=-1; /* 0x005D2E88 */
    a->world_editor_route=1; /* 0x005D2A30 */
    memcpy(a->popup_buttons,native_popup_buttons,sizeof a->popup_buttons);
    memcpy(a->trade_images,native_trade_images,sizeof a->trade_images);
    for(int32_t i=0;i<13;++i) {
        const uint32_t r[9]={0,i==0?0x001b0012u:0x001b001bu,i==0?0x01930004u:0x01770004u,
            advice_image_offsets[i],i==0?0x004e2360u:0x0040a0e0u,0x0051f780u,1,i==0?1u:(uint32_t)i,0};
        memcpy(&a->advice_buttons[i],r,sizeof r);
    }
    memcpy(&a->resource_up,native_resource_up,sizeof a->resource_up);
    memcpy(&a->resource_down,native_resource_down,sizeof a->resource_down);
    labor_bind_inputs(a);
    a->initialize_bound=pharaoh_windows_simulation_bind_advisors(simulation,&a->initialize);
    pharaoh_windows_simulation_set_tomb_images(simulation,burial_tomb_images,a);
    {
        char flag[4];
        const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_ADVISORS",flag,sizeof flag);
        a->diagnostic_override=(uint32_t)(n>0&&n<sizeof flag&&flag[0]=='1');
    }
    a->open=(PharaohAdvisorOpenContext){
        .tutorial_override=a->diagnostic_override?&a->diagnostic_override:
            (const uint32_t *)(const void *)&h->settings.is_custom_scenario,
        .requested_advisor=(const uint32_t *)(const void *)&h->button_parameter,
        .tutorial_advisors=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_MENU_FLAGS,15),
        .current_window=current_window,.redraw=&h->graphics.redraw_requested,
        .active_advisor=&a->current_advisor,
        .saved_advisor=(uint32_t *)(void *)&h->settings.last_advisor, /* E38EA4 */
        .animation_step=(uint32_t *)(void *)&a->open_ticks,
        .gift_notification_banks=&saved->view.players[0].resource_list_filter, /* EA623C */
        .initialize=&a->initialize,.close_dialog=NULL,.warnings=&messages->warnings};
    shared_popup=&a->popup;
    return a;
}

void pharaoh_windows_advisors_bind_runtime_cells(PharaohWindowsAdvisors *a,
    const uint8_t *animation_due,PharaohImageDrawState *image_state,PharaohSpriteClipState *image_clip)
{
    if(a!=NULL) {a->animation_due=animation_due;a->image_state=image_state;a->image_clip=image_clip;}
}
void pharaoh_windows_advisors_bind_message_box(PharaohWindowsAdvisors *a,
    PharaohMessageBoxModalState *state,const PharaohMessageBoxModalOperations *operations)
{
    if(a!=NULL) {a->message_box=state;a->message_box_operations=operations;}
}
/* 0x00E38E68 for the empire button's 640x480 box, once the box is bound. */
static const int32_t *editor_route_display_mode(PharaohWindowsAdvisors *a)
{
    return a->message_box!=NULL?&a->host->settings.display_mode:&a->world_editor_zero;
}
void pharaoh_windows_advisors_bind_message_video(PharaohWindowsAdvisors *a,
    PharaohSmackerWindowVideoState *video,const PharaohSmackerWindowVideoStopOperations *stop)
{
    if(a!=NULL) {a->dialog_video=video;a->dialog_video_stop=stop;}
}
void pharaoh_windows_advisors_bind_victory_cheated(PharaohWindowsAdvisors *a,uint8_t *cheated)
{
    if(a!=NULL) a->victory_cheated=cheated; /* 0x00E38DD7 */
}
void pharaoh_windows_advisors_destroy(PharaohWindowsAdvisors *a)
{
    if(a!=NULL&&shared_popup==&a->popup) shared_popup=NULL;
    free(a);
}

void pharaoh_windows_advisors_open(void *data)
{
    PharaohWindowsAdvisors *const a=data;
    if(a==NULL) return;
    /* The simulation binds its owners on its first ticks; bind on each open. */
    a->initialize_bound=pharaoh_windows_simulation_bind_advisors(a->simulation,&a->initialize);
    /* 0x0040A0E0 posts the not-available warning before it initializes the
       advisor, so that branch needs no initialize owners. */
    const int32_t warning_only=a->open.tutorial_advisors!=NULL&&
        *a->open.tutorial_override==0&&*a->open.requested_advisor<15u&&
        a->open.tutorial_advisors[*a->open.requested_advisor]==0;
    if((!a->initialize_bound&&!warning_only)||a->open.tutorial_advisors==NULL) {
        pharaoh_windows_diagnostic_log("LostTomb: advisor window skipped (advisor initialize owners unbound)\n");
        return;
    }
    /* The message-dialog close branch (window 5) has no owner in this host. */
    if(*a->current_window==WindowMessageDialog) return;
    (void)pharaoh_advisors_show_checked(&a->open);
    if(*a->current_window!=WindowAdvisors) {
        char line[160];
        (void)snprintf(line,sizeof line,"LostTomb: advisor %d not available (menu flags",
            (int)a->host->button_parameter);
        for(int32_t i=1;i<15;++i) {
            const size_t used=strlen(line);
            (void)snprintf(line+used,sizeof line-used," %u",(unsigned)a->open.tutorial_advisors[i]);
        }
        (void)snprintf(line+strlen(line),sizeof line-strlen(line),")\n");
        pharaoh_windows_diagnostic_log(line);
    }
}

const PharaohAdvisorOpenContext *pharaoh_windows_advisors_hotkey_context(
    PharaohWindowsAdvisors *a)
{
    if(a==NULL) return NULL;
    a->initialize_bound=pharaoh_windows_simulation_bind_advisors(a->simulation,&a->initialize);
    if(!a->initialize_bound||a->open.tutorial_advisors==NULL) return NULL;
    return &a->open;
}

/* Native 0x0040B4E0. */
static void tab_action(PharaohWindowsAdvisors *a,uint32_t advisor)
{
    PharaohWindowsStartupHost *const h=a->host;
    if(advisor==0) {
        *a->current_window=WindowCity;h->graphics.redraw_requested=1;
        return;
    }
    if(*a->open.tutorial_override!=0||a->open.tutorial_advisors[advisor]!=0) {
        a->current_advisor=advisor;
        h->settings.last_advisor=(int32_t)advisor;
        h->graphics.redraw_requested=1;
    }
}
/* 0x004C5BF0 over the city message queue's dialog, as the world map help. */
static void advisor_open_message(void *data,int32_t message,int32_t background,int32_t templated)
{
    PharaohWindowsAdvisors *const a=data;
    const PharaohCityMessageQueueContext *const q=pharaoh_windows_simulation_message_queue(a->simulation);
    if(q==NULL||q->dialog==NULL||q->layouts==NULL) {
        advisor_unhosted(a,1u<<25,"0x004C5BF0 (advisor help message, queue unbound)");
        return;
    }
    PharaohMessageDialogOpenState dialog=*q->dialog;
    a->host->current_window_id=*a->current_window;
    pharaoh_message_dialog_show(&dialog,message,(uint32_t)background,(uint8_t)templated);
    *a->current_window=a->host->current_window_id;
}
/* Pinned 0x00576148: the help message of advisors 0..14. */
static const int32_t advisor_help_topics[15]={0,20,21,21,22,23,24,25,26,27,28,29,30,31,373};
/* The help buttons 0x00407290 (advisor page) and 0x00559DE0 (resource settings). */
static void advisor_help(PharaohWindowsAdvisors *a,void (*owner)(PharaohSmallButtonState *))
{
    PharaohSmallButtonState s;
    memset(&s,0,sizeof s);
    s.current_window=*a->current_window;
    s.redraw_requested=a->host->graphics.redraw_requested;
    s.active_advisor=(int32_t)a->current_advisor; /* 0x00605A44 */
    s.advisor_help_topics=advisor_help_topics;
    s.button_parameter=(uint32_t)a->host->button_parameter;
    s.open_message=advisor_open_message;s.user_data=a;
    owner(&s);
    a->host->graphics.redraw_requested=s.redraw_requested;
}
static int32_t bind_message_dialog(PharaohWindowsAdvisors *a);
static void controls_dispatch(void *data,uint32_t action);
static void dispatch(void *data,uint32_t action)
{
    PharaohWindowsAdvisors *const a=data;
    if(action==TAB_ACTION) {
        a->host->button_parameter=(int32_t)a->input.primary_parameter;
        tab_action(a,a->input.primary_parameter);
    } else if(action==FESTIVAL_BACK||action==FESTIVAL_HOLD) {
        a->host->button_parameter=(int32_t)a->input.primary_parameter; /* D3B198 */
        a->host->button_secondary_parameter=(int32_t)a->input.secondary_parameter; /* D3B194 */
        const PharaohFestivalDialogContext c=festival_context(a);
        if(action==FESTIVAL_BACK) pharaoh_festival_back(&c);
        else {
            const int32_t size=((const PharaohScenarioPlayerRuntime *)(const void *)c.player)->festival_size_choice;
            if(size==3) advisor_unhosted(a,8192u,"0x0045B4D0 (grand festival beer withdrawal)");
            pharaoh_festival_hold(&c);
        }
    } else if(action==SETTINGS_BACK) {
        *a->current_window=WindowAdvisors;a->host->graphics.redraw_requested=1; /* 0x00559E00 */
    } else if(action==WORLD_MAP_HELP) {
        world_map_help(a);
    } else if(action==WORLD_MAP_EXIT) {
        world_map_hide(a);
    } else if(action==TRADE_OPENED_MAP) { /* 0x00409530 */
        *a->current_window=WindowWorldMap;a->host->graphics.redraw_requested=1;
    } else if(action==SETTINGS_HELP) {
        advisor_help(a,pharaoh_small_button_resource_settings_help); /* 0x00559DE0 */
    } else if(action==ADVICE_OPEN) {
        a->host->button_parameter=(int32_t)a->input.primary_parameter; /* D3B198 */
        pharaoh_windows_advisors_open(a);
    } else if(action==ADVICE_HELP) {
        /* 0x004E2360: the dialog close 0x004C7F30, then help page 10. */
        if(bind_message_dialog(a)) controls_dispatch(a,ADVICE_HELP);
        else advisor_unhosted(a,32768u,"0x004E2360 (advice message help)");
    } else if(action==FESTIVAL_HELP) {
        advisor_help(a,pharaoh_small_button_show_message_29); /* 0x0040AAC0 */
    } else if(action==HELP_ACTION) {
        advisor_help(a,pharaoh_small_button_advisor_help); /* 0x00407290 */
    }
}

static void bind_draw(PharaohWindowsAdvisors *a)
{
    PharaohWindowsStartupHost *const h=a->host;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    const int32_t *const groups=(const int32_t *)(const void *)&h->sprite_tags[0].image_index;
    a->globals=(PharaohWindowGlobals){.origin_x=&h->graphics.ui_origin_x,
        .origin_y=&h->graphics.ui_origin_y,.screen_width=&h->graphics.screen_width,
        .screen_height=&h->graphics.screen_height,.focus=&a->focus,
        .panel_x=&a->panel_x,.panel_y=&a->panel_y,.panel_width=&a->panel_width,
        .panel_height=&a->panel_height,.open_ticks=&a->open_ticks,
        .text_width=h->text_input.drawing.cursor_x,
        .fonts=(const int32_t *)(const void *)&h->sprite_tags[635].image_index, /* F56F8C */
        .redraw_request=&h->graphics.redraw_requested};
    /* Sprite groups: base F55BB4, stride 8 bytes (two DWORDs). */
#define GROUP(address) (groups+((address)-0x00f55bb4u)/4u)
    a->frame=(PharaohAdvisorFrameContext){.g=&a->globals,.o=&a->draw,
        .view_x=&a->view_x,.view_width=&a->view_width,.view_y=&a->view_y,
        .view_height=&a->view_height,.background_image=GROUP(0x00f55c0cu),
        .button_bar_image=GROUP(0x00f5691cu),.button_highlight_image=GROUP(0x00f56914u),
        .buttons=a->tabs,.advisor_available=a->diagnostic_override?diagnostic_available:
            a->open.tutorial_advisors,
        .current_advisor=(const int32_t *)(const void *)&a->current_advisor,.user_data=a};
    a->frame.draw_labor=draw_labor;
    a->frame.draw_military=draw_military;
    a->frame.draw_navy=draw_navy;
    a->frame.draw_request=draw_request;
    a->frame.draw_finance=draw_finance;
    a->frame.draw_health=draw_health;
    a->frame.draw_education=draw_education;
    a->frame.draw_entertainment=draw_entertainment;
    a->frame.draw_population=draw_population;
    a->frame.draw_ratings=draw_ratings;
    a->frame.draw_resources=draw_resources;
    a->frame.draw_religion=draw_religion;
    a->frame.draw_summary=draw_summary;
    a->frame.draw_monuments=draw_monuments;
    a->labor=(PharaohLaborAdvisorContext){.g=&a->globals,.o=&a->draw,
        .players=(const uint8_t *)(const void *)saved->view.players,
        .current_player=(const uint32_t *)(const void *)saved->view.current_player,
        .portrait_image=GROUP(0x00f5681cu),.priority_image=GROUP(0x00f5670cu),
        .selected_category=&a->labor_category,.keyboard_focus=a->current_window,
        .priority_limit=&a->priority_limit,.space_text=suffix_space,
        .percent_close_text=suffix_percent,.space_close_text=suffix_paren,.deben_text=suffix_debens,
        .wage_bonus=labor_wage_bonus,.user_data=a};
    a->finance=(PharaohFinanceAdvisorLive){.g=a->globals,.draw=&a->draw,
        .players=(const PharaohFinancePlayerRecord *)(const void *)saved->view.players,
        .current_player=saved->view.current_player,
        .tax_rate=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_INTEREST_RATE,4),
        .advisor_image_base=GROUP(0x00f5681cu),.percent_text=percent_text,
        .deben_short_text=deben_short_text,.space_text=suffix_space,.user_data=a,
        .building_group_index=finance_group_index,.amount=military_amount,
        .separator=finance_separator};
    {
        /* 70573C: the active building counts (705AF0 holds the totals). */
        const PharaohCityBuildingCounts *const counts=pharaoh_mission_scene_counts(a->scene);
        a->health=(PharaohHealthReligionAdvisorLive){.draw=&a->draw,.g=a->globals,
            .image_base=GROUP(0x00f5681cu),
            .service_counts=counts!=NULL?(const int32_t *)(const void *)counts->active:NULL,
            .coverage=pharaoh_mission_scene_venue_coverage(a->scene), /* 78D5F0 */
            .current_player=(const uint32_t *)(const void *)saved->view.current_player,
            .players=saved->view.players,
            .text_height=h->text_input.drawing.cursor_y, /* E20774 */
            .suffix=suffix_space,.user=a,.number_centered=advisor_number_centered,
            .multiline=military_multiline};
        /* 7848E2 god flags and 784DB0 temple complex flags of the scenario metadata. */
        const int16_t *const gods=pharaoh_mission_scene_gods_enabled(a->scene);
        const PharaohScenarioMetadata *const metadata=
            (const PharaohScenarioMetadata *)(const void *)saved->view.metadata;
        a->health.god_enabled=gods;
        a->health.temple_enabled=gods!=NULL?(const int16_t *)(const void *)metadata->temple_complexes:NULL;
        a->health.god_buttons=native_god_buttons;
        a->health.building_counts=counts!=NULL?(const int32_t *)(const void *)counts->total:NULL;
        a->health.religion_mode=&a->religion_mode;
        a->health.wrath_bolt_image=GROUP(0x00f56794u);a->health.happy_ankh_image=GROUP(0x00f56464u);
        a->health.select_angriest=religion_select_angriest;a->health.religion_footer=religion_footer;
        a->festival=(PharaohAdvisorFestivalLive){.window=&a->globals,.draw=&a->draw,
            .players=(const PharaohUpgradePlayerRecord *)(const void *)saved->view.players,
            .current_player=saved->view.current_player,
            .month=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_CURRENT_MONTH,4),
            .festival_image=GROUP(0x00f55c5cu),.space_text=suffix_space};
        a->festival_border=(PharaohAdditionalBorderBindings){
            .players=(const uint8_t *)(const void *)saved->view.players,
            .current_player=saved->view.current_player,.flag=&a->focus,
            .redraw_count=&a->open_ticks,.x_b=&a->panel_x,.y_b=&a->panel_y,
            .origin_x=a->globals.origin_x,.origin_y=a->globals.origin_y};
        a->religion_bound=gods!=NULL&&counts!=NULL&&a->festival.month!=NULL&&
            pharaoh_windows_city_ui_bind_festival(h,&a->festival,&a->festival_border);
    }
    a->coverage=(PharaohCoverageAdvisorLive){.origin_x=a->globals.origin_x,
        .origin_y=a->globals.origin_y,.animation=a->globals.open_ticks,
        .left=a->globals.panel_x,.top=a->globals.panel_y,.width=a->globals.panel_width,
        .height=a->globals.panel_height,.image_base=GROUP(0x00f5681cu),
        .title_font=a->globals.fonts+PHARAOH_FONT_TITLE,.normal_font=a->globals.fonts,
        .small_font=a->globals.fonts+PHARAOH_FONT_HEADING, /* F56FB4, F56F8C, F56F9C */
        .text_width=a->globals.text_width,.service_counts=a->health.service_counts,
        .coverage=a->health.coverage,.current_player=a->health.current_player,
        .players=a->health.players,.suffix=suffix_space,
        .update_entertainment=coverage_done,.calculate_culture=coverage_culture_done};
    a->coverage_bound=pharaoh_windows_city_ui_bind_coverage_advisor(h,&a->coverage);
    {
        const PharaohScenarioMetadata *const scenario=(const PharaohScenarioMetadata *)(const void *)saved->view.metadata;
        a->ratings=(PharaohRatingsAdvisorLive){.g=&a->globals,.o=&a->draw,
            .players=(const uint8_t *)(const void *)saved->view.players,
            .current_player=(const int32_t *)(const void *)saved->view.current_player,
            .portrait_image=GROUP(0x00f5681cu),.background_image=GROUP(0x00f55bc4u),
            .goals=scenario->rating_goals,.goal_enabled=scenario->rating_goal_enabled,
            .population_enabled=&scenario->population_goal_enabled,
            .population_goal=&scenario->population_goal,.scenario_mode=&scenario->kingdom_fixed,
            .house_goal=&scenario->house_goal,.house_level=&scenario->house_level,
            .house_count=a->initialize.win_house_count, /* EADB28 */
            .suffix_general=suffix_space,.suffix_centered=suffix_dollar,.suffix_goal="",.user=a,
            .sprite_groups=(const PharaohSpriteGroupRecord *)(const void *)h->sprite_tags,
            .stored_amounts=scenario->monument_stored_amounts,
            .required_amounts=scenario->monument_required_amounts,
            .number_centered=advisor_number_centered,.multiline=military_multiline};
        a->ratings_bound=a->ratings.house_count!=NULL&&
            pharaoh_windows_city_ui_bind_ratings_advisor(h,&a->ratings,&a->rating_tabs,
                &a->rating_columns);
    }
    {
        PharaohInfoIndustryLiveContext ignored_industry;
        PharaohMapHouseWaterContext ignored_water;
        const uint8_t *const players=(const uint8_t *)(const void *)saved->view.players;
        pharaoh_mission_scene_bind_info_industry_world(a->scene,&ignored_industry,
            &a->population_food,&ignored_water);
        /* EA3E30, EA3E34 and EA3EFC are all fields in the live 49D8 player
           bank. The separate history ring starts at player+3C. */
        a->graphs=(PharaohAdvisorGraphsLive){.players=players,
            .player=(const int32_t *)(const void *)saved->view.current_player,
            .scale=&a->graph_scale,.shift=&a->graph_shift,.clip_bottom=&a->graph_clip_bottom,
            .screen_height=a->globals.screen_height,.origin_x=a->globals.origin_x,
            .origin_y=a->globals.origin_y,.image_base=GROUP(0x00f56904u),
            .font_id=a->globals.fonts-2,.suffix=suffix_space}; /* F56F84, suffix 57C048 */
        a->population_histories[0]=&saved->view.players[0].population_history;
        a->population_histories[1]=&saved->view.players[1].population_history;
        a->graph_calendar=(PharaohPopulationGraphContext){
            (const PharaohPopulationLeafPlayer *)(const void *)
                &saved->view.players[0].population_history.recorded_count,
            (const uint32_t *)(const void *)saved->view.current_player,
            pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR,2),
            pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_CURRENT_YEAR,4),
            pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_CURRENT_MONTH,4),
            &a->graph_dates};
        a->population_history=(PharaohHistoryGraphLive){.graph=&a->graphs,
            .calendar=&a->graph_calendar,
            .histories=a->population_histories,.text_width=a->globals.text_width,
            .user=a,.year=population_year};
        a->population=(PharaohPopulationAdvisorLive){.g=&a->globals,.draw=&a->draw,
            .mode=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_GRAPH_MODE,4),.portrait=GROUP(0x00f5681cu),
            .graph_background=GROUP(0x00f55c5cu),.bullet=GROUP(0x00f5690cu),
            .current_player=(const int32_t *)(const void *)saved->view.current_player,
            .players=players,.scenario_no_food=pharaoh_saved_scene_native_symbol(saved,
                PHARAOH_SCENE_NATIVE_FOOD_EDITOR,4),.suffix=suffix_space,
            .graph_age=population_graph_history,.graph_census=population_graph_age,
            .graph_history=population_graph_census,.food_supply=population_food_supply,
            .amount=military_amount,.multiline=military_multiline,.divide_fault=population_divide_fault,.user=a};
        a->population_bound=a->population.scenario_no_food!=NULL&&a->population.mode!=NULL&&
            pharaoh_windows_city_ui_bind_advisor_graphs(h,&a->graphs,&a->graph_number);
        /* The large graphs clip their bar images by the shared image clip
           bottom 0x00D3B550, which the image draw reads; a private cell left
           the bars unclipped below the graph frame. */
        if(a->graphs.drawing!=NULL&&a->graphs.drawing->clip!=NULL)
            a->graphs.clip_bottom=&a->graphs.drawing->clip->clip_y_max;
    }
    a->requests=(PharaohRequestListOperations){.user_data=a,.next=request_next,
        .is_enabled=request_enabled};
    {
        const uint8_t *const routes=pharaoh_saved_scene_native_symbol(saved,
            PHARAOH_SCENE_NATIVE_EMPIRE_ROUTES,50u*0x144u);
        a->military=(PharaohMilitaryAdvisorContext){.g=&a->globals,.o=&a->draw,
            .requests=&a->requests,.cities=routes!=NULL?&((const PharaohEmpireRouteRecord *)(const void *)routes)->kind:NULL, /* 7770F0 */
            .players=(const uint8_t *)(const void *)saved->view.players,
            .current_player=(const uint32_t *)(const void *)saved->view.current_player,
            .formations=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_FORMATIONS,
                FORMATION_RECORDS*sizeof(PharaohArmyFormation)),
            .formation_count=&a->formation_count,.portrait_image=GROUP(0x00f5681cu),
            .bullet_image=GROUP(0x00f5690cu),.standard_image=GROUP(0x00f56814u),
            .ship_standard_image=GROUP(0x00f56434u),.button_image=GROUP(0x00f56834u),
            .morale_image=GROUP(0x00f5642cu),.footer_image=GROUP(0x00f5643cu),
            .space_text=suffix_space,.return_rect=military_return_rect,
            .recall_rect=military_recall_rect,.recall_shown=&a->recall_shown,
            .walkers=(uint8_t *)(void *)saved->view.walkers,
            .buildings=(const uint8_t *)(const void *)saved->view.buildings,
            .ship_count=&a->ship_count,.ship_image=GROUP(0x00f56694u),
            .water_x=pharaoh_mission_scene_surface(a->scene)->area_x, /* D3B4E4 */
            .water_y=pharaoh_mission_scene_surface(a->scene)->area_y, /* D3B4E0 */
            .navy_return_rect=military_return_rect,.navy_recall_rect=military_recall_rect,
            .nth_ship=navy_nth_ship,.crew_text=navy_crew_text,.hull_text=navy_hull_text,
            .water_tile_next_to=navy_water_tile_next_to,.user_data=a,
            .active_formation_count=military_active_count,
            .nth_active_formation=military_nth_active,.formation_on_ship=military_on_ship,
            .invasion_running=military_invasion_running,.amount=military_amount,
            .multiline=military_multiline};
    }
    {
        const uint8_t *const routes=pharaoh_saved_scene_native_symbol(saved,
            PHARAOH_SCENE_NATIVE_EMPIRE_ROUTES,50u*0x144u);
        a->request=(PharaohRequestAdvisorLive){.g=a->globals,.draw=&a->draw,
            .players=(const uint8_t *)(const void *)saved->view.players,
            .current_player=saved->view.current_player,
            .route_records=routes!=NULL?&((const PharaohEmpireRouteRecord *)(const void *)routes)->kind:NULL, /* 7770F0 */
            .cities=(const PharaohEmpireCityRecord *)(const void *)saved->view.empire_cities,
            .alternate_city_names=&h->settings.classical_names, /* E39088 */
            .advisor_image_base=GROUP(0x00f5681cu),.route_image_base=GROUP(0x00f56b04u),
            .resource_image_base=GROUP(0x00f571fcu),.number_suffix=suffix_space,.user=a,
            .update_gift_costs=request_gift_costs,.next_request=request_live_next,
            .enabled=request_live_enabled,.route_city=request_route_city,
            .months_until_due=request_months_until_due,.months_left=request_months_left,
            .player_name=request_player_name,.draw_name=request_draw_name,
            .amount=military_amount,.multiline=military_multiline};
        /* 0x00524840 reads the current player's title (+0x444C), savings (+0x4450),
           the debens lost to theft this year (+0x4784), the mansion flag (+0x499C)
           and the salary rank and amount (+0x2C9C/+0x2C98). */
        const PharaohScenarioPlayerRuntime *const p=&saved->view.players[*saved->view.current_player];
        a->political_view=(PharaohPoliticalPlayerView){
            .title=&p->initial_rank,
            .savings=&p->personal_savings,
            .field_4784=(const int32_t *)(const void *)&p->festival_events_current_year,
            .field_499c=(const int32_t *)(const void *)&p->salary_enabled,
            .field_2c9c=&p->rank_clamped,
            .field_2c98=&p->salary};
        a->political_player=0;
        a->political=(PharaohPoliticalPanelLive){.mode=&a->open_ticks, /* F53F48 */
            .player=&a->political_player,.x=&a->panel_x,.y=&a->panel_y,
            .origin_x=a->globals.origin_x,.origin_y=a->globals.origin_y,.focus=&a->focus,
            .title_font=GROUP(0x00f56fbcu),.body_font=a->globals.fonts+PHARAOH_FONT_HEADING,
            .text_width=a->globals.text_width,.player_views=&a->political_view,
            .savings_suffix=suffix_debens,.empty_suffix=suffix_space,.user=a, /* 5E03EC, 57C048 */
            .inner=political_inner,.language=political_text,.centered=political_centered,
            .number=political_number,.border=political_border,.available=political_available};
    }
    {
        const PharaohResourceAvailabilityContext *const r=
            pharaoh_mission_scene_resource_availability(a->scene);
        a->resource_panel=(PharaohPanelExtensions){.origin_x=a->globals.origin_x,
            .origin_y=a->globals.origin_y,.panel_x=&a->panel_x,.panel_y=&a->panel_y,
            .focused=&a->focus,.font_normal=a->globals.fonts,
            .font_title=a->globals.fonts+PHARAOH_FONT_TITLE,.text_width=a->globals.text_width,
            .font_alt=a->globals.fonts+PHARAOH_FONT_F94,.font_white=a->globals.fonts+PHARAOH_FONT_HEADING,
            .font_selected=a->globals.fonts+PHARAOH_FONT_HIGHLIGHT,.icon_base=GROUP(0x00f571fcu),
            .number_draw=&a->graph_number,.number_scratch=a->graphs.scratch,
            .amount_suffix="",.number_suffix=suffix_space,.rate_suffix=suffix_debens,
            .money_suffix=suffix_5f89cc,.rate_values=salary_rates,
            .current_player=saved->view.current_player,
            .players=(const uint8_t *)(const void *)saved->view.players};
        a->resource_page=(PharaohWindowExtensionsLive){.availability=r,
            .animation=&a->open_ticks,.panel_x=&a->panel_x,.panel_y=&a->panel_y,
            .panel_width=&a->panel_width,.panel_height=&a->panel_height,
            .resource_icon_base=GROUP(0x00f5681cu),.name=(const uint8_t *)h->settings.player_name};
        a->resource_scroll=(PharaohPlayerListScroll){.input={.count=r->resource_count,
            .origin_x=&a->panel_x,.origin_y=&a->panel_y},
            .current_player=saved->view.current_player,
            .players=(PharaohUpgradePlayerRecord *)(void *)saved->view.players,
            .image_base=GROUP(0x00f56494u)};
        a->resource_list=(PharaohResourceListLive){.g=&a->globals,.draw=&a->draw,
            .players=(uint8_t *)(void *)saved->view.players,
            .current_player=saved->view.current_player,.resource_count=r->resource_count,
            .resource_ids=r->resources,.resource_image_base=GROUP(0x00f571fcu),
            .prices=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_RESOURCE_PRICES,
                36u*8u),
            .luxury_marker_top=&a->luxury_marker_top,.luxury_marker_bottom=&a->luxury_marker_bottom,
            .up=&a->resource_up,.down=&a->resource_down,.cities=r->supply->cities,
            .limits=r->supply->route_limits,.luxury=&a->luxury,.number_suffix=suffix_space};
        a->trade_supply=r->supply;
        a->resource_settings=(PharaohResourceSettingsLive){.g=a->globals,.draw=&a->draw,
            .players=(uint8_t *)(void *)saved->view.players,
            .current_player=saved->view.current_player,.resource=&a->settings_resource,
            .resource_image_base=GROUP(0x00f571fcu),
            .industry_total=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_INDUSTRY_TOTAL,36u*4u),
            .industry_active=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_INDUSTRY_ACTIVE,36u*4u),
            .trade_focus=&a->trade_focus,.stockpile_focus=&a->stockpile_focus,
            .number_suffix=suffix_space,.user=a,.can_import=settings_can_import,
            .potential_import=settings_potential_import,.can_export=settings_can_export,
            .potential_export=settings_potential_export,.can_produce=settings_can_produce,
            .amount=settings_amount};
        a->resources_bound=a->resource_list.prices!=NULL&&
            pharaoh_windows_simulation_bind_luxury(a->simulation,&a->luxury)&&
            pharaoh_windows_city_ui_bind_panel_extensions(h,&a->resource_panel,&a->resource_page)&&
            pharaoh_windows_city_ui_bind_resource_list(h,&a->resource_list,&a->resource_scroll);
        a->settings_bound=a->resources_bound&&a->trade_supply!=NULL&&
            a->resource_settings.industry_total!=NULL&&a->resource_settings.industry_active!=NULL&&
            a->festival.amount!=NULL&&pharaoh_mission_scene_export_keep(a->scene)!=NULL;
    }
    {
        uint8_t *const manager=event_manager(a);
        const PharaohScenarioPlayerRuntime *const player=
            &saved->view.players[*saved->view.current_player];
        a->summary=(PharaohCitySummaryLive){.g=&a->globals,.draw=&a->draw,
            .players=(const uint8_t *)(const void *)saved->view.players,
            .current_player=saved->view.current_player,.portrait_image=GROUP(0x00f5681cu),
            .row_image=GROUP(0x00f5690cu),
            .rows=(const PharaohCitySummaryButton *)(const void *)native_summary_rows,
            .scenario_flag=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_FOOD_EDITOR,4),
            .food=&a->population_food,
            .events=manager!=NULL?(PharaohScenarioEvent *)(void *)(manager+4):NULL,
            .event_count=(const int32_t *)(const void *)manager, /* 785D70 */
            .messages=&a->summary_messages,.flood=saved->view.floodplain_settings,
            .flood_month=(const int32_t *)(const void *)saved->view.floodplain_settings, /* D38360 */
            .flood_phase=&pharaoh_mission_scene_flood_world(a->scene)->season_month, /* D386D0 */
            .buildings=saved->view.buildings,
            .osiris_complex_id=&player->temple_complex_building_id, /* EA5F9C */
            .osiris_complex_count=&player->temple_complex_enabled, /* EA5CE8 */
            .number_suffix=suffix_space,.percent_suffix=percent_text,.money_suffix=suffix_5f89cc};
        a->summary_bound=manager!=NULL&&a->summary.scenario_flag!=NULL&&
            saved->view.floodplain_settings!=NULL&&
            pharaoh_windows_simulation_bind_invasion_tokens(a->simulation,&a->summary_messages)&&
            pharaoh_windows_city_ui_bind_summary(h,&a->summary);
    }
    {
        /* The scene's 0x0040CC40-family receivers; the four tomb progress
           methods ignore their receiver (0x00546790 with buildings/walkers). */
        PharaohMonumentBuildRequirements *const req=
            pharaoh_mission_scene_build_menu_live(a->scene)->monuments;
        const int32_t *const required=pharaoh_saved_scene_native_symbol(saved,
            PHARAOH_SCENE_NATIVE_MONUMENT_REQUIRED,36u*4u);
        a->monuments_panel=(PharaohAdvisorPanelLive){
            .players=(uint8_t *)(void *)saved->view.players,
            .player=saved->view.current_player,.origin_x=a->globals.origin_x,
            .origin_y=a->globals.origin_y,.x=&a->panel_x,.y=&a->panel_y,
            .width=&a->panel_width,.height=&a->panel_height,.animation=&a->open_ticks,
            .title_image=GROUP(0x00f5681cu),
            .font_title_id=a->globals.fonts+PHARAOH_FONT_TITLE, /* F56FB4 */
            .font_small_id=a->globals.fonts, /* F56F8C */
            .font_body_id=a->globals.fonts+PHARAOH_FONT_HEADING, /* F56F9C */
            .text_width=a->globals.text_width,.provision_amounts=required};
        a->burial_required=(int32_t *)(void *)(uintptr_t)required;
        a->burial_delivered=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_MONUMENT_DELIVERED,36u*4u);
        a->provisions=(PharaohMonumentProvisionLive){.g=&a->globals,.draw=&a->draw,
            .required=required,
            .delivered=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_MONUMENT_DELIVERED,
                36u*4u),
            .resource_images=GROUP(0x00f571fcu),.current_player=saved->view.current_player,
            .players=(const uint8_t *)(const void *)saved->view.players,
            .goal_definitions=pharaoh_saved_scene_native_symbol(saved,
                PHARAOH_SCENE_NATIVE_MONUMENT_GOALS,6),
            .definitions=pharaoh_monument_definitions,
            .buttons=(const PharaohProvisionButtonRecord *)(const void *)native_provision_buttons,
            .buildings=saved->view.buildings,.text_height=h->text_input.drawing.cursor_y,
            .number_suffix=suffix_space,.percent_suffix=percent_text};
        if(req!=NULL&&req->demand!=NULL) {
            a->provisions.pyramid=req->demand->pyramid;a->provisions.complex=req->demand->complex;
            a->provisions.library=req->library;a->provisions.caesareum=req->caesareum;
            a->provisions.lighthouse=req->lighthouse;a->provisions.small_tomb=req->royal_tombs;
            a->provisions.medium_tomb=req->royal_tombs;a->provisions.large_tomb=req->royal_tombs;
            a->provisions.grand_tomb=req->royal_tombs;
        }
        a->monuments_bound=req!=NULL&&req->demand!=NULL&&required!=NULL&&
            a->provisions.delivered!=NULL&&a->provisions.goal_definitions!=NULL&&
            pharaoh_windows_city_ui_bind_advisor_panel(h,&a->monuments_panel)&&
            pharaoh_windows_city_ui_bind_summary(h,&a->summary);
        a->provisions.number_rect=a->summary.number_rect; /* 0x004CD290 */
    }
#undef GROUP
}

int pharaoh_windows_advisors_owns_window(uint8_t w)
{
    return w==WindowAdvisors||w==WindowResourceSettings||w==WindowLaborPriority||w==WindowFestival||w==WindowHoldFestival||w==WindowSalary||w==WindowSalaryFromInfo||w==WindowDonate||w==WindowGift||w==WindowSummaryAdvice||w==WindowGodHelp||w==WindowMessageDialog||w==WindowBurialProvisions||w==WindowWorldMap||w==WindowTradeRouteOpened||w==WindowMissionWon||
        w==WindowEditorEmpireMap||w==WindowEditorEmpireWarning||
        w==WindowCampaignTransition||w==WindowMissionEnd||
        (w==WindowPopup&&(advisor_popup_active||
            (shared_popup!=NULL&&shared_popup->current_window==WindowPopup)));
}
/* The advisor foregrounds run with the UI redraw cell 0x00E38DC9 set (it lets
   0x00425730 draw the image buttons) and clear it at 0x004D82EF; the window
   redraw 0x00E38DCA stays with the background. */
static void ui_redraw_set(PharaohWindowsStartupHost *h,uint8_t value)
{
    uint8_t *const cell=pharaoh_windows_city_ui_redraw_cell(h);
    if(cell!=NULL) *cell=value;
}
/* 4D71C0 cases 0x2C/0x2D/0x2E: 0x00520F40 then 0x00524E20 / 0x005250F0 / 0x005255A0;
   foreground (E38DC9=1) 0x00524E20 / 0x005253C0 + arrows 5C8D68 /
   0x00525720; input right click -> 7, else rows 5C5468 x12 / 5C55B8 x7 + square
   5C8D68 / 5C5680 x5 at the panel origin. */
static int32_t request_dialog_frame(PharaohWindowsAdvisors *a)
{
    PharaohWindowsStartupHost *const h=a->host;
    const uint8_t w=*a->current_window;
    if(!a->resources_bound) return 0;
    const PharaohPanelExtensions *const p=&a->resource_panel;
    if(h->graphics.redraw_requested!=0||a->shown==0) {
        a->shown=1;
        /* 4D71C0 case 0x4D draws only 0x00524E20, over the frozen info page. */
        if(w!=WindowSalaryFromInfo) pharaoh_advisor_frame_draw(&a->frame);
        if(w==WindowSalary||w==WindowSalaryFromInfo) pharaoh_ui_finance_rates_panel(p);
        else if(w==WindowDonate) pharaoh_ui_finance_amount_panel(p);
        else pharaoh_ui_finance_value_panel(p);
        h->graphics.redraw_requested=0;
    }
    ui_redraw_set(h,1);
    if(w==WindowSalary||w==WindowSalaryFromInfo) pharaoh_ui_finance_rates_panel(p);
    else if(w==WindowDonate) {
        pharaoh_ui_finance_amount_buttons(p);
        pharaoh_windows_city_ui_square_draw(h,a->panel_x,a->panel_y,a->donate_arrows,2);
    }
    else pharaoh_ui_finance_gift_buttons(p);
    ui_redraw_set(h,0);
    if(h->game_input->mouse.right_button_released!=0) { /* E38DF8 */
        /* Input rows 0x2C and 0x4D: back to the advisors or the info page. */
        *a->current_window=w==WindowSalaryFromInfo?WindowBuildingInfo:WindowAdvisors;
        h->graphics.redraw_requested=1;
        return 1;
    }
    if(w==WindowSalary||w==WindowSalaryFromInfo) (void)labor_generic(a,a->salary_buttons,12);
    else if(w==WindowGift) (void)labor_generic(a,a->gift_buttons,5);
    else if(labor_generic(a,a->donate_buttons,7)==0) {
        pharaoh_windows_city_ui_square_focus(h,a->panel_x,a->panel_y,a->donate_arrows,2,10);
        pharaoh_windows_city_ui_square_input(h,a->panel_x,a->panel_y,a->donate_arrows,2,
            donate_step_action,a);
    }
    return 1;
}
/* 4D71C0 case 0x4C: 0x00520F40 then 0x00537940; foreground (E38DC9=1)
   0x00537A50; input right click -> 7, else the rows 5C5710 x3 at the panel origin,
   then the arrows 5C5768 at panel +(304,233): tip, input and draw. */
static int32_t burial_dialog_frame(PharaohWindowsAdvisors *a)
{
    PharaohWindowsStartupHost *const h=a->host;
    const int32_t *const square_focus=pharaoh_windows_city_ui_square_focus_id(h);
    if(!a->monuments_bound||a->burial_required==NULL||a->burial_delivered==NULL||square_focus==NULL)
        return 0;
    const uint8_t *const p=labor_player(a);
    const int32_t *const groups=(const int32_t *)(const void *)&h->sprite_tags[0].image_index;
    const MonumentsOverseerBurialGoodsBackgroundContext back={.window=&a->globals,
        .resource=&((const PharaohScenarioPlayerRuntime *)(const void *)p)->burial_goods_resource,
        .resource_image_base=groups+(0x00f571fcu-0x00f55bb4u)/4u,.draw=&a->draw};
    if(h->graphics.redraw_requested!=0||a->shown==0) {
        a->shown=1;
        pharaoh_advisor_frame_draw(&a->frame);
        MonumentsOverseerBurialGoodsDrawBackground(&back);
        h->graphics.redraw_requested=0;
    }
    ui_redraw_set(h,1);
    const MonumentsOverseerBurialGoodsForegroundContext fore={.window=&a->globals,
        .resource=back.resource,
        .amount=&((const PharaohScenarioPlayerRuntime *)(const void *)p)->burial_goods_amount,
        .secondary_focus=square_focus,.suffix="",.draw=&a->draw}; /* 7027D4 */
    MonumentsOverseerBurialGoodsDrawForeground(&fore);
    ui_redraw_set(h,0);
    if(h->game_input->mouse.right_button_released!=0) { /* E38DF8 */
        *a->current_window=WindowAdvisors;h->graphics.redraw_requested=1;
        return 1;
    }
    if(labor_generic(a,a->burial_buttons,3)!=0) return 1;
    const int32_t x=a->panel_x+304,y=a->panel_y+233;
    pharaoh_windows_city_ui_square_focus(h,x,y,a->burial_arrows,2,10);
    (void)pharaoh_windows_city_ui_square_input(h,x,y,a->burial_arrows,2,burial_arrow_action,a);
    pharaoh_windows_city_ui_square_draw(h,x,y,a->burial_arrows,2);
    return 1;
}
/* 4D71C0 case 0x2B: 0x00520F40 then 0x00529320; foreground (E38DC9=1)
   0x00529530 + image buttons 5C7BC8 at the panel origin; input right click -> 7, else
   image tip 0x00425BC0 (tips from 10), the image buttons, then the rows 5C51A8 x8. */
static int32_t festival_dialog_frame(PharaohWindowsAdvisors *a,int32_t mouse_x,int32_t mouse_y)
{
    PharaohWindowsStartupHost *const h=a->host;
    const int16_t *const gods=pharaoh_mission_scene_gods_enabled(a->scene);
    if(!a->religion_bound||gods==NULL) return 0;
    if(h->graphics.redraw_requested!=0||a->shown==0) {
        a->shown=1;
        pharaoh_advisor_frame_draw(&a->frame);
        pharaoh_advisor_festival_dialog_live(&a->festival,gods,labor_player(a));
        h->graphics.redraw_requested=0;
    }
    ui_redraw_set(h,1);
    pharaoh_advisor_festival_costs_live(&a->festival);
    a->draw.image_buttons(a->draw.user_data,a->panel_x,a->panel_y,a->festival_buttons,4);
    ui_redraw_set(h,0);
    const PharaohMouseUpdateState *const mouse=&h->game_input->mouse;
    if(mouse->right_button_released!=0) { /* E38DF8 */
        *a->current_window=WindowAdvisors;h->graphics.redraw_requested=1;
        return 1;
    }
    pharaoh_windows_city_ui_image_tooltip(h,a->panel_x,a->panel_y,a->festival_buttons,4,10);
    a->input.cursor_x=mouse_x;a->input.cursor_y=mouse_y;
    a->input.left_pressed=mouse->left_button_pressed;
    a->input.right_pressed=mouse->right_button_pressed;
    a->input.left_down=mouse->left_button_down;
    a->input.user_data=a;a->input.dispatch=dispatch;
    if(pharaoh_image_buttons_handle_mouse(a->panel_x,a->panel_y,a->festival_buttons,4,4,
        &a->input)!=0) return 1;
    (void)labor_generic(a,a->festival_rows,8);
    return 1;
}
/* 4D71C0 case 0x28: 0x00520F40, 0x00559E10, 0x0055A0E0 (the page-6 background through
   0x00520EA0) and 0x0055AD30; foreground (E38DC9=1) 0x0055AD30, image buttons 6035E0 and
   the arrows of the trade mode; input clears 7056C8/C4/C0, right click -> 7, image
   buttons (tips from 10 through 0x00425BC0), arrows, then the four rows. */
static int32_t resource_settings_frame(PharaohWindowsAdvisors *a,int32_t mouse_x,int32_t mouse_y)
{
    PharaohWindowsStartupHost *const h=a->host;
    if(!a->settings_bound) return 0;
    a->resource_settings.g=a->globals;
    if(h->graphics.redraw_requested!=0||a->shown==0) {
        a->shown=1;
        pharaoh_advisor_window_draw(&a->frame);
        pharaoh_resource_list_draw_live(&a->resource_list); /* 0x0055A0E0 */
        pharaoh_resource_settings_draw_live(&a->resource_settings);
        h->graphics.redraw_requested=0;
    }
    ui_redraw_set(h,1);
    pharaoh_resource_settings_draw_live(&a->resource_settings);
    a->draw.image_buttons(a->draw.user_data,a->panel_x,a->panel_y,a->trade_images,2);
    const int16_t mode=advisor_player(a)->trade_status[a->settings_resource];
    if(mode==2) pharaoh_windows_city_ui_square_draw(h,a->panel_x,a->panel_y,a->trade_arrows[1],2);
    if(mode==1) pharaoh_windows_city_ui_square_draw(h,a->panel_x,a->panel_y,a->trade_arrows[0],2);
    ui_redraw_set(h,0);
    a->focus=0;a->trade_focus=0;a->stockpile_focus=0;
    const PharaohMouseUpdateState *const mouse=&h->game_input->mouse;
    if(mouse->right_button_released!=0) {
        *a->current_window=WindowAdvisors;h->graphics.redraw_requested=1;
        return 1;
    }
    pharaoh_windows_city_ui_image_tooltip(h,a->panel_x,a->panel_y,a->trade_images,2,10);
    a->input.cursor_x=mouse_x;a->input.cursor_y=mouse_y;
    a->input.left_pressed=mouse->left_button_pressed;
    a->input.right_pressed=mouse->right_button_pressed;
    a->input.left_down=mouse->left_button_down;
    a->input.user_data=a;a->input.dispatch=dispatch;
    if(pharaoh_image_buttons_handle_mouse(a->panel_x,a->panel_y,a->trade_images,2,0x3634,
        &a->input)!=0) return 1;
    if(mode==1||mode==2) {
        PharaohSquareButtonRecord *const t=a->trade_arrows[mode==1?0:1];
        pharaoh_windows_city_ui_square_focus(h,a->panel_x,a->panel_y,t,2,10);
        if(pharaoh_windows_city_ui_square_input(h,a->panel_x,a->panel_y,t,2,settings_arrow_action,a))
            return 1;
    }
    if(generic_to(a,&a->focus,&a->trade_rows[0],1)) return 1;
    if(generic_to(a,&a->trade_focus,&a->trade_rows[1],1)) return 1;
    if(a->trade_focus==0) {
        if(generic_to(a,&a->trade_focus,&a->trade_rows[2],1)) return 1;
        if(a->trade_focus!=0) ++a->trade_focus;
    }
    (void)generic_to(a,&a->stockpile_focus,&a->trade_rows[3],1);
    return 1;
}

/* ---- Window 5, the message dialog (0x004C5E60 over the city) ---------- */
enum { DIALOG_MISSING_FORMAT=1,
       DIALOG_MISSING_REQUEST_BUTTONS=4, DIALOG_MISSING_FINISH=8,
       DIALOG_MISSING_VIDEO=16, DIALOG_MISSING_CITY=32 };
static void dialog_report(PharaohWindowsAdvisors *a,uint32_t bit,const char *line)
{
    if((a->dialog_reported&bit)!=0) return;
    a->dialog_reported|=bit;
    pharaoh_windows_diagnostic_log(line);
}
/* 0x00448330 over the phrase table 0x00784F20 (EVENTMSG.TXT) and the token
   rows 0x005D2EC8: the dialog draw 0x004C5E60 formats the body, title and
   subtitle of every message posted with phrases (0x00D3B184 set). */
static void dialog_format(void *data,int32_t id,char *out,int32_t size)
{
    PharaohWindowsAdvisors *const a=data;
    PharaohWindowsEventText *const text=pharaoh_windows_event_text_bind(a->host,
        pharaoh_mission_scene_storage(a->scene),pharaoh_mission_scene_messages(a->scene));
    if(text==NULL)
        dialog_report(data,DIALOG_MISSING_FORMAT,
            "LostTomb: request phrase table 0x00784F20 (EVENTMSG.TXT) unavailable\n");
    pharaoh_windows_event_text_format(text,id,out,size);
}
static void dialog_city(void *data)
{
    PharaohWindowsAdvisors *a=data;
    const PharaohSidebarBackgroundState *state;
    const PharaohSidebarBackgroundOperations *ops;
    if(!pharaoh_windows_city_ui_sidebar(a->host,&state,&ops)) return;
    /* 0x004DDDC0 repaints the city behind the panel; the city UI leaves it
       unbound, so whatever was on screen (a closed dropdown) stays there. */
    if(ops->draw_city==NULL) {
        dialog_report(a,DIALOG_MISSING_CITY,
            "LostTomb: message dialog city repaint 0x004DDDC0 unbound\n");
        return;
    }
    ops->draw_city(ops->user_data);
}
static void dialog_sidebar(void *data)
{
    PharaohWindowsAdvisors *a=data;
    const PharaohSidebarBackgroundState *state;
    const PharaohSidebarBackgroundOperations *ops;
    if(!pharaoh_windows_city_ui_sidebar(a->host,&state,&ops)) return;
    pharaoh_sidebar_draw_background(state,ops);
}
static void dialog_panel(void *data,int32_t x,int32_t y,int32_t w,int32_t h)
{PharaohWindowsAdvisors *a=data;a->draw.panel(a->draw.user_data,x,y,w,h);}
static void dialog_centered(void *data,const uint8_t *text,int32_t x,int32_t y,
    int32_t width,int32_t font,uint16_t color)
{pharaoh_windows_city_ui_draw_centered_string(((PharaohWindowsAdvisors *)data)->host,
    text,x,y,width,font,color);}
static void dialog_raw(void *data,const uint8_t *text,int32_t x,int32_t y,
    int32_t font,uint16_t color)
{PharaohWindowsAdvisors *a=data;a->draw.string(a->draw.user_data,text,x,y,font,color);}
static void dialog_image(void *data,int32_t image,int32_t x,int32_t y)
{PharaohWindowsAdvisors *a=data;a->draw.sprite(a->draw.user_data,image,x,y);}
static void hold_festival_grey(void *data,int32_t x,int32_t y,int32_t w,int32_t h,
    uint32_t shift) /* 0x004CF090 */
{PharaohWindowsAdvisors *a=data;a->draw.grey_rect(a->draw.user_data,x,y,w,h,(int32_t)shift);}
/* 4D71C0 case 0x52: 0x00516080 alone; foreground (E38DC9=1) 0x00516210 and the
   image buttons 5C7C58 at 30,30; input 0x004DC993: right click -> 9, else the
   image tip 0x00425BC0 (tips from 10), the image buttons at 30,30, then the
   rows 5C5288 x8 at 30,30 (focus 7056C8). */
static int32_t hold_festival_frame(PharaohWindowsAdvisors *a,int32_t mouse_x,int32_t mouse_y)
{
    PharaohWindowsStartupHost *const h=a->host;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    const int16_t *const gods=pharaoh_mission_scene_gods_enabled(a->scene);
    if(!a->religion_bound||gods==NULL||a->provisions.resource_images==NULL) return 0;
    const PharaohFestivalWindowState s={.players=(PharaohFestivalPlayer *)(void *)saved->view.players,
        .current_player=(const uint32_t *)(const void *)saved->view.current_player,.gods_enabled=gods,
        .god_image_base=a->festival.festival_image,
        .coin_image_base=a->provisions.resource_images,
        .origin_x=a->globals.origin_x,.origin_y=a->globals.origin_y,.focus=&a->focus,
        .font_title=a->globals.fonts+PHARAOH_FONT_TITLE,.font_normal=a->globals.fonts,
        .text_width=a->globals.text_width};
    const PharaohFestivalWindowOperations o={a,dialog_panel,dialog_image,hold_festival_grey,
        political_border,political_centered,political_text,settings_amount};
    if(h->graphics.redraw_requested!=0||a->shown==0) {
        a->shown=1;
        pharaoh_festival_window_draw_background(&s,&o);
        h->graphics.redraw_requested=0;
    }
    ui_redraw_set(h,1);
    pharaoh_festival_window_draw_foreground(&s,&o);
    a->draw.image_buttons(a->draw.user_data,30,30,a->hold_festival_buttons,4);
    ui_redraw_set(h,0);
    const PharaohMouseUpdateState *const mouse=&h->game_input->mouse;
    if(mouse->right_button_released!=0) { /* E38DF8 */
        *a->current_window=WindowBuildingInfo;h->graphics.redraw_requested=1;
        return 1;
    }
    pharaoh_windows_city_ui_image_tooltip(h,30,30,a->hold_festival_buttons,4,10);
    a->input.cursor_x=mouse_x;a->input.cursor_y=mouse_y;
    a->input.left_pressed=mouse->left_button_pressed;
    a->input.right_pressed=mouse->right_button_pressed;
    a->input.left_down=mouse->left_button_down;
    a->input.user_data=a;a->input.dispatch=dispatch;
    if(pharaoh_image_buttons_handle_mouse(30,30,a->hold_festival_buttons,4,4,&a->input)!=0)
        return 1;
    (void)labor_generic_at(a,30,30,a->hold_festival_rows,8);
    return 1;
}
static void dialog_pattern(void *data,int32_t x,int32_t y,int32_t w,int32_t h)
{pharaoh_windows_city_ui_draw_panel_pattern(((PharaohWindowsAdvisors *)data)->host,x,y,w,h);}
static void dialog_wrapped(void *data,const uint8_t *text,int32_t x,int32_t y,
    int32_t width,int32_t font,uint16_t color)
{pharaoh_windows_city_ui_draw_wrapped_string(((PharaohWindowsAdvisors *)data)->host,
    text,x,y,width,font,color);}
static void dialog_rich(void *data,const uint8_t *text,int32_t x,int32_t y,
    int32_t width,int32_t calculate,int32_t flags)
{
    PharaohWindowsAdvisors *a=data;
    struct PharaohRichTextState *const rich=pharaoh_windows_city_ui_rich_text(a->host);
    const int32_t clip[4]={*a->dialog.clip_left,*a->dialog.clip_top,
        *a->dialog.clip_right,*a->dialog.clip_bottom};
    if(rich==NULL) return;
    /* 0x004C8070 centres @G images on D3B14C, the body width 0x004C5E60 set. */
    rich->text_width_blocks=a->dialog_body_width;
    a->dialog_line_count=pharaoh_windows_startup_host_draw_rich_text(a->host,rich,text,
        /* 0x004C8590 draws a link with D3B164 (font_a) and other text with
           D3B168 (font_b). */
        x,y,width,calculate,flags,a->dialog_font_b,a->dialog_font_a,
        /* The scrolled-to line is 0x00D3B130, the position the thumb 0x004C72B0
           reads; 0x00D3B134 is its maximum, not the offset the text draws at. */
        a->dialog_scroll_position,a->dialog_visible_lines,clip);
}
static void dialog_inner(void *data,int32_t x,int32_t y,int32_t w,int32_t h)
{PharaohWindowsAdvisors *a=data;a->draw.inner_panel(a->draw.user_data,x,y,w,h,0,0);}
static void dialog_fill(void *data,int32_t x,int32_t y,int32_t w,int32_t h,uint16_t color)
{PharaohWindowsAdvisors *a=data;a->draw.fill_rect(a->draw.user_data,x,y,w,h,color);}
static void dialog_reset_links(void *data)
{
    struct PharaohRichTextState *const rich=
        pharaoh_windows_city_ui_rich_text(((PharaohWindowsAdvisors *)data)->host);
    if(rich!=NULL) pharaoh_rich_text_reset_links(rich);
}
static void dialog_text(void *data,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t font,uint16_t color)
{PharaohWindowsAdvisors *a=data;a->draw.text(a->draw.user_data,group,entry,x,y,font,color,0,0);}
static void dialog_year(void *data,int32_t mode,int32_t year,int32_t x,int32_t y,
    int32_t font,uint16_t color)
{pharaoh_windows_city_ui_draw_year(((PharaohWindowsAdvisors *)data)->host,mode,year,x,y,font,color);}
static void dialog_amount(void *data,int32_t group,int32_t entry,int32_t value,
    int32_t x,int32_t y,int32_t font,uint16_t color)
{pharaoh_windows_city_ui_draw_amount(((PharaohWindowsAdvisors *)data)->host,group,entry,
    value,x,y,font,color);}
static void dialog_number(void *data,int32_t value,char prefix,const char *suffix,
    int32_t x,int32_t y,int32_t font,uint16_t color)
{PharaohWindowsAdvisors *a=data;a->draw.number(a->draw.user_data,value,prefix,suffix,x,y,
    font,color,0,0);}
static void request_border(void *data,int32_t style,int32_t x,int32_t y,int32_t w,
    int32_t h,int32_t selected) /* 0x00536C30 */
{PharaohWindowsAdvisors *const a=data;a->draw.border(a->draw.user_data,style,x,y,w,h,selected,0,0);}
static void victory_centered(void *d,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font,int32_t color);
/* 0x004C5CE0 at the shown layout's position 0x00E209BE. */
static void dialog_request_buttons(void *data)
{
    PharaohWindowsAdvisors *const a=data;
    PharaohWindowsStartupHost *const h=a->host;
    PharaohWindowsCityMessages *const m=pharaoh_windows_simulation_city_messages(a->simulation);
    if(m==NULL) return;
    PharaohLabelRenderer labels={0};
    labels.origin_x=h->graphics.ui_origin_x;labels.origin_y=h->graphics.ui_origin_y;
    const PharaohMenuRenderer renderer={&labels,a,victory_centered,request_border};
    const PharaohLiveActionButtons buttons={
        .enabled_mask=(const uint8_t *)(const void *)&m->phrase_count,
        .selected_position=&m->dialog_message,
        .positions=(const PharaohLiveActionPosition *)(const void *)
            (h->text_catalog.media_index+0x1e),
        .font=&a->globals.fonts[0],.focus=a->globals.focus, /* F56F8C, 7056C8 */
        .rect1=&a->dialog_request[0].bounds,.rect2=&a->dialog_request[1].bounds,
        .rect3=&a->dialog_request[2].bounds,.renderer=&renderer};
    pharaoh_ui_action_buttons_draw(&buttons);
}
/* 0x004C72B0 closes every dialog draw with the scroll thumb. It needs the live
   image draw of the frame, which only exists inside a mission frame. */
static void dialog_finish(void *data)
{
    PharaohWindowsAdvisors *const a=data;
    a->dialog_thumb.drawing=a->host->game_image_draw;
    if(a->dialog_thumb.drawing==NULL||a->dialog_thumb.base==NULL) {
        dialog_report(a,DIALOG_MISSING_FINISH,
            "LostTomb: message dialog scroll thumb 0x004C72B0 has no frame to draw on\n");
        return;
    }
    pharaoh_ui_draw_slider_thumb(&a->dialog_thumb);
}

/* ---- Window 5 controls: draw 0x004C7340, input 0x004C7770 ------------ */
enum { CONTROLS_MISSING_SPECIAL=2,
       CONTROLS_MISSING_CATEGORY_ZERO=4, CONTROLS_MISSING_EXTRA=8 };
static void controls_report(PharaohWindowsAdvisors *a,uint32_t bit,const char *line)
{
    if((a->dialog_controls_reported&bit)!=0) return;
    a->dialog_controls_reported|=bit;
    pharaoh_windows_diagnostic_log(line);
}
/* The pinned tables 0x005C7DA8..0x005C8050, 40 bytes each. Every right
   callback is 0x0051F780, the proven empty native RET. */
static void controls_button(PharaohImageButtonRecord *b,int16_t width,int16_t height,
    int16_t trigger,int16_t group,int16_t offset,uint32_t action,uint32_t parameter)
{
    memset(b,0,sizeof(*b));b->width=width;b->height=height;b->trigger=trigger;
    b->image_group=group;b->image_offset=offset;b->enabled=1;
    const uint32_t right=UINT32_C(0x0051f780);
    memcpy((uint8_t *)b+16,&action,4);memcpy((uint8_t *)b+20,&right,4);
    memcpy((uint8_t *)b+28,&parameter,4);
}
static void controls_tables(PharaohWindowsAdvisors *a)
{
    controls_button(a->dialog_back,31,20,4,359,8,UINT32_C(0x004c7ee0),0);     /* 5C7DA8 */
    controls_button(a->dialog_dismiss,24,24,4,403,4,UINT32_C(0x004c7f30),0);  /* 5C7DD0 */
    controls_button(a->dialog_up,39,26,6,365,8,UINT32_C(0x004c7e90),0);       /* 5C7DF8 */
    controls_button(a->dialog_down,39,26,6,365,12,UINT32_C(0x004c7e90),1);    /* 5C7E20 */
    controls_button(a->dialog_category[0],18,27,4,403,0,UINT32_C(0x004e2360),1);/* 5C7E48 */
    controls_button(a->dialog_extra,27,27,4,462,0,UINT32_C(0x004e2380),1);    /* 5C7E70 */
    controls_button(a->dialog_category[1],27,27,4,375,0,UINT32_C(0x0040a0e0),1);/* 5C7EC0 */
    controls_button(a->dialog_category[5],27,27,4,375,3,UINT32_C(0x0040a0e0),2);/* 5C7EE8 */
    controls_button(a->dialog_category[4],27,27,4,375,6,UINT32_C(0x0040a0e0),4);/* 5C7F38 */
    controls_button(a->dialog_category[2],27,27,4,375,12,UINT32_C(0x0040a0e0),6);/* 5C7F88 */
    controls_button(a->dialog_category[3],27,27,4,375,15,UINT32_C(0x0040a0e0),7);/* 5C7FB0 */
    controls_button(a->dialog_category[6],27,27,4,375,18,UINT32_C(0x0040a0e0),8);/* 5C7FD8 */
    controls_button(a->dialog_category[7],27,27,4,375,27,UINT32_C(0x0040a0e0),11);/* 5C8050 */
}
/* Native 0x00425990 reads the trigger of the storage after the counted record.
   For these one-record tables that is the next table's own trigger. */
static int16_t controls_trailing(const PharaohWindowsAdvisors *a,
    const PharaohImageButtonRecord *b)
{return (b==a->dialog_dismiss||b==a->dialog_up)?(int16_t)6:(int16_t)4;}
static int32_t controls_problem_tile(void *data,int32_t group) /* 0x004B80B0 */
{
    PharaohWindowsAdvisors *const a=data;
    const struct PharaohCityPendingMessageContext *const pending=
        pharaoh_windows_city_ui_pending_messages(a->host);
    return pending!=NULL?(int32_t)pharaoh_city_problem_group_tile(pending,group):0;
}
static void controls_dispatch(void *data,uint32_t action)
{
    PharaohWindowsAdvisors *const a=data;
    if(action==UINT32_C(0x0051f780)) return;
    if(action==UINT32_C(0x004c7f30)) { /* dismiss */
        pharaoh_message_dialog_close_live(&a->dialog_close);
        a->host->current_window_id=*a->current_window;
        a->dialog_bound=0;
        return;
    }
    if(action==UINT32_C(0x004c7e90)) { /* scroll one line, parameter 0 up 1 down */
        const uint32_t parameter=a->dialog_input.primary_parameter;
        if(parameter==0) {if(a->dialog_scroll_position>0) --a->dialog_scroll_position;}
        else if(a->dialog_scroll_position<a->dialog_scroll) ++a->dialog_scroll_position;
        struct PharaohRichTextState *const rich=
            pharaoh_windows_city_ui_rich_text(a->host);
        if(rich!=NULL) pharaoh_rich_text_reset_links(rich);
        a->dialog_thumb_override=0; /* D3B12C, as native 0x004C7E90 */
        a->host->graphics.redraw_requested=2;
        return;
    }
    if(action==UINT32_C(0x0040a0e0)) { /* a category button opens its advisor */
        a->host->button_parameter=(int32_t)a->dialog_input.primary_parameter;
        pharaoh_windows_advisors_open(a);
        return;
    }
    if(action==UINT32_C(0x004c7ee0)) { /* back: pop the page history */
        const int32_t count=a->dialog_history_count;
        if(count<=0) return;
        const int32_t top=count-1;
        *a->dialog_controls.page=a->dialog_history_page[top];
        a->dialog_history_count=top;
        a->dialog_scroll_position=a->dialog_history_scroll[top];
        struct PharaohRichTextState *const rich=
            pharaoh_windows_city_ui_rich_text(a->host);
        if(rich!=NULL) pharaoh_rich_text_reset_links(rich);
        a->dialog_line_count=0;     /* D3B138 */
        a->dialog_thumb_override=0; /* D3B12C */
        *a->globals.redraw_request=1;
        return;
    }
    if(action==UINT32_C(0x004e2360)) { /* "?": close, then the help page 10 */
        PharaohWindowsCityMessages *const m=pharaoh_windows_simulation_city_messages(a->simulation);
        if(m==NULL) {
            controls_report(a,CONTROLS_MISSING_CATEGORY_ZERO,
                "LostTomb: message dialog help 0x004E2360 has no message channel\n");
            return;
        }
        pharaoh_message_dialog_close_live(&a->dialog_close);
        a->host->current_window_id=*a->current_window;
        a->dialog_bound=0;
        pharaoh_city_message_dialog_show(&m->queue,10,0);
        *a->current_window=(uint8_t)a->host->current_window_id;
        return;
    }
    if(action==UINT32_C(0x004e2380)) { /* go to the message's place */
        PharaohWindowsCityMessages *const m=pharaoh_windows_simulation_city_messages(a->simulation);
        if(m==NULL||m->queue.messages==NULL||m->queue.shown_index==NULL) {
            controls_report(a,CONTROLS_MISSING_EXTRA,
                "LostTomb: message dialog go-to 0x004E2380 has no message channel\n");
            return;
        }
        uint8_t redraw=0;
        const PharaohDialogButtonActions go={
            .page=a->dialog_controls.page,
            .pages=(const uint8_t *)(const void *)a->dialog.layouts,
            .messages=(const uint8_t *)(const void *)m->queue.messages,
            .current_message=*m->queue.shown_index,
            .current_window=a->current_window,.redraw=&redraw,.user_data=a,
            .problem_tile=controls_problem_tile,.focus_tile=military_focus_tile};
        pharaoh_message_dialog_go_to(&go);
        a->host->current_window_id=*a->current_window;
        a->dialog_bound=0;
        if(redraw) *a->globals.redraw_request=1;
        return;
    }
    controls_report(a,CONTROLS_MISSING_EXTRA,
        "LostTomb: message dialog control action unbound\n");
}
static int32_t controls_image_mouse(void *data,int32_t x,int32_t y,
    PharaohImageButtonRecord *b,int32_t count)
{
    PharaohWindowsAdvisors *const a=data;
    return pharaoh_image_buttons_handle_mouse(x,y,b,count,controls_trailing(a,b),
        &a->dialog_input);
}
static void controls_tooltip(void *data,int32_t x,int32_t y,
    const PharaohImageButtonRecord *b,int32_t count,int32_t first_id)
{
    PharaohWindowsAdvisors *const a=data;
    pharaoh_image_buttons_set_tooltip(x,y,b,count,first_id,a->dialog_input.cursor_x,
        a->dialog_input.cursor_y,&a->dialog_hit);
}
/* The category 8 arm: 0x00426450 and 0x004261D0 over the 0x005E02C0 table. */
static int32_t controls_special_focus(void *data,int32_t x,int32_t y,int32_t count)
{
    PharaohWindowsAdvisors *const a=data;
    return pharaoh_windows_city_ui_generic_focus(a->host,x,y,a->dialog_request,count,
        *a->current_window);
}
static int32_t controls_special_mouse(void *data,int32_t x,int32_t y,int32_t count)
{
    PharaohWindowsAdvisors *const a=data;
    const PharaohMouseUpdateState *const m=&a->host->game_input->mouse;
    PharaohGenericButtonInputState *const g=&a->generic_input;
    g->origin_x=x;g->origin_y=y;
    g->cursor_x=m->logical_x;g->cursor_y=m->logical_y;
    g->left_down=m->left_button_down;g->left_pressed=m->left_button_pressed;
    g->left_released=m->left_button_released;g->right_down=m->right_button_down;
    g->right_pressed=m->right_button_pressed;g->right_released=m->right_button_released;
    g->action_context=a;
    return pharaoh_generic_buttons_handle_mouse(g,a->dialog_request,count);
}
static void controls_special_draw(void *data) {dialog_request_buttons(data);}
/* 0x004C7DB0 over the live rich text, the same snapshot the briefing uses. */
static int32_t controls_scrollbar(void *data)
{
    PharaohWindowsAdvisors *const a=data;
    struct PharaohRichTextState *const rich=pharaoh_windows_city_ui_rich_text(a->host);
    if(rich==NULL) return 0;
    PharaohRichTextScrollbarState scroll={a->dialog_input.cursor_x,
        a->dialog_input.cursor_y,a->dialog_input.left_down,
        a->dialog_body_x,a->dialog_body_y,a->dialog_body_width,a->dialog_body_height,
        a->dialog_scroll,a->dialog_scroll_position,a->dialog_thumb_offset,
        (uint8_t)a->dialog_thumb_override,0};
    if(pharaoh_rich_text_handle_scrollbar(&scroll,rich)==0) return 0;
    a->dialog_scroll_position=scroll.scroll_position;
    a->dialog_thumb_override=scroll.dragging;
    a->dialog_thumb_offset=scroll.drag_position;
    a->host->graphics.redraw_requested=scroll.redraw_requested;
    return 1;
}
/* 0x004C7F70 over the live links: the rich text holds them in the native order
   (left, right, top, bottom, id), so the rows are a field rename. */
static int32_t controls_link_hit(void *data)
{
    PharaohWindowsAdvisors *const a=data;
    struct PharaohRichTextState *const rich=pharaoh_windows_city_ui_rich_text(a->host);
    if(rich==NULL) return -1;
    const PharaohRichTextLink *const links=rich->links;
    const int32_t count=rich->link_count;
    if(count<=0) return -1;
    PharaohMessageInputRow rows[PHARAOH_RICH_TEXT_LINK_LIMIT];
    const int32_t used=count<PHARAOH_RICH_TEXT_LINK_LIMIT?count:
        PHARAOH_RICH_TEXT_LINK_LIMIT;
    for(int32_t i=0;i<used;++i) {
        rows[i].top=links[i].top;rows[i].bottom=links[i].bottom;
        rows[i].left=links[i].left;rows[i].right=links[i].right;
        rows[i].value=links[i].id;
    }
    return pharaoh_message_input_hit_test(a->host->game_input->mouse.left_button_pressed,
        rows,used,a->dialog_input.cursor_x,a->dialog_input.cursor_y);
}

/* Bind the window 5 draw on the live message channel; 0 when the channel or
   the scene message records are not available yet. */
static int32_t bind_message_dialog(PharaohWindowsAdvisors *a)
{
    PharaohWindowsStartupHost *const h=a->host;
    PharaohWindowsCityMessages *const m=
        pharaoh_windows_simulation_city_messages(a->simulation);
    const PharaohCityMessageQueueContext *const queue=
        pharaoh_windows_simulation_message_queue(a->simulation);
    const PharaohCityMessageScenarioReset *const records=
        pharaoh_mission_scene_messages(a->scene);
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    /* D3B5BC is the height 0x0053E590 stores for the image it drew last; the
       dialog's image draw is that sprite draw, so its clip cell is the one
       0x004C5E60 reads to move the body below the picture. */
    int16_t *const image_height=h->game_image_draw!=NULL&&h->game_image_draw->clip!=NULL?
        &h->game_image_draw->clip->image_height:pharaoh_windows_city_ui_image_height_cell(h);
    /* The body clip D3B55C/558/554/550 is the sprite clip every image draw
       reads, so pictures scrolled past the body edge are cut like the text. */
    PharaohSpriteClipState *const sprite_clip=h->game_image_draw!=NULL?
        h->game_image_draw->clip:NULL;
    /* Sprite groups: base F55BB4, stride 8 bytes (two DWORDs). */
    const int32_t *const groups=(const int32_t *)(const void *)&h->sprite_tags[0].image_index;
#define GROUP(address) (groups+((address)-0x00f55bb4u)/4u)
    if(m==NULL||queue==NULL||records==NULL||records->messages==NULL||
        records->shown_index==NULL||saved==NULL||image_height==NULL||
        *h->text_catalog.media_text==NULL||a->globals.fonts==NULL) return 0;
    a->dialog_ops=(PharaohMessageDialogDrawOperations){.user=a,
        .format=dialog_format,.city=dialog_city,.sidebar=dialog_sidebar,
        .panel=dialog_panel,.centered=dialog_centered,.raw=dialog_raw,
        .image=dialog_image,.pattern=dialog_pattern,.wrapped=dialog_wrapped,
        .rich=dialog_rich,.inner=dialog_inner,.fill=dialog_fill,
        .reset_links=dialog_reset_links,.text=dialog_text,.year=dialog_year,
        .amount=dialog_amount,.player_name=request_player_name,
        .number=dialog_number,.request_buttons=dialog_request_buttons,
        .finish=dialog_finish};
    a->dialog=(PharaohMessageDialogDrawLive){
        /* Native MM index E209A0: a record's type is 0x00E209B8 and its body
           offset 0x00E20A04, so the 0x50 layouts start 0x18 bytes into it. */
        .layouts=(PharaohDialogLayoutRecord *)(void *)(h->text_catalog.media_index+0x18),
        .language_data=(const uint8_t *)*h->text_catalog.media_text,
        .messages=records->messages,.selected_message=records->shown_index, /* E951E4 */
        .layout_id=&m->dialog_message,.has_phrases=&m->has_phrases,
        .origin_x=a->globals.origin_x,.origin_y=a->globals.origin_y,
        .screen_width=a->globals.screen_width,.screen_height=a->globals.screen_height,
        .font_a=a->globals.fonts+PHARAOH_FONT_FAC,
        .font_b=a->globals.fonts+PHARAOH_FONT_HEADING,
        .font_title=a->globals.fonts+PHARAOH_FONT_TITLE,
        .font_subtitle=a->globals.fonts,
        .active_font_a=&a->dialog_font_a,.active_font_b=&a->dialog_font_b,
        /* D3B140 is the parameter 0x004C5BF0 stores (message_parameter). */
        .suppress_background=queue->dialog!=NULL&&queue->dialog->message_parameter!=NULL?
            (const int32_t *)(const void *)queue->dialog->message_parameter:&a->dialog_suppress,
        .redraw=a->globals.redraw_request,
        .x=&a->dialog_x,.y=&a->dialog_y,.padding=&a->dialog_padding,
        .body_x=&a->dialog_body_x,.body_y=&a->dialog_body_y,
        .subtitle_width=&a->dialog_subtitle_width,
        .special_image_mode=&a->dialog_special_mode,
        .special_image=GROUP(0x00f55c7cu),.special_image_alt=GROUP(0x00f5690cu),
        .image_base=GROUP(0x00f55c04u),.image_base_alt=GROUP(0x00f5731cu),
        .resource_base=GROUP(0x00f571fcu),.last_image_height=image_height,
        .text_height=h->text_input.drawing.cursor_y, /* E20774 */
        .text_width=a->globals.text_width,
        .line_count=&a->dialog_line_count,.visible_lines=&a->dialog_visible_lines,
        .body_height=&a->dialog_body_height,.body_width=&a->dialog_body_width,
        .scroll=&a->dialog_scroll,.scroll_up_visible=&a->dialog_scroll_up,
        .scroll_down_visible=&a->dialog_scroll_down,
        .show_video=(const int32_t *)(const void *)&m->show_video,
        .clip_left=sprite_clip!=NULL?&sprite_clip->clip_x_min:&a->dialog_clip_left,
        .clip_right=sprite_clip!=NULL?&sprite_clip->clip_x_max:&a->dialog_clip_right,
        .clip_top=sprite_clip!=NULL?&sprite_clip->clip_y_min:&a->dialog_clip_top,
        .clip_bottom=sprite_clip!=NULL?&sprite_clip->clip_y_max:&a->dialog_clip_bottom,
        .month=&a->dialog_month,.year=&a->dialog_year_value,
        .parameter=(const int32_t *)(const void *)&m->dialog_parameter,
        .resource=&a->dialog_resource,
        .current_player=saved->view.current_player,
        .players=(const uint8_t *)(const void *)saved->view.players,
        .alternate_names=&h->settings.classical_names,
        .cities=(const PharaohEmpireCityRecord *)(const void *)saved->view.empire_cities,
        /* 0x00785D70 count, 0x00785D74 records of the event manager. */
        .event_count=(const int32_t *)(const void *)event_manager(a),
        .events=event_manager(a)!=NULL?(const PharaohScenarioEvent *)(const void *)(event_manager(a)+4):NULL,
        .suffix_general=suffix_space,.suffix_quantity=percent_text,
        .ops=&a->dialog_ops};
    /* 0x004C72B0: maximum D3B134 and the body metrics are the dialog's own
       cells; the position and the drag override belong to the controls. */
    a->dialog_thumb=(PharaohSliderDrawBindings){.drawing=h->game_image_draw,
        .maximum=&a->dialog_scroll,.value=&a->dialog_scroll_position,
        .height_blocks=&a->dialog_body_height,.width_blocks=&a->dialog_body_width,
        .override_enabled=&a->dialog_thumb_override,.override_offset=&a->dialog_thumb_offset,
        .origin_x=&a->dialog_body_x,.origin_y=&a->dialog_body_y,
        .base=GROUP(0x00f56494u)};
#undef GROUP
    /* 0x004C7340 / 0x004C7770. The pages are the same 0x50 records the draw
       reads; D3B138 is the line count the draw writes and the link jump clears. */
    controls_tables(a);
    a->dialog_input.user_data=a;a->dialog_input.dispatch=controls_dispatch;
    a->dialog_controls=(PharaohDialogControlsLive){
        .category=&a->dialog_category_id,.special_flag=&m->phrase_count,
        .video=(const int32_t *)(const void *)&m->show_video,
        .draw_active=pharaoh_windows_city_ui_redraw_cell(h),
        .force_refresh=h->native_force_refresh,
        .close_requested=&h->game_input->mouse.right_button_released,
        .redraw=a->globals.redraw_request,.focus=a->globals.focus,
        .page=(int32_t *)(void *)&m->dialog_message,
        .history_count=&a->dialog_history_count,
        .history_page=a->dialog_history_page,.history_scroll=a->dialog_history_scroll,
        .scroll=&a->dialog_scroll_position,.drag=&a->dialog_line_count,
        .link_state=&a->dialog_thumb_override,.show_scroll=&a->dialog_scroll,
        .x=&a->dialog_x,.y=&a->dialog_y,
        .panel_x=&a->dialog_body_x,.panel_y=&a->dialog_body_y,
        .panel_w=&a->dialog_body_width,.panel_h=&a->dialog_body_height,
        .font_id=a->globals.fonts,
        .pages=(const PharaohDialogPageControls *)(const void *)a->dialog.layouts,
        .category_buttons={a->dialog_category[0],a->dialog_category[1],
            a->dialog_category[2],a->dialog_category[3],a->dialog_category[4],
            a->dialog_category[5],a->dialog_category[6],a->dialog_category[7]},
        .back=a->dialog_back,.dismiss=a->dialog_dismiss,.up=a->dialog_up,
        .down=a->dialog_down,.extra=a->dialog_extra,
        .draw=pharaoh_windows_city_ui_image_button_draw(h),
        .font=pharaoh_windows_city_ui_font(h,a->globals.fonts[0]),
        .text=&h->text_input.drawing,.selection=&h->text_selection,
        .close=&a->dialog_close,
        .rich=pharaoh_windows_city_ui_rich_text(h),.user=a,
        .image_mouse=controls_image_mouse,.tooltip=controls_tooltip,
        .special_focus=controls_special_focus,.special_mouse=controls_special_mouse,
        .special_draw=controls_special_draw,.scrollbar=controls_scrollbar,
        .link_hit=controls_link_hit};
    /* The dialog close is hosted now, so the advisor open may run from window 5. */
    a->open.close_dialog=&a->dialog_close;
    a->dialog_month=(int32_t)m->month;a->dialog_year_value=m->year;
    a->dialog_close=(PharaohMessageDialogLiveCloseContext){
        .show_video=(int32_t *)(void *)&m->show_video,
        .previous_window=(const uint8_t *)(const void *)&m->previous_window,
        .current_window=a->current_window,
        .message_category=(int32_t *)(void *)&m->category,
        .redraw=a->globals.redraw_request,.video=a->dialog_video,
        .video_stop=a->dialog_video_stop};
    return 1;
}

/* 4D71C0 case 5: 0x004C5E60 and the controls 0x004C7340 on a redraw request;
   input is 0x004C7770, which owns the close, the buttons and the scrollbar. */
static int32_t message_dialog_frame(PharaohWindowsAdvisors *a,int32_t mouse_x,
    int32_t mouse_y)
{
    PharaohWindowsStartupHost *const h=a->host;
    if(!bind_message_dialog(a)) return 0;
    const int32_t fresh=a->dialog_bound==0;
    /* The dropdown the row came from still paints over the opening frame, so
       the dialog repeats its draw on the frame after it opened. */
    if(fresh||a->dialog_bound==1||h->graphics.redraw_requested!=0) {
        a->dialog_bound=1;
        if(fresh) a->dialog_line_count=0; /* native D3B138 measure pass */
        pharaoh_message_dialog_draw_live(&a->dialog);
        h->graphics.redraw_requested=0;
    }
    /* The foreground 0x004C7340 runs every frame and sets its own draw flag,
       so a hovered or pressed button changes its image without a redraw. */
    pharaoh_message_dialog_draw_controls_live(&a->dialog_controls);
    /* The release of the click that opened the dialog still belongs to the menu
       row, and the host keeps the flag set until the next event: the window
       takes the mouse only once a frame without a pending release has run. */
    const PharaohMouseUpdateState *const mouse=&h->game_input->mouse;
    if(a->dialog_bound==1) {
        if(fresh||mouse->right_button_released!=0||mouse->left_button_released!=0)
            return 1;
        a->dialog_bound=2;
        return 1;
    }
    if(mouse->right_button_released!=0&&*a->dialog_close.show_video!=0) {
        dialog_report(a,DIALOG_MISSING_VIDEO,
            "LostTomb: message dialog video stop unbound; closing anyway\n");
        *a->dialog_close.show_video=0;
    }
    a->dialog_input.cursor_x=mouse_x;a->dialog_input.cursor_y=mouse_y;
    a->dialog_input.left_pressed=mouse->left_button_pressed;
    a->dialog_input.right_pressed=mouse->right_button_pressed;
    a->dialog_input.left_down=mouse->left_button_down;
    pharaoh_message_dialog_handle_controls_live(&a->dialog_controls); /* 004C7770 */
    if(*a->current_window!=WindowMessageDialog) {
        /* The host keeps a second copy of the native window byte; the dialog
           closes on the city frame's cell, so the copy follows it. */
        h->current_window_id=*a->current_window;
        a->dialog_bound=0;
    }
    return 1;
}

/* The popup draw owners of the city UI, with the advisor host as user data so the
   image buttons reach popup_dispatch. */
static void popup_panel(void *p,int32_t x,int32_t y,int32_t w,int32_t h)
{const PharaohWindowsAdvisors *a=p;a->popup_draw.panel(a->popup_draw.user_data,x,y,w,h);}
static void popup_centered(void *p,int32_t g,int32_t e,int32_t x,int32_t y,int32_t w,
    int32_t font,uint16_t color)
{const PharaohWindowsAdvisors *a=p;a->popup_draw.centered(a->popup_draw.user_data,g,e,x,y,w,font,color);}
static void popup_wrapped(void *p,int32_t g,int32_t e,int32_t x,int32_t y,int32_t w,
    int32_t font,uint16_t color)
{const PharaohWindowsAdvisors *a=p;a->popup_draw.wrapped(a->popup_draw.user_data,g,e,x,y,w,font,color);}
static int32_t popup_width(void *p,int32_t g,int32_t e,int32_t font)
{const PharaohWindowsAdvisors *a=p;return a->popup_draw.text_width(a->popup_draw.user_data,g,e,font);}
static void popup_buttons_draw(void *p,int32_t x,int32_t y,PharaohImageButtonRecord *b,int32_t n)
{const PharaohWindowsAdvisors *a=p;a->popup_draw.buttons_draw(a->popup_draw.user_data,x,y,b,n);}
/* Image buttons 5C8168: accept 0x00426590 and cancel 0x004265B0. */
static void popup_dispatch(void *data,uint32_t action)
{
    PharaohWindowsAdvisors *const a=data;
    if(action==POPUP_ACCEPT) PopUpValidationConfirm(&a->popup);
    else if(action==POPUP_CANCEL) PopUpValidationCancel(&a->popup);
    else return;
    *a->current_window=a->popup.current_window;
    a->host->graphics.redraw_requested=1;
}
/* 0x00425990 over the popup buttons. */
static int32_t popup_buttons_mouse(void *p,int32_t x,int32_t y,PharaohImageButtonRecord *b,int32_t n)
{
    PharaohWindowsAdvisors *const a=p;
    a->input.user_data=a;a->input.dispatch=popup_dispatch;
    return pharaoh_image_buttons_handle_mouse(x,y,b,n,POPUP_TRAILING_TRIGGER,&a->input);
}
/* 4D71C0 case 0x3F: 0x00425570 over the frozen page on a redraw, foreground
   0x00425640 and input 0x00426530. Leaving the popup redraws the return window. */
static int32_t popup_frame(PharaohWindowsAdvisors *a,int32_t mouse_x,int32_t mouse_y)
{
    PharaohWindowsStartupHost *const h=a->host;
    if(!pharaoh_windows_city_ui_bind_popup_message(h,&a->popup_draw)) return 0;
    const PharaohPopupMessageOperations o={a,popup_panel,popup_centered,popup_wrapped,
        popup_width,popup_buttons_draw,popup_buttons_mouse};
    const PharaohMouseUpdateState *const mouse=&h->game_input->mouse;
    const int32_t text_id=(int32_t)a->popup.key,button_count=(int32_t)a->popup.mode;
    const PharaohPopupMessageState s={&a->popup.popup_x,&a->popup.popup_y,&text_id,
        &button_count,&a->popup.callback,(const uint8_t *)&a->popup.previous_window,a->popup_buttons,
        a->globals.fonts+PHARAOH_FONT_TITLE,a->globals.fonts+PHARAOH_FONT_NORMAL,
        &mouse->right_button_released,&a->popup_mouse_handled,&h->graphics.redraw_requested,
        a->current_window};
    if(h->graphics.redraw_requested!=0||a->shown==0) {
        a->shown=1;
        pharaoh_popup_message_draw_background(&s,&o);
        h->graphics.redraw_requested=0;
    }
    pharaoh_popup_message_draw_foreground(&s,&o);
    a->input.cursor_x=mouse_x;a->input.cursor_y=mouse_y;
    a->input.left_pressed=mouse->left_button_pressed;
    a->input.right_pressed=mouse->right_button_pressed;
    a->input.left_down=mouse->left_button_down;
    pharaoh_popup_message_handle_input(&s,&o);
    if(*a->current_window!=WindowPopup) {
        advisor_popup_active=0;a->shown=0;h->graphics.redraw_requested=1;
        a->popup.current_window=*a->current_window;
    }
    return 1;
}

/* ---- World map (window 0x14) ----
   Opened by the commerce page button 0x00559890 through 0x00409FA0
   (WorldMap.Show). 4D71C0 case 0x14 draws the frame 0x0052D4D0 on a redraw;
   the foreground (every frame, E38DC9=1) draws the map 0x0052F8B0, the frame
   again, the city name 0x0052D940 and the image buttons 0x005C7CE8 (help at
   20,h-44), 0x005C7D10 (exit at w-44,h-44) and 0x005C7D38 (commerce overseer
   at 24,h-110). Input (4D8310 case 0x14): edge scroll 0x00442730 by
   0x004CF660, the three image buttons (tips 10/11/12 through 0x00425BC0), a
   left press inside the map insets picks the nearest object or
   marker (0x00407A10), a right press clears the selection, a selected open-
   able city offers the button 0x005C3DA0, and a right release leaves
   (0x00409520, WorldMap.Hide). */
/* 0x005D2A10..0x005D2A20: content 1200x1600, insets 16/16, bottom panel 130. */
static const int32_t world_content_width=1200,world_content_height=1600,
    world_inset_x=16,world_inset_y=16,world_inset_bottom=130;
static const char world_number_suffix[]=""; /* 0x007027D4 */
static const char world_object_suffix[]=" "; /* 0x0057C048 */

static int32_t *world_cell(PharaohWindowsAdvisors *a,uint32_t address,int32_t *fallback)
{
    int32_t *const p=pharaoh_saved_scene_native_address(pharaoh_mission_scene_storage(a->scene),
        address,4);
    return p!=NULL?p:fallback;
}
static void world_sprite(void *d,int32_t id,int32_t x,int32_t y)
{PharaohWindowsAdvisors *const a=d;a->draw.sprite(a->draw.user_data,id,x,y);}
static void world_centered(void *d,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font,uint16_t color,int32_t ox,int32_t oy)
{PharaohWindowsAdvisors *const a=d;a->draw.centered(a->draw.user_data,group,entry,x,y,width,font,color,ox,oy);}
static void world_text(void *d,int32_t group,int32_t entry,int32_t x,int32_t y,int32_t font,
    uint16_t color,int32_t ox,int32_t oy)
{PharaohWindowsAdvisors *const a=d;a->draw.text(a->draw.user_data,group,entry,x,y,font,color,ox,oy);}
static void world_number(void *d,int32_t value,char prefix,const char *suffix,int32_t x,
    int32_t y,int32_t font,uint16_t color,int32_t ox,int32_t oy)
{PharaohWindowsAdvisors *const a=d;a->draw.number(a->draw.user_data,value,prefix,suffix,x,y,font,color,ox,oy);}
static void world_border(void *d,int32_t style,int32_t x,int32_t y,int32_t w,int32_t h,
    int32_t flags,int32_t ox,int32_t oy)
{PharaohWindowsAdvisors *const a=d;a->draw.border(a->draw.user_data,style,x,y,w,h,flags,ox,oy);}
static void world_line(void *d,int32_t x1,int32_t y1,int32_t x2,int32_t y2,int32_t color)
{PharaohWindowsAdvisors *const a=d;a->draw.line(a->draw.user_data,x1,y1,x2,y2,(uint16_t)color);}
static void world_amount(void *d,int32_t group,int32_t entry,int32_t value,int32_t x,int32_t y,
    int32_t font,uint16_t color) /* 0x004CCC30 */
{PharaohWindowsAdvisors *const a=d;pharaoh_windows_city_ui_draw_amount(a->host,group,entry,value,x,y,font,color);}
static void world_inset(void *d,int32_t x,int32_t y,int32_t w,int32_t h) /* 0x004CD890 */
{PharaohWindowsAdvisors *const a=d;pharaoh_windows_city_ui_draw_inset_rect(a->host,x,y,w,h);}
static void world_multiline(void *d,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font,uint16_t color,int32_t ox,int32_t oy) /* 0x004D6160 */
{PharaohWindowsAdvisors *const a=d;pharaoh_windows_city_ui_draw_multiline(a->host,group,entry,x,y,width,font,color,ox,oy);}
static void world_dash_blink(void *d) /* 0x004CD810 */
{PharaohWindowsAdvisors *const a=d;pharaoh_windows_city_ui_dash_blink(a->host);}
static void world_dashed_rect(void *d,int32_t x,int32_t y,int32_t w,int32_t h) /* 0x004CD710 */
{PharaohWindowsAdvisors *const a=d;pharaoh_windows_city_ui_draw_dashed_rect(a->host,x,y,w,h);}
static void world_city_for_object(void *d,int32_t object) /* 0x00444920, result unused */
{PharaohWindowsAdvisors *const a=d;(void)WorldMapGetCityForObject(a->world_trade.cities,object);}
static int32_t world_text_width(void *d,int32_t group,int32_t entry,int32_t font) /* 0x004CC6C0 */
{PharaohWindowsAdvisors *const a=d;return pharaoh_windows_city_ui_entry_width(a->host,group,entry,font);}
static uint8_t world_next_frame(void *d,int32_t image,uint8_t frame) /* 0x0052F790 */
{
    PharaohWindowsAdvisors *const a=d;
    if(a->animation_due==NULL) return frame;
    return (uint8_t)pharaoh_sprite_animation_next_frame(a->host->sprite_images,
        (int32_t)a->host->loaded_libraries->next_image,a->animation_due,image,frame);
}
/* Route samples are the heap block the route rebuild allocated (32-bit pointer). */
static PharaohEventCalendarView world_calendar(PharaohWindowsAdvisors *a)
{
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    return (PharaohEventCalendarView){
        pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR,2),
        pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_CURRENT_YEAR,4),
        pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_CURRENT_MONTH,4)};
}
static PharaohScenarioEvent *world_next_invasion(void *d,PharaohScenarioEvent *previous,
    int32_t create) /* 0x0044BB90 */
{
    PharaohWindowsAdvisors *const a=d;
    (void)create; /* the map walks with create 0 */
    return pharaoh_windows_simulation_next_invasion(a->simulation,previous);
}
static uint8_t world_event_running(void *d,PharaohScenarioEvent *e) /* 0x0044D700 */
{const PharaohEventCalendarView c=world_calendar(d);return pharaoh_event_is_running(e,&c);}
static int32_t world_months_remaining(void *d,PharaohScenarioEvent *e) /* 0x0044D750 */
{const PharaohEventCalendarView c=world_calendar(d);return pharaoh_event_months_remaining(e,&c);}
static PharaohScenarioEvent *world_next_request(void *d,PharaohScenarioEvent *previous) /* 0x0044BAF0 */
{return (PharaohScenarioEvent *)(void *)(uintptr_t)request_next(d,(const uint8_t *)previous);}
static uint8_t world_request_progress(void *d,PharaohScenarioEvent *e,int32_t *route,
    int32_t *percent,uint8_t *ours,int32_t *extra) /* 0x00449750 */
{
    PharaohWindowsAdvisors *const a=d;
    return pharaoh_request_troop_progress(&a->world_request_status,e,route,percent,ours,extra);
}
static void world_city_trade(void *d) /* 0x0052DB10 */
{PharaohWindowsAdvisors *const a=d;pharaoh_empire_window_draw_city_trade_live(&a->world_trade);}
static void world_route_info(void *d) /* 0x0052E610 */
{PharaohWindowsAdvisors *const a=d;pharaoh_empire_window_draw_route_info(&a->world_state,&a->world_ops);}
static void world_refresh_scroll(void *d) /* 0x00442800 */
{PharaohWindowsAdvisors *const a=d;pharaoh_empire_check_scroll_boundaries_borrowed(&a->world_scroll);}

/* Bind every owner of the window 0x14 draw and input; 0 when a saved cell is missing. */
static int32_t bind_world_map(PharaohWindowsAdvisors *a)
{
    PharaohWindowsStartupHost *const h=a->host;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    uint8_t *const manager=event_manager(a);
    uint8_t *const routes=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_EMPIRE_ROUTES,
        50u*0x144u);
    int32_t *const scroll_x=pharaoh_saved_scene_native_address(saved,0x00775910u,4);
    int32_t *const scroll_y=pharaoh_saved_scene_native_address(saved,0x0077590Cu,4);
    int32_t *const selected_object=pharaoh_saved_scene_native_address(saved,0x00784F14u,4);
    int32_t *const selected_city=world_cell(a,0x00784F18u,&a->world_selected_city);
    a->world_selected_object=selected_object;a->world_selected_city_cell=selected_city;
    const PharaohEmpireTradeAmounts *const limits=
        pharaoh_saved_scene_native_address(saved,0x0077646Cu,sizeof(PharaohEmpireTradeAmounts));
    const PharaohEmpireTradeAmounts *const traded=
        pharaoh_saved_scene_native_address(saved,0x0077592Cu,sizeof(PharaohEmpireTradeAmounts));
    const int32_t *const groups=(const int32_t *)(const void *)&h->sprite_tags[0].image_index;
#define WORLD_GROUP(address) (groups+((address)-0x00f55bb4u)/4u)
    if(manager==NULL||routes==NULL||scroll_x==NULL||scroll_y==NULL||selected_object==NULL||
        limits==NULL||traded==NULL||a->request.cities==NULL||h->sprite_images==NULL||
        h->loaded_libraries==NULL||a->image_state==NULL||a->image_clip==NULL) return 0;
    PharaohEmpireObjectRecord *const objects=(PharaohEmpireObjectRecord *)(void *)saved->view.empire_objects;
    a->world_draw=(PharaohWindowDrawOperations){.user_data=a,.sprite=world_sprite,
        .centered=world_centered,.text=world_text,.number=world_number,
        .fill_rect=dialog_fill};
    a->world_scroll=(PharaohEmpireScrollBorrowedBounds){scroll_x,scroll_y,&world_content_width,
        &world_content_height,&world_inset_x,&world_inset_y,&world_inset_bottom,
        &h->graphics.render_width,&h->graphics.render_height};
    a->world_travel=(PharaohRequestTravelContext){objects,a->request.cities,
        (PharaohEmpireRouteRecord *)(void *)routes};
    a->world_request_status=(PharaohRequestStatusContext){
        .events=(PharaohScenarioEvent *)(void *)(manager+4),
        .event_count=(const int32_t *)(const void *)manager,
        .players=(const uint8_t *)(const void *)saved->view.players,
        .current_player=(const uint32_t *)(const void *)saved->view.current_player,
        .route_kinds=&((const PharaohEmpireRouteRecord *)(const void *)routes)->kind, /* 7770F0 */
        .objects=a->world_travel.objects,.cities=a->world_travel.cities,
        .routes=a->world_travel.routes,.travel=&a->world_travel};
    a->world_map=(PharaohEmpireMapLive){.g=&a->globals,.draw=&a->world_draw,
        .animation=&a->world_animation,.route_animation=&a->world_route_animation,
        .display_width=&h->graphics.render_width,.display_height=&h->graphics.render_height,
        .inset_x=&world_inset_x,.inset_y=&world_inset_y,.inset_bottom=&world_inset_bottom,
        .content_width=&world_content_width,.content_height=&world_content_height,
        .view_width=&a->image_state->crop_width,.view_height=&a->image_state->crop_height,
        .scroll_x=scroll_x,.scroll_y=scroll_y,.draw_scroll_x=&a->image_state->crop_x,
        .draw_scroll_y=&a->image_state->crop_y,.clip_left=&a->image_clip->clip_x_min,
        .clip_top=&a->image_clip->clip_y_min,.clip_right=&a->image_clip->clip_x_max,
        .clip_bottom=&a->image_clip->clip_y_max,.background=WORLD_GROUP(0x00f56db4u),
        .pixel_mode=(const int32_t *)(const void *)&h->sprite_pixels.pixel_mode,
        .font=WORLD_GROUP(0x00f56f84u),
        .image_count=(const int32_t *)(const void *)&h->loaded_libraries->next_image,
        .banner=WORLD_GROUP(0x00f56b0cu),.dots=WORLD_GROUP(0x00f568c4u),
        .ship=WORLD_GROUP(0x00f569b4u),.land=WORLD_GROUP(0x00f569acu),
        .window=a->current_window,.editor_names=&h->settings.classical_names,
        .expanded=&a->world_editor_zero,.selected_object=&a->world_editor_zero,
        .selected_route=&a->world_editor_route,.empire_tool=&a->world_editor_zero,
        .objects=objects,.routes=(PharaohEmpireRouteRecord *)(void *)routes,
        .cities=a->request.cities,.images=h->sprite_images,.markers=a->world_markers,
        .marker_count=&a->world_marker_count,.suffix=world_object_suffix,
        .dash_blink=world_dash_blink,.dashed_rect=world_dashed_rect,
        .city_route_probe=world_city_for_object,.text_measure=world_text_width,
        .next_frame=world_next_frame,
        .next_invasion=world_next_invasion,.event_running=world_event_running,
        .months_remaining=world_months_remaining,.next_request=world_next_request,
        .request_progress=world_request_progress};
    a->world_ops=(PharaohEmpireWindowOperations){.user_data=a,.image=world_sprite,
        .centered=world_centered,.city_trade=world_city_trade,.route_info=world_route_info,
        .multiline=world_multiline};
    a->world_state=(PharaohEmpireWindowState){.origin_x=a->globals.origin_x,
        .origin_y=a->globals.origin_y,.screen_width=a->globals.screen_width,
        .screen_height=a->globals.screen_height,.border_image_base=WORLD_GROUP(0x00f5697cu),
        .font_title=WORLD_GROUP(0x00f56fb4u),.editor_active=&h->editor_flag_605a3c,
        .selected_object=selected_object,.selected_city=selected_city,
        .editor_names=&h->settings.classical_names,
        .objects=(const PharaohEmpireHitObject *)(const void *)objects,
        .cities=(const PharaohEmpireCityNameView *)(const void *)a->request.cities,
        .font_normal=WORLD_GROUP(0x00f56f8cu),.selected_route=&a->world_selected_route,
        .window_id=a->current_window,.markers=a->world_markers,.events=manager+4,
        .event_count=(const int32_t *)(const void *)manager};
    a->world_trade_ops=(PharaohEmpireCityTradeOperations){.user_data=a,.centered=world_centered,
        .text=world_text,.number=world_number,.amount=world_amount,.inset=world_inset,
        .image=world_sprite,.line=world_line,.border=world_border};
    a->world_trade=(PharaohEmpireCityTradeLive){.selected_object=selected_object,
        .selected_city=selected_city,.screen_width=a->globals.screen_width,
        .screen_height=a->globals.screen_height,.origin_x=a->globals.origin_x,
        .origin_y=a->globals.origin_y,.font_black=WORLD_GROUP(0x00f56f8cu),
        .font_small=WORLD_GROUP(0x00f56f84u),.resource_images=WORLD_GROUP(0x00f571fcu),
        .arrow_images=WORLD_GROUP(0x00f56974u),.focus_secondary=&a->world_route_focus,
        .text_width=a->globals.text_width,.objects=objects,.cities=a->request.cities,
        .limits=limits,.traded=traded,.routes=(const PharaohEmpireRouteRecord *)(const void *)routes,
        .players=(const uint8_t *)(const void *)saved->view.players,
        .current_player=(const int32_t *)(const void *)saved->view.current_player,
        .number_suffix=world_number_suffix,.draw=&a->world_trade_ops};
    a->world_hit=(PharaohEmpireHitTestView){.right_went_down=&h->game_input->mouse.right_button_pressed,
        .mouse_x=&h->game_input->mouse.logical_x,.mouse_y=&h->game_input->mouse.logical_y,
        .window_width=&h->graphics.render_width,.window_height=&h->graphics.render_height,
        .horizontal_inset=&world_inset_x,.top_inset=&world_inset_y,.bottom_inset=&world_inset_bottom,
        .scroll_x=scroll_x,.scroll_y=scroll_y,.expanded_layout=&a->world_editor_zero,
        .objects=(const PharaohEmpireHitObject *)(const void *)objects,.markers=a->world_markers,
        .marker_count=&a->world_marker_count,.distance_x=&a->world_distance_x,
        .distance_y=&a->world_distance_y,.redraw_requested=&h->graphics.redraw_requested};
#undef WORLD_GROUP
    return 1;
}

/* 0x00559890: the commerce page's world map button runs 0x00409FA0 and redraws. */
static void world_map_show(PharaohWindowsAdvisors *a)
{
    PharaohWindowsStartupHost *const h=a->host;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    const PharaohTutorialCompletionContext *const tutorial=
        pharaoh_windows_simulation_tutorial_completion(a->simulation);
    PharaohWindowsCityMessages *const messages=pharaoh_windows_simulation_city_messages(a->simulation);
    PharaohCityWarningContext *const warnings=pharaoh_windows_simulation_city_warnings(a->simulation);
    const uint32_t *const not_available=pharaoh_saved_scene_native_address(saved,0x0078D828u,4);
    /* 0x00409FA0 posts the not-available warning before it touches the
       empire map, so a mission without empire data still shows it. */
    const int32_t bound=bind_world_map(a);
    const int32_t warning_only=h->editor_flag_605a3c!=1u&&
        h->settings.is_custom_scenario==0&&not_available!=NULL&&*not_available!=0u;
    if((!bound&&!warning_only)||tutorial==NULL||messages==NULL||warnings==NULL||not_available==NULL) {
        advisor_unhosted(a,1u,"0x00559890 (world map owners unbound)");
        return;
    }
    uint32_t marker_count=(uint32_t)a->world_marker_count;
    a->route_secondary_text.catalog=h->text_selection.catalog;
    const PharaohEditorCityRouteLiveContext c={.editor_active=&h->editor_flag_605a3c,
        .custom_scenario=&h->settings.is_custom_scenario,.native_78d828=not_available,
        .display_mode=editor_route_display_mode(a),.current_window=a->current_window,
        .message_box=a->message_box,.message_box_operations=a->message_box_operations,
        .redraw=&h->graphics.redraw_requested,.native_5d2e88=&a->world_selected_route,
        .native_f53fdc=&marker_count,.city_map_kind=&a->world_editor_kind,
        .city_map_active=&a->world_editor_active,.tutorial_flags=tutorial->flags,
        .selected_mission=tutorial->mission_id,.tutorial_rules=tutorial->rules,
        .next_window=&messages->previous_window,.primary_text=&h->text_selection,
        .secondary_text=&a->route_secondary_text,.warnings=warnings,.tutorial=tutorial,
        .scroll=&a->world_scroll};
    pharaoh_editor_city_enter(&c);
    h->current_window_id=*a->current_window;
    a->world_marker_count=(int32_t)marker_count;
    h->graphics.redraw_requested=1;
    a->shown=0;
}
/* 0x00409520 = 0x0040A090: outside the editor the map returns to the city. */
static void world_map_hide(PharaohWindowsAdvisors *a)
{
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    const uint32_t *const point=pharaoh_saved_scene_native_address(saved,0x00784F10u,4);
    int16_t *const committed=pharaoh_saved_scene_native_address(saved,0x007848DCu,2);
    PharaohMapViewPoint *const points=pharaoh_saved_scene_native_address(saved,0x007843D8u,
        sizeof(PharaohMapViewPoint));
    const uint32_t zero=0;
    int16_t committed_cell=0;
    const PharaohSmallButtonMapViewBorrowedState s={.enabled=&a->host->editor_flag_605a3c,
        .selected_map_point=point!=NULL?point:&zero,.scroll_x_word=a->world_scroll.x,
        .scroll_y_word=a->world_scroll.y,.committed_map_point=committed!=NULL?committed:&committed_cell,
        .map_points=points,.current_window=a->current_window,
        .redraw_requested=&a->host->graphics.redraw_requested,
        .refresh_map_point=world_refresh_scroll,.user_data=a};
    pharaoh_small_button_commit_map_view_borrowed(&s);
}
static int32_t world_map_frame(PharaohWindowsAdvisors *a,const PharaohCameraScrollInput *scroll)
{
    PharaohWindowsStartupHost *const h=a->host;
    if(!bind_world_map(a)) {
        advisor_unhosted(a,1u<<20,"window 0x14 (world map owners unbound)");
        return 0;
    }
    if(h->graphics.redraw_requested!=0||a->shown==0) {
        a->shown=1;
        pharaoh_empire_window_draw_frame(&a->world_state,&a->world_ops);
        h->graphics.redraw_requested=0;
    }
    uint8_t *const ui_redraw=pharaoh_windows_city_ui_redraw_cell(h);
    if(ui_redraw!=NULL) *ui_redraw=1; /* E38DC9 */
    pharaoh_empire_map_draw_live(&a->world_map);
    pharaoh_empire_window_draw_frame(&a->world_state,&a->world_ops);
    pharaoh_empire_window_draw_city_name(&a->world_state,&a->world_ops);
    const int32_t w=*a->globals.screen_width,hh=*a->globals.screen_height;
    const int32_t bx[3]={20,w-44,24},by[3]={hh-44,hh-44,hh-110};
    for(int32_t i=0;i<3;++i)
        a->draw.image_buttons(a->draw.user_data,bx[i],by[i],&a->world_buttons[i],1);
    /* Input. */
    const PharaohMouseUpdateState *const mouse=&h->game_input->mouse;
    if(scroll!=NULL) {
        pharaoh_empire_scroll_map(&a->world_scroll,
            pharaoh_camera_scroll_direction(scroll));
    }
    a->input.cursor_x=mouse->logical_x;a->input.cursor_y=mouse->logical_y;
    a->input.left_pressed=mouse->left_button_pressed;
    a->input.right_pressed=mouse->right_button_pressed;
    a->input.left_down=mouse->left_button_down;
    a->input.user_data=a;a->input.dispatch=dispatch;
    for(int32_t i=0;i<3;++i) {
        /* 4D9A3F: tips 10/11/12 (5C7CE8/5C7D10/5C7D38), each before its button. */
        pharaoh_windows_city_ui_image_tooltip(h,bx[i],by[i],&a->world_buttons[i],1,10+i);
        if(pharaoh_image_buttons_handle_mouse(bx[i],by[i],&a->world_buttons[i],1,4,&a->input)!=0)
            return 1;
    }
    if(mouse->left_button_pressed!=0&&mouse->logical_x>=world_inset_x&&
        mouse->logical_x<h->graphics.render_width-2*world_inset_x&&mouse->logical_y>=world_inset_y&&
        mouse->logical_y<h->graphics.render_height-world_inset_bottom-world_inset_y) {
        pharaoh_empire_find_nearest_target(&a->world_hit,a->world_selected_object,
            &a->world_selected_route);
        h->graphics.redraw_requested=1;
    }
    if(mouse->right_button_pressed!=0) {
        *a->world_selected_object=0;a->world_selected_route=-1;
        h->graphics.redraw_requested=1;
    } else {
        const int32_t selected=*a->world_selected_object;
        if(selected!=0&&a->world_trade.objects[selected-1].kind==EmpireObjectCity) {
            const int32_t city=WorldMapGetCityForObject(a->world_trade.cities,selected-1);
            *a->world_selected_city_cell=city;
            const PharaohEmpireCityRecord *const r=&a->world_trade.cities[city];
            if((r->kind==EmpireCityPharaohTrade||r->kind==EmpireCityEgyptianTrade||r->kind==EmpireCityForeignTrade)&&r->is_open==0) {
                /* 0x005C3DA0 at ((w-500)/2,h-105): open the trade route (0x00409490). */
                const int32_t ox=(w-500)/2,oy=hh-105;
                a->world_route_focus=pharaoh_windows_city_ui_generic_focus(h,ox,oy,
                    &a->world_open_route,1,*a->current_window);
                PharaohGenericButtonInputState *const g=&a->generic_input;
                g->origin_x=ox;g->origin_y=oy;
                g->cursor_x=mouse->logical_x;g->cursor_y=mouse->logical_y;
                g->left_down=mouse->left_button_down;g->left_pressed=mouse->left_button_pressed;
                g->left_released=mouse->left_button_released;g->right_down=mouse->right_button_down;
                g->right_pressed=mouse->right_button_pressed;g->right_released=mouse->right_button_released;
                g->action_context=a;
                if(pharaoh_generic_buttons_handle_mouse(g,&a->world_open_route,1)!=0) return 1;
            }
        }
    }
    if(mouse->right_button_released!=0) world_map_hide(a); /* E38DF8 */
    return 1;
}
/* Open trade route (0x00409490 asks, 0x004022D0 pays) over the shared C of
   game/editor/popup_actions.c; its city view starts 4 bytes into each 0x6A
   record of 0x0077DE00 (route +4, open +5, cost +0x4E). */
static void world_pay_route(void *d,int32_t player,int32_t amount) /* 0x004E9680 */
{
    PharaohWindowsAdvisors *const a=d;
    FinanceProcessConstruction(pharaoh_mission_scene_storage(a->scene)->view.players,
        &a->host->editor_flag_605a3c,player,amount);
}
static void world_build_menu(void *d) /* 0x00404350 */
{PharaohWindowsAdvisors *const a=d;pharaoh_build_menu_update(pharaoh_mission_scene_build_menu_live(a->scene));}
static void world_build_buttons(void *d) /* 0x004051A0 */
{PharaohWindowsAdvisors *const a=d;pharaoh_sidebar_update_build_buttons(pharaoh_mission_scene_build_menu_live(a->scene));}
static void world_open_route_confirm(const void *context);
static void world_payment_dialog(void *d,int32_t message,enum PharaohEditorDialogAction action,
    int32_t style) /* 0x004264D0 */
{
    PharaohWindowsAdvisors *const a=d;
    PharaohWindowsStartupHost *const h=a->host;
    a->popup.current_window=*a->current_window;
    a->popup.origin_x=h->graphics.ui_origin_x;a->popup.origin_y=h->graphics.ui_origin_y;
    if(action==PHARAOH_EDITOR_DIALOG_CONFIRM_CITY_PAYMENT)
        pharaoh_popup_window_open_context(&a->popup,(uint32_t)message,world_open_route_confirm,
            a,(uint32_t)style);
    else pharaoh_popup_window_open(&a->popup,(uint32_t)message,popup_no_operation,(uint32_t)style);
    *a->current_window=a->popup.current_window;
    h->graphics.redraw_requested=1;
    advisor_popup_active=1;a->shown=0;
}
static PharaohEditorPopupState world_payment_state(PharaohWindowsAdvisors *a)
{
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    const uint8_t *const routes=pharaoh_saved_scene_native_symbol(saved,
        PHARAOH_SCENE_NATIVE_EMPIRE_ROUTES,50u*0x144u);
    return (PharaohEditorPopupState){
        .cities=(PharaohEditorEmpireCity *)(void *)((uint8_t *)(void *)saved->view.empire_cities+4),
        .selected_city=(uint32_t)*a->world_selected_city_cell,
        .selected_player=(uint32_t)*saved->view.current_player,
        .family_exists=a->popup.popup_flag, /* D3B439 */
        .popup_result=a->popup.previous_window, /* 70570C */
        .players=saved->view.players,
        .route_kinds=routes!=NULL?&((const PharaohEmpireRouteRecord *)(const void *)routes)->kind:NULL, /* 7770F0 */
        .apply_finance=world_pay_route,.refresh_finance=world_build_menu,
        .refresh_city=world_build_buttons,.show_dialog=world_payment_dialog,.user_data=a};
}
static void world_open_route_action(void *d) /* 0x00409490 */
{
    PharaohWindowsAdvisors *const a=d;
    PharaohEditorPopupState s=world_payment_state(a);
    if(s.route_kinds==NULL) return;
    pharaoh_editor_request_city_payment(&s);
}
/* 0x004022D0: on accept pay the cost, open the city and continue to window 0x26. */
static void world_open_route_confirm(const void *context)
{
    PharaohWindowsAdvisors *const a=(PharaohWindowsAdvisors *)(uintptr_t)context;
    PharaohEditorPopupState s=world_payment_state(a);
    pharaoh_editor_confirm_city_payment(&s);
    a->popup.previous_window=(uint8_t)s.popup_result;
    if(s.redraw_requested!=0) a->host->graphics.redraw_requested=1;
}
/* Window 0x26 (trade route opened): background 0x00525B90; foreground the image
   buttons 0x005C7D60 (commerce overseer at 92,248 and back to the map 0x00409530 at
   522,252, tips from 10 through 0x00425BC0 at the UI origin). */
static int32_t trade_opened_frame(PharaohWindowsAdvisors *a)
{
    PharaohWindowsStartupHost *const h=a->host;
    if(!bind_world_map(a)) return 0;
    if(h->graphics.redraw_requested!=0||a->shown==0) {
        a->shown=1;
        pharaoh_windows_city_ui_draw_trade_route_opened(h,a->world_trade.cities,
            a->world_selected_city_cell);
        h->graphics.redraw_requested=0;
    }
    h->graphics.redraw_requested=1;
    const int32_t ox=h->graphics.ui_origin_x,oy=h->graphics.ui_origin_y;
    a->draw.image_buttons(a->draw.user_data,ox,oy,a->trade_opened_buttons,2);
    pharaoh_windows_city_ui_image_tooltip(h,ox,oy,a->trade_opened_buttons,2,10);
    const PharaohMouseUpdateState *const mouse=&h->game_input->mouse;
    a->input.cursor_x=mouse->logical_x;a->input.cursor_y=mouse->logical_y;
    a->input.left_pressed=mouse->left_button_pressed;
    a->input.right_pressed=mouse->right_button_pressed;
    a->input.left_down=mouse->left_button_down;
    a->input.user_data=a;a->input.dispatch=dispatch;
    (void)pharaoh_image_buttons_handle_mouse(ox,oy,a->trade_opened_buttons,2,4,&a->input);
    return 1;
}
/* 0x00409510: the help button shows message 0x20 through 0x004C5BF0(0x20,1,0). */
static void world_map_help(PharaohWindowsAdvisors *a)
{
    const PharaohCityMessageQueueContext *const q=pharaoh_windows_simulation_message_queue(a->simulation);
    if(q==NULL||q->dialog==NULL||q->layouts==NULL) {
        advisor_unhosted(a,1u<<22,"0x00409510 (message 0x20, queue unbound)");
        return;
    }
    PharaohMessageDialogOpenState dialog=*q->dialog;
    a->host->current_window_id=*a->current_window;
    pharaoh_message_dialog_show(&dialog,0x20,1,0);
    *a->current_window=a->host->current_window_id;
    a->host->graphics.redraw_requested=1;
}

/* 4D71C0 case 0x43: 0x004191F0 alone over the frozen city; foreground
   0x00419DB0; input 0x004D8310: the generic buttons 0x005C65D0 at the dialog
   panel F53DB8/F53DB4, three when the mission id (E38EA8) is 2 or more, a
   custom scenario (E38EBC) or the campaign (E38EA9) is set, else one. */
static void victory_panel(void *d,int32_t x,int32_t y,int32_t w,int32_t h)
{PharaohWindowsAdvisors *a=d;a->draw.panel(a->draw.user_data,x,y,w,h);}
static void victory_large_label(void *d,int32_t id,int32_t x,int32_t y,int32_t w,int32_t focused)
{pharaoh_windows_city_ui_draw_large_label(((PharaohWindowsAdvisors *)d)->host,id,x,y,w,focused);}
static void victory_centered(void *d,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font,int32_t color)
{PharaohWindowsAdvisors *a=d;a->draw.centered(a->draw.user_data,group,entry,x,y,width,font,(uint16_t)color,0,0);}
/* 0x004EA880 over 0x00EA17FC, 0x00EA1380, 0x00784C48 and the current
   player's goal 0x00EA6018. */
static int32_t victory_defeat_options(void *d)
{
    PharaohWindowsAdvisors *const a=d;
    PharaohWindowsSimulationNewGameCells cells;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    int32_t enabled_fallback=0;
    const int32_t goal=saved->view.players[*saved->view.current_player].difficulty;
    pharaoh_windows_simulation_new_game_cells(a->simulation,&cells);
    return pharaoh_native_scenario_state_004ea880(
        cells.population_failure!=NULL?*cells.population_failure:0,
        a->host->replay_available,*world_cell(a,0x00784c48u,&enabled_fallback),goal);
}
static int32_t victory_dialog_frame(PharaohWindowsAdvisors *a)
{
    PharaohWindowsStartupHost *const h=a->host;
    PharaohWindowsSimulationNewGameCells cells;
    pharaoh_windows_simulation_new_game_cells(a->simulation,&cells);
    if(cells.outcome==NULL) return 0;
    const PharaohVictoryDialogOperations ops={a,victory_panel,victory_large_label,
        victory_centered,victory_defeat_options};
    PharaohVictoryDialogState st={.origin_x=h->graphics.ui_origin_x,
        .origin_y=h->graphics.ui_origin_y,.screen_width=h->graphics.screen_width,
        .screen_height=h->graphics.screen_height,.victory_state=*cells.outcome,
        .focused_button=a->focus,.mission_id=h->settings.mission_id,
        .scenario_mode=h->settings.is_custom_scenario,.campaign_mode=h->settings.campaign,
        .large_font=a->globals.fonts[10],.black_font=a->globals.fonts[0], /* F56FB4, F56F8C */
        .panel_x=&a->victory_panel_x,.panel_y=&a->victory_panel_y,
        .view_x=&a->view_x,.view_y=&a->view_y,.view_width=&a->view_width,
        .view_height=&a->view_height,.label_focused=&a->victory_label_focused};
    if(h->graphics.redraw_requested!=0||a->shown==0) {
        a->shown=1;
        pharaoh_victory_dialog_draw_background(&st,&ops);
        h->graphics.redraw_requested=0;
    }
    ui_redraw_set(h,1);
    pharaoh_victory_dialog_draw_foreground(&st,&ops);
    ui_redraw_set(h,0);
    const int32_t count=h->settings.mission_id>=2||h->settings.is_custom_scenario!=0||
        h->settings.campaign!=0?3:1;
    const int32_t x=a->panel_x,y=a->panel_y;
    a->panel_x=a->victory_panel_x;a->panel_y=a->victory_panel_y;
    (void)labor_generic(a,a->victory_buttons,count);
    a->panel_x=x;a->panel_y=y;
    return 1;
}

/* ---- Mission end: window 0x42 after the victory video, then 0x33 ---- */
/* 0x005D19D4, read from the pinned EXE: 37 rows of eight WORDs. The score
   0x0041C380 adds the first WORD of the row of each completed monument kind. */
static const int16_t mission_end_monument_points[37*8]={
    0,0,1,1,0,24,25,20, 4,1,1,1,1,24,25,20, 10,1,1,2,0,12,25,20, 4,1,1,2,1,12,25,20,
    12,1,1,2,2,12,25,20, 26,1,1,2,3,12,25,20, 48,1,1,2,4,12,25,20, 80,1,1,3,0,24,0,20,
    3,1,1,3,1,24,0,20, 9,1,1,3,2,24,0,20, 20,1,1,3,3,24,0,20, 36,1,1,3,4,24,0,20,
    60,1,1,4,0,24,25,20, 4,1,1,4,1,24,25,20, 12,1,1,4,2,24,25,20, 26,1,1,4,3,24,25,20,
    48,1,1,4,4,24,25,20, 80,1,1,5,0,12,0,0, 2,1,1,5,1,12,0,0, 3,1,1,5,2,12,0,0,
    11,1,2,1,0,24,20,0, 10,0,2,2,0,26,20,0, 1,0,2,2,1,26,20,0, 3,0,2,3,0,30,20,0,
    4,1,2,4,0,30,20,0, 5,1,2,4,1,30,20,0, 5,1,2,4,2,30,20,0, 5,1,2,5,0,35,20,0,
    8,1,2,6,0,35,29,20, 12,1,2,7,0,35,26,20, 10,1,2,8,0,30,25,20, 5,1,2,9,0,30,25,20,
    5,1,2,10,0,33,34,11, 4,1,2,11,1,33,34,11, 12,1,2,12,2,33,34,11, 26,1,2,13,3,33,34,11,
    48,1,2,14,0,20,30,0
};
/* 0x0041C380's (building, 0) progress calls by monument type, over the same
   monument contexts as 0x0040CF20. */
static int32_t mission_end_progress(void *d,int32_t type,int32_t building)
{
    PharaohWindowsAdvisors *const a=d;
    if(!a->monuments_bound) {
        advisor_unhosted(a,524288u,"0x0041C380 monument progress (monument contexts unbound)");
        return 0;
    }
    switch(type) {
    case BuildingSunTemple: return monument_sun_temple(a,building,0);         /* 0x00542AD0 */
    case BuildingMausoleum: return monument_mausoleum(a,building,0);          /* 0x004DF040 */
    case BuildingAlexandriaLibrary: return monument_library(a,building,0);    /* 0x0040D940 */
    case BuildingCaesareum: return monument_caesareum(a,building,0);          /* 0x00417050 */
    case BuildingLighthouse: return monument_lighthouse(a,building,0);        /* 0x004E6710 */
    case BuildingSmallRoyalTomb: return monument_small_tomb(a,building,0);    /* 0x00545740 */
    case BuildingAbuSimbel: return monument_abu_simbel(a,building,0);         /* 0x00401540 */
    case BuildingMediumRoyalTomb: return monument_medium_tomb(a,building,0);  /* 0x00558BE0 */
    case BuildingLargeRoyalTomb: return monument_large_tomb(a,building,0);    /* 0x00555E80 */
    case BuildingGrandRoyalTomb: return monument_grand_tomb(a,building,0);    /* 0x0054F470 */
    default: return 0;
    }
}
/* 0x004F1310 report of the pyramid; 0x0041C380 reads its percentage +0x34. */
static int32_t mission_end_pyramid(void *d,int32_t building)
{
    PharaohWindowsAdvisors *const a=d;
    PharaohPyramidProgressReport r;
    if(!a->monuments_bound) {
        advisor_unhosted(a,524288u,"0x0041C380 pyramid progress (monument contexts unbound)");
        return 0;
    }
    memset(&r,0,sizeof r);
    pharaoh_pyramid_build_progress_report(a->provisions.pyramid,building,&r);
    return r.percent;
}
static int32_t mission_end_score(void *d,int32_t months) /* 0x0041C380 */
{
    PharaohWindowsAdvisors *const a=d;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    const PharaohCityScoreContext c={(const uint8_t *)(const void *)saved->view.buildings,
        (const uint8_t *)(const void *)saved->view.players,
        (const uint32_t *)(const void *)saved->view.current_player,mission_end_monument_points};
    const PharaohCityScoreOperations o={a,mission_end_pyramid,mission_end_progress};
    return pharaoh_city_score(&c,&o,months);
}
static void mission_end_language(void *d,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t font,int32_t color) /* 0x004CCBB0 */
{PharaohWindowsAdvisors *a=d;a->draw.text(a->draw.user_data,group,entry,x,y,font,(uint16_t)color,0,0);}
static int32_t mission_end_count_monuments(void *d) /* 0x004192B0 */
{
    PharaohWindowsAdvisors *const a=d;
    PharaohMonumentBuildRequirements *const req=pharaoh_mission_scene_build_menu_live(a->scene)->monuments;
    if(req==NULL) return 0;
    const PharaohVictoryMonumentState st={req,a->victory_panel_x,a->victory_panel_y,a->globals.fonts[0]};
    const PharaohVictoryMonumentOperations o={a,mission_end_language};
    return pharaoh_victory_count_finished_monuments(&st,&o);
}
/* The player cells 0x004194C0 reads per result row: culture +0x42CC,
   prosperity +0x42D0, kingdom +0x42D8, population +0x24, treasury +0x0C. */
static int32_t mission_end_rating(void *d,int32_t text)
{
    const PharaohScenarioPlayerRuntime *const p=advisor_player(d);
    return text==0?p->culture_rating:text==1?p->prosperity_rating:text==3?p->kingdom_rating:
        text==4?p->population:p->treasury;
}
static int32_t mission_end_difficulty(void *d)
{
    return advisor_player(d)->difficulty;
}
static int32_t mission_end_transition_text(void *d) /* 0x004181A0 */
{
    PharaohWindowsStartupHost *const h=((PharaohWindowsAdvisors *)d)->host;
    return pharaoh_mission_transition_text_id(&h->campaign_index,&h->settings,
        h->settings.is_custom_scenario);
}
static const char *mission_end_string(void *d,int32_t group,int32_t entry) /* 0x004CC110 */
{
    PharaohWindowsStartupHost *const h=((PharaohWindowsAdvisors *)d)->host;
    pharaoh_text_select(&h->text_selection,group,entry);
    return h->text_selection.current;
}
static void mission_end_expand(void *d,const char *source,char *out,int32_t size) /* 0x00448370 */
{
    PharaohWindowsAdvisors *const a=d;
    PharaohWindowsEventText *const text=pharaoh_windows_event_text_bind(a->host,
        pharaoh_mission_scene_storage(a->scene),pharaoh_mission_scene_messages(a->scene));
    if(text==NULL) {
        advisor_unhosted(a,1048576u,"0x00448370 (EVENTMSG.TXT unavailable)");
        if(size>0) (void)strncpy_s(out,(size_t)size,source,_TRUNCATE);
        return;
    }
    pharaoh_event_text_expand(pharaoh_windows_event_text_tokens(),
        pharaoh_windows_event_text_operations(text),source,out,size);
}
static void mission_end_inner(void *d,int32_t x,int32_t y,int32_t w,int32_t h)
{PharaohWindowsAdvisors *a=d;a->draw.inner_panel(a->draw.user_data,x,y,w,h,0,0);}
static void mission_end_multiline(void *d,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font,int32_t color) /* 0x004CCFD0 */
{pharaoh_windows_city_ui_draw_multiline(((PharaohWindowsAdvisors *)d)->host,group,entry,x,y,width,
    font,(uint16_t)color,0,0);}
static void mission_end_number(void *d,int32_t value,int32_t x,int32_t y,int32_t font,int32_t color)
{   /* 0x004CCE00 with prefix '@' (none) and the suffix " " at 0x0057C048 */
    PharaohWindowsAdvisors *a=d;
    a->draw.number(a->draw.user_data,value,'@'," ",x,y,font,(uint16_t)color,0,0);
}
static void mission_end_text(void *d,const char *text,int32_t x,int32_t y,int32_t width,
    int32_t font,int32_t color) /* 0x004CD010 */
{pharaoh_windows_city_ui_draw_wrapped_string(((PharaohWindowsAdvisors *)d)->host,
    (const uint8_t *)text,x,y,width,font,(uint16_t)color);}

/* The high-score file write 0x004C58D0 ("wb", 0x1DB0 bytes). */
static void *mission_end_open(const char *path,const char *mode)
{FILE *f=NULL;return fopen_s(&f,path,mode)==0?f:NULL;}
static uint32_t mission_end_write(void *data,uint32_t size,uint32_t count,void *file)
{return (uint32_t)fwrite(data,size,count,file);}
static int32_t mission_end_close(void *file){return fclose(file);}
static void mission_end_save_scores(void *context,PharaohHighScoreRecord *records,const char *path)
{
    static const PharaohBuildingFileBindings files={"wb",mission_end_open,mission_end_write,
        mission_end_close};
    (void)context;
    (void)pharaoh_building_file_transfer_record(&files,records,path);
}
static int32_t mission_end_compare(void *d,const char *x,const char *y) /* 0x00562370 */
{(void)d;return _stricmp(x,y);}
static void mission_end_store(void *d,int32_t index,int32_t count,int32_t score,int32_t months)
{   /* 0x004C5970 into the table 0x00D38708 */
    PharaohWindowsAdvisors *const a=d;
    PharaohWindowsStartupHost *const h=a->host;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    const PharaohHighScoreStoreLive s={h->high_scores->records,
        (const uint8_t *)(const void *)saved->view.players,saved->view.current_player,
        h->settings.player_name,"save\\highscore.jas",mission_end_save_scores,NULL};
    pharaoh_high_score_store_live(&s,index,count,score,months);
}
static const char *mission_end_record_path(void *d) /* 0x00516A20 */
{
    PharaohWindowsAdvisors *const a=d;
    return pharaoh_player_record_path(a->profile_path,a->host->settings.player_name);
}
static uint8_t mission_end_save_profile(void *campaign,const char *path) /* 0x0041B8A0 */
{
    PharaohWindowsAdvisors *const a=campaign;
    (void)path;
    pharaoh_windows_startup_host_save_profile(a->host);
    return 1;
}
static void mission_end_baseline(void *d,int32_t index,int32_t count,int32_t score,int32_t months)
{   /* 0x0041C600 into the campaign records 0x007009DC */
    PharaohWindowsAdvisors *const a=d;
    PharaohWindowsStartupHost *const h=a->host;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    const PharaohMissionResultContext c={
        (PharaohMissionResultRecord *)(void *)h->campaign.mission_records,
        (const uint8_t *)(const void *)saved->view.players,
        (const uint32_t *)(const void *)saved->view.current_player,h->settings.player_name,
        a,a,mission_end_record_path,mission_end_save_profile};
    pharaoh_mission_result_record(&c,index,count,score,months);
}
/* Window 0x42 input 0x004D8310: clear 0x007028F4, the high-score pass
   0x004C5A40, then the timed transition 0x0041AA20 to 0x33 after 1000 ms. */
static int32_t mission_end_transition_frame(PharaohWindowsAdvisors *a)
{
    PharaohWindowsStartupHost *const h=a->host;
    PharaohWindowsSimulationConstruction cons;
    pharaoh_windows_simulation_bind_construction(a->simulation,&cons);
    a->shown=0;
    a->end_transition_flag=0;
    if(h->high_scores==NULL||h->high_scores_operations==NULL||a->victory_cheated==NULL||
        cons.year==NULL||cons.month==NULL||cons.scenario_start_year==NULL)
        advisor_unhosted(a,2097152u,"0x004C5A40 (high-score cells)");
    else {
        PharaohHighScoreUpdateContext c={.disabled=&h->settings.is_custom_scenario,
            .year=cons.year,.month=cons.month,.start_year=cons.scenario_start_year,
            .one_shot=a->victory_cheated,.mission=&h->settings.mission_id,
            .status=&a->high_score_result,.family=h->settings.player_name,
            .previous_family=a->previous_family,.scores=h->high_scores,
            .baseline=(const PharaohHighScoreRecord *)(const void *)h->campaign.mission_records,
            .operations=h->high_scores_operations,.user=a,.score=mission_end_score,
            .count=mission_end_count_monuments,.compare=mission_end_compare,
            .update=mission_end_store,.update_baseline=mission_end_baseline};
        pharaoh_high_score_update_live(&c);
    }
    pharaoh_windows_timed_window_start(a->current_window,&h->graphics.redraw_requested,2,
        WindowMissionEnd,1000);
    return 1;
}
/* Window 0x33: 4D71C0 draws 0x004194C0 alone; a won mission advances on a
   right release (E38DF8) through 0x00418640. */
static int32_t mission_end_frame(PharaohWindowsAdvisors *a)
{
    PharaohWindowsStartupHost *const h=a->host;
    PharaohWindowsSimulationNewGameCells cells;
    PharaohWindowsSimulationConstruction cons;
    pharaoh_windows_simulation_new_game_cells(a->simulation,&cells);
    pharaoh_windows_simulation_bind_construction(a->simulation,&cons);
    if(cells.outcome==NULL||cons.year==NULL||cons.month==NULL||cons.scenario_start_year==NULL)
        return 0;
    const int32_t mission=h->settings.mission_id;
    const char *const best=h->high_scores!=NULL&&mission>=0&&mission<PHARAOH_HIGH_SCORE_CAPACITY?
        h->high_scores->records[mission].family:""; /* 0x00D38710 + mission*0x4C */
    PharaohVictoryScreenState st={.origin_x=h->graphics.ui_origin_x,
        .origin_y=h->graphics.ui_origin_y,.screen_width=h->graphics.screen_width,
        .screen_height=h->graphics.screen_height,.victory_state=*cells.outcome,
        .scenario_start_year=*cons.scenario_start_year,.current_year=*cons.year,
        .current_month=*cons.month,.high_score_result=a->high_score_result,
        .player_name=h->settings.player_name,.previous_high_score_name=a->previous_family,
        .mission_high_score_name=best,.large_font=a->globals.fonts[10],  /* F56FB4 */
        .white_font=a->globals.fonts[4],.black_font=a->globals.fonts[0], /* F56F9C, F56F8C */
        .text_width=a->globals.text_width,.text_height=h->text_input.drawing.cursor_y,.panel_x=&a->victory_panel_x,
        .panel_y=&a->victory_panel_y,.view_x=&a->view_x,.view_y=&a->view_y,
        .view_width=&a->view_width,.view_height=&a->view_height};
    const PharaohVictoryScreenOperations ops={a,victory_defeat_options,mission_end_score,
        mission_end_transition_text,mission_end_rating,mission_end_difficulty,
        mission_end_count_monuments,mission_end_string,mission_end_expand,victory_panel,
        mission_end_inner,mission_end_language,victory_centered,mission_end_multiline,
        mission_end_number,mission_end_text};
    if(h->graphics.redraw_requested!=0||a->shown==0) {
        a->shown=1;
        pharaoh_victory_screen_draw(&st,&ops);
        h->graphics.redraw_requested=0;
    }
    if(*cells.outcome!=PHARAOH_VICTORY_STATE_WON) {
        /* 0x004D75D0 draws 0x00419DB0 over a lost mission; 0x004DCDF0 runs
           the 0x004EA8D0 table of 0x004EA880 buttons 0x70 above its panel. */
        const int32_t options=victory_defeat_options(a);
        const PharaohVictoryDialogOperations dops={a,victory_panel,victory_large_label,
            victory_centered,victory_defeat_options};
        PharaohVictoryDialogState dst={.origin_x=h->graphics.ui_origin_x,
            .origin_y=h->graphics.ui_origin_y,.screen_width=h->graphics.screen_width,
            .screen_height=h->graphics.screen_height,.victory_state=*cells.outcome,
            .focused_button=a->focus,.mission_id=h->settings.mission_id,
            .scenario_mode=h->settings.is_custom_scenario,.campaign_mode=h->settings.campaign,
            .large_font=a->globals.fonts[10],.black_font=a->globals.fonts[0], /* F56FB4, F56F8C */
            .panel_x=&a->victory_panel_x,.panel_y=&a->victory_panel_y,
            .view_x=&a->view_x,.view_y=&a->view_y,.view_width=&a->view_width,
            .view_height=&a->view_height,.label_focused=&a->victory_label_focused};
        ui_redraw_set(h,1);
        pharaoh_victory_dialog_draw_foreground(&dst,&dops);
        ui_redraw_set(h,0);
        if(options>=1&&options<=3) {
            const int32_t x=a->panel_x,y=a->panel_y;
            a->panel_x=a->victory_panel_x;a->panel_y=a->victory_panel_y-0x70;
            (void)labor_generic(a,a->defeat_buttons[options-1],options);
            a->panel_x=x;a->panel_y=y;
        }
        return 1;
    }
    if(h->game_input->mouse.right_button_released!=0) { /* E38DF8 */
        if(h->mission_advance==NULL) advisor_unhosted(a,8388608u,"0x00418640 (mission advance)");
        else h->mission_advance(h->mission_advance_user);
    }
    return 1;
}


/* ---- The empire editor (window 0x15) ------------------------------------ */
/* 4D71C0 case 0x15 draws the background 0x0052D4E0 on a redraw; the
   foreground 4D7B3B the map 0x0052F8B0, the city name 0x0052D940, the tool
   labels 0x0052E6F0, the selection details 0x0052EC50 and, while an ornament
   is added or selected, the image arrows 0x005C8C60 (0x004256A0). The input
   case 4D9CAD is the shared dispatcher's route editing over the cells
   pharaoh_windows_editor_cells()->empire_*. Window 0x47 (the resource
   warning) keeps the frame and returns to 0x15 on a right press. */
enum { EmpireOrnamentFirstTag=459,EmpireOrnamentLastTag=460,EmpireModeImageTags=5,
       EmpireSmallFontTag=634,EmpireToolsX=15,EmpireToolsBottom=116,EmpirePanelX=223,
       EmpirePanelBottom=114,EmpireToolCount=8,EmpireSquareCount=5,EmpireNoToken=0,
       EmpireFoodKindsPopup=0x7d };
/* The kind images 0x00F56A14, 0x00F5682C, 0x00F569BC, 0x00F569A4 and 0x00F569AC. */
static const int32_t empire_mode_image_tags[EmpireModeImageTags]={460,399,449,446,447};
static PharaohWindowsAdvisors *empire_editor_drawing; /* the void(void) leaves of 0x0052D4E0 */
static PharaohScenarioMetadata *empire_metadata(PharaohWindowsAdvisors *a)
{return (PharaohScenarioMetadata *)(void *)pharaoh_mission_scene_storage(a->scene)->view.metadata;}
static const int32_t *empire_tag(PharaohWindowsAdvisors *a,int32_t tag)
{return (const int32_t *)(const void *)&a->host->sprite_tags[tag].image_index;}
static void empire_unhosted(PharaohWindowsAdvisors *a,uint32_t bit,const char *what)
{
    if(a->empire_unhosted_logged&bit) return;
    a->empire_unhosted_logged|=bit;
    char line[160];
    snprintf(line,sizeof line,"LostTomb: empire editor action %s not hosted\n",what);
    pharaoh_windows_diagnostic_log(line);
}
static void empire_labels(PharaohWindowsAdvisors *a) /* 0x0052E6F0 */
{
    const PharaohFileMenuDrawContext c={.origin_x=a->globals.origin_x,.origin_y=a->globals.origin_y,
        .screen_height=a->globals.screen_height,.editor_tool=&pharaoh_windows_editor_cells()->empire_tool,
        .normal_font=a->globals.fonts,.user_data=a,.centered=world_centered};
    pharaoh_ui_editor_tool_labels_live(&c);
}
static void empire_raised(void *d,int32_t x,int32_t y,int32_t w,int32_t h) /* 0x004CD930 */
{PharaohWindowsAdvisors *const a=d;pharaoh_graphics_draw_raised_rect(a->empire_page.graphics,x,y,w,h);}
static void empire_centered_number(void *d,int32_t value,char prefix,const char *suffix,int32_t x,
    int32_t y,int32_t w,int32_t font,uint16_t color) /* 0x004CCE90 */
{PharaohWindowsAdvisors *const a=d;pharaoh_windows_city_ui_draw_number_centered(a->host,value,prefix,suffix,x,y,w,font,color);}
static void empire_hint(void *d) /* 0x0052F850 */
{
    PharaohWindowsAdvisors *const a=d;
    const PharaohPanelExtensions *const p=&a->resource_panel;
    const PharaohRaisedButtonBindings c={.text_flag=a->globals.text_width,
        .height=a->globals.screen_height,.origin_x=a->globals.origin_x,.origin_y=a->globals.origin_y,
        .font_id=a->globals.fonts,.font=p->resolve_font(p->font_context,*a->globals.fonts),
        .text=p->text,.graphics=a->empire_page.graphics};
    pharaoh_ui_draw_raised_language_button(&c);
}
static void empire_details(PharaohWindowsAdvisors *a) /* 0x0052EC50 */
{
    PharaohWindowsEditorCells *const e=pharaoh_windows_editor_cells();
    PharaohWindowsStartupHost *const h=a->host;
    const PharaohEmpireEditorInfoLive c={.g=a->globals,.draw=&a->world_draw,.mode=&e->empire_tool,
        .object_mode=&e->empire_add_kind,.selected_image=&e->empire_image,
        .selected_object=&e->empire_object,.selected_route=&e->empire_route,
        .image_count=(const int32_t *)(const void *)&h->loaded_libraries->next_image,
        .images=h->sprite_images,.objects=a->world_map.objects,.routes=a->world_map.routes,
        .alternate_names=&h->settings.classical_names,.resource_image_base=a->world_trade.resource_images,
        /* By address: 0x00D3B55C, 0x00D3B554, 0x00D3B558, 0x00D3B550. */
        .clip_left=&a->image_clip->clip_x_min,.clip_right=&a->image_clip->clip_y_min,
        .clip_top=&a->image_clip->clip_x_max,.clip_bottom=&a->image_clip->clip_y_max,
        .small_font=empire_tag(a,EmpireSmallFontTag),.number_suffix=world_object_suffix,
        .route_suffix=world_number_suffix,.user=a,.raised=empire_raised,.inset=world_inset,
        .centered_number=empire_centered_number,.multiline=world_multiline,
        .next_frame=world_next_frame,.hint=empire_hint};
    pharaoh_empire_editor_info_draw_live(&c);
}
static void empire_background_labels(void) {if(empire_editor_drawing!=NULL) empire_labels(empire_editor_drawing);}
static void empire_background_details(void) {if(empire_editor_drawing!=NULL) empire_details(empire_editor_drawing);}

/* ---- Its input owners -------------------------------------------------- */
static PharaohSavedSceneStorage *empire_storage(PharaohWindowsAdvisors *a)
{return (PharaohSavedSceneStorage *)(void *)pharaoh_mission_scene_storage(a->scene);}
static int32_t empire_focus(void *d,int32_t x,int32_t y,PharaohGenericButton *t,int32_t n,
    int32_t ox,int32_t oy) /* 0x00426450 and 0x004D6740 */
{
    PharaohWindowsAdvisors *const a=d;(void)ox;(void)oy;
    return pharaoh_windows_city_ui_generic_focus(a->host,x,y,t,n,*a->current_window);
}
static int32_t empire_layout(void *d,int32_t x,int32_t y,PharaohGenericButton *t,int32_t n,
    int32_t focus) /* folded into empire_focus */
{(void)d;(void)x;(void)y;(void)t;(void)n;return focus;}
static int32_t empire_buttons(void *d,int32_t x,int32_t y,PharaohGenericButton *t,int32_t n) /* 0x004261D0 */
{
    PharaohWindowsAdvisors *const a=d;
    const PharaohMouseUpdateState *const m=&a->host->game_input->mouse;
    PharaohGenericButtonInputState *const g=&a->generic_input;
    g->origin_x=x;g->origin_y=y;g->cursor_x=m->logical_x;g->cursor_y=m->logical_y;
    g->left_down=m->left_button_down;g->left_pressed=m->left_button_pressed;
    g->left_released=m->left_button_released;g->right_down=m->right_button_down;
    g->right_pressed=m->right_button_pressed;g->right_released=m->right_button_released;
    g->action_context=a;
    return pharaoh_generic_buttons_handle_mouse(g,t,n);
}
static PharaohEmpireEditorButtons empire_buttons_state(PharaohWindowsAdvisors *a);
static void empire_square_action(void *d,uint32_t token) /* 0x004074E0 */
{
    PharaohWindowsAdvisors *const a=d;
    (void)token;
    const PharaohEmpireEditorButtons b=empire_buttons_state(a);
    pharaoh_empire_editor_step_image(&b);
}
static int32_t empire_squares(void *d,int32_t x,int32_t y,PharaohSquareButtonRecord *t,int32_t n) /* 0x00425C40 */
{PharaohWindowsAdvisors *const a=d;return pharaoh_windows_city_ui_square_input(a->host,x,y,t,n,empire_square_action,a);}
static void empire_next_object(void *d) /* 0x00442500 */
{
    PharaohWindowsAdvisors *const a=d;
    pharaoh_native_empire_hit_index_update_00442500(
        (const uint8_t *)(const void *)&a->world_map.objects[0].in_use,
        (int32_t)sizeof(PharaohEmpireObjectRecord),&pharaoh_windows_editor_cells()->empire_next_object);
}
static void empire_city_dimensions(void *d) /* 0x004426C0 */
{PharaohWindowsAdvisors *const a=d;pharaoh_empire_refresh_city_image_dimensions(pharaoh_mission_scene_empire_images(a->scene));}
static void empire_scroll(void *d,int32_t direction) /* 0x00442730 */
{PharaohWindowsAdvisors *const a=d;pharaoh_empire_scroll_map(&a->world_scroll,direction);}
static void empire_cities_init(void *d) /* 0x00444720 */
{
    PharaohWindowsAdvisors *const a=d;
    PharaohSavedSceneStorage *const s=empire_storage(a);
    PharaohEmpireCityInitContext c={.objects=a->world_map.objects,
        .cities=(PharaohEmpireCityRecord *)(void *)s->view.empire_cities,.routes=a->world_map.routes,
        .trade_amounts=pharaoh_saved_scene_native_symbol(s,PHARAOH_SCENE_NATIVE_TRADE_TRADED,
            20u*sizeof(PharaohEmpireTradeAmounts)),
        .trade_amount_defaults=pharaoh_saved_scene_native_symbol(s,PHARAOH_SCENE_NATIVE_TRADE_LIMITS,
            20u*sizeof(PharaohEmpireTradeAmounts))};
    if(c.trade_amounts!=NULL&&c.trade_amount_defaults!=NULL) pharaoh_empire_objects_init_cities(&c);
}
static int32_t empire_pick(void *d) /* 0x00407870 */
{PharaohWindowsAdvisors *const a=d;return pharaoh_empire_pick_object_on_right_press(&a->world_hit);}
static void empire_trade_update(void *d,int32_t index) /* 0x00442A40 */
{
    PharaohWindowsAdvisors *const a=d;
    pharaoh_windows_city_ui_editor_validate_resources(a->host,index);
}
static void empire_objects_start(void *d) /* 0x00442EF0 */
{
    PharaohWindowsAdvisors *const a=d;
    pharaoh_empire_editor_objects_start(a->world_map.objects,&empire_metadata(a)->kingdom_fixed);
}
static void empire_city_kinds(void *d) /* 0x00442F80 */
{PharaohWindowsAdvisors *const a=d;pharaoh_empire_editor_update_city_kinds(a->world_map.objects);}
/* Route samples are the heap block the route rebuild allocated (32-bit pointer). */
static uint8_t *empire_samples(void *d,uint32_t path) {(void)d;return (uint8_t *)(uintptr_t)path;}
static uint32_t empire_allocate(void *d,uint32_t size) /* 0x00561A1D */
{return (uint32_t)(uintptr_t)pharaoh_crt_operator_new(&((PharaohWindowsAdvisors *)d)->host->crt.heap,size);}
static void empire_free(void *d,uint32_t path) /* 0x00561A2B */
{pharaoh_crt_free(&((PharaohWindowsAdvisors *)d)->host->crt.heap,(void *)(uintptr_t)path);}
static PharaohEditorRoute *empire_route(PharaohEmpireRouteRecord *r) {return (PharaohEditorRoute *)(void *)r;}
static int32_t empire_route_hit(void *d,PharaohEmpireRouteRecord *r,int32_t x,int32_t y,uint8_t *on) /* 0x004DDBD0 */
{(void)d;return pharaoh_editor_route_point_at(empire_route(r),x,y,on);}
static void empire_route_remove(void *d,PharaohEmpireRouteRecord *r,int32_t point) /* 0x004DD930 */
{
    PharaohWindowsAdvisors *const a=d;
    const PharaohRouteRemoveContext c={&a->host->crt.heap,a->world_map.objects,
        a->world_map.images,*a->world_map.image_count};
    (void)pharaoh_editor_route_remove_point_live(&c,empire_route(r),point);
}
static int32_t empire_route_last(void *d,PharaohEmpireRouteRecord *r) /* 0x004DD8D0 */
{(void)d;return pharaoh_editor_route_last_point(empire_route(r));}
static void empire_route_enable(void *d,PharaohEmpireRouteRecord *r,uint8_t value) /* 0x004DD900 */
{(void)d;pharaoh_editor_route_set_in_use(empire_route(r),value);}
static void empire_route_clear(void *d,PharaohEmpireRouteRecord *r) /* 0x004DD8E0 */
{(void)d;(void)pharaoh_editor_route_clear(empire_route(r));}
static int32_t empire_route_start(void *d,PharaohEmpireRouteRecord *r) /* 0x004DD910 */
{(void)d;return pharaoh_editor_route_start_object(empire_route(r));}
static int32_t empire_route_end(void *d,PharaohEmpireRouteRecord *r) /* 0x004DD920 */
{(void)d;return pharaoh_editor_route_end_object(empire_route(r));}
static void empire_route_cities(void *d,PharaohEmpireRouteRecord *r) /* 0x00407F90 */
{
    PharaohWindowsAdvisors *const a=d;
    (void)pharaoh_editor_route_bind_cities(empire_route(r),a->world_map.objects,a->world_map.images,
        *a->world_map.image_count);
}
/* 0x004264D0 over the advisors' popup: it returns to window 0x15. */
static void empire_popup(void *d,int32_t key,const void *callback,int32_t mode)
{
    PharaohWindowsAdvisors *const a=d;(void)callback; /* every caller passes 0x0051F780 */
    advisor_popup_open(a,(uint32_t)key,popup_no_operation,(uint32_t)mode);
}
static void empire_place_warning(void *d,int32_t text,int32_t flags) /* 0x004264D0 */
{empire_popup(d,text,NULL,flags);}
static uint8_t empire_food_valid(void *d) /* 0x00409820 */
{PharaohWindowsAdvisors *const a=d;return pharaoh_empire_editor_food_kinds_valid(a->world_map.objects)?1u:0u;}
static void empire_return(void *d) {world_map_hide(d);} /* 0x0040B590 outside window 1: 0x0040A090 */
static int32_t empire_free_route(void *d) /* 0x00407340 */
{PharaohWindowsAdvisors *const a=d;return pharaoh_native_empire_free_slot_00407340((uint8_t *)(void *)a->world_map.routes);}
static void empire_remove_object(void *d,int32_t index) /* 0x00442540 */
{
    PharaohWindowsAdvisors *const a=d;
    pharaoh_empire_hit_object_remove((PharaohEmpireHitObject *)(void *)a->world_map.objects,index);
}
static uint16_t empire_city_image(void *d,int32_t index) /* 0x004425C0 */
{
    PharaohWindowsAdvisors *const a=d;
    const PharaohEmpireImagesContext *const images=pharaoh_mission_scene_empire_images(a->scene);
    return (uint16_t)pharaoh_empire_object_city_image(a->world_map.objects,index,
        *images->scenario_rank,images->catalog);
}
static void empire_load(void *d,int32_t slot) /* 0x00444270 */
{
    PharaohWindowsAdvisors *const a=d;
    if(a->empire_load_slot!=NULL) a->empire_load_slot(a->empire_load_owner,slot);
    else empire_unhosted(a,1u<<2,"0x00444270 (empire file slot load; it rewrites Pharaoh2.emp)");
}
static PharaohEmpireEditorButtons empire_buttons_state(PharaohWindowsAdvisors *a)
{
    PharaohWindowsEditorCells *const e=pharaoh_windows_editor_cells();
    PharaohWindowsStartupHost *const h=a->host;
    return (PharaohEmpireEditorButtons){.button_parameter=&h->button_parameter,
        .object_count=&e->empire_next_object,.selected_object=&e->empire_object,
        .selected_image=&e->empire_image,.tool=&e->empire_tool,.new_object=&e->empire_route,
        .objects=(uint8_t *)(void *)a->world_map.objects,.placements=(uint8_t *)(void *)a->world_map.routes,
        .image_base=empire_tag(a,EmpireOrnamentFirstTag),.image_limit=empire_tag(a,EmpireOrnamentLastTag),
        .current_window=a->current_window,.redraw_requested=&h->graphics.redraw_requested,
        .no_operation=NULL,.user_data=a,.food_kinds_valid=empire_food_valid,.open_popup=empire_popup,
        .city_return=empire_return,.free_slot=empire_free_route,.remove_object=empire_remove_object,
        .update_hit_index=empire_next_object,.init_cities=empire_cities_init,
        .city_image=empire_city_image,.load_empire=empire_load};
}
static void empire_place(void *d,int32_t index,int32_t keep_primary) /* 0x00407620 */
{
    PharaohWindowsAdvisors *const a=d;
    PharaohWindowsStartupHost *const h=a->host;
    PharaohWindowsEditorCells *const e=pharaoh_windows_editor_cells();
    const PharaohMouseUpdateState *const m=&h->game_input->mouse;
    const PharaohEmpireImagesContext *const images=pharaoh_mission_scene_empire_images(a->scene);
    PharaohSavedSceneStorage *const s=empire_storage(a);
    const PharaohEmpireObjectPlaceContext c={.mouse_left=&m->left_button_down,
        .mouse_right=&m->left_button_released,.mouse_middle=&m->left_button_pressed,
        .mouse_x=&m->logical_x,.mouse_y=&m->logical_y,.inset_x=&world_inset_x,
        .inset_top=&world_inset_y,.inset_bottom=&world_inset_bottom,
        .window_width=&h->graphics.render_width,.window_height=&h->graphics.render_height,
        .objects=(uint8_t *)(void *)a->world_map.objects,
        .route_in_use=&((const PharaohEmpireCityRecord *)(const void *)s->view.empire_cities)->is_open,
        .placing_kind=&e->empire_add_kind,.placing_image=&e->empire_image,.warning_kind=&e->empire_tool,
        .ornament_base=empire_tag(a,EmpireOrnamentFirstTag),.ornament_max=empire_tag(a,EmpireOrnamentLastTag),
        .selected_object=&e->empire_object,.image_count=images->image_count,
        .image_records=(const uint8_t *)(const void *)images->images,
        .editing_secondary=&empire_metadata(a)->empire_expanded,.scroll_x=a->world_scroll.x,
        .scroll_y=a->world_scroll.y,.drag_state=&e->empire_route_dirty,
        .redraw=&h->graphics.redraw_requested};
    const PharaohEmpireObjectPlaceOperations o={.user_data=a,.show_warning=empire_place_warning,
        .rebuild_routes=empire_city_dimensions,.refresh_cities=empire_cities_init};
    pharaoh_empire_object_place(&c,&o,index,keep_primary);
}

/* ---- The button tables' actions ---------------------------------------- */
/* 0x004261D0 publishes the pressed button's parameter (0x00D3B198) first. */
static PharaohWindowsAdvisors *empire_action_begin(void *d)
{
    PharaohWindowsAdvisors *const a=d;
    a->host->button_parameter=a->generic_input.selected_primary_parameter;
    return a;
}
static void empire_tool_action(void *d) /* 0x00407370 */
{
    PharaohWindowsAdvisors *const a=empire_action_begin(d);
    const PharaohEmpireEditorButtons b=empire_buttons_state(a);
    pharaoh_empire_editor_tool(&b);
}
static void empire_load_action(void *d) /* 0x004074C0 */
{
    PharaohWindowsAdvisors *const a=empire_action_begin(d);
    const PharaohEmpireEditorButtons b=empire_buttons_state(a);
    pharaoh_empire_editor_load(&b);
}
/* The route and kind buttons work on a copy of their cells (0x005D2A30,
   0x0077591C, 0x005D2A2C, 0x00775928, 0x00775920, 0x00775924). */
static PharaohEditorCityRouteState empire_route_state(PharaohWindowsAdvisors *a)
{
    PharaohWindowsEditorCells *const e=pharaoh_windows_editor_cells();
    PharaohWindowsStartupHost *const h=a->host;
    PharaohEditorCityRouteState s={.routes=(PharaohEditorRoute *)(void *)a->world_map.routes,
        .cities=a->world_map.objects,.selected_route=e->empire_route,.selected_city=e->empire_object,
        .cursor_y=*a->globals.screen_height,.route_edit_active=e->empire_route_dirty,
        .empire_tool=e->empire_tool,.button_parameter=(uint32_t)h->button_parameter,
        .current_building_kind=e->empire_add_kind,.selected_image=e->empire_image,
        .current_screen=*a->current_window,.redraw_requested=h->graphics.redraw_requested,
        .user_data=a};
    for(int32_t i=0;i<EmpireModeImageTags;++i) s.mode_images[i]=*empire_tag(a,empire_mode_image_tags[i]);
    return s;
}
static void empire_route_publish(PharaohWindowsAdvisors *a,const PharaohEditorCityRouteState *s)
{
    PharaohWindowsEditorCells *const e=pharaoh_windows_editor_cells();
    PharaohWindowsStartupHost *const h=a->host;
    e->empire_route=s->selected_route;e->empire_object=s->selected_city;
    e->empire_route_dirty=s->route_edit_active;e->empire_tool=s->empire_tool;
    h->button_parameter=(int32_t)s->button_parameter;e->empire_add_kind=s->current_building_kind;
    e->empire_image=s->selected_image;*a->current_window=s->current_screen;
    h->graphics.redraw_requested=s->redraw_requested;
}
#define EMPIRE_ROUTE_ACTION(name,owner) \
    static void name(void *d) { \
        PharaohWindowsAdvisors *const a=empire_action_begin(d); \
        PharaohEditorCityRouteState s=empire_route_state(a); \
        owner(&s);empire_route_publish(a,&s); }
EMPIRE_ROUTE_ACTION(empire_route_kind_action,pharaoh_editor_route_toggle_kind)        /* 0x004081C0 */
EMPIRE_ROUTE_ACTION(empire_route_remove_action,pharaoh_editor_route_remove)           /* 0x004080E0 */
EMPIRE_ROUTE_ACTION(empire_add_kind_action,pharaoh_editor_route_select_mode_image)    /* 0x004081F0 */
#undef EMPIRE_ROUTE_ACTION
/* ---- The keypad 0x0E and the text lists over the empire map ----------- */
/* 0x00408120, the route number's completion: it validates the new route. */
static void empire_route_selected(void *d)
{
    PharaohWindowsAdvisors *const a=d;
    PharaohEditorCityRouteState s=empire_route_state(a);
    pharaoh_editor_route_selection_completed(&s);
    empire_route_publish(a,&s);
}
/* 0x00407D40, the spacing's completion: it resamples the selected route over
   the CRT heap. */
static void empire_route_spaced(void *d)
{
    PharaohWindowsAdvisors *const a=d;
    PharaohWindowsEditorCells *const e=pharaoh_windows_editor_cells();
    const PharaohRouteSpacingContext c={&a->host->crt.heap,a->world_map.objects,
        a->world_map.images,*a->world_map.image_count,
        (PharaohEditorRoute *)(void *)a->world_map.routes,&e->empire_route,&e->empire_route_dirty};
    pharaoh_editor_route_apply_spacing_live(&c);
}
/* 0x00403800 with the handler 0x00408120: its target is the selected route
   cell 0x005D2A30, for which the route state carries a copy. */
static void empire_route_number(void *d,int32_t x,int32_t y,int32_t *target,
    enum PharaohEditorRouteNumericHandler handler)
{
    PharaohWindowsAdvisors *const a=d;(void)target;(void)handler;
    pharaoh_windows_city_ui_editor_keypad(a->host,x,y,PHARAOH_EDITOR_NUMERIC_INT32,NULL,NULL,
        &pharaoh_windows_editor_cells()->empire_route,empire_route_selected,a);
}
/* 0x004038E0 with the handler 0x00407D40 over the route's spacing. */
static void empire_route_byte(void *d,int32_t x,int32_t y,uint8_t *target,
    enum PharaohEditorRouteNumericHandler handler)
{
    PharaohWindowsAdvisors *const a=d;(void)handler;
    pharaoh_windows_city_ui_editor_keypad(a->host,x,y,PHARAOH_EDITOR_NUMERIC_INT8,target,NULL,NULL,
        empire_route_spaced,a);
}
#define EMPIRE_KEYPAD_ACTION(name,owner) \
    static void name(void *d) { \
        PharaohWindowsAdvisors *const a=empire_action_begin(d); \
        PharaohEditorCityRouteState s=empire_route_state(a); \
        s.open_int32=empire_route_number;s.open_uint8=empire_route_byte; \
        owner(&s); \
        const uint8_t opened=*a->current_window,redraw=a->host->graphics.redraw_requested; \
        empire_route_publish(a,&s); \
        *a->current_window=opened;a->host->current_window_id=opened; \
        a->host->graphics.redraw_requested=(uint8_t)(redraw|s.redraw_requested); }
EMPIRE_KEYPAD_ACTION(empire_route_select_action,pharaoh_editor_route_open_selection) /* 0x00408190 */
EMPIRE_KEYPAD_ACTION(empire_route_spacing_action,pharaoh_editor_route_open_spacing)  /* 0x004080A0 */
#undef EMPIRE_KEYPAD_ACTION
/* 0x004084B0, the city route's completion: it clamps the route number. */
static void empire_city_route_clamped(void *d)
{
    PharaohWindowsAdvisors *const a=d;
    PharaohEditorCityRouteState s=empire_route_state(a);
    pharaoh_editor_city_route_clamp(&s);
}
static void empire_city_list(void *d,int32_t x,int32_t y,int32_t count,int32_t group,
    int32_t text_base,uint8_t *target8,int16_t *target16,int32_t *target32,int32_t use,
    int32_t target_kind,uint8_t keep_items,void *on_choose,uint8_t in_editor,int32_t rows,
    int32_t heading) /* 0x00403C00 */
{
    PharaohWindowsAdvisors *const a=d;(void)on_choose; /* the city rows pass none */
    const PharaohSelectionPopupRequest r={.x=x,.y=y,.count=count,.language_group=group,
        .first_text=text_base,.byte_destination=target8,.word_destination=target16,
        .dword_destination=target32,.post_action=use,.storage_width=target_kind,
        .preserve_mapping=keep_items,.alternate_mode=in_editor,.rows=rows,.disable_edges=heading};
    pharaoh_windows_editor_select_list_open(a->current_window,&r);
}
static void empire_city_number(void *d,int32_t x,int32_t y,int32_t width,uint8_t *target8,
    int16_t *target16,int32_t *target32,int32_t mode) /* 0x00403790 */
{
    PharaohWindowsAdvisors *const a=d;(void)mode; /* the city rows pass the plain mode */
    pharaoh_windows_city_ui_editor_keypad(a->host,x,y,width,target8,target16,target32,NULL,NULL);
}
/* 0x004038E0 with the completion 0x004084B0, the city rows' only one. */
static void empire_city_byte(void *d,int32_t x,int32_t y,uint8_t *target,
    PharaohEditorCityCompletion completion)
{
    PharaohWindowsAdvisors *const a=d;(void)completion;
    pharaoh_windows_city_ui_editor_keypad(a->host,x,y,PHARAOH_EDITOR_NUMERIC_INT8,target,NULL,NULL,
        empire_city_route_clamped,a);
}
static int32_t empire_trade_amount(void *d,int32_t city,int32_t resource) /* 0x00444A00 */
{return pharaoh_empire_object_trade_amount(((PharaohWindowsAdvisors *)d)->world_map.objects,city,resource);}
static int32_t empire_city_sells(void *d,int32_t city,int32_t resource) /* 0x00443000 */
{
    return (int32_t)pharaoh_empire_object_city_sells_resource(((PharaohWindowsAdvisors *)d)->world_map.objects,
        city,(uint32_t)resource);
}
static int32_t empire_city_buys(void *d,int32_t city,int32_t resource) /* 0x00443040 */
{
    return (int32_t)pharaoh_empire_object_city_buys_resource(((PharaohWindowsAdvisors *)d)->world_map.objects,
        city,(uint32_t)resource);
}
static void empire_permission_set(void *d,int32_t city,int32_t resource,int32_t value) /* 0x00444A40 */
{
    PharaohEditorPermissionState s={.records=(PharaohEditorPermissionRecord *)(void *)
        ((PharaohWindowsAdvisors *)d)->world_map.objects};
    pharaoh_editor_permission_set(&s,city,resource,value);
}
static PharaohEditorCityDetailState empire_city_state(PharaohWindowsAdvisors *a)
{
    PharaohWindowsEditorCells *const e=pharaoh_windows_editor_cells();
    PharaohWindowsStartupHost *const h=a->host;
    return (PharaohEditorCityDetailState){.cities=(PharaohEditorCityRecord *)(void *)a->world_map.objects,
        .selected_city=e->empire_object,.cursor_y=*a->globals.screen_height,
        .alternate_text=h->settings.classical_names,.selection_active=e->empire_route_dirty,
        .current_window=*a->current_window,.redraw_requested=h->graphics.redraw_requested,
        .select_list_open=empire_city_list,.numeric_show=empire_city_number,
        .numeric_show_int8=empire_city_byte,.resources=e->empire_trade_resources,
        .trade_amount=empire_trade_amount,.city_sells=empire_city_sells,.city_buys=empire_city_buys,
        .permission_set=empire_permission_set,.user_data=a};
}
#define EMPIRE_CITY_ACTION(name,owner) \
    static void name(void *d) { \
        PharaohWindowsAdvisors *const a=empire_action_begin(d); \
        PharaohEditorCityDetailState s=empire_city_state(a); \
        const uint8_t entry=*a->current_window; \
        owner(&s); \
        pharaoh_windows_editor_cells()->empire_route_dirty=s.selection_active; \
        if(*a->current_window==entry) *a->current_window=s.current_window; \
        a->host->current_window_id=*a->current_window; \
        if(s.redraw_requested) a->host->graphics.redraw_requested=1; }
EMPIRE_CITY_ACTION(empire_city_type_action,pharaoh_editor_city_cycle_type)              /* 0x004083F0 */
EMPIRE_CITY_ACTION(empire_city_name_action,pharaoh_editor_city_open_name)               /* 0x004082D0 */
EMPIRE_CITY_ACTION(empire_city_text_action,pharaoh_editor_city_open_text)               /* 0x00408340 */
EMPIRE_CITY_ACTION(empire_label_text_action,pharaoh_editor_city_open_alt_text)          /* 0x00408440 */
EMPIRE_CITY_ACTION(empire_city_route_action,pharaoh_editor_city_open_route)             /* 0x004084E0 */
EMPIRE_CITY_ACTION(empire_city_value_action,pharaoh_editor_city_open_value)             /* 0x004085B0 */
EMPIRE_CITY_ACTION(empire_invasion_path_action,pharaoh_editor_city_open_invasion_path)  /* 0x00408A00 */
EMPIRE_CITY_ACTION(empire_invasion_years_action,pharaoh_editor_city_open_invasion_years)/* 0x00408A60 */
/* The trade amounts window 0x24, which the city UI draws over the map. */
EMPIRE_CITY_ACTION(empire_city_resources_action,pharaoh_editor_city_show_resources)     /* 0x00408540 */
#undef EMPIRE_CITY_ACTION
/* The trade prices window 0x4E, which the city UI draws over the map. */
static void empire_prices_action(void *d) /* 0x0040CE60 */
{
    PharaohWindowsAdvisors *const a=empire_action_begin(d);
    PharaohSmallButtonState s={0};
    s.current_window=*a->current_window;
    pharaoh_small_button_open_editor_trade_prices(&s);
    *a->current_window=s.current_window;a->host->current_window_id=s.current_window;
    if(s.redraw_requested!=0) a->host->graphics.redraw_requested=1;
}
static void empire_sells_action(void *d) /* 0x00408610 */
{pharaoh_windows_city_ui_editor_resource_row(empire_action_begin(d)->host,EditorResourceRowSold);}
static void empire_buys_action(void *d) /* 0x00408840 */
{pharaoh_windows_city_ui_editor_resource_row(empire_action_begin(d)->host,EditorResourceRowBought);}
static void empire_buys_second_action(void *d) /* 0x00408920 */
{pharaoh_windows_city_ui_editor_resource_row(empire_action_begin(d)->host,EditorResourceRowSecond);}

/* The tables 0x005C3268 (tools, 15,h-116), 0x005C3348 (prices), 0x005C3418
   (routes), 0x005C33C0 (new object kind), 0x005C3DC0 (city), 0x005C3EC0
   (sold resources), 0x005C4048 (bought resources), 0x005C3E88 (invasion),
   0x005C3E68 (label) and the image arrows 0x005C8C60, read from the pinned
   executable; the panels sit at 223,h-114. */
static PharaohGenericButton empire_row(int16_t x1,int16_t y1,int16_t x2,int16_t y2,
    PharaohGenericButtonAction action,uint8_t trigger,int32_t parameter)
{
    return (PharaohGenericButton){.bounds={x1,y1,x2,y2},.left_action=action,
        .right_action=labor_no_action,.trigger=trigger,.primary_parameter=parameter};
}
static void empire_bind_tables(PharaohWindowsAdvisors *a)
{
    enum { Press=PHARAOH_GENERIC_BUTTON_TRIGGER_PRESS,Release=PHARAOH_GENERIC_BUTTON_TRIGGER_RELEASE };
    static const int32_t tool_parameters[EmpireToolCount]={1,2,3,4,14,15,0,8};
    for(int32_t i=0;i<EmpireToolCount;++i) {
        const int16_t x=(int16_t)(i<4?0:104),y=(int16_t)(30+20*(i%4));
        a->empire_tools[i]=empire_row(x,y,(int16_t)(x+100),(int16_t)(y+18),
            i==6?empire_load_action:empire_tool_action,(uint8_t)(i<2?Press:Release),tool_parameters[i]);
    }
    a->empire_prices=empire_row(8,80,128,100,empire_prices_action,Press,1);
    a->empire_route_rows[0]=empire_row(170,10,350,35,empire_route_select_action,Release,0);
    a->empire_route_rows[1]=empire_row(170,35,350,60,empire_route_kind_action,Release,0);
    a->empire_route_rows[2]=empire_row(170,60,350,85,empire_route_spacing_action,Release,0);
    a->empire_route_rows[3]=empire_row(170,85,350,110,empire_route_remove_action,Press,0);
    for(int16_t i=0;i<3;++i)
        a->empire_kind_rows[i]=empire_row(170,(int16_t)(8+25*i),350,(int16_t)(28+25*i),
            empire_add_kind_action,Press,i);
    a->empire_city_rows[0]=empire_row(170,2,350,22,empire_city_name_action,Release,0);
    a->empire_city_rows[1]=empire_row(370,2,550,22,empire_city_text_action,Release,0);
    a->empire_city_rows[2]=empire_row(70,2,170,22,empire_city_type_action,Press,0);
    a->empire_city_rows[3]=empire_row(230,27,280,47,empire_city_route_action,Release,0);
    a->empire_city_rows[4]=empire_row(300,27,400,47,empire_city_resources_action,Press,0);
    a->empire_city_rows[5]=empire_row(480,27,540,47,empire_city_value_action,Release,0);
    for(int16_t i=0;i<14;++i) {
        const int16_t x=(int16_t)(175+27*(i%7)),y=(int16_t)(52+28*(i/7));
        a->empire_sell_rows[i]=empire_row(x,y,(int16_t)(x+26),(int16_t)(y+26),empire_sells_action,Release,i);
    }
    for(int16_t i=0;i<16;++i) {
        const int16_t x=(int16_t)(300+30*(i%8)),y=(int16_t)(52+28*(i/8));
        a->empire_trade_rows[i]=empire_row(x,y,(int16_t)(x+26),(int16_t)(y+26),
            i<8?empire_buys_action:empire_buys_second_action,Release,i%8);
    }
    a->empire_invasion_rows[0]=empire_row(300,46,350,66,empire_invasion_path_action,Release,0);
    a->empire_invasion_rows[1]=empire_row(300,76,350,96,empire_invasion_years_action,Release,0);
    a->empire_label_row=empire_row(170,30,350,50,empire_label_text_action,Release,0);
    /* 0x005C8C60: previous, next, first, middle, last (0x004074E0). */
    const PharaohSquareButtonRecord squares[EmpireSquareCount]={
        {8,8,16,24,EmpireNoToken,0,0,0,4,1,0},{8,32,18,24,EmpireNoToken,0,0,0,4,0,0},
        {32,8,25,24,EmpireNoToken,0,0,0,4,2,0},{32,32,25,24,EmpireNoToken,0,0,0,4,3,0},
        {32,56,25,24,EmpireNoToken,0,0,0,4,4,0}};
    memcpy(a->empire_squares,squares,sizeof squares);
    a->empire_tables_bound=1;
}

/* Bind the editor cells into the window 0x14 owners and the input
   dispatcher's state 0x15; 0 while an owner is missing. */
static int32_t bind_empire_editor(PharaohWindowsAdvisors *a,const PharaohCameraScrollInput *scroll)
{
    PharaohWindowsStartupHost *const h=a->host;
    PharaohWindowsEditorCells *const e=pharaoh_windows_editor_cells();
    if(!bind_world_map(a)||h->city_ui==NULL||empire_metadata(a)==NULL||
       pharaoh_mission_scene_empire_images(a->scene)==NULL||
       !pharaoh_windows_city_ui_bind_panel_extensions(h,&a->resource_panel,&a->empire_page)) return 0;
    if(!a->empire_tables_bound) empire_bind_tables(a);
    const int32_t *const expanded=&empire_metadata(a)->empire_expanded;
    a->world_map.expanded=expanded;a->world_map.selected_object=&e->empire_object;
    a->world_map.selected_route=&e->empire_route;a->world_map.empire_tool=&e->empire_tool;
    a->world_hit.expanded_layout=expanded;
    a->empire_page.empire=&a->world_state;a->empire_page.empire_ops=&a->world_ops;
    a->empire_page.draw_empire_controls=empire_background_labels;
    a->empire_page.draw_empire_details=empire_background_details;
    a->empire_ops=(PharaohInputDispatchOps){.user=a,.focus=empire_focus,.layout=empire_layout,
        .buttons=empire_buttons,.square_buttons=empire_squares,.empire_scroll=empire_scroll,
        .empire_hit_refresh=empire_next_object,.empire_image_refresh=empire_city_dimensions,
        .object_edit_prepare=empire_place,.object_edit_pick=empire_pick,
        .object_trade_update=empire_trade_update,.object_trade_refresh1=empire_objects_start,
        .object_trade_refresh2=empire_city_kinds,.route_samples=empire_samples,
        .route_allocate=empire_allocate,.route_free=empire_free,.route_hit=empire_route_hit,
        .route_remove=empire_route_remove,.route_last=empire_route_last,
        .route_enable=empire_route_enable,.route_clear=empire_route_clear,
        .route_start_city=empire_route_start,.route_end_city=empire_route_end,
        .route_bind_cities=empire_route_cities};
    PharaohMouseUpdateState *const m=&h->game_input->mouse;
    PharaohInputDispatchPartial *const c=&a->empire_input;
    memset(c,0,sizeof *c);
    c->ops=&a->empire_ops;c->window=a->current_window;c->redraw=&h->graphics.redraw_requested;
    c->mouse_handled=&a->empire_scratch.mouse_handled;
    c->right_f8=&m->right_button_released;c->right_f7=&m->right_button_pressed;
    c->left_03=&m->left_button_pressed;c->left_04=&m->left_button_released;c->left_00=&m->left_button_down;
    c->pending_mode=&a->empire_scratch.pending_mode;c->scratch_20990=&a->empire_scratch.input_scratch;
    c->hover_header=&a->empire_scratch.hover[0];c->hover_middle=&a->empire_scratch.hover[1];
    c->hover_last=&a->empire_scratch.hover[2];
    c->hit_x=&a->empire_scratch.hit_x;c->hit_y=&a->empire_scratch.hit_y;
    c->mouse_x=&m->logical_x;c->mouse_y=&m->logical_y;
    c->origin_x=a->globals.origin_x;c->origin_y=a->globals.origin_y;
    c->width=a->globals.screen_width;c->height=a->globals.screen_height;
    c->focus_id=a->globals.focus;c->camera_input=scroll;
    c->empire_inset_x=&world_inset_x;c->empire_inset_y=&world_inset_y;
    c->empire_bottom_inset=&world_inset_bottom;
    c->empire_width=&h->graphics.render_width;c->empire_height=&h->graphics.render_height;
    c->empire_objects=a->world_map.objects;
    c->route_scroll_x=a->world_scroll.x;c->route_scroll_y=a->world_scroll.y;
    c->route_selected=&e->empire_route;c->route_drag=&e->empire_route_point;
    c->route_dirty=&e->empire_route_dirty;c->empire_edit_mode=&e->empire_tool;
    c->empire_edit_object=&e->empire_object;c->empire_edit_image=&e->empire_image;
    c->empire_edit_add_kind=&e->empire_add_kind;c->empire_edit_filter=&e->empire_next_object;
    c->empire_edit_delay=&e->empire_click_delay;c->routes=a->world_map.routes;
    c->route_image_count=(const int32_t *)(const void *)&h->loaded_libraries->next_image;
    c->route_images=h->sprite_images;
    c->route_controls[0]=a->empire_tools;c->route_controls[1]=&a->empire_prices;
    c->route_controls[2]=a->empire_route_rows;c->route_controls[3]=a->empire_kind_rows;
    c->route_controls[4]=a->empire_city_rows;c->route_controls[5]=a->empire_sell_rows;
    c->route_controls[6]=a->empire_trade_rows;c->route_controls[7]=a->empire_invasion_rows;
    c->route_type2=&a->empire_label_row;c->route_square=a->empire_squares;
    return 1;
}
static int32_t empire_editor_frame(PharaohWindowsAdvisors *a,const PharaohCameraScrollInput *scroll)
{
    PharaohWindowsStartupHost *const h=a->host;
    PharaohWindowsEditorCells *const e=pharaoh_windows_editor_cells();
    if(!bind_empire_editor(a,scroll)) {
        empire_unhosted(a,1u<<31,"window 0x15 (empire editor owners unbound)");
        return 0;
    }
    if(*a->current_window==WindowEditorEmpireWarning) {
        /* No draw: the warning 0x005344C0 stays over the frozen map. */
        pharaoh_input_dispatch_live(&a->empire_input);
        return 1;
    }
    if(h->graphics.redraw_requested!=0||a->shown==0) {
        a->shown=1;
        empire_editor_drawing=a;
        pharaoh_ui_empire_trade_window(&a->empire_page);
        empire_editor_drawing=NULL;
        h->graphics.redraw_requested=0;
    }
    pharaoh_empire_map_draw_live(&a->world_map);
    pharaoh_empire_window_draw_city_name(&a->world_state,&a->world_ops);
    empire_labels(a);
    empire_details(a);
    const int32_t panel_y=*a->globals.screen_height-EmpirePanelBottom;
    if((e->empire_tool==EmpireEditorToolObjects&&e->empire_add_kind==0)||
       (e->empire_tool==EmpireEditorToolObjectSelected&&a->world_map.objects[e->empire_object].kind==0))
        pharaoh_windows_city_ui_square_draw(h,EmpirePanelX,panel_y,a->empire_squares,EmpireSquareCount);
    pharaoh_input_dispatch_live(&a->empire_input);
    return 1;
}
/* The Kingdom button 0x0040B590 of the editor sidebar enters window 0x15
   through 0x00409FA0 with these cells. */
int32_t pharaoh_windows_advisors_message_video_input(PharaohWindowsAdvisors *a,
    int32_t mouse_x,int32_t mouse_y)
{
    if(a==NULL||a->current_window==NULL||!bind_message_dialog(a)) return 0;
    const PharaohMouseUpdateState *const mouse=&a->host->game_input->mouse;
    a->dialog_input.cursor_x=mouse_x;a->dialog_input.cursor_y=mouse_y;
    a->dialog_input.left_pressed=mouse->left_button_pressed;
    a->dialog_input.right_pressed=mouse->right_button_pressed;
    a->dialog_input.left_down=mouse->left_button_down;
    pharaoh_message_dialog_handle_controls_live(&a->dialog_controls); /* 004C7770 */
    a->host->current_window_id=*a->current_window;
    return 1;
}
void pharaoh_windows_advisors_empire_nudge(PharaohWindowsAdvisors *a,int32_t direction,
    int32_t step)
{
    if(a==NULL||a->current_window==NULL||a->scene==NULL||a->world_map.objects==NULL) return;
    PharaohWindowsEditorCells *const e=pharaoh_windows_editor_cells();
    if(e->empire_object<0) return;
    /* The records through their full-stride view: in use, the position
       and the expanded map's position (0x00784CB4). */
    PharaohEmpireHitObject *const o=
        &((PharaohEmpireHitObject *)(void *)a->world_map.objects)[e->empire_object];
    PharaohEmpireObjectPosition p={o->in_use,o->x,o->y,o->expanded_x,o->expanded_y};
    PharaohEmpireObjectNudgeState s={.current_window=*a->current_window,
        .empire_tool=(uint8_t)e->empire_tool,
        .expanded_layout=(uint8_t)(empire_metadata(a)->empire_expanded!=0),
        .selected_object=0,.objects=&p,.route_dragging=e->empire_route_dirty};
    pharaoh_editor_empire_nudge_object(&s,direction,(int16_t)step);
    o->x=p.x;o->y=p.y;o->expanded_x=p.expanded_x;o->expanded_y=p.expanded_y;
    e->empire_route_dirty=s.route_dragging; /* 0x005D2A2C */
}
void pharaoh_windows_advisors_bind_empire_load(PharaohWindowsAdvisors *a,
    void (*load)(void *owner,int32_t slot),void *owner)
{
    if(a!=NULL) {a->empire_load_slot=load;a->empire_load_owner=owner;}
}
void pharaoh_windows_advisors_editor_popup(void *advisors,int32_t message)
{
    if(advisors!=NULL) advisor_popup_open(advisors,(uint32_t)message,popup_no_operation,1u);
}
/* The panel origin 0x00F53F0C/0x00F53F08 the palace salary button 0x0040AD30 sets. */
void pharaoh_windows_advisors_panel_cells(PharaohWindowsAdvisors *a,int32_t **x,int32_t **y)
{
    *x=a!=NULL?&a->panel_x:NULL;*y=a!=NULL?&a->panel_y:NULL;
}
/* 0x004264D0 over the advisors' popup: the building info buttons open it. */
PharaohPopupWindowState *pharaoh_windows_advisors_popup(PharaohWindowsAdvisors *a)
{
    return a!=NULL?&a->popup:NULL;
}
void pharaoh_windows_advisors_change_tax(void *advisors,uint32_t token)
{
    PharaohWindowsAdvisors *const a=advisors;
    if(a==NULL) return;
    a->initialize_bound=pharaoh_windows_simulation_bind_advisors(a->simulation,&a->initialize);
    if(a->initialize_bound) finance_tax_action(a,token);
}
void pharaoh_windows_advisors_arm_popup(PharaohWindowsAdvisors *a)
{
    if(a==NULL) return;
    a->popup.current_window=*a->current_window;
    a->popup.origin_x=a->host->graphics.ui_origin_x;
    a->popup.origin_y=a->host->graphics.ui_origin_y;
}
void pharaoh_windows_advisors_show_popup(PharaohWindowsAdvisors *a)
{
    if(a==NULL||a->popup.current_window!=WindowPopup||*a->current_window==WindowPopup) return;
    *a->current_window=WindowPopup;
    a->host->graphics.redraw_requested=1;
    advisor_popup_active=1;a->shown=0;
}
/* 0x004C7F30 over the message dialog cells, or NULL before they exist. */
const PharaohMessageDialogLiveCloseContext *pharaoh_windows_advisors_dialog_close(
    PharaohWindowsAdvisors *a)
{
    if(a==NULL||a->current_window==NULL) return NULL;
    /* Mission start asks for the close cells before the first advisor frame
       has bound the window globals the dialog binding reads (fonts). */
    if(a->globals.fonts==NULL&&pharaoh_windows_city_ui_bind_window_draw(a->host,&a->draw))
        bind_draw(a);
    return bind_message_dialog(a)?&a->dialog_close:NULL;
}
const PharaohEditorCityRouteLiveContext *pharaoh_windows_advisors_editor_route(PharaohWindowsAdvisors *a)
{
    /* The advisor page cells bind_world_map reads (the cities 0x0077DE00). */
    if(a==NULL||!pharaoh_windows_city_ui_bind_window_draw(a->host,&a->draw)) return NULL;
    bind_draw(a);
    if(!bind_world_map(a)) return NULL;
    PharaohWindowsStartupHost *const h=a->host;
    PharaohWindowsEditorCells *const e=pharaoh_windows_editor_cells();
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    PharaohCityWarningContext *const warnings=pharaoh_windows_simulation_city_warnings(a->simulation);
    const uint32_t *const tutorial_counter=
        pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_TUTORIAL_COUNTER,4);
    PharaohSavedGameInitializeContext *const init=pharaoh_mission_scene_initialize(a->scene);
    PharaohMapViewPoint *const views=pharaoh_saved_scene_native_symbol(saved,
        PHARAOH_SCENE_NATIVE_EMPIRE_SLOT_VIEWS,40u*sizeof(PharaohMapViewPoint));
    /* 0x0040B590 is also the play-mode Kingdom button: its 0x00409FA0 tail
       reads the tutorial flags 0x007027B8, mission 0x00E38EA8, rules
       0x005794B0 and stores 20 into 0x00D3B17C. */
    const PharaohTutorialCompletionContext *const tutorial=
        pharaoh_windows_simulation_tutorial_completion(a->simulation);
    PharaohWindowsCityMessages *const messages=pharaoh_windows_simulation_city_messages(a->simulation);
    if(warnings==NULL||tutorial_counter==NULL||init->current_climate==NULL||views==NULL||
        tutorial==NULL||messages==NULL) return NULL;
    a->route_secondary_text.catalog=h->text_selection.catalog;
    a->empire_route_entry=(PharaohEditorCityRouteLiveContext){.editor_active=&h->editor_flag_605a3c,
        .custom_scenario=&h->settings.is_custom_scenario,.native_78d828=tutorial_counter,
        .display_mode=editor_route_display_mode(a),.current_window=a->current_window,
        .message_box=a->message_box,.message_box_operations=a->message_box_operations,
        .redraw=&h->graphics.redraw_requested,.native_5d2e88=&a->world_selected_route,
        .native_f53fdc=(uint32_t *)(void *)&a->world_marker_count,
        .city_map_kind=(uint32_t *)(void *)&e->empire_tool,
        .city_map_active=(uint32_t *)(void *)&e->empire_add_kind,
        .warnings=warnings,.scroll=&a->world_scroll,
        .selected_map_point=(const uint32_t *)(const void *)init->current_climate,
        .committed_map_point=&empire_metadata(a)->environment,.map_points=views,
        /* The 640x480 message box: 0x004CC110 (E20768) and 0x004CC160 (E20764). */
        .primary_text=&h->text_selection,.secondary_text=&a->route_secondary_text,
        .tutorial_flags=tutorial->flags,.selected_mission=tutorial->mission_id,
        .tutorial_rules=tutorial->rules,.tutorial=tutorial,
        .next_window=&messages->previous_window};
    return &a->empire_route_entry;
}

static int32_t advisors_frame_body(PharaohWindowsAdvisors *a,int32_t mouse_x,int32_t mouse_y,
    const PharaohCameraScrollInput *scroll)
{
    PharaohWindowsStartupHost *const h=a->host;
    if(!pharaoh_windows_city_ui_bind_window_draw(h,&a->draw)) return 0;
    bind_draw(a);
    if(*a->current_window==WindowSalary||*a->current_window==WindowSalaryFromInfo||
       *a->current_window==WindowDonate||*a->current_window==WindowGift)
        return request_dialog_frame(a);
    if(*a->current_window==WindowMessageDialog) return message_dialog_frame(a,mouse_x,mouse_y);
    if(*a->current_window==WindowBurialProvisions) return burial_dialog_frame(a);
    if(*a->current_window==WindowMissionWon) return victory_dialog_frame(a);
    if(*a->current_window==WindowCampaignTransition) return mission_end_transition_frame(a);
    if(*a->current_window==WindowMissionEnd) return mission_end_frame(a);
    if(*a->current_window==WindowWorldMap) return world_map_frame(a,scroll);
    if(*a->current_window==WindowEditorEmpireMap||*a->current_window==WindowEditorEmpireWarning)
        return empire_editor_frame(a,scroll);
    if(*a->current_window==WindowTradeRouteOpened) return trade_opened_frame(a);
    if(*a->current_window==WindowFestival) return festival_dialog_frame(a,mouse_x,mouse_y);
    if(*a->current_window==WindowHoldFestival) return hold_festival_frame(a,mouse_x,mouse_y);
    if(*a->current_window==WindowPopup) return popup_frame(a,mouse_x,mouse_y);
    if(*a->current_window==WindowResourceSettings) return resource_settings_frame(a,mouse_x,mouse_y);
    if(*a->current_window==WindowSummaryAdvice) {
        /* 4D71C0 case 0x4F: 0x00538050 alone over the page; no foreground; input:
           right click -> 7, else the advisor button of player+0x4768 when 6FDC88 enables it
           (its image tip 0x00425BC0 at +32,+272 from 40 plus the advisor). */
        PharaohScenarioPlayerRuntime *const p=advisor_player(a);
        if(!a->summary_bound||a->open.tutorial_advisors==NULL) return 0;
        if(h->graphics.redraw_requested!=0||a->shown==0) {
            a->shown=1;
            PharaohImageButtonRecord *table[13];
            for(int32_t i=0;i<13;++i) table[i]=&a->advice_buttons[i];
            (void)pharaoh_city_summary_advice_live(&a->summary,&a->requests,h->button_parameter,
                &p->advice_advisor,a->open.tutorial_advisors,table);
            h->graphics.redraw_requested=0;
        }
        const PharaohMouseUpdateState *const mouse=&h->game_input->mouse;
        if(mouse->right_button_released!=0) {
            *a->current_window=WindowAdvisors;h->graphics.redraw_requested=1;
            return 1;
        }
        const int32_t i=p->advice_advisor;
        if(i>=0&&i<13&&a->open.tutorial_advisors[i]!=0) {
            pharaoh_windows_city_ui_image_tooltip(h,a->panel_x+32,a->panel_y+272,
                &a->advice_buttons[i],1,i+40);
            a->input.cursor_x=mouse_x;a->input.cursor_y=mouse_y;
            a->input.left_pressed=mouse->left_button_pressed;
            a->input.right_pressed=mouse->right_button_pressed;
            a->input.left_down=mouse->left_button_down;
            a->input.user_data=a;a->input.dispatch=dispatch;
            (void)pharaoh_image_buttons_handle_mouse(a->panel_x+32,a->panel_y+272,
                &a->advice_buttons[i],1,27,&a->input);
        }
        return 1;
    }
    if(*a->current_window==WindowGodHelp) {
        /* 4D71C0 case 0x50: 0x00538850 alone over the page on screen; no foreground;
           input: right click -> 7. */
        if(h->graphics.redraw_requested!=0||a->shown==0) {
            a->shown=1;
            pharaoh_windows_city_ui_draw_god_help(h,&h->button_parameter,&a->panel_x,&a->panel_y);
            h->graphics.redraw_requested=0;
        }
        if(h->game_input->mouse.right_button_released!=0) {
            *a->current_window=WindowAdvisors;h->graphics.redraw_requested=1;
        }
        return 1;
    }
    /* Background 0x00520EA0 on a redraw request (cleared after it, as 4D71C0
       does), then the foreground 0x00521060, the help button and the page rows. */
    /* The opening frame's request is consumed by the city frame that ran the
       action, so the first window 7 frame also draws the background. */
    if(*a->current_window==WindowLaborPriority) {
        /* 4D71C0 case 0x2A: 520F40, 521080, 5215D0, 521800; foreground 5219C0;
           input: right click back to window 7, else the 5C4BB8 rows. */
        if(h->graphics.redraw_requested!=0||a->shown==0) {
            a->shown=1;
            pharaoh_advisor_frame_draw(&a->frame);
            pharaoh_labor_advisor_draw(&a->labor);
            pharaoh_labor_advisor_draw_categories(&a->labor);
            pharaoh_labor_priority_popup_draw(&a->labor);
            h->graphics.redraw_requested=0;
        }
        pharaoh_labor_priority_popup_draw_focus(&a->labor);
        if(h->game_input->mouse.right_button_released!=0) {
            *a->current_window=WindowAdvisors;h->graphics.redraw_requested=1;
            return 1;
        }
        if(a->initialize_bound) (void)labor_generic(a,a->priority_buttons,a->priority_limit+1);
        return 1;
    }
    if(h->graphics.redraw_requested!=0||a->shown==0) {
        a->shown=1;
        pharaoh_advisor_window_draw(&a->frame);
        h->graphics.redraw_requested=0;
    }
    ui_redraw_set(h,1); /* E38DC9 */
    pharaoh_window_advisors_draw_foreground(&a->open_ticks,&h->graphics.redraw_requested);
    a->draw.image_buttons(a->draw.user_data,a->panel_x,(a->panel_height-2)*16+a->panel_y,a->help,1);
    if(a->current_advisor==1) {
        pharaoh_windows_city_ui_square_draw(h,a->panel_x,a->panel_y,a->wage_arrows,2); /* 0x004256A0 */
        pharaoh_labor_advisor_draw_categories(&a->labor);
    }
    else if(a->current_advisor==2&&a->military.formations!=NULL&&a->draw.border_rect!=NULL)
        pharaoh_military_advisor_draw_foreground(&a->military);
    else if(a->current_advisor==3&&a->military.walkers!=NULL&&a->draw.border_rect!=NULL)
        pharaoh_navy_advisor_draw_foreground(&a->military); /* 0x00523BB0 */
    else if(a->current_advisor==4&&a->request.cities!=NULL)
        pharaoh_advisor_political_controls_live(&a->political); /* 0x00524840 */
    else if(a->current_advisor==5&&a->ratings_bound)
        pharaoh_tab_strip_draw_all(&a->rating_tabs); /* 0x004F7770 */
    else if(a->current_advisor==7&&a->population_bound)
        pharaoh_windows_city_ui_two_button_focus(h,&a->focus,&a->graph_previous_focus,
            &a->panel_x,&a->panel_y); /* 0x005271F0 */
    else if(a->current_advisor==12&&pharaoh_windows_city_ui_tax_arrows(h)!=NULL)
        pharaoh_windows_city_ui_square_draw(h,a->panel_x,a->panel_y,
            pharaoh_windows_city_ui_tax_arrows(h),2); /* 0x004D7D14 */
    else if(a->current_advisor==11&&a->religion_bound)
        pharaoh_info_draw_secondary_border(&a->festival_border); /* 0x005292B0 */
    else if(a->current_advisor==14&&a->monuments_bound)
        pharaoh_monument_provision_draw_live(&a->provisions); /* 0x0052B6D0 */
    else if(a->current_advisor==6&&a->resources_bound)
        pharaoh_resource_list_draw_live(&a->resource_list);
    ui_redraw_set(h,0); /* 0x004D82EF */
    /* Input, window 7 branch of 0x004D8310: tabs, help, right click. */
    const PharaohMouseUpdateState *const mouse=&h->game_input->mouse;
    a->input.cursor_x=mouse_x;a->input.cursor_y=mouse_y;
    a->input.left_pressed=mouse->left_button_pressed;
    a->input.right_pressed=mouse->right_button_pressed;
    a->input.left_down=mouse->left_button_down;
    a->input.user_data=a;a->input.dispatch=dispatch;
    /* 4DBF4E: tips 10.. for the tabs 5F8320 and 25 for the help 5C7B80. */
    pharaoh_windows_city_ui_image_tooltip(h,h->graphics.ui_origin_x,a->panel_y+0x1b0,
        a->tabs,ADVISOR_TABS,10);
    if(pharaoh_image_buttons_handle_mouse(h->graphics.ui_origin_x,a->panel_y+0x1b0,
        a->tabs,ADVISOR_TABS,0,&a->input)!=0) return 1;
    if(*a->current_window!=WindowAdvisors) return 1;
    pharaoh_windows_city_ui_image_tooltip(h,a->panel_x,(a->panel_height-2)*16+a->panel_y,
        a->help,1,25);
    if(pharaoh_image_buttons_handle_mouse(a->panel_x,(a->panel_height-2)*16+a->panel_y,
        a->help,1,4,&a->input)!=0) return 1;
    if(mouse->right_button_released!=0) { /* E38DF8 */
        *a->current_window=WindowCity;h->graphics.redraw_requested=1;
        advisor_player(a)->resource_list_filter=0;
        return 1;
    }
    if(a->current_advisor==1&&a->initialize_bound) {
        if(labor_generic(a,a->labor_rows,9)!=0) return 1;
        pharaoh_windows_city_ui_square_focus(h,a->panel_x,a->panel_y,a->wage_arrows,2,10);
        pharaoh_windows_city_ui_square_input(h,a->panel_x,a->panel_y,a->wage_arrows,2,
            labor_wage_action,a);
    }
    else if(a->current_advisor==6&&a->resources_bound) { /* 0x004DC24D */
        const int32_t rows=*a->resource_list.resource_count;
        const int32_t n=(rows>15?15:rows)+3;
        if(labor_generic(a,a->resource_rows,n)==0) {
            a->resource_scroll.input.mouse_x=&h->game_input->mouse.logical_x;
            a->resource_scroll.input.mouse_y=&h->game_input->mouse.logical_y;
            a->resource_scroll.input.mouse_active=&h->game_input->mouse.left_button_down;
            a->resource_scroll.input.redraw=&h->graphics.redraw_requested;
            (void)pharaoh_ui_player_list_scroll_click(&a->resource_scroll); /* 0x0055BB90 */
        }
    }
    else if((a->current_advisor==7&&a->population_bound)||a->current_advisor==4||
        (a->current_advisor==5&&a->ratings_bound)||
        (a->current_advisor==2&&a->military.formations!=NULL)||
        (a->current_advisor==3&&a->military.walkers!=NULL)||
        (a->current_advisor==11&&a->religion_bound)||(a->current_advisor==13&&a->summary_bound)||
        (a->current_advisor==14&&a->monuments_bound)) {
        static const uint8_t counts[15]={0,9,20,20,8,4,0,2,0,0,0,1,0,12,8};
        if(labor_generic(a,a->page_buttons[a->current_advisor],counts[a->current_advisor])!=0)
            return 1;
        if(a->current_advisor==11) (void)labor_generic(a,a->religion_gods,5);
    }
    else if(a->current_advisor==12&&a->initialize_bound&&
        pharaoh_windows_city_ui_tax_arrows(h)!=NULL) { /* 0x004DC459 */
        PharaohSquareButtonRecord *const tax=pharaoh_windows_city_ui_tax_arrows(h);
        pharaoh_windows_city_ui_square_focus(h,a->panel_x,a->panel_y,tax,2,10);
        pharaoh_windows_city_ui_square_input(h,a->panel_x,a->panel_y,tax,2,finance_tax_action,a);
    }
    return 1;
}
/* Mouse help after the window's input, as the frame 0x004D6B60 orders it. */
static void advisors_tooltip(PharaohWindowsAdvisors *a)
{
    PharaohWindowsStartupHost *const h=a->host;
    const PharaohEmpireCityTradeLive *const t=&a->world_trade;
    PharaohEmpireTradeTooltipView *trade=NULL;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    if(*a->current_window==WindowWorldMap&&t->objects!=NULL&&t->players!=NULL) {
        const PharaohScenarioPlayerRuntime *const player=
            (const PharaohScenarioPlayerRuntime *)(const void *)t->players+*t->current_player;
        const int16_t ra[3]={player->ra_trade_bonus_months, /* the Ra trade modifiers */
            player->ra_trade_penalty_months,player->ra_trade_minor_penalty_months};
        a->world_tip=(PharaohEmpireTradeTooltipView){.objects=t->objects,.cities=t->cities,
            .route_limits=t->limits,.selected_object=*t->selected_object,
            .selected_city=*t->selected_city,.screen_width=*t->screen_width,
            .screen_height=*t->screen_height,.mouse_x=h->game_input->mouse.logical_x,
            .mouse_y=h->game_input->mouse.logical_y,.ra_bonus=ra[0],.ra_penalty=ra[1],
            .ra_minor_penalty=ra[2],.text_width=t->text_width};
        trade=&a->world_tip;
    }
    PharaohWindowsEditorCells *const editor=pharaoh_windows_editor_cells();
    const int editor_map=(*a->current_window==WindowEditorEmpireMap||
        *a->current_window==WindowEditorEmpireWarning)&&a->empire_tables_bound;
    if(editor_map&&t->objects!=NULL) { /* 0x004C95D0 reads the editor's object */
        a->world_tip=(PharaohEmpireTradeTooltipView){.objects=t->objects,.cities=t->cities,
            .route_limits=t->limits,.selected_object=editor->empire_object,
            .screen_width=*t->screen_width,.screen_height=*t->screen_height,
            .mouse_x=h->game_input->mouse.logical_x,.mouse_y=h->game_input->mouse.logical_y,
            .text_width=t->text_width};
        trade=&a->world_tip;
    }
    const PharaohWindowsTooltipOwner owner={.focus=&a->focus,
        .advisor=(const int32_t *)(const void *)&a->current_advisor,
        .origin_x=&h->graphics.ui_origin_x,.origin_y=&h->graphics.ui_origin_y,.trade=trade,
        .empire_objects=t->objects,.selected_object=a->world_selected_object,
        .editor_object=&editor->empire_object,
        .editor_sold_rows=editor_map?a->empire_sell_rows:NULL,
        .editor_trade_rows=editor_map?a->empire_trade_rows:NULL,
        .gods=(const uint16_t *)(const void *)pharaoh_mission_scene_gods_enabled(a->scene),
        .players=(const uint8_t *)(const void *)saved->view.players,
        .current_player=(const int32_t *)(const void *)saved->view.current_player,
        .luxury=a->resources_bound?&a->luxury:NULL};
    pharaoh_windows_city_ui_tooltip_frame(h,&owner);
}
int32_t pharaoh_windows_advisors_frame(PharaohWindowsAdvisors *a,int32_t mouse_x,int32_t mouse_y,
    const PharaohCameraScrollInput *scroll)
{
    if(a==NULL) return 0;
    if(!pharaoh_windows_advisors_owns_window(*a->current_window)) {a->shown=0;return 0;}
    pharaoh_windows_city_ui_tooltip_input_prefix(a->host); /* 0x004D8310 prefix */
    const int32_t drawn=advisors_frame_body(a,mouse_x,mouse_y,scroll);
    if(drawn!=0) advisors_tooltip(a);
    return drawn;
}
