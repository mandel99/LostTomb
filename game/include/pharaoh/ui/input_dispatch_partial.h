#ifndef PHARAOH_INPUT_DISPATCH_PARTIAL_H
#define PHARAOH_INPUT_DISPATCH_PARTIAL_H
#include <stdint.h>
#include <stdbool.h>
#include "pharaoh/ui/generic_button_focus.h"
#include "pharaoh/assets/sprite_libraries.h"
#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/runtime/timed_window_transition.h"
#include "pharaoh/runtime/camera_scroll.h"
#include "pharaoh/runtime/smacker_window_video_start.h"
#include "pharaoh/ui/popup_message.h"
#include "pharaoh/ui/city_ingame_dispatch.h"
/* Complete input dispatcher owner of 004D8310. Adapters bind existing clean owners to the
   live globals; do not capture origin, cursor or scratch state permanently. */
typedef struct PharaohInputDispatchOps {
    void *user;
    int32_t (*focus)(void *,int32_t,int32_t,PharaohGenericButton *,int32_t,int32_t,int32_t); /* 426450 */
    int32_t (*layout)(void *,int32_t,int32_t,PharaohGenericButton *,int32_t,int32_t); /* 4D6740 */
    int32_t (*buttons)(void *,int32_t,int32_t,PharaohGenericButton *,int32_t); /* 4261D0 */
    int32_t (*image_buttons)(void *,int32_t,int32_t,PharaohImageButtonRecord *,int32_t); /* 425990 */
    int32_t (*square_buttons)(void *,int32_t,int32_t,PharaohSquareButtonRecord *,int32_t); /* 425C40 */
    int32_t (*menu_bar)(void *,const PharaohMenuBarFocusRecord *,int32_t); /* 425F20 */
    int32_t (*campaign_count)(void *); /* 41BB30 */
    void (*show_main_menu)(void *); /* 4CB6A0 */
    void (*clear_video_buffer)(void *); /* 4CF1C0 */
    void (*prepare_campaign_transition)(void *); /* 4C5A40 */
    void (*message_input)(void *); /* 4C7770 */
    void (*bink_end)(void *); /* 413420 */
    void (*building_info)(void *); /* 4F96E0 */
    void (*menu_bar_close)(void *); /* 426090 */
    void (*special_input)(void *); /* 4E1E10 */
    void (*event_editor_back)(void *); /* 448CF0 */
    int32_t (*high_scores_drag)(void *); /* 4C57D0 */
    void (*final_window_input)(void *); /* 41D310 */
    void (*text_input)(void *,int32_t); /* 4CC500 */
    void (*save_accept)(void *); /* 402720 */
    void (*settings_accept)(void *); /* 4099B0 */
    void (*save_scroll)(void *); /* 4029D0 */
    void (*event_scroll)(void *); /* 4483F0 */
    void (*image_tip)(void *,int32_t,int32_t,PharaohImageButtonRecord *,int32_t,int32_t); /* 425BC0 */
    void (*square_tip)(void *,int32_t,int32_t,PharaohSquareButtonRecord *,int32_t,int32_t); /* 425E80 */
    void (*square_draw)(void *,int32_t,int32_t,PharaohSquareButtonRecord *,int32_t); /* 4256A0 */
    int32_t (*player_drag)(void *); /* 5168E0 */
    int32_t (*player_count)(void *); /* 5165B0 */
    void (*player_back)(void *); /* 402BB0 */
    void (*player_menu)(void *); /* 4CB970 */
    uint32_t (*clock_ms)(void *); /* timeGetTime, IAT 0x0056F22C */
    void (*display_timeout)(void *); /* 402DE0 */
    void (*briefing_accept)(void *); /* 418220 */
    void (*mission_input)(void *); /* 419090 */
    void (*campaign_input)(void *); /* 418FE0 */
    uint8_t (*campaign_extra_available)(void *); /* 41B8F0 */
    void (*city_cursor)(void *); /* 405F80 */
    void (*city_sidebar_hover)(void *); /* 406190 */
    int32_t (*city_sidebar_input)(void *,int32_t); /* 4061E0 */
    void (*city_clear_overlay)(void *); /* 4E2AB0 */
    void (*city_order_1e)(void *); /* 40C440 */
    void (*city_order_49)(void *); /* 40C570 */
    void (*city_order_1f)(void *); /* 40BA40 */
    void (*city_order_20)(void *); /* 40B830 */
    void (*overlay_submenu)(void *); /* 409E40 */
    void (*walking_noop)(void *,int32_t); /* 51F780, native ignores stack argument */
    void (*mission_advance)(void *); /* 418640 */
    int32_t (*defeat_count)(void *); /* 4EA880 */
    PharaohGenericButton *(*defeat_buttons)(void *); /* 4EA8D0 */
    int32_t (*map_drag)(void *); /* 41F4D0 */
    int32_t (*map_image_count)(void *); /* 41E170 */
    PharaohImageButtonRecord *(*map_row_buttons)(void *); /* 41E100 */
    uint8_t (*map_difficulty_visible)(void *); /* 41E140 */
    PharaohImageButtonRecord *(*map_difficulty_buttons)(void *); /* 41E130 */
    PharaohGenericButton *(*map_toggle)(void *); /* 41E120 */
    int32_t (*map_generic_count)(void *); /* 41F210 */
    PharaohGenericButton *(*map_generic_buttons)(void *); /* 41E190 */
    void (*map_back)(void *); /* 41F650 */
    void (*empire_scroll)(void *,int32_t); /* 442730 */
    void (*empire_pick)(void *,int32_t *,int32_t *); /* 407A10 */
    int32_t (*empire_city_id)(void *,int32_t); /* 444920 */
    void (*empire_back)(void *); /* 409520 */
    int32_t (*top_menu_focus)(void *,const PharaohMenuBarFocusRecord *,int32_t); /* 426100 */
    int32_t (*top_menu_select)(void *,const PharaohMenuBarFocusRecord *,int32_t); /* 426030 */
    void (*tutorial_update)(void *); /* 417B40 */
    uint8_t (*rotate_input)(void *); /* 425840 */
    void (*top_menu_hover)(void *); /* 406250 */
    void (*top_menu_help)(void *); /* 4072C0 */
    int32_t (*select_legion)(void *); /* 40B630 */
    int32_t (*select_transport)(void *); /* 40B790 */
    int32_t (*select_warship)(void *); /* 40B6D0 */
    void (*construction_begin)(void *); /* 405C20 */
    void (*construction_drag)(void *); /* 405D90 */
    void (*construction_finish)(void *); /* 405E90 */
    int32_t (*construction_cancel)(void *); /* 405BA0 */
    void (*building_info_open)(void *); /* 4F7E50 */
    void (*advisor_scroll)(void *); /* 55BB90 */
    void (*empire_hit_refresh)(void *); /* 442500 */
    void (*empire_image_refresh)(void *); /* 4426C0 */
    void (*object_edit_prepare)(void *,int32_t,int32_t); /* 407620 */
    int32_t (*object_edit_pick)(void *); /* 407870 */
    void (*object_trade_update)(void *,int32_t); /* 442A40 */
    void (*object_trade_refresh1)(void *); /* 442EF0 */
    void (*object_trade_refresh2)(void *); /* 442F80 */
    /* Native path is a 32-bit pointer. Integration maps the token to host memory. */
    uint8_t *(*route_samples)(void *,uint32_t);
    uint32_t (*route_allocate)(void *,uint32_t); /* 561A1D */
    void (*route_free)(void *,uint32_t); /* 561A2B */
    int32_t (*route_hit)(void *,PharaohEmpireRouteRecord *,int32_t,int32_t,uint8_t *); /* 4DDBD0 */
    void (*route_remove)(void *,PharaohEmpireRouteRecord *,int32_t); /* 4DD930 */
    int32_t (*route_last)(void *,PharaohEmpireRouteRecord *); /* 4DD8D0 */
    void (*route_enable)(void *,PharaohEmpireRouteRecord *,uint8_t); /* 4DD900 */
    void (*route_clear)(void *,PharaohEmpireRouteRecord *); /* 4DD8E0 */
    int32_t (*route_start_city)(void *,PharaohEmpireRouteRecord *); /* 4DD910 */
    int32_t (*route_end_city)(void *,PharaohEmpireRouteRecord *); /* 4DD920 */
    void (*route_bind_cities)(void *,PharaohEmpireRouteRecord *); /* 407F90 */
} PharaohInputDispatchOps;
typedef struct PharaohInputDispatchPartial {
    const PharaohInputDispatchOps *ops;
    uint8_t *window,*redraw,*mouse_handled; /* 0x00E38DDA/CA/C9 */
    uint8_t *right_f8; /* 0x00E38DF8 */
    const uint8_t *right_f7,*left_03,*left_04; /* 0x00E38DF7,0x00E38E03,0x00E38E04 */
    int32_t *pending_mode,*scratch_20990,*hover_header,*hover_middle,*hover_last; /* 0x00E38E14,0x00E20990,0x007056A8/B0/B8 */
    int32_t *hit_x,*hit_y; /* 0x00E38E2C/28 */
    const int32_t *mouse_x,*mouse_y; /* 0x00E38E34/30 */
    const int32_t *origin_x,*origin_y,*width,*height; /* 0x00E38DA8/A4/B0/AC */
    int32_t *focus_id; /* 0x007056C8 */
    const int32_t *campaign_gate_a,*campaign_gate_b; /* 0x006FDC98,0x007027B0 */
    int32_t *transition_reset; /* 0x007028F4 */
    const int8_t *campaign_option; /* 0x00E38EA8 signed */
    const uint8_t *campaign_extra; /* 0x00E38EA9 */
    const int32_t *campaign_block; /* 0x00E38EBC */
    const int32_t *campaign_x,*campaign_y; /* 0x00F53DB8/B4 */
    const int32_t *editor_mode; /* 0x00605A3C */
    int32_t *editor_variant; /* 0x00605A38 */
    const int32_t *sidebar_mode,*sidebar_x,*collapsed_x; /* 0x00F53F78,0x00F53F64,0x00F53F60 */
    const int32_t *video_message_active,*bink_active; /* 0x00D3B180,0x006FDC54 */
    int32_t *input_20998; /* 0x00E20998 */
    uint8_t *video_exit; /* 0x00D3B43D */
    int32_t *video_system_state; /* 0x00F54118, aliases smacker->video_system_state */
    const int32_t *current_player,*player_limit; /* 0x00EAAC28,0x00E39080 */
    uint8_t *players; /* 0x00EA1870, stride 49D8 */
    const int32_t *panel_x,*panel_y,*dynamic_count; /* 0x00F53F0C/08,0x00F535C8 */
    /* Per-state relocated table pointers. Tables used by implemented branches:
       00=57BD88,17=57BE78,43=5C65D0,0A=5C2E20,56=5C2EB0,
       0B=5C3070,0C=5C3038,16=5C3368,19=5C5E20,18=5D9E20,
       1B=5C5EB0,46=5C6CD8,4B=5C6F08,1C=5C63D8,25=5C5CD0,
       24=5C3488,4E=5C3648,2C/4D=5C5468,2E=5C5680,54=5F8910. */
    PharaohGenericButton *generic[256];
    PharaohGenericButton *sidebar_button; /* 0x005C6CB8 */
    PharaohImageButtonRecord *campaign_images,*editor_images,*sidebar_images,*collapsed_images,*scores_images; /* 0x0057BE30,0x005C7760,0x005C7370,0x005C75B0,0x005E01D0 */
    PharaohSquareButtonRecord *square_45,*square_0b,*square_0c; /* 0x005C8EE8,0x005C8DF8,0x005C8D98 */
    const PharaohMenuBarFocusRecord *menu_normal,*menu_editor; /* 0x005C91F0,0x005C9230 */
    int32_t *button_parameter; /* 0x00D3B198 */
    const uint8_t *return_window; /* 0x00D3B1BC */
    const int32_t *list_count; /* 0x00605984 */
    const int32_t *campaign_panel_x,*campaign_panel_y; /* 0x006FDCA0/9C */
    const uint8_t *mission_extra; /* 0x007027A4 */
    const int32_t *display_started; /* 0x006057E8 */
    int32_t *selected_ship,*selected_transport; /* 0x00D05708/0C */
    PharaohImageButtonRecord *images_0d,*images_10,*images_27,*images_2b,*images_52,*images_2f; /* 0x005C79F0,0x005C7A80,0x005D9A48,0x005C7BC8,0x005C7C58,0x005F7EE0 */
    PharaohImageButtonRecord *campaign_back,*campaign_controls,*campaign_extra_button; /* 0x00579788,0x005C81B0,0x005797B0 */
    PharaohSquareButtonRecord *square_2d,*square_4c; /* 0x005C8D68,0x005C5768 */
    /* Further generic table slots: 0D/10=5C3118,27=5D9A90,2A=5C4BB8,
       2B=5C51A8,52=5C5288,2D=5C55B8,4C=5C5710,2F=5F7F28,
       30=5E0408,3E=5C68A8. */
    const PharaohTimedWindowTransitionContext *timed;
    const PharaohTimedWindowTransitionStartContext *timed_start;
    const PharaohPopupMessageState *popup;
    const PharaohPopupMessageOperations *popup_ops;
    PharaohSmackerWindowVideoState *smacker;
    const PharaohSmackerMovieOpenOperations *smacker_open;
    const PharaohSmackerWindowVideoStopOperations *smacker_stop;
    const char *logo,*intro,*credits; /* 0x005E1E18/08,0x005E1DF8 */
    const PharaohCityBuildMenuInputContext *build_menu;
    const PharaohCameraScrollInput *camera_input;
    const PharaohCameraScrollContext *camera;
    int32_t *focus_secondary,*focus_third; /* 0x007056C4/C0 */
    const int32_t *overlay_y,*overlay_row,*overlay_count,*overlay_open; /* 0x007056E8/D0/D8/DC */
    PharaohGenericButton *overlay_sub_buttons; /* 0x005C2D08 */
    const uint8_t *modal_return,*dialog_return; /* 0x00605980,0x00605958 */
    const int32_t *modal_x,*modal_y,*dialog_x,*dialog_y,*dialog_count; /* 0x00605974/70,0x00605954/4C/48 */
    int32_t *dialog_reset; /* 0x00605A58 */
    const uint8_t *victory_state; /* 0x00E38DD9 */
    const int32_t *map_kind; /* 0x00704DB0 */
    const uint8_t *player_option_enabled; /* 0x006FDC88 */
    PharaohImageButtonRecord *const *player_option_buttons; /* relocated pointers from 0x005F78F0 */
    const int32_t *trade_resource; /* 0x0060598C */
    PharaohGenericButton *trade_buttons[4]; /* 6034E0/3520/3540/3560 */
    PharaohSquareButtonRecord *trade_squares[2]; /* 6035B0/3580 */
    PharaohImageButtonRecord *trade_images,*images_26; /* 0x006035E0,0x005C7D60 */
    PharaohImageButtonRecord *empire_images[3]; /* 5C7CE8/7D10/7D38 */
    const int32_t *empire_inset_x,*empire_inset_y,*empire_bottom_inset; /* 0x005D2A18/1C/20 */
    const int32_t *empire_width,*empire_height; /* 0x00E38D9C/98 */
    int32_t *empire_object,*empire_marker,*empire_city; /* 0x00784F14,0x005D2E88,0x00784F18 */
    const PharaohEmpireObjectRecord *empire_objects; /* 0x0077F748 */
    const PharaohEmpireCityRecord *empire_cities; /* 0x0077DE00 */
    int32_t *city_input_reset,*city_selection_reset; /* 0x00E94E14,0x00605994 */
    const int32_t *top_menu_hover_index,*city_tile_selected; /* 0x0070569C,0x00BCA2C4 */
    const uint8_t *left_00; /* 0x00E38E00 */
    PharaohGenericButton *editor_dialog; /* 0x005763D8 */
    PharaohSquareButtonRecord *editor_dialog_square; /* 0x005C8EB8 */
    PharaohImageButtonRecord *city_top_images,*city_bottom_images,*collapsed_top_images; /* 0x005C7300/7980/7348 */
    const int32_t *advisor_kind,*panel_height_blocks,*advisor_rows; /* 0x00605A44,0x00F53F00,0x00F53E6C */
    PharaohImageButtonRecord *advisor_tabs,*advisor_close; /* 0x005F8320,0x005C7B80 */
    PharaohGenericButton *advisor_buttons[15]; /* per advisor ID */
    PharaohGenericButton *advisor_extra; /* 0x005C59E8 */
    PharaohSquareButtonRecord *advisor_square_1,*advisor_square_12; /* 0x005C8D08,0x005C8D38 */
    const int32_t *route_scroll_x,*route_scroll_y; /* 0x00775910/0C */
    int32_t *route_selected,*route_drag,*route_dirty; /* 0x005D2A30,0x005E1DB0,0x005D2A2C */
    int32_t *empire_edit_mode,*empire_edit_object,*empire_edit_image; /* 0x00775928/1C/24 */
    const int32_t *empire_edit_add_kind,*empire_edit_filter; /* 0x00775920/18 */
    int32_t *empire_edit_delay; /* 0x00E38DDC */
    PharaohEmpireRouteRecord *routes; /* 0x00776FB0 */
    const int32_t *route_image_count; /* 126517C */
    const PharaohSpriteImageRecord *route_images; /* 10D69F8 */
    PharaohGenericButton *route_controls[8]; /* 5C3268/3348/3418/33C0/3DC0/3EC0/4048/3E88 */
    PharaohGenericButton *route_type2; /* 0x005C3E68 */
    PharaohSquareButtonRecord *route_square; /* 0x005C8C60 */
} PharaohInputDispatchPartial;
/* Compatibility name retained. All 256 selector values execute the native common entry. */
bool pharaoh_input_dispatch_partial(const PharaohInputDispatchPartial *c);
/* True for explicit native selectors; false for native default/no-op selectors.
   The dispatcher itself executes the common prologue for either value. */
bool pharaoh_input_dispatch_partial_supports(uint8_t window);
void pharaoh_input_dispatch_live(const PharaohInputDispatchPartial *c);
#endif
