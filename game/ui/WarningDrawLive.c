#include "ui/WarningDrawLive.h"
#include "ui/WindowIds.h"
void WarningDrawLive(const WarningDrawLiveState *c)
{
    const WindowDrawOperations *d=c->draw; void *u=d->userData;
    CityWarning *w=*c->warnings;
    if(*c->windowId!=WindowCity && *c->windowId!=WindowCityAlternate)c->clear(u);
    int32_t offset=*c->extraOffset?70:0;
    uint8_t state=*c->windowId;
    if((state==WindowCity||state==WindowCityAlternate||state==WindowCityBuildMenu)&&c->selectHint(u)){
        int32_t y=w[0].y+offset;
        c->animated(u,9,w[0].x-229,y,29,1,1);
        d->sprite(u,*c->warningImage+16,w[0].x-228,y+2);
        d->sprite(u,*c->warningImage+16,w[0].x+200,y+2);
        c->rawCentered(u,(const uint8_t *)c->hint->current,w[0].x-229,y+4,460,c->window->fonts[4],0);
        offset+=25;
    }
    *c->activeCount=0;
    for(int32_t i=0;i<5;i++){
        CityWarning *r=&w[i];
        if(!r->inUse)continue;
        ++*c->activeCount;
        int32_t y=r->y+offset,x=r->x,width=r->boxWidth;
        c->animated(u,i+9,x-width/2+1,y,width/16+1,0,1);
        if(c->animations[i]>40){
            if(r->boxWidth<460){
                d->sprite(u,*c->warningImage+15,x-r->boxWidth/2+2,y+2);
                d->sprite(u,*c->warningImage+15,x+r->boxWidth/2-30,y+2);
            }
            c->rawCentered(u,(const uint8_t *)r->text,x-r->boxWidth/2+1,y+4,r->boxWidth,c->window->fonts[4],0);
        }
        if(c->click(u,i+9)){*c->refresh=1;c->animations[i]=(int32_t)((uint32_t)c->animations[i]+4);}
        if(*c->clock>(int32_t)((uint32_t)r->time+15000))r->inUse=0;
    }
}
