#include "scenario/RequestTravel.h"
#include <stddef.h>
#include <string.h>
#include "events/EventQueries.h"

_Static_assert(sizeof(ScenarioEvent)==124 &&
    offsetof(ScenarioEvent,type)==2 &&
    offsetof(ScenarioEvent,routeRuntimeValue)==28 &&
    sizeof(EmpireRouteRecord)==324 &&
    offsetof(EmpireRouteRecord,pointCount)==321 &&
    offsetof(EmpireRouteRecord,inUse)==322,
    "native request travel fields");

int32_t RequestTravelMonths(const RequestTravelContext *c,
    const ScenarioEvent *event)
{
    int32_t index;
    if(event->type==EventInvasion){
        index=event->requestRoute.value;
        if(index<0 || index>=50) return 0;
        EmpireRouteRecord *const route=&c->routes[index];
        if(route->pointCount<=1) route->inUse=0;
        if(route->inUse==0) return 0;
    }else{
        if(!EventUsesTradeCity(event)) return 0;
        index=event->routeRuntimeValue;
        const int32_t city=EmpireCityForTradeRoute(c->cities,
            (uint32_t)index);
        uint8_t oursFirst;
        (void)EmpireRouteFindForCity(c->objects,c->cities,c->routes,
            city,&oursFirst);
    }
    return EmpireRouteTravelMonths(&c->routes[index]);
}
