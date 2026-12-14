#include "scenario/AllowedBuildings.h"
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
        if ((EmpireCanProduceResource(s, Clay) ||
             EmpireCanProduceResourcePotentially(s, Clay)) &&
            CityResourceAvailableFromEvents(c, Straw)) return 1;
        if (CityResourceAvailableFromEvents(c, Clay) &&
            EmpireCanProduceResource(s, Grain)) return 1;
        if (CanImportPotentially(s, Clay) &&
            CityResourceAvailableFromEvents(c, Straw)) return 1;
        if (CityResourceAvailableFromEvents(c, Clay) &&
            CanImportPotentially(s, Straw)) return 1;
        if (!CityResourceAvailableFromEvents(c, Clay)) return 0;
        return CityResourceAvailableFromEvents(c, Straw);
    }
    if (resource == Lamps) {
        if (!EmpireCanProduceResource(s, Clay) &&
            !EmpireCanProduceResourcePotentially(s, Clay) &&
            !CityResourceAvailableFromEvents(c, Clay) &&
            !CityResourceAvailableFromEvents(c, Pottery)) return 0;
        return CanImportPotentially(s, Oil) != 0;
    }
    switch (resource) {
    case Weapons: if (s->allowedBuildings[AllowedWeaponsmith] == 0) return 0; resource = Copper; break;
    case Pottery: resource = Clay; break;
    case Beer: resource = Barley; break;
    case Linen: resource = Flax; break;
    case LuxuryGoods: resource = Gems; break;
    case Papyrus: resource = Reeds; break;
    case Chariots: if (s->allowedBuildings[AllowedChariotMaker] == 0) return 0; resource = Wood; break;
    case Paint: resource = Henna; break;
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
    for (int32_t resource = Grain; resource < ResourceStorableEnd; ++resource) {
        if (EmpireCanProduceResource(s, resource) ||
            CanImportPotentially(s, resource) ||
            CityResourceAvailableFromEvents(c, resource) ||
            s->players[*s->currentPlayer].resourceKnown[resource] != 0) {
            c->resources[*c->resourceCount] = resource;
            ++*c->resourceCount;
        }
    }
    for (int32_t resource = Grain; resource < ResourceFoodEnd; ++resource) {
        if (EmpireCanProduceResource(s, resource) ||
            CanImportPotentially(s, resource) ||
            CityResourceAvailableFromEvents(c, resource) ||
            s->players[*s->currentPlayer].foodKnown[resource] != 0) {
            c->foods[*c->foodCount] = resource;
            ++*c->foodCount;
        }
    }
    CityRecord *p = &s->players[*s->currentPlayer];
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
    const CityRecord *p = &c->players[*c->currentPlayer];
    return EmpireCanImportResource(c->cities, c->routeLimits,
        resource, p->raTradeBonusMonths, p->raTradePenaltyMonths,
        p->raTradeMinorPenaltyMonths);
}

static uint32_t CanImportPotentially(const EmpireSupplyContext *c,
    int32_t resource)
{
    const CityRecord *p = &c->players[*c->currentPlayer];
    return EmpireCanImportResourcePotentially(c->cities, c->routeLimits,
        resource, p->raTradeBonusMonths, p->raTradePenaltyMonths,
        p->raTradeMinorPenaltyMonths);
}

/* Completed EconomySupply53 algorithms; native00443B90/00443D90.
 * Recipe remapping, recursive call order and final own-city scans retained. */
uint32_t EmpireCanProduceResource(const EmpireSupplyContext *c, int32_t resource)
{
    if(resource==Beer){resource=Barley;if(CanImportPotentially(c, Barley))return 1;}
    else if(resource==Linen){resource=Flax;if(CanImportPotentially(c, Flax))return 1;}
    else if(resource==Paint){resource=Henna;if(CanImportPotentially(c, Henna))return 1;}
    else if(resource==Lamps){
        if((EmpireCanProduceResource(c, Pottery)||EmpireCanProduceResourcePotentially(c, Pottery))&&CanImport(c, Oil))return 1;
        if(CanImportPotentially(c, Pottery)&&CanImport(c, Oil))return 1;
    }
    else if(resource==LuxuryGoods){resource=Gems;if(CanImportPotentially(c, Gems))return 1;}
    else if(resource==Pottery){resource=Clay;if(CanImportPotentially(c, Clay))return 1;}
    else if(resource==Weapons){
        resource=Copper;if(!c->allowedBuildings[AllowedWeaponsmith])return 0;
        if(CanImportPotentially(c, Copper))return 1;
    }
    else if(resource==Chariots){
        resource=Wood;if(!c->allowedBuildings[AllowedChariotMaker])return 0;
        if(CanImportPotentially(c, Wood))return 1;
    }
    else if(resource==Bricks){
        if((EmpireCanProduceResource(c, Clay)||EmpireCanProduceResourcePotentially(c, Clay))&&EmpireCanProduceResource(c, Grain))return 1;
        if((EmpireCanProduceResource(c, Clay)||EmpireCanProduceResourcePotentially(c, Clay))&&CanImportPotentially(c, Straw))return 1;
        if(EmpireCanProduceResource(c, Grain)&&CanImportPotentially(c, Clay))return 1;
        if(CanImportPotentially(c, Straw)&&CanImportPotentially(c, Clay))return 1;
    }
    else if(resource==Papyrus){resource=Reeds;if(CanImportPotentially(c, Reeds))return 1;}
    else if(resource==Straw){if(EmpireCanProduceResource(c, Grain))return 1;}
    for(int32_t i=0;i<EmpireCityCount;++i){
        const EmpireCityRecord *city=&c->cities[i];
        if(city->inUse&&city->kind==EmpireCityOurs&&city->sells[resource]==1)return 1;
    }
    return 0;
}

uint32_t EmpireCanProduceResourcePotentially(const EmpireSupplyContext *c, int32_t resource)
{
    if(resource==Beer){resource=Barley;if(CanImportPotentially(c, Barley))return 1;}
    else if(resource==Linen){resource=Flax;if(CanImportPotentially(c, Flax))return 1;}
    else if(resource==Paint){resource=Henna;if(CanImportPotentially(c, Henna))return 1;}
    else if(resource==LuxuryGoods){resource=Gems;if(CanImportPotentially(c, Gems))return 1;}
    else if(resource==Pottery){resource=Clay;if(CanImportPotentially(c, Clay))return 1;}
    else if(resource==Weapons){resource=Copper;if(CanImportPotentially(c, Copper))return 1;}
    else if(resource==Chariots){resource=Wood;if(CanImportPotentially(c, Wood))return 1;}
    else if(resource==Bricks){
        if((EmpireCanProduceResource(c, Grain)||EmpireCanProduceResourcePotentially(c, Straw))&&
           (EmpireCanProduceResource(c, Clay)||EmpireCanProduceResourcePotentially(c, Clay)))return 1;
    }
    else if(resource==Lamps){if(EmpireCanProduceResource(c, Pottery)&&CanImportPotentially(c, Oil))return 1;}
    else{
        if(resource==Papyrus)resource=Reeds;
        if(CanImportPotentially(c, resource))return 1;
    }
    for(int32_t i=0;i<EmpireCityCount;++i){
        const EmpireCityRecord *city=&c->cities[i];
        if(city->inUse&&city->kind==EmpireCityOurs&&city->sells[resource]==1)return 1;
    }
    return 0;
}
