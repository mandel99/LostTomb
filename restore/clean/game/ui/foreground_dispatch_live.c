#include "pharaoh/ui/foreground_dispatch_live.h"
#include "pharaoh/core/integer_clamp.h"
#include "pharaoh/core/static_objects.h"
#include "pharaoh/runtime/platform_measure_speed.h"
static int32_t add(int32_t x,int32_t y){return (int32_t)((uint32_t)x+(uint32_t)y);}
static int32_t mul16(int32_t x){return (int32_t)((uint32_t)x*16u);}
static int16_t trade_order(const PharaohForegroundDispatchLive *c){
    const uint8_t *p=c->players+(size_t)*c->current_player*0x49d8u+0x2826+2u*(unsigned)*c->trade_resource;
    return (int16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));
}
#define X (*c->g->origin_x)
#define Y (*c->g->origin_y)
#define PX (*c->g->panel_x)
#define PY (*c->g->panel_y)
#define SCREEN_W (*c->g->screen_width)
#define H (*c->g->screen_height)
#define REDRAW (*c->ui_redraw)
#define IMG(x,y,table,n) o->image_buttons(u,(x),(y),c->table,(n))
#define ARR(x,y,table,n) o->square_buttons(u,(x),(y),c->table,(n))
void pharaoh_foreground_dispatch_live(const PharaohForegroundDispatchLive *c){
    const PharaohForegroundDispatchOperations *o=c->ops; void *u=o->user;
    int32_t count,x,y,focus;
    switch(*c->window){
    case 0:
        if(*c->digital_ok && !o->stream_is_playing(u,0) && *c->music_enabled) o->stream_play(u,c->setup_music,0,0);
        pharaoh_actor_walking_no_operation();o->front_menu_draw(u);break;
    case 0x17:
        o->campaign_menu_draw(u);count=o->campaign_menu_image_button_count(u);if(count){REDRAW=1;IMG(X,Y,mission_buttons,count);}break;
    case 0x3f:o->popup_message_draw_foreground(u);break;
    case 1:
        if(!*c->editor_active){
            o->city_render_current_view(u);o->sidebar_draw_buttons(u);o->sidebar_draw_caption(u,0,add(*c->city_view_width,11));o->sidebar_draw_minimap(u,0);o->city_draw_mission_status(u);
            o->placement_cost_draw(u);o->debug_city_draw(u);o->debug_evolution_draw(u);o->debug_building_draw(u);o->debug_walker_draw(u);o->city_message_queue_process(u);o->windows_debug_frame_update(u);
        }else{
            if(!*c->editor_preview)o->city_render_current_view(u);else{o->editor_preview_draw(u);ARR(add(X,12),add(Y,40),preview_arrows,2);}
            o->sidebar_draw_minimap(u,0);o->editor_sidebar_text_draw(u);o->debug_building_draw(u);
        }break;
    case 3:o->city_render_current_view(u);o->menu_dropdown_draw(u);break;
    case 0x11:o->message_list_draw_messages(u);break;
    case 6:o->city_render_current_view(u);o->city_build_popup_draw_foreground(u);break;
    case 8:o->city_render_current_view(u);o->city_overlay_menu_draw(u);break;
    case 5:o->message_dialog_draw(u);break;
    case 0x13:o->smacker_video_draw(u,0);if(*c->dialog_video)o->message_dialog_draw(u);break;
    case 0x4a:if(*c->video_player)o->video_blit(u,*c->video_player);break;
    case 0x23:if(*c->tooltip_window==1)o->city_render_current_view(u);o->tooltip_draw_composed_text_box(u);break;
    case 9:
        REDRAW=1;o->building_info_live_draw_foreground(u);
        if(*c->orders_shown){
            int16_t type=c->buildings[*c->building_id].building_type;
            if(type==0x48||type==0xc1)count=o->building_order_count(u);
            else if(type==0x46||type==0xbe){count=0;for(int i=0;i<36;i++)if(pharaoh_native_type_is_supported_005013a0(c->order_types[i]))++count;}
            else count=*c->order_count;
            y=count?add(mul16(add(pharaoh_int32_divide_round_up((int32_t)((uint32_t)count*4),3),7)),-8):0x1b0;
            IMG(*c->building_x,y,building_buttons,2);
        }else{
            int32_t kind=*c->building_kind;
            IMG(*c->building_x,add(add(mul16(*c->building_height),*c->building_y),-40),building_buttons,2);
            if(kind!=5&&kind!=6&&*c->building_kind==2)o->building_info_draw_advisor_buttons(u);
        }break;
    case 2:o->city_sidebar_slide(u);break;
    case 0xa:o->display_options_draw(u);break;
    case 0x56:o->game_options_draw(u);break;
    case 0x45:o->difficulty_options_draw(u);break;
    case 0xb:o->sound_options_draw(u);if(*c->sound_animation>20)ARR(add(X,208),add(Y,60),sound_arrows,8);break;
    case 0xc:o->speed_options_draw(u);if(*c->speed_animation>20)ARR(add(X,128),add(Y,40),speed_arrows,4);break;
    case 0xd:o->file_dialog_draw(u);break;
    case 0x10:o->map_file_dialog_draw(u);break;
    case 0x16:o->editor_start_year_draw(u);break;
    case 0x19:o->editor_flood_draw(u);break;
    case 0x18:o->event_editor_draw(u);break;
    case 0x1b:o->editor_allowed_buildings_draw(u);break;
    case 0x27:o->editor_event_list_draw(u);break;
    case 0x46:o->editor_gods_window_draw(u);break;
    case 0x4b:o->editor_monuments_draw(u);break;
    case 0x1c:o->editor_win_criteria_draw(u);break;
    case 0x25:o->editor_settings_draw(u);break;
    case 0x24:o->editor_trade_amounts_draw(u);break;
    case 0x4e:o->editor_trade_prices_draw(u);break;
    case 0x14:
        REDRAW=1;o->empire_map_draw(u);o->empire_background_draw(u);o->empire_window_draw_city_name(u);
        IMG(20,add(H,-44),empire_help,1);IMG(add(SCREEN_W,-44),add(H,-44),empire_exit,1);IMG(24,add(H,-110),empire_advisors,1);break;
    case 0x15:
        o->empire_map_draw(u);o->empire_window_draw_city_name(u);o->empire_editor_mode_draw(u);o->empire_editor_info_draw(u);pharaoh_actor_walking_no_operation();
        if((*c->empire_mode==1&&!*c->empire_object_mode)||(*c->empire_mode==2&&!c->empire_objects[*c->empire_selected].kind))ARR(223,add(H,-114),empire_arrows,5);
        break;
    case 0x26:REDRAW=1;IMG(X,Y,city_intro,2);break;
    case 0xe:o->numeric_input_draw(u,*c->numeric_x,*c->numeric_y);break;
    case 0xf:case 0x48:o->select_list_draw(u,*c->list_x,*c->list_y,*c->list_rows);break;
    case 7:
        REDRAW=1;o->advisors_draw(u);IMG(PX,add(PY,mul16(add(*c->g->panel_height,-2))),advisor_help,1);
        switch(*c->advisor){
        case 1:ARR(PX,PY,labor_arrows,2);o->labor_advisor_draw_categories(u);break;
        case 2:o->military_advisor_draw_foreground(u);break;case 3:o->navy_advisor_draw_foreground(u);break;case 4:o->advisor_four_draw(u);break;
        case 5:o->tab_strip_draw_all(u);break;case 6:o->resource_overview_draw(u);break;case 7:o->advisor_seven_draw(u);break;
        case 11:o->advisor_eleven_draw(u);break;case 12:ARR(PX,PY,advisor_twelve_arrows,2);break;
        case 14:o->provision_draw(u);break;default:break;
        }break;
    case 0x28:
        REDRAW=1;o->resource_settings_draw(u,0);IMG(PX,PY,resource_buttons,2);
        if(trade_order(c)==2)ARR(PX,PY,export_arrows,2);
        if(trade_order(c)==1)ARR(PX,PY,import_arrows,2);break;
    case 0x2a:o->labor_priority_popup_draw_focus(u);break;
    case 0x2b:REDRAW=1;o->festival_dialog_draw(u);IMG(PX,PY,festival_buttons,4);break;
    case 0x52:REDRAW=1;o->festival_window_draw_foreground(u);IMG(30,30,hold_festival_buttons,4);break;
    case 0x2c:case 0x4d:REDRAW=1;o->salary_draw(u);break;
    case 0x2d:REDRAW=1;o->donate_draw(u);ARR(PX,PY,donate_arrows,2);break;
    case 0x2e:REDRAW=1;o->gift_draw(u);break;
    case 0x4c:REDRAW=1;o->burial_provisions_draw(u);break;
    case 0x43:o->victory_dialog_draw_foreground(u);break;
    case 0x33:if(*c->victory_state!=1)o->victory_dialog_draw_foreground(u);break;
    case 0x35:case 0x3b:
        {uint8_t window=*c->window;REDRAW=1;o->mission_briefing_draw_scroll(u);
        IMG(add(*c->briefing_x,564),add(*c->briefing_y,410),accept_button,1);
        IMG(add(*c->briefing_x,110),add(*c->briefing_y,416),difficulty_buttons,2);
        if(window==0x35&&o->campaign_has_choices(u))IMG(add(*c->briefing_x,10),add(*c->briefing_y,412),back_button,1);}break;
    case 0x34:REDRAW=1;if(*c->mission_choice)IMG(add(*c->briefing_x,580),add(*c->briefing_y,410),accept_button,1);o->mission_choice_draw_markers(u);break;
    case 0x3d:
        REDRAW=1;count=o->map_selection_image_button_count(u);{PharaohImageButtonRecord *b=o->map_selection_row_buttons(u);o->image_buttons(u,X,Y,b,count);}
        if(o->map_selection_difficulty_buttons_visible(u)){PharaohImageButtonRecord *b=o->map_selection_image_buttons(u);o->image_buttons(u,X,Y,b,2);}o->map_selection_draw_list(u);break;
    case 0x2f:REDRAW=1;count=o->player_selection_image_button_count(u);IMG(X,Y,player_buttons,count);o->player_selection_draw_foreground(u);break;
    case 0x30:o->main_menu_draw_foreground(u);break;
    case 0x3e:o->display_confirm_draw(u);break;
    case 0x36:
        REDRAW=1;o->name_input_draw(u);IMG(add(X,464),add(Y,249),accept_button,1);
        focus=o->get_button_focus(u,add(X,352),add(Y,246),c->name_button,1,X,Y);
        focus=o->layout_buttons(u,add(X,352),add(Y,246),c->name_button,1,focus);*c->g->focus=focus;
        if(o->handle_button_mouse(u,add(X,352),add(Y,246),c->name_button,1))return;
        if(*c->right_released){*c->right_released=0;o->front_menu_open_player_selection(u);return;}break;
    case 0x51:
        if(*c->display_mode==1){x=110;y=30;}else if(*c->display_mode==2){x=190;y=90;}else{x=302;y=174;}
        focus=o->get_button_focus(u,x,y,c->name_list_buttons,43,X,Y);focus=o->layout_buttons(u,x,y,c->name_list_buttons,43,focus);*c->g->focus=focus;
        if(o->handle_button_mouse(u,x,y,c->name_list_buttons,43))return;o->name_list_draw(u);break;
    case 0x1e:case 0x49:case 0x1f:case 0x20:o->city_render_current_view(u);o->sidebar_draw_minimap(u,0);o->city_draw_mission_status(u);break;
    case 0x53:o->high_scores_draw_background(u);IMG(X,Y,high_scores,2);break;
    case 0x55:o->cheat_input_draw(u);break;
    default:break;
    }
    REDRAW=0;if(*c->fast_forward_note)o->fast_forward_note_draw(u);pharaoh_actor_walking_no_operation();
}
#undef X
#undef Y
#undef PX
#undef PY
#undef SCREEN_W
#undef H
#undef REDRAW
#undef IMG
#undef ARR
