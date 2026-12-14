#include "ui/MessageWindowLive.h"
#include "commerce/ResourceIds.h"
#include "runtime/SettingsIni.h"
#include "ui/MessageIds.h"
_Static_assert(sizeof(MessageDefinitionLive)==80,"message stride");
_Static_assert(sizeof(MessageRequestLive)==124,"request stride");
static int RawSpecial(int32_t r){return r==24||r==25||r==26||r==30||r==35;}
void MessageWindowDrawLive(const MessageWindowLive *c){
    const WindowDrawOperations *d=c->draw;void *u=c->user;
    const MessageDefinitionLive *m=&c->definitions[*c->id];
    const uint8_t *blob=*c->blob,*body=blob+m->body,*sub=blob+m->subtitle;
    int movie=blob[m->media]!='@';char bodyBuf[1000],subBuf[200],extraBuf[200];
    if(*c->eventMode){
        int32_t t=c->messages[*c->eventIndex].phrases[MessagePhraseBody];if(t>=0){c->format(u,t,bodyBuf,1000);body=(const uint8_t *)bodyBuf;}
        t=c->messages[*c->eventIndex].phrases[MessagePhraseTitle];if(t>=0){c->format(u,t,subBuf,200);sub=(const uint8_t *)subBuf;}
        t=c->messages[*c->eventIndex].phrases[MessagePhraseSubtitle];if(t>=0)c->format(u,t,extraBuf,200);
    }
    *c->heading=*c->headingFont;*c->highlight=*c->highlightFont;*c->y=*c->originY+28;*c->x=*c->originX;
    if(!*c->backgroundMode){c->city(u);if(*c->redraw==1)c->sidebar(u);}
    d->panel(d->userData,*c->x,*c->y,30,28);d->rect(d->userData,*c->x+7,*c->y+9,466,239,0);c->resetLinks(u);
    if(movie)c->video(u,(const char *)(*c->blob+c->definitions[*c->id].media),*c->x+8,*c->y+8,0,*c->state);
    else{int32_t base=*c->imageBase;int32_t image=base+IniToInteger((const char *)(*c->blob+c->definitions[*c->id].media+1))-1;
        int32_t w,h;if(c->dimensions(u,image,&w,&h))d->sprite(d->userData,image,*c->x+8+(466-w)/2,*c->y+8+(239-h)/2);}
    c->inner(u,*c->x+8,*c->y+245,29,10);c->centeredString(u,sub,*c->x+8,*c->y+414,464,*c->normalFont,0);
    *c->textWidth=0;c->selection(u,25,*c->cityId,*c->x+16,*c->y+257,*c->headingFont,0);
    c->drawYear(u,0,*c->year,*c->x+18+*c->textWidth,*c->y+257,*c->headingFont,0);
    m=&c->definitions[*c->id];if(m->category==MessageTypeMessage&&m->subtype==MessageSubtypeDisaster&&*c->id==251)c->amount(u,8,0,*c->argument,*c->x+90+*c->textWidth,*c->y+257,*c->headingFont,0);
    else{c->selection(u,63,5,*c->x+90+*c->textWidth,*c->y+257,*c->headingFont,0);int32_t x=*c->x+90+*c->textWidth,y=*c->y+257,font=*c->headingFont;const char *name=c->playerName(u);d->string(d->userData,(const uint8_t *)name,x,y,font,0);}
    m=&c->definitions[*c->id];int32_t lines=m->height-(*c->scrollY-*c->y+*c->scrollOffset)/16;
    *c->textHeight=0;*c->lines=lines-1;*c->linesMinusOne=lines-2;*c->lineWidth=m->width-4;
    c->rich(u,body,*c->x+16,*c->y+277,480,0,0);
    m=&c->definitions[*c->id];if(m->category==MessageTypeMessage&&m->subtype==MessageSubtypeRequest){
        int32_t request=*c->argument;const MessageRequestLive *r=request>=0&&request<*c->requestCount?&c->requests[request]:0;
        const int16_t *phrases=c->messages[*c->eventIndex].phrases;int32_t resource=phrases[MessagePhraseItem],amount=phrases[MessagePhraseAmount],duration=phrases[MessagePhraseMonthsToComply];
        if(!RawSpecial(resource)&&resource!=Chariots&&resource!=Weapons&&resource!=Deben)amount*=100;
        c->number(u,amount,'@',c->suffix,*c->x+8,*c->y+384,*c->headingFont,0);
        d->sprite(d->userData,*c->resourceBase+(resource==Deben?21:resource),*c->x+70,*c->y+379);
        int plural=RawSpecial(resource)||((resource==Chariots||resource==Weapons)&&amount>1);
        c->selection(u,23,resource+(plural?54:0),*c->x+100,*c->y+384,*c->headingFont,0);
        if(r->status<2){*c->textWidth=0;c->amount(u,8,4,duration,*c->x+250,*c->y+384,*c->headingFont,0);c->selection(u,12,2,*c->x+250+*c->textWidth,*c->y+384,*c->headingFont,0);}
    }
    c->finish(u);
}
