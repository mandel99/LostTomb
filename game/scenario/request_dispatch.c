#include "pharaoh/scenario/request_dispatch.h"
#include <stddef.h>
#include "pharaoh/events/event_actions.h"

_Static_assert(offsetof(PharaohScenarioEvent,item)==4 &&
    offsetof(PharaohScenarioEvent,amount)==12 &&
    offsetof(PharaohScenarioEvent,months_left)==46 &&
    offsetof(PharaohScenarioEvent,state)==48,
    "native request fields");

/* The native inlines one generator advance (0x004D7090) on D3B1C4..D3B384,
   then takes the first seed's low two bits. */
static int16_t delivery_months(const PharaohRandomGeneratorContext *r)
{
    pharaoh_random_generator_advance(r);
    return (int16_t)((r->values->seed_1&3)+1);
}

void pharaoh_scenario_request_dispatch(const PharaohRequestDispatchContext *c,
    int32_t event_id)
{
    if(event_id<0 || event_id>=*c->event_count) return;
    PharaohScenarioEvent *const event=&c->events[event_id];
    const int32_t amount=event->amount.value;
    event->state=(int16_t)((event->state!=0)+2);
    const int32_t item=event->item.value;
    if(item==36){
        event->months_left=delivery_months(c->random);
        *c->treasury-=(uint32_t)amount;
        *c->request_expenses+=(uint32_t)amount;
    }else if(item==37){
        event->state=PHARAOH_REQUEST_RECEIVED;
        event->months_left=(int16_t)pharaoh_request_travel_months(c->travel,event);
        pharaoh_formation_legions_dispatch_to_request(c->military,event->id);
        if(event->months_left<=0) event->months_left=12;
    }else{
        event->months_left=delivery_months(c->random);
        /* Native WORD amount*100 cannot overflow signed32. */
        (void)pharaoh_storage_withdraw_city(c->storage,*c->current_player,item,amount*100);
    }
}
