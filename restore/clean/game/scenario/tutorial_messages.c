#include "pharaoh/scenario/tutorial_messages.h"

#include <string.h>
#include "pharaoh/ui/message_ids.h"

static int16_t legion_message_body(int infantry,int archers,int chariots)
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
void pharaoh_tutorial_update_mission_messages(
    const PharaohTutorialMissionMessagesContext *c)
{
    const PharaohTutorialCompletionContext *const t=c->completion;
    if(*t->advisor_override!=0) return;
    for(int32_t i=15;i<=25;++i){
        if(t->flags[i]==0 && t->rules[i].mission_threshold==*t->mission_id)
            pharaoh_tutorial_set_flag(t,i);
    }
    if(t->menu_flags[44]!=0) return;
    const int infantry=t->menu_flags[60]!=0 && c->allowed_legions[0]!=0;
    const int archers=t->menu_flags[72]!=0 && c->allowed_legions[1]!=0;
    const int chariots=t->menu_flags[84]!=0 && c->allowed_legions[2]!=0;
    if(infantry || archers || chariots){
        /* Native 0x00417B40 reserves 32 stack bytes, then 0x004E0CF0 copies
           the first 30.  Only slots 0, 1 and 8 are initialized before that
           copy; the remaining packet bytes have no declared C input. */
        union { uint8_t bytes[30]; int16_t words[15]; } parameters;
        const int16_t body=585,title=584;
        const int16_t legion_body=legion_message_body(infantry,archers,chariots);
        memcpy(parameters.bytes,&body,sizeof body);
        memcpy(parameters.bytes+sizeof body,&title,sizeof title);
        memcpy(parameters.bytes+8*sizeof(int16_t),&legion_body,sizeof legion_body);
        *t->messages->ui->popup=1;
        pharaoh_city_message_post(t->messages,MessageTemplateGeneral,0,0,
            parameters.words,0);
    }
    t->menu_flags[44]=1;
}
