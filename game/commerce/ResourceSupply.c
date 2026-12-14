#include "commerce/ResourceSupply.h"
#include "commerce/ResourceIds.h"

#include <string.h>
#include "events/EventQueries.h"
#include "commerce/EmpireQueries.h"

static uint32_t CanImport(const EmpireSupplyContext *c, int32_t resource);
static uint32_t CanImportPotentially(const EmpireSupplyContext *c,
    int32_t resource);

/* Native00559480: all ten known direct call sites consume TEST AL,AL.
 * Preserve the logical byte, rather than legacy incidental upper EAX. */
uint8_t CityResourceAvailableFromEvents(
    const ResourceAvailabilityContext *c, int32_t resource)
{
    for (uint32_t i = *c->eventCount; i != 0;) {
        const ScenarioEvent *e = &c->events[--i];
        if (e->type == EventGiftFromPharaoh && (e->itemValue == resource ||
            e->itemMin == resource || e->itemMax == resource)) return 1;
    }
    const EmpireSupplyContext *s = c->supply;
    if (resource == Bricks) {
        if ((EmpireCanProduceResource(s, 11) ||
             EmpireCanProduceResourcePotentially(s, 11)) &&
            CityResourceAvailableFromEvents(c, 9)) return 1;
        if (CityResourceAvailableFromEvents(c, 11) &&
            EmpireCanProduceResource(s, 1)) return 1;
        if (CanImportPotentially(s, 11) &&
            CityResourceAvailableFromEvents(c, 9)) return 1;
        if (CityResourceAvailableFromEvents(c, 11) &&
            CanImportPotentially(s, 9)) return 1;
        if (!CityResourceAvailableFromEvents(c, 11)) return 0;
        return CityResourceAvailableFromEvents(c, 9);
    }
    if (resource == Lamps) {
        if (!EmpireCanProduceResource(s, 11) &&
            !EmpireCanProduceResourcePotentially(s, 11) &&
            !CityResourceAvailableFromEvents(c, 11) &&
            !CityResourceAvailableFromEvents(c, 13)) return 0;
        return CanImportPotentially(s, 31) != 0;
    }
    switch (resource) {
    case Weapons: if (s->allowedBuildings[41] == 0) return 0; resource = 29; break;
    case Pottery: resource = 11; break;
    case Beer: resource = 14; break;
    case Linen: resource = 16; break;
    case LuxuryGoods: resource = 18; break;
    case Papyrus: resource = 22; break;
    case Chariots: if (s->allowedBuildings[42] == 0) return 0; resource = 20; break;
    case Paint: resource = 32; break;
    default: return 0;
    }
    return CityResourceAvailableFromEvents(c, resource);
}

/* Complete ResourceAvailability list rebuild, native005596D0. Known flags
 * persist; only the two output counts/lists are cleared before rebuilding. */
void CityResourceDetermineAvailable(
    const ResourceAvailabilityContext *c)
{
    const EmpireSupplyContext *s = c->supply;
    *c->resourceCount = 0;
    memset(c->resources, 0, 36 * sizeof(*c->resources));
    memset(c->foods, 0, 36 * sizeof(*c->foods));
    *c->foodCount = 0;
    for (int32_t resource = 1; resource < 36; ++resource) {
        if (EmpireCanProduceResource(s, resource) ||
            CanImportPotentially(s, resource) ||
            CityResourceAvailableFromEvents(c, resource) ||
            s->players[*s->currentPlayer].resourceKnown[resource] != 0) {
            c->resources[*c->resourceCount] = resource;
            ++*c->resourceCount;
        }
    }
    for (int32_t resource = 1; resource < 9; ++resource) {
        if (EmpireCanProduceResource(s, resource) ||
            CanImportPotentially(s, resource) ||
            CityResourceAvailableFromEvents(c, resource) ||
            s->players[*s->currentPlayer].foodKnown[resource] != 0) {
            c->foods[*c->foodCount] = resource;
            ++*c->foodCount;
        }
    }
    ScenarioPlayerRuntime *p = &s->players[*s->currentPlayer];
    for (int32_t i = 0; i < *c->resourceCount; ++i)
        if (c->resources[i] != 0) p->resourceKnown[c->resources[i]] = 1;
    for (int32_t i = 0; i < *c->foodCount; ++i)
        if (c->foods[i] != 0) p->foodKnown[c->foods[i]] = 1;
}

_Static_assert(offsetof(ScenarioEvent, type) == 2 &&
    offsetof(ScenarioEvent, itemValue) == 6 &&
    offsetof(ScenarioEvent, itemMin) == 8 &&
    offsetof(ScenarioEvent, itemMax) == 10,
    "native event resource fields");

