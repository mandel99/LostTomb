/* Window 0x11, the city message list, over the C owners 0x004E1870 (background),
   0x004E1A50 (foreground), 0x004E1E10 (input), 0x004E2090 (thumb drag) and the
   button handlers 0x004E2160/21B0/21D0/2290/2300 and 0x004EA760. */
#include "pharaoh/platform/windows_message_list.h"

#include "pharaoh/platform/windows_city_ui.h"
#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/platform/windows_simulation.h"
#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/scenario/mission_scene.h"
#include "pharaoh/ui/button_border.h"
#include "pharaoh/ui/city_pending_actions.h"
#include "pharaoh/ui/generic_button_input.h"
#include "pharaoh/ui/image_button_input.h"
#include "pharaoh/ui/message_list_draw.h"
#include "pharaoh/ui/popup_message.h"
#include "pharaoh/ui/settings_actions.h"
#include "pharaoh/ui/warning_input_live.h"
#include "pharaoh/ui/window_draw_operations.h"
#include "pharaoh/ui/window_ids.h"

#include "pharaoh/platform/windows_event_text.h"
#include <stdio.h>
#include <string.h>

enum {
    LIST_ROWS = 10,
    /* Image-button handler DWORDs of the pinned tables (dispatch tokens). */
    ACTION_NONE = 0x0051f780, /* the empty native RET */
    ACTION_HELP = 0x004e21b0,
    ACTION_CLOSE = 0x004ea760,
    ACTION_SCROLL = 0x004e2160,
    /* Report bits. */
    REPORT_UNBOUND = 1, REPORT_PHRASES = 2, REPORT_DIVIDE = 4, REPORT_FONT = 8
};

typedef struct PharaohWindowsMessageList {
    PharaohWindowsStartupHost *host;
    uint8_t *window;
    PharaohMessageListLayout layout;   /* 0x00E950F4 */
    int32_t thumb_dragged, thumb_y;    /* 0x00E95118, 0x00E95114 */
    int32_t list_focus, close_focus;   /* 0x007056C8, 0x007056C4 */
    PharaohImageButtonRecord help[1], close[1], up[1], down[1]; /* 5C7E98 5C80F0 5C8118 5C8140 */
    PharaohGenericButton delete_read[1], rows[LIST_ROWS];        /* 5C4810 5C4830 */
    PharaohGenericButtonFocusState focus_hit;
    PharaohImageButtonInputState image_input;
    PharaohGenericButtonInputState generic_input;
    PharaohCityPendingMessageContext pending;
    PharaohPopupMessageOperations popup;
    PharaohWindowDrawOperations draw;
    PharaohMessageListOperations ops;
    PharaohMessageListState background;
    PharaohMessageListForegroundState foreground;
    PharaohButtonBorderContext border;
    PharaohWarningScrollLive scroll;
    PharaohWarningInputLive input;
    /* Without EVENTMSG.TXT 0x00784F20 an empty table formats every phrase as
       the empty string, the native result for an unknown id. */
    PharaohTextPointerTable no_phrases;
    PharaohWindowsEventText *phrases;
    char number_scratch[256];
    uint32_t reported;
} PharaohWindowsMessageList;

static PharaohWindowsMessageList message_list;

static void report_once(PharaohWindowsMessageList *l,uint32_t bit,const char *line)
{
    if((l->reported&bit)!=0) return;
    l->reported|=bit;
    pharaoh_windows_diagnostic_log(line);
}

static void image_button(PharaohImageButtonRecord *b,int16_t width,int16_t height,
    int16_t trigger,int16_t group,int16_t offset,uint32_t action,uint32_t parameter)
{
    const uint32_t right=ACTION_NONE;
    memset(b,0,sizeof(*b));
    b->width=width;b->height=height;b->trigger=trigger;
    b->image_group=group;b->image_offset=offset;b->enabled=1;
    memcpy((uint8_t *)b+16,&action,4);memcpy((uint8_t *)b+20,&right,4);
    memcpy((uint8_t *)b+28,&parameter,4);
}

/* Generic-button actions: 0x004261D0 publishes the row's parameters in
   0x00D3B198/0x00D3B194 before it calls the handler. */
