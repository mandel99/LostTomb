#include "ui/CityMessagePublish.h"
#include "ui/WindowIds.h"
#include "ui/WindowStateActions.h"
#include "core/StaticObjects.h"
#include <stddef.h>
#include <string.h>
#include "ui/MessageIds.h"

_Static_assert(sizeof(MenuMessageRecord)==48 &&
    offsetof(MenuMessageRecord,kind)==8 &&
    offsetof(MenuMessageRecord,message)==10 &&
    offsetof(MenuMessageRecord,sequence)==12 &&
    offsetof(MenuMessageRecord,read)==14 &&
    offsetof(MenuMessageRecord,source)==15 &&
    offsetof(MenuMessageRecord,templateId)==16 &&
    offsetof(MenuMessageRecord,native26)==38 &&
    sizeof(CityMessageMediaLayout)==80 &&
    offsetof(CityMessageMediaLayout,subtype)==2 &&
    offsetof(CityMessageMediaLayout,mediaOffset)==60,
    "native message publication layouts");

void CityMessagePost(const CityMessagePublishContext *c,
    int32_t message,uint32_t argument0,uint32_t argument1,
    const int16_t *parameters,uint8_t forcePopup)
{
    const CityMessageQueueContext *const q=c->ui;
    *q->popup=forcePopup!=0?1:
        CityMessageShouldPopup(c->policy,message,parameters);
    const uint8_t window=*c->windowId;
    if(window==WindowLegionCommand || window==WindowFortLegionCommand || window==WindowTransportCommand || window==WindowWarshipCommand)
        *c->windowId=WindowCity;
    int32_t index=CityMessageNewId(q->messages);
    if(index==-1) return;
    SoundEffectRequest(c->sound,c->soundOperations,9);
    if(*q->popup==0) *c->messageButtonAlert=1;
    MenuMessageRecord *event=&q->messages[index];
    int16_t year;
    memcpy(&year,c->currentYear,sizeof(year));
    const uint32_t used=*c->messagesUsed;
    event->message=(int16_t)message;
    event->read=0;
    event->kind=year;
    event->source=*(const uint8_t *)c->currentMonth;
    event->first=argument0;
    event->second=argument1;
    const uint32_t sequence=*c->nextSequence;
    event->sequence=(int16_t)sequence;
    *c->messagesUsed=used+1;
    *c->newestIndex=index;
    *c->nextSequence=sequence+1;
    uint8_t templated=0;
    uint8_t *const packet=(uint8_t *)event+16;
    if(parameters==NULL){
        const int16_t missing=-1;
        event->templateId=missing;
        memcpy(packet+2,&missing,2);
        memcpy(packet+4,&missing,2);
    }else{
        const uint8_t *const source=(const uint8_t *)parameters;
        /* Native forward REP MOVSD(7), MOVSW; overlap order is observable. */
        for(int32_t i=0;i<7;++i){
            uint32_t value;
            memcpy(&value,source+i*4,4);
            memcpy(packet+i*4,&value,4);
        }
        uint16_t last;
        memcpy(&last,source+28,2);
        memcpy(packet+28,&last,2);
        templated=*parameters>=0;
    }
    if(*c->windowId==WindowCity){
        CityMessageSetCategory((uint32_t)message,q->category);
        index=*c->newestIndex;
    }
    const CityMessageMediaLayout *const layout=&q->layouts[message];
    if(layout->subtype==MessageSubtypeDisaster || layout->subtype==MessageSubtypeInvasion){
        *c->specialMessagePresent=1;
        *c->specialMessageFlag=1;
    }
    if(*q->popup!=0){
        if(*c->windowId==WindowCity){
            event=&q->messages[index];
            *q->shownIndex=index;
            *q->delay=5;
            event->read=1;
            const uint32_t month=event->source;
            *q->year=event->kind;
            const uint32_t first=event->first;
            *q->month=month;
            const uint32_t second=event->second;
            *q->modalReset=0;
            *q->first=first;
            *q->second=second;
            *q->currentMessage=message;
            TooltipInvalidate(*q->currentTick,q->tooltipId,
                q->tooltipTick);
            const char *const filename=*q->strings+layout->mediaOffset;
            if(FileExistsWithMediaFallback(q->files,filename)==0)
                (void)NativeReturnZero0047d350();
            else *q->showVideo=1;
            CityMessageDialogShow(q,*q->currentMessage,templated);
        }else{
            for(int32_t i=0;i<20;++i) if(q->queue[i]==0){
                q->queue[i]=q->messages[index].sequence;
                break;
            }
        }
    }else if(*c->postedOnce==1){
        /* Both native7/6 argument branches call this genuine zero leaf. */
        (void)NativeReturnZero0047d350();
    }
    *c->postedOnce=1;
    *q->popup=0;
    *q->redraw=1;
}
