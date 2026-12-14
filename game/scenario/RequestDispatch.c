#include "scenario/RequestDispatch.h"
#include <stddef.h>
#include "events/EventActions.h"

_Static_assert(offsetof(ScenarioEvent,item)==4 &&
    offsetof(ScenarioEvent,amount)==12 &&
    offsetof(ScenarioEvent,monthsLeft)==46 &&
    offsetof(ScenarioEvent,state)==48,
    "native request fields");

/* The native inlines one generator advance (0x004D7090) on D3B1C4..D3B384,
   then takes the first seed's low two bits. */
static int16_t DeliveryMonths(const RandomGeneratorContext *r)
{
    RandomGeneratorAdvance(r);
    return (int16_t)((r->values->seed1&3)+1);
}

void ScenarioRequestDispatch(const RequestDispatchContext *c,
    int32_t eventId)
{
    if(eventId<0 || eventId>=*c->eventCount) return;
    ScenarioEvent *const event=&c->events[eventId];
    const int32_t amount=event->amount.value;
    event->state=(int16_t)((event->state!=RequestNormal)+2);
    const int32_t item=event->item.value;
    if(item==36){
        event->monthsLeft=DeliveryMonths(c->random);
        *c->treasury-=(uint32_t)amount;
        *c->requestExpenses+=(uint32_t)amount;
    }else if(item==37){
        event->state=RequestReceived;
        event->monthsLeft=(int16_t)RequestTravelMonths(c->travel,event);
        FormationLegionsDispatchToRequest(c->military,event->id);
        if(event->monthsLeft<=0) event->monthsLeft=12;
    }else{
        event->monthsLeft=DeliveryMonths(c->random);
        /* Native WORD amount*100 cannot overflow signed32. */
        (void)StorageWithdrawCity(c->storage,*c->currentPlayer,item,amount*100);
    }
}
