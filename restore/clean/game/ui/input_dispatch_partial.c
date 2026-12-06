#include "pharaoh/ui/input_dispatch_partial.h"
#include "pharaoh/ui/window_ids.h"
#include <math.h>
#include <stddef.h>
/* All integer coordinates wrap at 32 bits. No original absolute addresses
   are dereferenced; table pointers are relocated by the integration layer. */
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static void go(const PharaohInputDispatchPartial *c,uint8_t next){*c->window=next;*c->redraw=1;}
static int32_t coord(const int32_t *p,int32_t d){return p?add(*p,d):d;}
static int32_t generic_to(int32_t *focus_out,const PharaohInputDispatchPartial *c,PharaohGenericButton *t,int32_t count,const int32_t *count_live,const int32_t *x,const int32_t *y,int32_t dx,int32_t dy){
    const PharaohInputDispatchOps *o=c->ops;void *u=o->user;
    int32_t hit=o->focus(u,coord(x,dx),coord(y,dy),t,count_live?add(*count_live,count):count,*c->origin_x,*c->origin_y);
    int32_t f=o->layout(u,coord(x,dx),coord(y,dy),t,count_live?add(*count_live,count):count,hit);
    *focus_out=f;
    return o->buttons(u,coord(x,dx),coord(y,dy),t,count_live?add(*count_live,count):count);
}
static int32_t generic(const PharaohInputDispatchPartial *c,PharaohGenericButton *t,int32_t count,const int32_t *count_live,const int32_t *x,const int32_t *y,int32_t dx,int32_t dy){
    return generic_to(c->focus_id,c,t,count,count_live,x,y,dx,dy);
}
static int32_t mul(int32_t a,int32_t b){return (int32_t)((uint32_t)a*(uint32_t)b);}
static int32_t sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t player_dword(const PharaohInputDispatchPartial *c,uint32_t offset){
    const uint8_t *p=c->players+(uint32_t)*c->current_player*0x49d8u+offset;
    return (int32_t)((uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24));
}
static uint16_t player_word(const PharaohInputDispatchPartial *c,uint32_t offset){
    const uint8_t *p=c->players+(uint32_t)*c->current_player*0x49d8u+offset;
    return (uint16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));
}
static int32_t image_tip_input(const PharaohInputDispatchPartial *c,PharaohImageButtonRecord *t,int n,int tip,const int32_t *x,const int32_t *y,int dx,int dy){
    const PharaohInputDispatchOps *o=c->ops;void *u=o->user;
    o->image_tip(u,coord(x,dx),coord(y,dy),t,n,tip);
    return o->image_buttons(u,coord(x,dx),coord(y,dy),t,n);
}
#include "route_dispatch.inc"
typedef struct GenericBranch {uint8_t window,count,right_flag,back,panel;int16_t dx,dy;} GenericBranch;
/* Flag 7 and flag 8 are distinct native input bytes; do not merge. */
static const GenericBranch simple[]={
 {0x00,5,0,0,0,0,0},{0x0a,5,8,1,0,0,0},{0x56,14,8,1,0,0,0},
 {0x16,2,7,0x25,0,160,44},{0x19,3,7,1,0,0,80},
 {0x1b,47,7,1,0,16,32},{0x46,20,7,1,0,0,0},{0x4b,19,7,0x1c,0,0,0},
 {0x1c,18,7,1,0,16,32},{0x25,12,7,1,0,12,12},{0x24,16,7,0x15,0,16,32},
 {0x4e,69,7,0x15,0,16,0},{0x2c,12,8,7,1,0,0},{0x4d,12,8,9,1,0,0},
 {0x2e,5,8,7,1,0,0}
};
static const GenericBranch *find_simple(uint8_t w){for(unsigned i=0;i<sizeof simple/sizeof simple[0];++i)if(simple[i].window==w)return &simple[i];return 0;}
bool pharaoh_input_dispatch_partial_supports(uint8_t w){
 if(find_simple(w))return true;
 switch(w){case WindowEditorEmpireMap:case WindowCity:case WindowAdvisors:case WindowCityOverlayMenu:case WindowNumericInput:case WindowSelectList:case WindowSelectListAlt:case WindowTradeRouteOpened:case WindowMissionEnd:case WindowMapSelection:case WindowSummaryAdvice:case WindowResourceSettings:case WindowWorldMap:case WindowCitySidebarSlide:case WindowCityTopMenu:case 0x04:case WindowMessageDialog:case WindowCityBuildMenu:case WindowBuildingInfo:case WindowSoundOptions:case WindowSpeedOptions:case WindowMessageList:case 0x12:case WindowVideo:case WindowCampaignMenu:case WindowEditorEvent:case 0x37:case 0x38:case 0x39:case 0x3a:case WindowLogoScreen:case WindowPopup:case WindowIntroVideo:case WindowCreditsVideo:case WindowCampaignTransition:case WindowMissionWon:case WindowLogoVideo:case WindowDifficultyOptions:case 0x47:case WindowVideoPlayer:case WindowGodHelp:case WindowNameList:case WindowHighScores:case 0x54:case WindowCheatInput:case WindowFileDialog:case WindowMapFileDialog:case WindowEditorEventList:case WindowLaborPriority:case WindowFestival:case WindowHoldFestival:case WindowDonate:case WindowBurialProvisions:case WindowPlayerSelection:case WindowMainMenu:case WindowDisplayConfirm:case WindowNameInput:case WindowMissionChoice:case WindowMissionBriefing:case WindowMissionBriefingAlt:case WindowLegionCommand:case WindowFortLegionCommand:case WindowTransportCommand:case WindowWarshipCommand:return true;default:return false;}
}
bool pharaoh_input_dispatch_partial(const PharaohInputDispatchPartial *c){
 uint8_t w=*c->window;
 const PharaohInputDispatchOps *o=c->ops;void *u=o->user;
 /* 004D8310..004D8364: read these three inputs before clearing scratch. */
 int32_t pending=*c->pending_mode,x=*c->mouse_x,y=*c->mouse_y;
 *c->scratch_20990=0;*c->hover_last=0;*c->hover_middle=0;*c->hover_header=0;
 *c->hit_x=x;*c->hit_y=y;
 if(pending==2){*c->pending_mode=0;*c->redraw=1;}
 const GenericBranch *b=find_simple(w);
 if(b){if((b->right_flag==7&&*c->right_f7)||(b->right_flag==8&&*c->right_f8))go(c,b->back);else (void)generic(c,c->generic[w],b->count,0,b->panel?c->panel_x:c->origin_x,b->panel?c->panel_y:c->origin_y,b->dx,b->dy);return true;}
 switch(w){
 case WindowCampaignMenu:{int32_t n=o->campaign_count(u);if(n>0&&o->image_buttons(u,*c->origin_x,*c->origin_y,c->campaign_images,n))break;
  if(!generic(c,c->generic[w],11,0,c->origin_x,c->origin_y,0,0)&&*c->right_f8&&(*c->campaign_gate_a==1||!*c->campaign_gate_b))o->show_main_menu(u);break;}
 case 0x04:pharaoh_timed_window_transition_dispatch(c->timed);break;
 case WindowPopup:pharaoh_popup_message_handle_input(c->popup,c->popup_ops);break;
 case WindowIntroVideo:case WindowCreditsVideo:case WindowLogoVideo:{*c->video_system_state=2;o->clear_video_buffer(u);
  int32_t dx=w==WindowCreditsVideo?640:500,dy=w==WindowCreditsVideo?480:292;
  (void)pharaoh_smacker_window_video_start(c->smacker,w==WindowCreditsVideo?c->credits:w==WindowIntroVideo?c->intro:c->logo,add(*c->width,-dx)/2,add(*c->height,-dy)/2,1,w==WindowCreditsVideo?0x3c:w==WindowIntroVideo?0x41:0x40,c->smacker_open);break;}
 case WindowCampaignTransition:*c->transition_reset=0;o->prepare_campaign_transition(u);pharaoh_timed_window_transition_start(c->timed_start,2,WindowMissionEnd,1000);break;
 case WindowMissionWon:{int n=(*c->campaign_option>=2||*c->campaign_block!=0||*c->campaign_extra!=0)?3:1;
  (void)generic(c,c->generic[w],n,0,c->campaign_x,c->campaign_y,0,0);break;}
 case 0x12:if(*c->editor_mode!=1&&!*c->sidebar_mode)(void)o->buttons(u,*c->sidebar_x,24,c->sidebar_button,1);break;
 case WindowCityBuildMenu:
  if(*c->right_f8){go(c,1);break;}if(pharaoh_city_build_menu_handle_input(c->build_menu))break;
  if(*c->editor_mode==1&&o->image_buttons(u,*c->sidebar_x,30,c->editor_images,*c->editor_variant?2:15)){*c->mouse_handled=1;break;}
  if(!*c->sidebar_mode){if(o->buttons(u,*c->sidebar_x,30,c->sidebar_button,1))break;if(o->image_buttons(u,*c->sidebar_x,30,c->sidebar_images,16))*c->mouse_handled=1;}
  else if(*c->sidebar_mode==1&&o->image_buttons(u,*c->collapsed_x,24,c->collapsed_images,12))*c->mouse_handled=1;
  break;
 case WindowMessageDialog:o->message_input(u);break;
 case WindowVideo:if(*c->video_message_active)o->message_input(u);else{if(*c->right_f8)pharaoh_smacker_window_video_stop(c->smacker,c->smacker_stop);if(*c->left_04)pharaoh_smacker_window_video_stop(c->smacker,c->smacker_stop);}break;
 case WindowVideoPlayer:if(*c->video_message_active)o->message_input(u);else if(*c->bink_active&&(*c->right_f8||*c->left_04))o->bink_end(u);break;
 case WindowBuildingInfo:o->building_info(u);break;
 case WindowCityTopMenu:if(!o->menu_bar(u,*c->editor_mode==1?c->menu_editor:c->menu_normal,4)&&*c->right_f8)o->menu_bar_close(u);break;
 case WindowMessageList:o->special_input(u);break;
 case WindowCitySidebarSlide:pharaoh_camera_scroll_apply(c->camera,pharaoh_camera_scroll_direction(c->camera_input));break;
 case WindowDifficultyOptions:if(*c->right_f8){
   uint8_t *p=c->players+(uint32_t)*c->current_player*0x49d8u+0x47a8;int32_t limit=*c->player_limit;go(c,1);
   int32_t v=(int32_t)((uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24));
   if(v>limit)for(unsigned i=0;i<4;i++)p[i]=(uint8_t)((uint32_t)limit>>(8*i));
  }else (void)o->square_buttons(u,add(*c->origin_x,0x120),add(*c->origin_y,0x70),c->square_45,2);break;
 case WindowSoundOptions:case WindowSpeedOptions:if(*c->right_f8){go(c,1);break;}if(!generic(c,c->generic[w],w==0x0b?6:2,0,c->origin_x,c->origin_y,0,0)){
  (void)o->square_buttons(u,add(*c->origin_x,w==0x0b?208:128),add(*c->origin_y,w==0x0b?60:40),w==0x0b?c->square_0b:c->square_0c,w==0x0b?8:4);}break;
 case WindowEditorEvent:if(*c->right_f7)o->event_editor_back(u);else (void)generic(c,c->generic[w],30,0,c->origin_x,c->origin_y,0,0);break;
 case 0x47:if(*c->right_f7)go(c,0x15);break;
 case 0x37:if(*c->right_f8||*c->left_03)go(c,0x38);break;
 case 0x38:case 0x39:if(*c->right_f8||*c->left_03){*c->video_exit=1;*c->redraw=1;}break;
 case 0x3a:if(*c->right_f8||*c->left_03)go(c,0);break;
 case WindowLogoScreen:if(*c->right_f8||*c->left_04)go(c,0);break;
 case WindowNameList:if(*c->right_f8){*c->input_20998=0;go(c,0x36);}break;
 case WindowGodHelp:if(*c->right_f8)go(c,7);break;
 case WindowHighScores:if(*c->right_f8)go(c,0);else if(!o->high_scores_drag(u))(void)o->image_buttons(u,*c->origin_x,*c->origin_y,c->scores_images,2);break;
 case 0x54:(void)generic(c,c->generic[w],0,c->dynamic_count,0,0,0,0);break;
 case WindowCheatInput:o->final_window_input(u);break;
 case WindowFileDialog:case WindowMapFileDialog:{
  o->text_input(u,w==0x0d?2:4);
  if(*c->input_20998){*c->input_20998=0;*c->button_parameter=1;if(w==0x0d)o->save_accept(u);else o->settings_accept(u);}
  if(w==0x0d&&*c->right_f8){uint8_t next=*c->return_window;*c->right_f8=0;go(c,next);break;}
  if(w==0x10&&*c->right_f7){go(c,1);break;}
  if(generic(c,c->generic[w],12,0,c->origin_x,c->origin_y,0,0))break;
  PharaohImageButtonRecord *t=w==0x0d?c->images_0d:c->images_10;
  o->image_tip(u,*c->origin_x,*c->origin_y,t,4,10);
  if(!o->image_buttons(u,*c->origin_x,*c->origin_y,t,4))o->save_scroll(u);
  break;}
 case WindowEditorEventList:
  if(*c->right_f7){go(c,1);break;}
  if(generic(c,c->generic[w],14,0,c->origin_x,c->origin_y,0,0))break;
  o->image_tip(u,*c->origin_x,*c->origin_y,c->images_27,2,10);
  if(!o->image_buttons(u,*c->origin_x,*c->origin_y,c->images_27,2))o->event_scroll(u);
  break;
 case WindowLaborPriority:if(*c->right_f8)go(c,7);else (void)generic(c,c->generic[w],1,c->list_count,c->panel_x,c->panel_y,0,0);break;
 case WindowFestival:case WindowHoldFestival:{
  if(*c->right_f8){go(c,w==0x2b?7:9);break;}
  const int32_t *px=w==0x2b?c->panel_x:0,*py=w==0x2b?c->panel_y:0;int d=w==0x2b?0:30;
  PharaohImageButtonRecord *t=w==0x2b?c->images_2b:c->images_52;
  o->image_tip(u,coord(px,d),coord(py,d),t,4,10);
  if(!o->image_buttons(u,coord(px,d),coord(py,d),t,4))(void)generic(c,c->generic[w],8,0,px,py,d,d);
  break;}
 case WindowDonate:case WindowBurialProvisions:{
  if(*c->right_f8){go(c,7);break;}
  if(generic(c,c->generic[w],w==0x2d?7:3,0,c->panel_x,c->panel_y,0,0))break;
  int dx=w==0x2d?0:304,dy=w==0x2d?0:233;
  PharaohSquareButtonRecord *t=w==0x2d?c->square_2d:c->square_4c;
  o->square_tip(u,add(*c->panel_x,dx),add(*c->panel_y,dy),t,2,10);
  (void)o->square_buttons(u,add(*c->panel_x,dx),add(*c->panel_y,dy),t,2);
  if(w==0x4c)o->square_draw(u,add(*c->panel_x,dx),add(*c->panel_y,dy),t,2);
  break;}
 case WindowPlayerSelection:{
  if(o->player_drag(u))break;
  int n=o->player_count(u);
  if(o->image_buttons(u,*c->origin_x,*c->origin_y,c->images_2f,n))break;
  if(!generic(c,c->generic[w],16,0,c->origin_x,c->origin_y,0,0)&&*c->right_f8)o->player_back(u);
  break;}
 case WindowMainMenu:if(!generic(c,c->generic[w],5,0,c->origin_x,c->origin_y,0,0)&&*c->right_f8)o->player_menu(u);break;
 case WindowDisplayConfirm:if(!generic(c,c->generic[w],1,0,c->origin_x,c->origin_y,80,64)){
  int32_t tick=(int32_t)o->clock_ms(u);if(tick>add(*c->display_started,10000))o->display_timeout(u);}break;
 case WindowNameInput:o->text_input(u,1);if(!o->image_buttons(u,add(*c->origin_x,464),add(*c->origin_y,249),c->campaign_back,1)&&*c->input_20998)o->briefing_accept(u);break;
 case WindowMissionChoice:if(!*c->mission_extra||!o->image_buttons(u,add(*c->campaign_panel_x,580),add(*c->campaign_panel_y,410),c->campaign_back,1))o->mission_input(u);break;
 case WindowMissionBriefing:case WindowMissionBriefingAlt:
  if(o->image_buttons(u,add(*c->campaign_panel_x,564),add(*c->campaign_panel_y,410),c->campaign_back,1))break;
  if(o->image_buttons(u,add(*c->campaign_panel_x,110),add(*c->campaign_panel_y,416),c->campaign_controls,2))break;
  if(w==0x35&&o->campaign_extra_available(u)&&o->image_buttons(u,add(*c->campaign_panel_x,10),add(*c->campaign_panel_y,412),c->campaign_extra_button,1))break;
  o->campaign_input(u);break;
 case WindowLegionCommand:case WindowFortLegionCommand:case WindowTransportCommand:case WindowWarshipCommand:
  o->city_cursor(u);
  if(!*c->sidebar_mode){o->city_sidebar_hover(u);if(o->city_sidebar_input(u,1))break;}
  pharaoh_camera_scroll_apply(c->camera,pharaoh_camera_scroll_direction(c->camera_input));
  if(*c->right_f8){*c->window=WindowCity;if(w==0x1f)*c->selected_ship=0;if(w==0x20)*c->selected_transport=0;o->city_clear_overlay(u);*c->redraw=1;break;}
  o->city_cursor(u);if(*c->left_03){if(w==0x1e)o->city_order_1e(u);else if(w==0x49)o->city_order_49(u);else if(w==0x1f)o->city_order_1f(u);else o->city_order_20(u);}break;
 case WindowCity:{
  *c->city_input_reset=0;
  const PharaohMenuBarFocusRecord *menu=*c->editor_mode==1?c->menu_editor:c->menu_normal;
  *c->hover_header=o->top_menu_focus(u,menu,4);
  if(o->top_menu_select(u,menu,4))break;
  if(*c->editor_mode==0)o->tutorial_update(u);
  pharaoh_camera_scroll_apply(c->camera,pharaoh_camera_scroll_direction(c->camera_input));
  if(*c->editor_mode==1){
   if(*c->editor_variant>0){
    int32_t hit=o->focus(u,add(*c->origin_x,12),add(*c->origin_y,40),c->editor_dialog,8,*c->origin_x,*c->origin_y);
    *c->focus_id=o->layout(u,add(*c->origin_x,12),add(*c->origin_y,40),c->editor_dialog,8,hit);
   }else o->image_tip(u,*c->sidebar_x,30,c->editor_images,15,1);
   o->city_sidebar_hover(u);if(o->city_sidebar_input(u,0)||o->rotate_input(u))break;
   int n=15;
   if(*c->editor_variant){
    if(*c->right_f7){*c->editor_variant=0;*c->redraw=1;break;}
    o->text_input(u,5);n=2;
    if(generic(c,c->editor_dialog,10,0,c->origin_x,c->origin_y,12,40))break;
    if(o->square_buttons(u,add(*c->origin_x,12),add(*c->origin_y,40),c->editor_dialog_square,2))break;
   }
   if(o->image_buttons(u,*c->sidebar_x,24,c->editor_images,n)){*c->mouse_handled=1;break;}
   if(*c->editor_variant==1)break;
  }else if(!*c->sidebar_mode){
   o->city_sidebar_hover(u);if(o->city_sidebar_input(u,0)||o->rotate_input(u))break;
   o->top_menu_hover(u);if(*c->top_menu_hover_index&&*c->right_f8){o->top_menu_help(u);break;}
   if(image_tip_input(c,c->city_top_images,2,10,c->sidebar_x,0,0,30)){*c->mouse_handled=1;break;}
   o->image_tip(u,*c->sidebar_x,30,c->sidebar_images,16,30);
   if(o->buttons(u,*c->sidebar_x,30,c->sidebar_button,1))break;
   if(o->image_buttons(u,*c->sidebar_x,30,c->sidebar_images,16)||image_tip_input(c,c->city_bottom_images,2,50,c->sidebar_x,0,0,30)){*c->mouse_handled=1;break;}
  }else if(*c->sidebar_mode==1){
   if(o->rotate_input(u))break;
   o->top_menu_hover(u);if(*c->top_menu_hover_index&&*c->right_f8){o->top_menu_help(u);break;}
   if(image_tip_input(c,c->collapsed_top_images,1,10,c->collapsed_x,0,0,24)||image_tip_input(c,c->collapsed_images,12,30,c->collapsed_x,0,0,24)){*c->mouse_handled=1;break;}
  }
  o->city_cursor(u);*c->city_selection_reset=0;
  if(!*c->city_tile_selected)break;
  if(*c->left_03){if(!o->select_legion(u)&&!o->select_transport(u)&&!o->select_warship(u))o->construction_begin(u);}
  else if(*c->left_00)o->construction_drag(u);
  else if(*c->left_04)o->construction_finish(u);
  else if(*c->right_f8&&!o->construction_cancel(u))o->building_info_open(u);
  break;}
 case WindowAdvisors:{
  int32_t tab_x=*c->origin_x,tab_y=add(*c->panel_y,432);
  o->image_tip(u,tab_x,tab_y,c->advisor_tabs,14,10);
  if(o->image_buttons(u,tab_x,tab_y,c->advisor_tabs,14))break;
  o->image_tip(u,*c->panel_x,add(*c->panel_y,mul(add(*c->panel_height_blocks,-2),16)),c->advisor_close,1,25);
  if(o->image_buttons(u,*c->panel_x,add(*c->panel_y,mul(add(*c->panel_height_blocks,-2),16)),c->advisor_close,1))break;
  if(*c->right_f8){uint8_t *p=c->players+(uint32_t)*c->current_player*0x49d8u;go(c,1);p[0x49cc]=0;break;}
  int32_t advisor=*c->advisor_kind;
  static const uint8_t counts[15]={0,9,20,20,8,4,0,2,0,0,0,1,0,12,8};
  if(advisor==6){
   int32_t rows=*c->advisor_rows,n=add(rows>15?15:rows,3);
   PharaohGenericButton *t=c->advisor_buttons[6];
   int32_t hit=o->focus(u,*c->panel_x,*c->panel_y,t,n,*c->origin_x,*c->origin_y);
   *c->focus_id=o->layout(u,*c->panel_x,*c->panel_y,t,n,hit);
   rows=*c->advisor_rows;n=add(rows>15?15:rows,3);
   if(!o->buttons(u,*c->panel_x,*c->panel_y,t,n))o->advisor_scroll(u);
  }else if(advisor>=0&&advisor<15){
   if(counts[advisor]&&generic(c,c->advisor_buttons[advisor],counts[advisor],0,c->panel_x,c->panel_y,0,0))break;
   if(advisor==11)(void)generic(c,c->advisor_extra,5,0,c->panel_x,c->panel_y,0,0);
   if(advisor==1||advisor==12){PharaohSquareButtonRecord *t=advisor==1?c->advisor_square_1:c->advisor_square_12;
    o->square_tip(u,*c->panel_x,*c->panel_y,t,2,10);(void)o->square_buttons(u,*c->panel_x,*c->panel_y,t,2);}
  }break;}
 case WindowCityOverlayMenu:
  if(*c->right_f7){go(c,1);break;}
  if(generic(c,c->generic[w],10,0,c->sidebar_x,c->overlay_y,-170,32))break;
  o->overlay_submenu(u);
  if(*c->overlay_open){
   int32_t hit=o->focus(u,add(*c->sidebar_x,-348),add(add(*c->overlay_y,mul(*c->overlay_row,24)),32),c->overlay_sub_buttons,*c->overlay_count,*c->origin_x,*c->origin_y);
   *c->focus_secondary=o->layout(u,add(*c->sidebar_x,-348),add(add(*c->overlay_y,mul(*c->overlay_row,24)),32),c->overlay_sub_buttons,*c->overlay_count,hit);
   (void)o->buttons(u,add(*c->sidebar_x,-348),add(add(*c->overlay_y,mul(*c->overlay_row,24)),32),c->overlay_sub_buttons,*c->overlay_count);
  }break;
 case WindowNumericInput:
  if(*c->right_f7)go(c,*c->modal_return);else (void)generic(c,c->generic[w],12,0,c->modal_x,c->modal_y,0,0);break;
 case WindowSelectList:case WindowSelectListAlt:
  if(*c->right_f7){uint8_t next=*c->dialog_return;*c->dialog_reset=0;go(c,next);}
  else (void)generic(c,c->generic[w],0,c->dialog_count,c->dialog_x,c->dialog_y,0,0);break;
 case WindowTradeRouteOpened:(void)image_tip_input(c,c->images_26,2,10,c->origin_x,c->origin_y,0,0);break;
 case WindowSummaryAdvice:{
  if(*c->right_f8){go(c,7);break;}
  int32_t i=player_dword(c,0x4768);
  if(c->player_option_enabled[i]){
   o->image_tip(u,add(*c->panel_x,32),add(*c->panel_y,272),c->player_option_buttons[i],1,add(i,40));
   i=player_dword(c,0x4768);
   (void)o->image_buttons(u,add(*c->panel_x,32),add(*c->panel_y,272),c->player_option_buttons[i],1);
  }break;}
 case WindowMissionEnd:{
  if(*c->victory_state==1){if(*c->right_f8){o->walking_noop(u,0);o->walking_noop(u,1);o->mission_advance(u);}break;}
  int32_t ox=*c->origin_x,oy=*c->origin_y,n=o->defeat_count(u);
  PharaohGenericButton *t=o->defeat_buttons(u);
  int32_t hit=o->focus(u,*c->campaign_x,add(*c->campaign_y,-112),t,n,ox,oy);
  n=o->defeat_count(u);t=o->defeat_buttons(u);
  *c->focus_id=o->layout(u,*c->campaign_x,add(*c->campaign_y,-112),t,n,hit);
  n=o->defeat_count(u);t=o->defeat_buttons(u);
  (void)o->buttons(u,*c->campaign_x,add(*c->campaign_y,-112),t,n);break;}
 case WindowMapSelection:{
  if(o->map_drag(u))break;
  int32_t n=o->map_image_count(u);PharaohImageButtonRecord *t=o->map_row_buttons(u);
  if(o->image_buttons(u,*c->origin_x,*c->origin_y,t,n))break;
  if(o->map_difficulty_visible(u)){t=o->map_difficulty_buttons(u);if(o->image_buttons(u,*c->origin_x,*c->origin_y,t,2))break;}
  if(*c->map_kind==1){
   int32_t ox=*c->origin_x,oy=*c->origin_y;PharaohGenericButton *gt=o->map_toggle(u);
   int32_t hit=o->focus(u,add(*c->origin_x,360),add(*c->origin_y,410),gt,1,ox,oy);
   gt=o->map_toggle(u);*c->focus_secondary=o->layout(u,add(*c->origin_x,360),add(*c->origin_y,410),gt,1,hit);
   gt=o->map_toggle(u);if(o->buttons(u,add(*c->origin_x,350),add(*c->origin_y,410),gt,1))break;
  }
  int32_t ox=*c->origin_x,oy=*c->origin_y;n=o->map_generic_count(u);PharaohGenericButton *gt=o->map_generic_buttons(u);
  int32_t hit=o->focus(u,*c->origin_x,*c->origin_y,gt,n,ox,oy);
  n=o->map_generic_count(u);gt=o->map_generic_buttons(u);*c->focus_id=o->layout(u,*c->origin_x,*c->origin_y,gt,n,hit);
  n=o->map_generic_count(u);gt=o->map_generic_buttons(u);
  if(!o->buttons(u,*c->origin_x,*c->origin_y,gt,n)&&*c->right_f8)o->map_back(u);
  break;}
 case WindowResourceSettings:{
  *c->focus_id=0;*c->focus_secondary=0;*c->focus_third=0;
  if(*c->right_f8){go(c,7);break;}
  if(image_tip_input(c,c->trade_images,2,10,c->panel_x,c->panel_y,0,0))break;
  uint16_t v=player_word(c,0x2826u+2u*(uint32_t)*c->trade_resource);
  if(v==1||v==2){PharaohSquareButtonRecord *t=c->trade_squares[v-1];o->square_tip(u,*c->panel_x,*c->panel_y,t,2,10);if(o->square_buttons(u,*c->panel_x,*c->panel_y,t,2))break;}
  if(generic(c,c->trade_buttons[0],1,0,c->panel_x,c->panel_y,0,0))break;
  if(generic_to(c->focus_secondary,c,c->trade_buttons[1],1,0,c->panel_x,c->panel_y,0,0))break;
  if(!*c->focus_secondary){if(generic_to(c->focus_secondary,c,c->trade_buttons[2],1,0,c->panel_x,c->panel_y,0,0))break;if(*c->focus_secondary)*c->focus_secondary=add(*c->focus_secondary,1);}
  (void)generic_to(c->focus_third,c,c->trade_buttons[3],1,0,c->panel_x,c->panel_y,0,0);break;}
 case WindowEditorEmpireMap:route_edit_dispatch(c,x,y);break;
 case WindowWorldMap:{
  o->empire_scroll(u,pharaoh_camera_scroll_direction(c->camera_input));
  if(image_tip_input(c,c->empire_images[0],1,10,0,c->height,20,-44))break;
  if(image_tip_input(c,c->empire_images[1],1,11,c->width,c->height,-44,-44))break;
  if(image_tip_input(c,c->empire_images[2],1,12,0,c->height,24,-110))break;
  if(*c->left_03&&*c->mouse_x>=*c->empire_inset_x&&*c->mouse_x<sub(*c->empire_width,mul(*c->empire_inset_x,2))&&*c->mouse_y>=*c->empire_inset_y&&*c->mouse_y<sub(sub(*c->empire_height,*c->empire_bottom_inset),*c->empire_inset_y)){
   o->empire_pick(u,c->empire_object,c->empire_marker);*c->redraw=1;
  }
  if(*c->right_f7){*c->empire_object=0;*c->empire_marker=-1;*c->redraw=1;}
  else if(*c->empire_object!=0){
   int32_t i=add(*c->empire_object,-1);
   if(c->empire_objects[i].kind==1){
    int32_t id=o->empire_city_id(u,i);*c->empire_city=id;
    const PharaohEmpireCityRecord *city=&c->empire_cities[id];
    if((city->kind==1||city->kind==3||city->kind==5)&&!city->is_open){
     PharaohGenericButton *t=c->generic[w];
     int32_t hit=o->focus(u,add(*c->width,-500)/2,add(*c->height,-105),t,1,*c->origin_x,*c->origin_y);
     *c->focus_secondary=o->layout(u,add(*c->width,-500)/2,add(*c->height,-105),t,1,hit);
     if(o->buttons(u,add(*c->width,-500)/2,add(*c->height,-105),t,1))break;
    }
   }
  }
  if(*c->right_f8)o->empire_back(u);break;}
 default:break;
 }
 return true;
}

void pharaoh_input_dispatch_live(const PharaohInputDispatchPartial *c){(void)pharaoh_input_dispatch_partial(c);}
