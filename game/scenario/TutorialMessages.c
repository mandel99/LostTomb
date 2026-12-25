#include "scenario/TutorialMessages.h"

#include <string.h>
#include "ui/MessageIds.h"

static int16_t LegionMessageBody(int infantry,int archers,int chariots)
{
    if(infantry){
        if(archers) return (int16_t)(chariots?592:589);
        return (int16_t)(chariots?590:586);
    }
    if(archers) return (int16_t)(chariots?591:587);
    return 588;
}

/* Complete MissionProgress reuse; preserve the observed retained packet
   instead of the reference candidate's unqualified zero initialization. */
void TutorialUpdateMissionMessages(
    const TutorialMissionMessagesContext *c)
{
    const TutorialCompletionContext *const t=c->completion;
    if(*t->advisorOverride!=0) return;
    for(int32_t i=15;i<=25;++i){
        if(t->flags[i]==0 && t->rules[i].missionThreshold==*t->missionId)
            TutorialSetFlag(t,i);
    }
    /* 0x00417CC6..0x00417D05: the posted flag and the soldiers carried
       over in each legion kind. */
    if(*t->legionMessagePosted!=0) return;
    const int infantry=t->carriedLegions[0].soldiers!=0 && c->allowedLegions[0]!=0;
    const int archers=t->carriedLegions[1].soldiers!=0 && c->allowedLegions[1]!=0;
    const int chariots=t->carriedLegions[2].soldiers!=0 && c->allowedLegions[2]!=0;
    if(infantry || archers || chariots){
        /* Native 0x00417B40 reserves 32 stack bytes, then 0x004E0CF0 copies
           the first 30.  Only slots 0, 1 and 8 are initialized before that
           copy; the remaining packet bytes have no declared C input and
           are zeroed, as in the monument-completion packets of the original saves. */
        union { uint8_t bytes[30]; int16_t words[15]; } parameters={{0}};
        const int16_t body=585,title=584;
        const int16_t legionBody=LegionMessageBody(infantry,archers,chariots);
        memcpy(parameters.bytes,&body,sizeof body);
        memcpy(parameters.bytes+sizeof body,&title,sizeof title);
        memcpy(parameters.bytes+8*sizeof(int16_t),&legionBody,sizeof legionBody);
        *t->messages->ui->popup=1;
        CityMessagePost(t->messages,MessageTextTemplate,0,0,
            parameters.words,0);
    }
    *t->legionMessagePosted=1;
}
