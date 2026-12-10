#ifndef PHARAOH_UI_FOREGROUND_DISPATCH_LIVE_H
#define PHARAOH_UI_FOREGROUND_DISPATCH_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/commerce/empire_queries.h"
#include <stddef.h>
/* Typed native-argument adapters; bind canonical owner contexts through user. */
typedef struct PharaohForegroundDispatchOperations {
    void *user;
    void (*image_buttons)(void *,int32_t,int32_t,PharaohImageButtonRecord *,int32_t); /* 00425730 */
    void (*square_buttons)(void *,int32_t,int32_t,const PharaohSquareButtonRecord *,int32_t); /* 004256A0 */
    void (*video_blit)(void *,void *); /* 00413470 */
    void (*editor_preview_draw)(void *); /* 004138D0 */
    void (*fast_forward_note_draw)(void *); /* 00414C40 */
    void (*front_menu_draw)(void *); /* 004180C0 */
    void (*mission_briefing_draw_scroll)(void *); /* 00418F70 */
    void (*mission_choice_draw_markers)(void *); /* 00419140 */
    void (*victory_dialog_draw_foreground)(void *); /* 00419DB0 */
    uint8_t (*campaign_has_choices)(void *); /* 0041B8F0 */
    int32_t (*campaign_menu_image_button_count)(void *); /* 0041BB30 */
    void (*campaign_menu_draw)(void *); /* 0041BE10 */
    void (*cheat_input_draw)(void *); /* 0041D210 */
    PharaohImageButtonRecord * (*map_selection_row_buttons)(void *); /* 0041E100 */
    PharaohImageButtonRecord * (*map_selection_image_buttons)(void *); /* 0041E130 */
    uint8_t (*map_selection_difficulty_buttons_visible)(void *); /* 0041E140 */
    int32_t (*map_selection_image_button_count)(void *); /* 0041E170 */
    void (*map_selection_draw_list)(void *); /* 0041F220 */
    void (*menu_dropdown_draw)(void *); /* 00425430 */
    void (*popup_message_draw_foreground)(void *); /* 00425640 */
    int32_t (*handle_button_mouse)(void *,int32_t,int32_t,PharaohGenericButton *,int32_t); /* 004261D0 */
    int32_t (*get_button_focus)(void *,int32_t,int32_t,PharaohGenericButton *,int32_t,int32_t,int32_t); /* 00426450 */
    void (*placement_cost_draw)(void *); /* 0043E1A0 */
    void (*editor_event_list_draw)(void *); /* 00448640 */
    void (*event_editor_draw)(void *); /* 0044AAF0 */
    void (*high_scores_draw_background)(void *); /* 004C5660 */
    void (*message_dialog_draw)(void *); /* 004C7340 */
    void (*tooltip_draw_composed_text_box)(void *); /* 004CAF10 */
    void (*main_menu_draw_foreground)(void *); /* 004CB5A0 */
    int32_t (*layout_buttons)(void *,int32_t,int32_t,PharaohGenericButton *,int32_t,int32_t); /* 004D6740 */
    void (*city_render_current_view)(void *); /* 004DDDC0 */
    void (*city_message_queue_process)(void *); /* 004E1320 */
    void (*message_list_draw_messages)(void *); /* 004E1A50 */
    void (*windows_debug_frame_update)(void *); /* 004E61F0 */
    void (*tab_strip_draw_all)(void *); /* 004F7770 */
    void (*building_info_live_draw_foreground)(void *); /* 004F94A0 */
    int32_t (*building_order_count)(void *); /* 005027B0 */
    void (*building_info_draw_advisor_buttons)(void *); /* 00515BF0 */
    void (*festival_window_draw_foreground)(void *); /* 00516210 */
    int32_t (*player_selection_image_button_count)(void *); /* 005165B0 */
    void (*player_selection_draw_foreground)(void *); /* 00516720 */
    void (*front_menu_open_player_selection)(void *); /* 00516BB0 */
    void (*sidebar_draw_buttons)(void *); /* 0051EC90 */
    void (*sidebar_draw_caption)(void *,int32_t,int32_t); /* 0051ED30 */
    void (*sidebar_draw_minimap)(void *,int32_t); /* 0051EFB0 */
    void (*city_draw_mission_status)(void *); /* 0051F790 */
    void (*city_sidebar_slide)(void *); /* 0051FD60 */
    void (*city_build_popup_draw_foreground)(void *); /* 00520000 */
    void (*city_overlay_menu_draw)(void *); /* 005208F0 */
    void (*name_input_draw)(void *); /* 00520B90 */
    void (*name_list_draw)(void *); /* 00520D00 */
    void (*advisors_draw)(void *); /* 00521060 */
    void (*labor_advisor_draw_categories)(void *); /* 005215D0 */
    void (*labor_priority_popup_draw_focus)(void *); /* 005219C0 */
    void (*military_advisor_draw_foreground)(void *); /* 00522A60 */
    void (*navy_advisor_draw_foreground)(void *); /* 00523BB0 */
    void (*advisor_four_draw)(void *); /* 00524840 */
    void (*salary_draw)(void *); /* 00524E20 */
    void (*donate_draw)(void *); /* 005253C0 */
    void (*gift_draw)(void *); /* 00525720 */
    void (*advisor_seven_draw)(void *); /* 005271F0 */
    void (*advisor_eleven_draw)(void *); /* 005292B0 */
    void (*festival_dialog_draw)(void *); /* 00529530 */
    void (*provision_draw)(void *); /* 0052B6D0 */
    void (*empire_background_draw)(void *); /* 0052D4D0 */
    void (*empire_window_draw_city_name)(void *); /* 0052D940 */
    void (*empire_editor_mode_draw)(void *); /* 0052E6F0 */
    void (*empire_editor_info_draw)(void *); /* 0052EC50 */
    void (*empire_map_draw)(void *); /* 0052F8B0 */
    void (*editor_start_year_draw)(void *); /* 005305E0 */
    void (*editor_flood_draw)(void *); /* 00530780 */
    void (*numeric_input_draw)(void *,int32_t,int32_t); /* 005309B0 */
    void (*select_list_draw)(void *,int32_t,int32_t,int32_t); /* 00530D70 */
    void (*display_options_draw)(void *); /* 00531190 */
    void (*game_options_draw)(void *); /* 00531480 */
    void (*difficulty_options_draw)(void *); /* 00531BE0 */
    void (*speed_options_draw)(void *); /* 00531CC0 */
    void (*sound_options_draw)(void *); /* 00531EF0 */
    void (*file_dialog_draw)(void *); /* 00532340 */
    void (*map_file_dialog_draw)(void *); /* 005325F0 */
    void (*editor_settings_draw)(void *); /* 00532920 */
    void (*editor_allowed_buildings_draw)(void *); /* 00532FE0 */
    void (*editor_win_criteria_draw)(void *); /* 00533470 */
    void (*editor_sidebar_text_draw)(void *); /* 00533E70 */
    void (*editor_trade_amounts_draw)(void *); /* 00534320 */
    void (*display_confirm_draw)(void *); /* 005345A0 */
    void (*debug_city_draw)(void *); /* 00534610 */
    void (*debug_evolution_draw)(void *); /* 00534DF0 */
    void (*debug_building_draw)(void *); /* 00535080 */
    void (*debug_walker_draw)(void *); /* 00536120 */
    void (*editor_gods_window_draw)(void *); /* 00537260 */
    void (*editor_monuments_draw)(void *); /* 005374A0 */
    void (*burial_provisions_draw)(void *); /* 00537A50 */
    void (*editor_trade_prices_draw)(void *); /* 00537CF0 */
    void (*smacker_video_draw)(void *,int32_t); /* 00538FA0 */
    void (*resource_overview_draw)(void *); /* 0055A0E0 */
    void (*resource_settings_draw)(void *,int32_t); /* 0055AD30 */
    void (*stream_play)(void *,const char *,uint32_t,uint32_t); /* 0055F449 */
    int32_t (*stream_is_playing)(void *,uint32_t); /* 0055F5A1 */
} PharaohForegroundDispatchOperations;
typedef struct PharaohForegroundDispatchLive {
    const PharaohWindowGlobals *g;
    const PharaohForegroundDispatchOperations *ops;
    const uint8_t *window; /* 0x00E38DDA */
    uint8_t *ui_redraw; /* 0x00E38DC9 */
    const uint8_t *music_enabled,*fast_forward_note,*victory_state,*mission_choice; /* 0x00E38E64,0x00E3908C,0x00E38DD9,0x007027A4 */
    uint8_t *right_released; /* 0x00E38DF8 */
    const int32_t *digital_ok,*editor_active,*editor_preview,*city_view_width; /* 0x00F55B88,0x00605A3C,0x00605A38,0x00F53F64 */
    const int32_t *dialog_video,*tooltip_window; /* 0x00D3B180,0x00D3A6C4 */
    void *const *video_player; /* 0x006FDC54 */
    const char *setup_music; /* 0x005761AC */
    const int32_t *orders_shown,*building_id,*order_count,*building_kind,*building_x,*building_y,*building_height; /* 0x00EADCC0,0x00EADD6C,0x00F53DD8,0x00EADD50,0x00EADD90,0x00EADD8C,0x00EADD84 */
    const uint32_t *order_types; /* 0x00F53E70,36 entries */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *sound_animation,*speed_animation; /* 0x00F53F1C,0x00F53F20 */
    const int32_t *empire_mode,*empire_object_mode,*empire_selected; /* 0x00775928,0x00775920,0x0077591C */
    const PharaohEmpireObjectRecord *empire_objects; /* 0x0077F748 */
    const int32_t *numeric_x,*numeric_y,*list_x,*list_y,*list_rows; /* 0x00605974,0x00605970,0x00605954,0x0060594C,0x00605950 */
    const int32_t *advisor,*current_player,*trade_resource; /* 0x00605A44,0x00EAAC28,0x0060598C */
    const uint8_t *players; /* 0x00EA1870, stride 49D8 */
    const int32_t *briefing_x,*briefing_y,*display_mode; /* 0x006FDCA0,0x006FDC9C,0x00E38E68 */
    PharaohImageButtonRecord *mission_buttons; /* 0x0057BE30 */
    PharaohImageButtonRecord *building_buttons; /* 0x005C7B10 */
    PharaohImageButtonRecord *empire_help; /* 0x005C7CE8 */
    PharaohImageButtonRecord *empire_exit; /* 0x005C7D10 */
    PharaohImageButtonRecord *empire_advisors; /* 0x005C7D38 */
    PharaohImageButtonRecord *city_intro; /* 0x005C7D60 */
    PharaohImageButtonRecord *advisor_help; /* 0x005C7B80 */
    PharaohImageButtonRecord *resource_buttons; /* 0x006035E0 */
    PharaohImageButtonRecord *festival_buttons; /* 0x005C7BC8 */
    PharaohImageButtonRecord *hold_festival_buttons; /* 0x005C7C58 */
    PharaohImageButtonRecord *accept_button; /* 0x00579788 */
    PharaohImageButtonRecord *difficulty_buttons; /* 0x005C81B0 */
    PharaohImageButtonRecord *back_button; /* 0x005797B0 */
    PharaohImageButtonRecord *player_buttons; /* 0x005F7EE0 */
    PharaohImageButtonRecord *high_scores; /* 0x005E01D0 */
    const PharaohSquareButtonRecord *preview_arrows; /* 0x005C8EB8 */
    const PharaohSquareButtonRecord *sound_arrows; /* 0x005C8DF8 */
    const PharaohSquareButtonRecord *speed_arrows; /* 0x005C8D98 */
    const PharaohSquareButtonRecord *empire_arrows; /* 0x005C8C60 */
    const PharaohSquareButtonRecord *labor_arrows; /* 0x005C8D08 */
    const PharaohSquareButtonRecord *advisor_twelve_arrows; /* 0x005C8D38 */
    const PharaohSquareButtonRecord *export_arrows; /* 0x00603580 */
    const PharaohSquareButtonRecord *import_arrows; /* 0x006035B0 */
    const PharaohSquareButtonRecord *donate_arrows; /* 0x005C8D68 */
    PharaohGenericButton *name_button,*name_list_buttons; /* 0x005C5AF8,0x005C4358 */
} PharaohForegroundDispatchLive;
void pharaoh_foreground_dispatch_live(const PharaohForegroundDispatchLive *c); /* 004D75D0 */
#endif
