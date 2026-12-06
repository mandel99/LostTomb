#include "pharaoh/ui/warning_draw_live.h"
#include "pharaoh/ui/window_ids.h"
void pharaoh_warning_draw_live(const PharaohWarningDrawLive *c)
{
    const PharaohWindowDrawOperations *d=c->draw; void *u=d->user_data;
    PharaohCityWarning *w=*c->warnings;
    if(*c->window_id!=WindowCity && *c->window_id!=0x12)c->clear(u);
    int32_t offset=*c->extra_offset?70:0;
    uint8_t state=*c->window_id;
    if((state==1||state==0x12||state==6)&&c->select_hint(u)){
        int32_t y=w[0].y+offset;
        c->animated(u,9,w[0].x-229,y,29,1,1);
        d->sprite(u,*c->warning_image+16,w[0].x-228,y+2);
        d->sprite(u,*c->warning_image+16,w[0].x+200,y+2);
        c->raw_centered(u,(const uint8_t *)c->hint->current,w[0].x-229,y+4,460,c->window->fonts[4],0);
        offset+=25;
    }
    *c->active_count=0;
    for(int32_t i=0;i<5;i++){
        PharaohCityWarning *r=&w[i];
        if(!r->in_use)continue;
        ++*c->active_count;
        int32_t y=r->y+offset,x=r->x,width=r->box_width;
        c->animated(u,i+9,x-width/2+1,y,width/16+1,0,1);
        if(c->animations[i]>40){
            if(r->box_width<460){
                d->sprite(u,*c->warning_image+15,x-r->box_width/2+2,y+2);
                d->sprite(u,*c->warning_image+15,x+r->box_width/2-30,y+2);
            }
            c->raw_centered(u,(const uint8_t *)r->text,x-r->box_width/2+1,y+4,r->box_width,c->window->fonts[4],0);
        }
        if(c->click(u,i+9)){*c->refresh=1;c->animations[i]=(int32_t)((uint32_t)c->animations[i]+4);}
        if(*c->clock>(int32_t)((uint32_t)r->time+15000))r->in_use=0;
    }
}