static void publish_parameters(PharaohWindowsMessageList *l)
{
    l->host->button_parameter=l->generic_input.selected_primary_parameter;
    l->host->button_secondary_parameter=l->generic_input.selected_secondary_parameter;
}
static void action_none(void *data) /* 0x0051F780 */
{(void)data;}
static void action_delete_read(void *data)
{PharaohWindowsMessageList *l=data;publish_parameters(l);pharaoh_city_message_list_delete_read(&l->pending);}
static void action_open_row(void *data)
{PharaohWindowsMessageList *l=data;publish_parameters(l);pharaoh_city_message_list_open_row(&l->pending);}
static void action_delete_row(void *data)
{PharaohWindowsMessageList *l=data;publish_parameters(l);pharaoh_city_message_list_delete_row(&l->pending);}

static void build_tables(PharaohWindowsMessageList *l)
{
    image_button(l->help,27,27,4,403,0,ACTION_HELP,0);     /* 5C7E98 */
    image_button(l->close,24,24,4,403,4,ACTION_CLOSE,0);   /* 5C80F0 */
    image_button(l->up,39,26,6,365,8,ACTION_SCROLL,0);     /* 5C8118 */
    image_button(l->down,39,26,6,365,12,ACTION_SCROLL,1);  /* 5C8140 */
    memset(l->delete_read,0,sizeof(l->delete_read));
    l->delete_read[0].bounds=(PharaohMenuRect){0,0,280,30};
    l->delete_read[0].left_action=action_delete_read;
    l->delete_read[0].right_action=action_none;
    l->delete_read[0].trigger=PHARAOH_GENERIC_BUTTON_TRIGGER_PRESS;
    memset(l->rows,0,sizeof(l->rows));
    for(int32_t i=0;i<LIST_ROWS;++i) {
        PharaohGenericButton *const b=&l->rows[i];
        b->bounds=(PharaohMenuRect){0,(int16_t)(i*20),416,(int16_t)(i*20+18)};
        b->left_action=action_open_row;b->right_action=action_delete_row;
        b->trigger=PHARAOH_GENERIC_BUTTON_TRIGGER_RELEASE;
        b->primary_parameter=i;
    }
}

/* Image-button dispatch of 0x00425990 over the four tables. */
static void image_dispatch(void *data,uint32_t action)
{
    PharaohWindowsMessageList *const l=data;
    PharaohWindowsStartupHost *const h=l->host;
    h->button_parameter=(int32_t)l->image_input.primary_parameter;
    h->button_secondary_parameter=(int32_t)l->image_input.secondary_parameter;
    if(action==ACTION_HELP) pharaoh_city_message_list_help(&l->pending);
    else if(action==ACTION_SCROLL) pharaoh_city_message_list_scroll(&l->pending);
    else if(action==ACTION_CLOSE) {
        PharaohSettingsActionState state={0};
        state.current_window=*l->window;state.redraw_requested=h->graphics.redraw_requested;
        pharaoh_settings_return_to_city(&state);
        *l->window=state.current_window;h->graphics.redraw_requested=state.redraw_requested;
    }
}
/* 0x00425990 reads the trigger after the counted record; each of these
   one-record tables is followed by storage whose trigger word is the value
   below, none of them 2, 4 or 6, so no press gating applies. */
