#include "pharaoh/ui/message_dialog_draw_live.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/events/event_queries.h"
#include "pharaoh/ui/message_ids.h"
#include "pharaoh/events/event_actions.h"
_Static_assert(sizeof(PharaohMenuMessageRecord)==48,"message stride");
_Static_assert(sizeof(PharaohScenarioEvent)==124,"event stride");
_Static_assert(sizeof(PharaohEmpireCityRecord)==106,"city stride");
_Static_assert(offsetof(PharaohScenarioEvent,state)==0x30,"event state");
static int32_t a(int32_t x,int32_t y){return (int32_t)((uint32_t)x+(uint32_t)y);}
static int32_t s(int32_t x,int32_t y){return (int32_t)((uint32_t)x-(uint32_t)y);}
static int32_t m(int32_t x,int32_t y){return (int32_t)((uint32_t)x*(uint32_t)y);}
static PharaohDialogLayoutRecord *layout(const PharaohMessageDialogDrawLive *c){return &c->layouts[*c->layout_id];}
static const PharaohMenuMessageRecord *message(const PharaohMessageDialogDrawLive *c){return &c->messages[*c->selected_message];}
static void rich(const PharaohMessageDialogDrawLive *c,const uint8_t *body,int dy,int calculate){const PharaohMessageDialogDrawOperations *o=c->ops;o->rich(o->user,body,a(*c->body_x,8),a(*c->body_y,dy),s(m(*c->body_width,16),16),calculate,0);}
static void text(const PharaohMessageDialogDrawLive *c,int group,int entry,int x,int y){c->ops->text(c->ops->user,group,entry,x,y,*c->font_b,0);}
static void number(const PharaohMessageDialogDrawLive *c,int value,const char *suffix,int x,int y){c->ops->number(c->ops->user,value,'@',suffix,x,y,*c->font_b,0);}
static void extend_image(const PharaohMessageDialogDrawLive *c,int dy){int32_t bottom=a(a(a(*c->y,dy),*c->last_image_height),8);if(bottom>*c->body_y)*c->body_y=bottom;}
/* 004C6C4C and 004C6C60 are identical selectors. Zero selects the direct branch. */
static const uint8_t resource_selector[12]={0,0,0,1,1,1,0,1,1,1,1,0};
static int special(int r){return r>=24&&r<=35&&!resource_selector[r-24];}
static void request_detail(const PharaohMessageDialogDrawLive *c){
    const PharaohMessageDialogDrawOperations *o=c->ops;
    int32_t id=*c->parameter;
    if(layout(c)->subtype!=MessageSubtypeRequest||id<0||id>=*c->event_count)return;
    const PharaohScenarioEvent *event=&c->events[id];
    const PharaohMenuMessageRecord *msg=message(c);
    int32_t quantity=msg->request_amount,r=msg->request_resource,reward=msg->request_reward;
    if(r==37)return;
    *c->text_width=0;
    if(!special(r)&&r!=28&&r!=10&&r!=36)quantity=m(quantity,100);
    o->image(o->user,a(*c->resource_base,r==36?21:r),a(*c->body_x,8),a(a(*c->body_y,*c->text_height),81));
    number(c,quantity,c->suffix_general,a(*c->body_x,20),a(a(*c->body_y,*c->text_height),86));
    /* Native plural offset is initially zero, and set by the second selector. */
    int32_t plural=special(r)||((r==28||r==10)&&quantity>1)?54:0;
    text(c,23,a(r,plural),a(a(*c->body_x,*c->text_width),20),a(a(*c->body_y,*c->text_height),86));
    if(event->type==PHARAOH_EVENT_REQUEST&&event->state<PHARAOH_REQUEST_DISPATCHED){
        *c->text_width=0;
        o->amount(o->user,8,4,reward,a(*c->body_x,220),a(a(*c->body_y,*c->text_height),86),*c->font_b,0);
        text(c,12,2,a(a(*c->body_x,*c->text_width),220),a(a(*c->body_y,*c->text_height),86));
    }
}
void pharaoh_message_dialog_draw_live(const PharaohMessageDialogDrawLive *c){
    const PharaohMessageDialogDrawOperations *o=c->ops;void *u=o->user;
    PharaohDialogLayoutRecord *l=layout(c);
    const uint8_t *body=c->language_data+l->body_offset,*title=c->language_data+l->title_offset,*subtitle=c->language_data+l->subtitle_offset;
    char bodybuf[1000],titlebuf[200],subbuf[200];
    if(*c->has_phrases){
        int32_t id=message(c)->template_id;
        if(id>=0){o->format(u,id,bodybuf,1000);body=(const uint8_t *)bodybuf;}
        id=message(c)->title_phrase;
        if(id>=0){o->format(u,id,titlebuf,200);title=(const uint8_t *)titlebuf;}
        id=message(c)->subtitle_phrase;
        if(id>=0){o->format(u,id,subbuf,200);subtitle=(const uint8_t *)subbuf;}
    }
    *c->active_font_a=*c->font_a;*c->active_font_b=*c->font_b;
    l=layout(c);*c->x=a(l->x,*c->origin_x);*c->y=a(l->y,*c->origin_y);
    if(!*c->suppress_background){o->city(u);if(*c->redraw==1)o->sidebar(u);}
    *c->padding=48;l=layout(c);if(l->type)*c->padding=32;
    *c->body_x=a(*c->x,16);o->panel(u,*c->x,*c->y,l->width,l->height);
    l=layout(c);
    if(!l->title_x){o->centered(u,title,*c->x,a(*c->y,l->subtype==MessageSubtypeTutorial?l->title_y:14),m(l->width,16),*c->font_title,0);*c->body_y=a(*c->y,48);}
    else{o->raw(u,title,a(*c->x,l->title_x),a(*c->y,l->title_y),*c->font_title,0);*c->body_y=a(*c->y,32);}
    l=layout(c);
    if(l->image){
        if(!*c->layout_id){
            l->image_x=16;l->image_y=16;
            int alt=*c->special_image_mode==2;
            o->image(u,alt?*c->special_image_alt:*c->special_image,a(*c->x,16),a(*c->y,16));
            if(alt){l=layout(c);o->pattern(u,a(a(*c->x,l->image_x),30),a(a(*c->y,l->image_y),40),2,1);}
        }else{o->image(u,a(l->image<1000?*c->image_base:*c->image_base_alt,l->image-(l->image<1000?1:1001)),a(*c->x,l->image_x),a(*c->y,l->image_y));}
        extend_image(c,layout(c)->image_y);
    }
    l=layout(c);
    if(l->image2){o->image(u,a(*c->image_base,l->image2-1),a(*c->x,l->image2_x),a(*c->y,l->image2_y));extend_image(c,layout(c)->image2_y);}
    l=layout(c);
    if(l->subtitle_x){
        *c->text_height=0;*c->subtitle_width=s(s(m(l->width,16),l->subtitle_x),16);
        o->wrapped(u,subtitle,a(*c->x,l->subtitle_x),a(*c->y,l->subtitle_y),*c->subtitle_width,*c->font_subtitle,0);
        int32_t bottom=a(a(*c->y,layout(c)->subtitle_y),*c->text_height);
        if(bottom>*c->body_y)*c->body_y=a(bottom,4);
    }
    if(!*c->line_count){
        int32_t available=s(layout(c)->height,a(s(*c->body_y,*c->y),*c->padding)/16);
        *c->scroll_up_visible=1;*c->scroll_down_visible=1;
        *c->body_height=s(available,1);*c->visible_lines=s(available,2);*c->body_width=layout(c)->width-4;
        rich(c,body,6,1);
        if(*c->line_count>*c->visible_lines)*c->scroll=s(*c->line_count,*c->visible_lines);
        else{*c->scroll=0;*c->scroll_up_visible=0;*c->scroll_down_visible=0;*c->body_width=layout(c)->width-2;}
        *c->redraw=1;
    }
    if(*c->line_count>*c->visible_lines)o->inner(u,a(a(*c->x,m(layout(c)->width,16)),-46),a(*c->body_y,26),2,s(*c->body_height,2));
    if(*c->show_video){l=layout(c);o->fill(u,a(*c->x,l->video_x),a(*c->y,l->video_y),200,200,0xf800);}
    o->inner(u,*c->body_x,*c->body_y,*c->body_width,*c->body_height);
    *c->clip_right=a(a(*c->body_x,m(*c->body_width,16)),-3);*c->clip_left=a(*c->body_x,3);
    *c->clip_top=a(*c->body_y,3);*c->clip_bottom=a(a(*c->body_y,m(*c->body_height,16)),-3);
    o->reset_links(u);
    if(layout(c)->type!=MessageTypeMessage)rich(c,body,6,0);
    else{
        if(layout(c)->subtype!=MessageSubtypeTutorial){
            *c->text_width=0;text(c,25,*c->month,a(*c->body_x,10),a(*c->body_y,6));
            o->year(u,0,*c->year,a(a(*c->body_x,*c->text_width),12),a(*c->body_y,6),*c->font_b,0);
            if(layout(c)->subtype==MessageSubtypeDisaster&&*c->parameter){
                if(*c->layout_id==251)o->amount(u,8,0,*c->parameter,a(*c->x,240),a(*c->body_y,6),*c->font_b,0);
                else text(c,41,*c->parameter,a(*c->x,240),a(*c->body_y,6));
            }else{
                text(c,63,5,a(a(*c->body_x,*c->text_width),80),a(*c->body_y,6));
                int32_t xx=a(a(*c->body_x,*c->text_width),80),yy=a(*c->body_y,6),font=*c->font_b;
                const uint8_t *name=o->player_name(u);o->raw(u,name,xx,yy,font,0);
            }
        }
        *c->text_height=0;
        switch(layout(c)->subtype){
        case MessageSubtypeDisaster:case MessageSubtypeInvasion:text(c,12,1,a(*c->x,100),a(*c->body_y,44));rich(c,body,86,0);break;
        case MessageSubtypeEmigration:{int32_t v=((const PharaohScenarioPlayerRuntime *)(const void *)c->players+*c->current_player)->sentiment_low_mood_cause;if(v>=1&&v<=5)text(c,12,v+2,a(*c->x,64),a(*c->body_y,44));rich(c,body,86,0);break;}
        case MessageSubtypeTutorial:rich(c,body,6,0);break;
        case MessageSubtypeDemandChange:case MessageSubtypePriceChange:{int subtype=layout(c)->subtype;
            /* 0047D350 is XOR EAX,EAX; RET. */
            o->image(u,a(*c->resource_base,*c->resource),a(*c->x,64),a(*c->body_y,40));
            if(subtype==MessageSubtypeDemandChange)text(c,*c->alternate_names?21:195,c->cities[*c->parameter].name_id,a(*c->x,100),a(*c->body_y,44));
            else number(c,*c->parameter,c->suffix_quantity,a(*c->x,100),a(*c->body_y,44));
            rich(c,body,86,0);break;}
        default:rich(c,body,56,0);break;
        }
        request_detail(c);o->request_buttons(u);
    }
    *c->clip_right=*c->screen_width;*c->clip_left=0;*c->clip_top=0;*c->clip_bottom=*c->screen_height;o->finish(u);
}
