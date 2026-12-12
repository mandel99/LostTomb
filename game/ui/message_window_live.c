#include "pharaoh/ui/message_window_live.h"
#include "pharaoh/commerce/resource_ids.h"
#include "pharaoh/runtime/settings_ini.h"
#include "pharaoh/ui/message_ids.h"
_Static_assert(sizeof(PharaohMessageDefinitionLive)==80,"message stride");
_Static_assert(sizeof(PharaohMessageEventLive)==48,"event stride");
_Static_assert(sizeof(PharaohMessageRequestLive)==124,"request stride");
static int raw_special(int32_t r){return r==24||r==25||r==26||r==30||r==35;}
void pharaoh_message_window_draw_live(const PharaohMessageWindowLive *c){
    const PharaohWindowDrawOperations *d=c->draw;void *u=c->user;
    const PharaohMessageDefinitionLive *m=&c->definitions[*c->id];
    const uint8_t *blob=*c->blob,*body=blob+m->body,*sub=blob+m->subtitle;
    int movie=blob[m->media]!='@';char body_buf[1000],sub_buf[200],extra_buf[200];
    if(*c->event_mode){
        int32_t t=c->events[*c->event_index].body;if(t>=0){c->format(u,t,body_buf,1000);body=(const uint8_t *)body_buf;}
        t=c->events[*c->event_index].subtitle;if(t>=0){c->format(u,t,sub_buf,200);sub=(const uint8_t *)sub_buf;}
        t=c->events[*c->event_index].extra;if(t>=0)c->format(u,t,extra_buf,200);
    }
    *c->heading=*c->heading_font;*c->highlight=*c->highlight_font;*c->y=*c->origin_y+28;*c->x=*c->origin_x;
    if(!*c->background_mode){c->city(u);if(*c->redraw==1)c->sidebar(u);}
    d->panel(d->user_data,*c->x,*c->y,30,28);d->rect(d->user_data,*c->x+7,*c->y+9,466,239,0);c->reset_links(u);
    if(movie)c->video(u,(const char *)(*c->blob+c->definitions[*c->id].media),*c->x+8,*c->y+8,0,*c->state);
    else{int32_t base=*c->image_base;int32_t image=base+pharaoh_ini_to_integer((const char *)(*c->blob+c->definitions[*c->id].media+1))-1;
        int32_t w,h;if(c->dimensions(u,image,&w,&h))d->sprite(d->user_data,image,*c->x+8+(466-w)/2,*c->y+8+(239-h)/2);}
    c->inner(u,*c->x+8,*c->y+245,29,10);c->centered_string(u,sub,*c->x+8,*c->y+414,464,*c->normal_font,0);
    *c->text_width=0;c->selection(u,25,*c->city_id,*c->x+16,*c->y+257,*c->heading_font,0);
    c->draw_year(u,0,*c->year,*c->x+18+*c->text_width,*c->y+257,*c->heading_font,0);
    m=&c->definitions[*c->id];if(m->category==MessageTypeMessage&&m->subtype==MessageSubtypeDisaster&&*c->id==251)c->amount(u,8,0,*c->argument,*c->x+90+*c->text_width,*c->y+257,*c->heading_font,0);
    else{c->selection(u,63,5,*c->x+90+*c->text_width,*c->y+257,*c->heading_font,0);int32_t x=*c->x+90+*c->text_width,y=*c->y+257,font=*c->heading_font;const char *name=c->player_name(u);d->string(d->user_data,(const uint8_t *)name,x,y,font,0);}
    m=&c->definitions[*c->id];int32_t lines=m->height-(*c->scroll_y-*c->y+*c->scroll_offset)/16;
    *c->text_height=0;*c->lines=lines-1;*c->lines_minus_one=lines-2;*c->line_width=m->width-4;
    c->rich(u,body,*c->x+16,*c->y+277,480,0,0);
    m=&c->definitions[*c->id];if(m->category==MessageTypeMessage&&m->subtype==MessageSubtypeRequest){
        int32_t request=*c->argument;const PharaohMessageRequestLive *r=request>=0&&request<*c->request_count?&c->requests[request]:0;
        const PharaohMessageEventLive *e=&c->events[*c->event_index];int32_t resource=e->resource,amount=e->amount,duration=e->duration;
        if(!raw_special(resource)&&resource!=ResourceChariots&&resource!=ResourceWeapons&&resource!=ResourceDeben)amount*=100;
        c->number(u,amount,'@',c->suffix,*c->x+8,*c->y+384,*c->heading_font,0);
        d->sprite(d->user_data,*c->resource_base+(resource==ResourceDeben?21:resource),*c->x+70,*c->y+379);
        int plural=raw_special(resource)||((resource==ResourceChariots||resource==ResourceWeapons)&&amount>1);
        c->selection(u,23,resource+(plural?54:0),*c->x+100,*c->y+384,*c->heading_font,0);
        if(r->status<2){*c->text_width=0;c->amount(u,8,4,duration,*c->x+250,*c->y+384,*c->heading_font,0);c->selection(u,12,2,*c->x+250+*c->text_width,*c->y+384,*c->heading_font,0);}
    }
    c->finish(u);
}