static int16_t trailing_trigger(const PharaohWindowsMessageList *l,
    const PharaohImageButtonRecord *b)
{
    if(b==l->help) return 27;
    if(b==l->down) return 34;
    return 39; /* 5C80F0 and 5C8118 */
}
static int32_t input_image_mouse(void *data,int32_t x,int32_t y,
    PharaohImageButtonRecord *b,int32_t count)
{
    PharaohWindowsMessageList *const l=data;
    PharaohWindowsStartupHost *const h=l->host;
    const PharaohMouseUpdateState *const m=&h->game_input->mouse;
    l->image_input.cursor_x=m->logical_x;l->image_input.cursor_y=m->logical_y;
    l->image_input.left_pressed=m->left_button_pressed;      /* E38E03 */
    l->image_input.right_pressed=m->right_button_released;   /* E38DF8 */
    l->image_input.left_down=m->left_button_down;            /* E38E00 */
    l->image_input.redraw_requested=0;
    l->image_input.user_data=l;l->image_input.dispatch=image_dispatch;
    const int32_t result=pharaoh_image_buttons_handle_mouse(x,y,b,count,
        trailing_trigger(l,b),&l->image_input);
    if(l->image_input.redraw_requested!=0) h->graphics.redraw_requested=1;
    return result;
}
static void input_tooltip(void *data,int32_t x,int32_t y,
    const PharaohImageButtonRecord *b,int32_t count,int32_t first)
{
    PharaohWindowsMessageList *const l=data;
    pharaoh_windows_city_ui_image_tooltip(l->host,x,y,b,count,first); /* 0x00425BC0 */
}
static int32_t input_focus(void *data,int32_t x,int32_t y,PharaohGenericButton *b,
    int32_t count)
{
    PharaohWindowsMessageList *const l=data;
    const PharaohMouseUpdateState *const m=&l->host->game_input->mouse;
    return pharaoh_generic_buttons_get_focus(x,y,b,count,m->logical_x,m->logical_y,
        &l->focus_hit); /* 0x00426450 */
}
static int32_t input_generic_mouse(void *data,int32_t x,int32_t y,
    PharaohGenericButton *b,int32_t count)
{
    PharaohWindowsMessageList *const l=data;
    const PharaohMouseUpdateState *const m=&l->host->game_input->mouse;
    l->generic_input=(PharaohGenericButtonInputState){.origin_x=x,.origin_y=y,
        .cursor_x=m->logical_x,.cursor_y=m->logical_y,
        .left_down=m->left_button_down,.left_pressed=m->left_button_pressed,
        .left_released=m->left_button_released,.right_down=m->right_button_down,
        .right_pressed=m->right_button_pressed,.right_released=m->right_button_released,
        .action_context=l};
    return pharaoh_generic_buttons_handle_mouse(&l->generic_input,b,count); /* 0x004261D0 */
}
static void scroll_divide_fault(void)
{
    report_once(&message_list,REPORT_DIVIDE,
        "LostTomb: message list thumb drag 0x004E2090 divided by zero\n");
}

/* Background owners of 0x004E1870. */
static void op_city(void *data)
{
    PharaohWindowsMessageList *const l=data;
    const PharaohSidebarBackgroundState *state;
    const PharaohSidebarBackgroundOperations *ops;
    if(!pharaoh_windows_city_ui_sidebar(l->host,&state,&ops)||ops->draw_city==NULL) return;
    ops->draw_city(ops->user_data); /* 0x004DDDC0 */
}
static void op_panel(void *data,int32_t x,int32_t y,int32_t w,int32_t h)
{PharaohWindowsMessageList *l=data;l->popup.panel(l->popup.user_data,x,y,w,h);}
static void op_inner(void *data,int32_t x,int32_t y,int32_t w,int32_t h)
{PharaohWindowsMessageList *l=data;l->draw.inner_panel(l->draw.user_data,x,y,w,h,0,0);}
static void op_centered(void *data,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font,uint16_t color)
{PharaohWindowsMessageList *l=data;l->popup.centered(l->popup.user_data,group,entry,x,y,width,font,color);}
static void op_text(void *data,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t font,uint16_t color)
{PharaohWindowsMessageList *l=data;l->draw.text(l->draw.user_data,group,entry,x,y,font,color,0,0);}
static void op_wrapped(void *data,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font,uint16_t color)
{PharaohWindowsMessageList *l=data;l->popup.wrapped(l->popup.user_data,group,entry,x,y,width,font,color);}