static uint32_t CanImport(const EmpireSupplyContext *c, int32_t resource)
{
    const ScenarioPlayerRuntime *p = &c->players[*c->currentPlayer];
    return EmpireCanImportResource(c->cities, c->routeLimits,
        resource, p->raTradeBonusMonths, p->raTradePenaltyMonths,
        p->raTradeMinorPenaltyMonths);
}

static uint32_t CanImportPotentially(const EmpireSupplyContext *c,
    int32_t resource)
{
    const ScenarioPlayerRuntime *p = &c->players[*c->currentPlayer];
    return EmpireCanImportResourcePotentially(c->cities, c->routeLimits,
        resource, p->raTradeBonusMonths, p->raTradePenaltyMonths,
        p->raTradeMinorPenaltyMonths);
}

/* Completed EconomySupply53 algorithms; native00443B90/00443D90.
 * Recipe remapping, recursive call order and final own-city scans retained. */
uint32_t EmpireCanProduceResource(const EmpireSupplyContext *c, int32_t resource)
{
    if(resource==Beer){resource=14;if(CanImportPotentially(c, 14))return 1;}
    else if(resource==Linen){resource=16;if(CanImportPotentially(c, 16))return 1;}
    else if(resource==Paint){resource=32;if(CanImportPotentially(c, 32))return 1;}
    else if(resource==Lamps){
        if((EmpireCanProduceResource(c, 13)||EmpireCanProduceResourcePotentially(c, 13))&&CanImport(c, 31))return 1;
        if(CanImportPotentially(c, 13)&&CanImport(c, 31))return 1;
    }
    else if(resource==LuxuryGoods){resource=18;if(CanImportPotentially(c, 18))return 1;}
    else if(resource==Pottery){resource=11;if(CanImportPotentially(c, 11))return 1;}
    else if(resource==Weapons){
        resource=29;if(!c->allowedBuildings[41])return 0;
        if(CanImportPotentially(c, 29))return 1;
    }
    else if(resource==Chariots){
        resource=20;if(!c->allowedBuildings[42])return 0;
        if(CanImportPotentially(c, 20))return 1;
    }
    else if(resource==Bricks){
        if((EmpireCanProduceResource(c, 11)||EmpireCanProduceResourcePotentially(c, 11))&&EmpireCanProduceResource(c, 1))return 1;
        if((EmpireCanProduceResource(c, 11)||EmpireCanProduceResourcePotentially(c, 11))&&CanImportPotentially(c, 9))return 1;
        if(EmpireCanProduceResource(c, 1)&&CanImportPotentially(c, 11))return 1;
        if(CanImportPotentially(c, 9)&&CanImportPotentially(c, 11))return 1;
    }
    else if(resource==Papyrus){resource=22;if(CanImportPotentially(c, 22))return 1;}
    else if(resource==Straw){if(EmpireCanProduceResource(c, 1))return 1;}
    for(int32_t i=0;i<EmpireCityCount;++i){
        const EmpireCityRecord *city=&c->cities[i];
        if(city->inUse&&city->kind==EmpireCityOurs&&city->sells[resource]==1)return 1;
    }
    return 0;
}

uint32_t EmpireCanProduceResourcePotentially(const EmpireSupplyContext *c, int32_t resource)
{
    if(resource==Beer){resource=14;if(CanImportPotentially(c, 14))return 1;}
    else if(resource==Linen){resource=16;if(CanImportPotentially(c, 16))return 1;}
    else if(resource==Paint){resource=32;if(CanImportPotentially(c, 32))return 1;}
    else if(resource==LuxuryGoods){resource=18;if(CanImportPotentially(c, 18))return 1;}
    else if(resource==Pottery){resource=11;if(CanImportPotentially(c, 11))return 1;}
    else if(resource==Weapons){resource=29;if(CanImportPotentially(c, 29))return 1;}
    else if(resource==Chariots){resource=20;if(CanImportPotentially(c, 20))return 1;}
    else if(resource==Bricks){
        if((EmpireCanProduceResource(c, 1)||EmpireCanProduceResourcePotentially(c, 9))&&
           (EmpireCanProduceResource(c, 11)||EmpireCanProduceResourcePotentially(c, 11)))return 1;
    }
    else if(resource==Lamps){if(EmpireCanProduceResource(c, 13)&&CanImportPotentially(c, 31))return 1;}
    else{
        if(resource==Papyrus)resource=22;
        if(CanImportPotentially(c, resource))return 1;
    }
    for(int32_t i=0;i<EmpireCityCount;++i){
        const EmpireCityRecord *city=&c->cities[i];
        if(city->inUse&&city->kind==EmpireCityOurs&&city->sells[resource]==1)return 1;
    }
    return 0;
}