static int32_t bind(PharaohWindowsMessageList *l,PharaohWindowsStartupHost *h,
    PharaohMissionScene *scene,PharaohWindowsSimulation *simulation,uint8_t *window)
{
    const PharaohCityPendingMessageContext *const pending=
        pharaoh_windows_city_ui_pending_messages(h);
    const PharaohCityMessageQueueContext *const queue=
        pharaoh_windows_simulation_message_queue(simulation);
    const PharaohCityMessageScenarioReset *const records=
        scene!=NULL?pharaoh_mission_scene_messages(scene):NULL;
    PharaohImageButtonDrawState *const buttons=pharaoh_windows_city_ui_image_button_draw(h);
    uint8_t *const ui_redraw=pharaoh_windows_city_ui_redraw_cell(h);
    if(pending==NULL||queue==NULL||queue->dialog==NULL||queue->current_message==NULL||
       records==NULL||records->current_id==NULL||records->shown_index==NULL||
       buttons==NULL||ui_redraw==NULL||h->game_image_draw==NULL||h->game_input==NULL||
       *h->text_catalog.media_text==NULL||
       !pharaoh_windows_city_ui_bind_popup_message(h,&l->popup)||
       !pharaoh_windows_city_ui_bind_window_draw(h,&l->draw)) return 0;
    /* Sprite groups and font ids: base F55BB4, two DWORDs a tag. */
    const int32_t *const groups=(const int32_t *)(const void *)&h->sprite_tags[0].image_index;
#define GROUP(address) (groups+((address)-0x00f55bb4u)/4u)
    const PharaohBitmapFont *const white=pharaoh_windows_city_ui_font(h,*GROUP(0x00f56f9cu));
    const PharaohBitmapFont *const red=pharaoh_windows_city_ui_font(h,*GROUP(0x00f56fa4u));
    if(white==NULL||red==NULL) {
        report_once(l,REPORT_FONT,"LostTomb: message list fonts 0x00F56F9C/0x00F56FA4 not loaded\n");
        return 0;
    }
    if(l->host==NULL) build_tables(l);
    l->host=h;l->window=window;
    l->pending=*pending;
    l->pending.list_selected=records->current_id;  /* E951E8 */
    l->pending.selected_message=records->shown_index; /* E951E4 */
    l->pending.thumb_dragged=&l->thumb_dragged;
    l->pending.queue=queue;
    l->pending.current_window=window;
    l->pending.redraw=&h->graphics.redraw_requested;
    l->pending.button_parameter=(const uint32_t *)(const void *)&h->button_parameter;
    l->ops=(PharaohMessageListOperations){.user_data=l,.city=op_city,.panel=op_panel,
        .inner_panel=op_inner,.centered=op_centered,.text=op_text,.wrapped=op_wrapped};
    l->background=(PharaohMessageListState){.layout=&l->layout,
        .origin_x=&h->graphics.ui_origin_x,.origin_y=&h->graphics.ui_origin_y, /* E38DA8/E38DA4 */
        .message_count=l->pending.message_count,
        .font_title=GROUP(0x00f56fb4u),.font_normal=GROUP(0x00f56f8cu),
        .font_empty=GROUP(0x00f56f94u)};
    l->border=(PharaohButtonBorderContext){.drawing=h->game_image_draw,
        .image_base=GROUP(0x00f5698cu),.tile_x_00d3b5e0=buttons->draw_x,
        .tile_y_00d3b5dc=buttons->draw_y};
    l->no_phrases=(PharaohTextPointerTable){0};
    l->phrases=pharaoh_windows_event_text_bind(h,pharaoh_mission_scene_storage(scene),records);
    l->foreground=(PharaohMessageListForegroundState){.layout=&l->layout,
        .messages=(PharaohMessageListRecord *)(void *)records->messages,
        /* MM index E209A0: the 0x50 layouts start at E209B8, 0x18 bytes in. */
        .language_messages=(const PharaohMessageLanguageRecord *)(const void *)
            (h->text_catalog.media_index+0x18),
        .language_message_data=(const uint8_t *)*h->text_catalog.media_text, /* E36C74 */
        .message_count=l->pending.message_count,.scroll_position=l->pending.scroll_limit,
        .scroll=l->pending.scroll_index,
        .thumb_dragged=&l->thumb_dragged,.thumb_y=&l->thumb_y,
        .focus_primary=&l->list_focus,.focus_secondary=&l->close_focus,
        .shown_type=queue->current_message,.shown_index=records->shown_index, /* E951DC/E951E4 */
        .ui_redraw=ui_redraw, /* E38DC9 */
        .message_icon_base=GROUP(0x00f566ecu),.panel_button_base=GROUP(0x00f56494u),
        .font_red=GROUP(0x00f56fa4u),.font_white=GROUP(0x00f56f9cu),
        .help_button=l->help,.close_button=l->close,
        .scroll_up_button=l->up,.scroll_down_button=l->down,
        .button_drawing=buttons,.image_drawing=h->game_image_draw,
        .button_border=&l->border,.font=white,.focused_font=red,
        .text_drawing=&h->text_input.drawing,.text_selection=&h->text_selection,
        .number_scratch_256=l->number_scratch,
        .event_texts=l->phrases!=NULL?pharaoh_windows_event_text_table(l->phrases):&l->no_phrases,
        .event_tokens=l->phrases!=NULL?pharaoh_windows_event_text_tokens():NULL,
        .event_operations=l->phrases!=NULL?pharaoh_windows_event_text_operations(l->phrases):NULL};
#undef GROUP
    const PharaohMouseUpdateState *const m=&h->game_input->mouse;
    l->scroll=(PharaohWarningScrollLive){.count=l->pending.scroll_limit, /* E9511C */
        .x=&l->layout.inner_x,.y=&l->layout.inner_y,
        .width_blocks=&l->layout.inner_width_blocks,
        .height_blocks=&l->layout.inner_height_blocks,
        .mouse_x=&m->logical_x,.mouse_y=&m->logical_y,.mouse_active=&m->left_button_down,
        .scroll=l->pending.scroll_index,.thumb=&l->thumb_y,.dragging=&l->thumb_dragged,
        .redraw=&h->graphics.redraw_requested,.divide_fault=scroll_divide_fault};
    l->input=(PharaohWarningInputLive){.scroll=&l->scroll,
        .outer_x=&l->layout.x,.outer_y=&l->layout.y,
        .outer_width=&l->layout.width_blocks,.outer_height=&l->layout.height_blocks,
        .image_buttons={l->help,l->close,l->up,l->down},
        .list_buttons=l->rows,.close_button=l->delete_read,
        .list_focus=&l->list_focus,.close_focus=&l->close_focus,
        .escape_pressed=&m->right_button_released, /* E38DF8 */
        .window=window,.redraw=&h->graphics.redraw_requested,.user=l,
        .tooltip=input_tooltip,.image_mouse=input_image_mouse,
        .focus=input_focus,.generic_mouse=input_generic_mouse};
    return 1;
}

/* Rows whose phrase id (record +0x12) is set format their title through the
   EVENTMSG table 0x00784F20: say so once when it could not be built. */
static void check_phrases(PharaohWindowsMessageList *l)
{
    const int32_t count=*l->foreground.message_count;
    const int32_t shown=count<LIST_ROWS?count:LIST_ROWS;
    for(int32_t row=0;row<shown;++row) {
        const PharaohMessageListRecord *const r=
            &l->foreground.messages[*l->foreground.scroll+row];
        if(r->phrases[1]>=0) {
            char line[200];
            (void)snprintf(line,sizeof(line),"LostTomb: message list row phrase %d needs "
                "EVENTMSG.TXT 0x00784F20, which could not be built; title left empty\n",
                (int)r->phrases[1]);
            report_once(l,REPORT_PHRASES,line);
            return;
        }
    }
}

int32_t pharaoh_windows_message_list_frame(PharaohWindowsStartupHost *h,
    PharaohMissionScene *scene,PharaohWindowsSimulation *simulation,uint8_t *window,
    uint8_t redraw)
{
    PharaohWindowsMessageList *const l=&message_list;
    if(h==NULL||window==NULL||*window!=WindowMessageList) return 0;
    if(!bind(l,h,scene,simulation,window)) {
        report_once(l,REPORT_UNBOUND,
            "LostTomb: message list window 0x11 owners not bound yet\n");
        return 0;
    }
    if(redraw!=0||h->graphics.redraw_requested!=0) {
        pharaoh_message_list_draw_background(&l->background,&l->ops); /* 0x004E1870 */
        h->graphics.redraw_requested=0;
    }
    if(l->phrases==NULL) check_phrases(l);
    pharaoh_message_list_draw_messages(&l->foreground); /* 0x004E1A50 */
    pharaoh_windows_city_ui_tooltip_input_prefix(h);
    /* The host keeps a second copy of the native window byte E38DDA: the
       close and escape write the frame's byte, the dialog open 0x004C5BF0
       of the help and row buttons writes the copy. */
    h->current_window_id=WindowMessageList;
    pharaoh_warning_window_input_live(&l->input); /* 0x004E1E10 */
    if(*window!=WindowMessageList) h->current_window_id=*window;
    else *window=h->current_window_id;
    return 1;
}
