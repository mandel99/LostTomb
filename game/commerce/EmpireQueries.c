#include "commerce/EmpireQueries.h"

#include "core/StaticObjects.h"

#include <stddef.h>
#include <string.h>
#include "commerce/ResourceIds.h"
#include "walker/WalkerMotionIds.h"

_Static_assert(sizeof(EmpireObjectRecord) ==
    EmpireObjectSize, "empire object record size");
_Static_assert(offsetof(EmpireObjectRecord, cityType) == 24,
    "empire object city type offset");
_Static_assert(offsetof(EmpireObjectRecord, soldResources) == 30,
    "empire object sold resource list offset");
_Static_assert(offsetof(EmpireObjectRecord, boughtResources) == 52,
    "empire object resource list offset");
_Static_assert(offsetof(EmpireObjectRecord, tradeAmounts) == 62,
    "empire object trade amount offset");
_Static_assert(sizeof(EmpireRouteRecord) == EmpireRouteSize,
    "empire route record size");
_Static_assert(sizeof(EmpireCityRecord) == 0x6a &&
    offsetof(EmpireCityRecord, routeId) == 4 &&
    offsetof(EmpireCityRecord, isOpen) == 5 &&
    offsetof(EmpireCityRecord, mapObject) == 0x56,
    "empire city record layout");
_Static_assert(sizeof(EmpireTradeAmounts) == 0x90,
    "empire trade amount row size");
_Static_assert(offsetof(EmpireRouteRecord, firstObject) == 0x13c &&
    offsetof(EmpireRouteRecord, kind) == 0x140 &&
    offsetof(EmpireRouteRecord, inUse) == 0x142,
    "empire route record field layout");

bool EmpireCityHasTradeLimit(
    const EmpireCityRecord *cities,
    const EmpireTradeAmounts *routeLimits,
    int32_t cityId, int32_t resourceKind,
    int16_t raBonus, int16_t raPenalty, int16_t raMinorPenalty)
{
    const uint8_t routeId = cities[cityId].routeId;
    const int32_t quota = routeLimits[routeId].resource[resourceKind];
    return GodsRaAdjustValue(quota,
        raBonus, raPenalty, raMinorPenalty) > 0;
}

static uint32_t EmpireCanTradeResource(
    const EmpireCityRecord cities[EmpireCityCount],
    const EmpireTradeAmounts *routeLimits, int32_t resourceKind,
    int16_t raBonus, int16_t raPenalty, int16_t raMinorPenalty,
    bool importing, bool requireOpen)
{
    int32_t cityId;
    for (cityId = 0; cityId < EmpireCityCount; ++cityId) {
        const EmpireCityRecord *city = &cities[cityId];
        if (city->inUse != 0u &&
            (city->kind == EmpireCityPharaohTrade || city->kind == EmpireCityEgyptianTrade || city->kind == EmpireCityForeignTrade) &&
            (!requireOpen || city->isOpen != 0u) &&
            (importing ? city->sells[resourceKind] :
                city->buys[resourceKind]) == 1u &&
            EmpireCityHasTradeLimit(cities, routeLimits,
                cityId, resourceKind, raBonus, raPenalty,
                raMinorPenalty)) return 1;
    }
    return 0;
}

/* Complete one-callee C translation of Pharaoh.exe 0x00443950. */
uint32_t EmpireCanImportResource(
    const EmpireCityRecord cities[EmpireCityCount],
    const EmpireTradeAmounts *routeLimits, int32_t resourceKind,
    int16_t raBonus, int16_t raPenalty, int16_t raMinorPenalty)
{
    return EmpireCanTradeResource(cities, routeLimits, resourceKind,
        raBonus, raPenalty, raMinorPenalty, true, true);
}

/* Complete one-callee C translation of Pharaoh.exe 0x004439C0. */
uint32_t EmpireCanImportResourcePotentially(
    const EmpireCityRecord cities[EmpireCityCount],
    const EmpireTradeAmounts *routeLimits, int32_t resourceKind,
    int16_t raBonus, int16_t raPenalty, int16_t raMinorPenalty)
{
    return EmpireCanTradeResource(cities, routeLimits, resourceKind,
        raBonus, raPenalty, raMinorPenalty, true, false);
}

/* Complete one-callee C translation of Pharaoh.exe 0x00443A20. */
uint32_t EmpireCanExportResourcePotentially(
    const EmpireCityRecord cities[EmpireCityCount],
    const EmpireTradeAmounts *routeLimits, int32_t resourceKind,
    int16_t raBonus, int16_t raPenalty, int16_t raMinorPenalty)
{
    return EmpireCanTradeResource(cities, routeLimits, resourceKind,
        raBonus, raPenalty, raMinorPenalty, false, false);
}

/* Complete one-callee C translation of Pharaoh.exe 0x00443B20. */
uint32_t EmpireCanExportResource(
    const EmpireCityRecord cities[EmpireCityCount],
    const EmpireTradeAmounts *routeLimits, int32_t resourceKind,
    int16_t raBonus, int16_t raPenalty, int16_t raMinorPenalty)
{
    return EmpireCanTradeResource(cities, routeLimits, resourceKind,
        raBonus, raPenalty, raMinorPenalty, false, true);
}

uint32_t EmpireObjectCityBuysResource(
    const EmpireObjectRecord *objects, int32_t objectIndex,
    uint32_t resourceKind)
{
    const EmpireObjectRecord *const object = &objects[objectIndex];
    for (int32_t i = 0; i < EmpireCityResourceSlots; ++i) {
        if (object->boughtResources[i] == resourceKind) return 1;
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00443000. */
uint32_t EmpireObjectCitySellsResource(
    const EmpireObjectRecord *objects, int32_t objectIndex,
    uint32_t resourceKind)
{
    const EmpireObjectRecord *const object = &objects[objectIndex];
    for (int32_t i = 0; i < EmpireCitySoldResourceSlots; ++i) {
        if (object->soldResources[i] == resourceKind) return 1;
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004437B0. */
uint32_t EmpireTradeCitySellsResource(
    const EmpireObjectRecord *objects, uint32_t resourceKind)
{
    for (int32_t i = 0; i < EmpireObjectCount; ++i) {
        const EmpireObjectRecord *const object = &objects[i];
        if (object->inUse != 0 && object->kind == EmpireObjectCity &&
            (object->cityType == EmpireCityPharaohTrade || object->cityType == EmpireCityEgyptianTrade ||
             object->cityType == EmpireCityForeignTrade) &&
            EmpireObjectCitySellsResource(
                objects, i, resourceKind) != 0) {
            return 1;
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00443A80. */
uint32_t EmpireAnyCitySellsResource(
    const EmpireObjectRecord *objects, uint32_t resourceKind)
{
    for (int32_t i = 0; i < EmpireObjectCount; ++i) {
        const EmpireObjectRecord *const object = &objects[i];
        if (object->inUse != 0 && object->kind == EmpireObjectCity &&
            EmpireObjectCitySellsResource(
                objects, i, resourceKind) != 0) {
            return 1;
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004425C0. */
int32_t EmpireObjectCityImage(
    const EmpireObjectRecord *objects, int32_t objectIndex,
    int32_t scenarioRank,
    const EmpireCityImageCatalog *catalog)
{
    const EmpireObjectRecord *const object = &objects[objectIndex];
    switch (object->cityType) {
    case EmpireCityOurs:
        return scenarioRank == 10 ? catalog->rankTenCityGroup :
            catalog->defaultCityGroup;
    case EmpireCityPharaohTrade:
        return catalog->rankTenCityGroup;
    case EmpireCityPharaoh:
        return catalog->typeTwoCityGroup;
    case EmpireCityEgyptianTrade:
        return catalog->defaultCityGroup + 6;
    case EmpireCityEgyptian:
        return catalog->typeFourCityGroup + 7;
    case EmpireCityForeignTrade:
        return catalog->defaultCityGroup +
            catalog->nameOffsets[object->nameId][0];
    case EmpireCityForeign:
        return catalog->typeFourCityGroup +
            catalog->nameOffsets[object->nameId][0];
    default:
        return 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x00443900. */
uint32_t EmpireOurCitySellsResource(
    const EmpireObjectRecord *objects, uint32_t resourceKind)
{
    for (int32_t i = 0; i < EmpireObjectCount; ++i) {
        const EmpireObjectRecord *const object = &objects[i];
        if (object->inUse != 0 && object->kind == EmpireObjectCity &&
            object->cityType == EmpireCityOurs &&
            EmpireObjectCitySellsResource(
                objects, i, resourceKind) != 0) {
            return 1;
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00443AD0. */
uint32_t EmpireAnyCityBuysResource(
    const EmpireObjectRecord *objects, uint32_t resourceKind)
{
    for (int32_t i = 0; i < EmpireObjectCount; ++i) {
        const EmpireObjectRecord *const object = &objects[i];
        if (object->inUse != 0 && object->kind == EmpireObjectCity &&
            EmpireObjectCityBuysResource(
                objects, i, resourceKind) != 0) {
            return 1;
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004448E0. */
void EmpireCityResetYearlyTradeAmounts(
    const EmpireCityRecord *cities,
    EmpireTradeAmounts *tradeAmounts)
{
    for (int32_t i = 0; i < EmpireCityCount; ++i) {
        if (cities[i].inUse != 0 && cities[i].isOpen != 0) {
            memset(&tradeAmounts[cities[i].routeId].resource[1], 0,
                (EmpireResourceCount - 1u) * sizeof(int32_t));
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x00444980. */
/* Complete C translation of Pharaoh.exe 0x00444920. */
int32_t WorldMapGetCityForObject(const EmpireCityRecord *cities, int32_t object)
{
    for (int32_t city = 0; city < EmpireCityCount; ++city)
        if (cities[city].inUse != 0 && cities[city].mapObject == object) return city;
    return 0;
}

bool EmpireCityIsTradeRouteOpen(
    const EmpireCityRecord *cities, uint32_t routeId)
{
    for (int32_t i = 0; i < EmpireCityCount; ++i) {
        if (cities[i].inUse != 0 && cities[i].routeId == routeId) {
            return cities[i].isOpen != 0;
        }
    }
    return false;
}

/* Complete C translation of Pharaoh.exe 0x004449D0. */
int32_t EmpireCityForTradeRoute(
    const EmpireCityRecord *cities, uint32_t routeId)
{
    for (int32_t i = 0; i < EmpireCityCount; ++i) {
        if (cities[i].inUse != 0 && cities[i].routeId == routeId) {
            return i;
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00442EF0. */
void EmpireEditorObjectsStart(
    EmpireObjectRecord objects[EmpireObjectCount],
    int16_t *selectedScenarioFlag)
{
    int32_t cityCount = 0;
    for (int32_t i = 0; i < EmpireObjectCount; ++i) {
        EmpireObjectRecord *const object = &objects[i];
        if (object->inUse == 0) continue;
        if (object->cityTypeCountdown != 0) --object->cityTypeCountdown;
        if (object->kind == EmpireObjectCity && object->cityType == EmpireCityOurs) ++cityCount;
    }
    *selectedScenarioFlag = cityCount < 0 ? 0 : 1;
    if (cityCount != 1) {
        for (int32_t i = 0; i < EmpireObjectCount; ++i) {
            EmpireObjectRecord *const object = &objects[i];
            if (object->inUse != 0 && object->kind == EmpireObjectCity &&
                object->cityType == EmpireCityOurs && object->cityTypeCountdown == 0) {
                object->cityType = EmpireCityEgyptian;
            }
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x00442F80. */
void EmpireEditorUpdateCityKinds(
    EmpireObjectRecord objects[EmpireObjectCount])
{
    int32_t cityCount = 0;
    for (int32_t i = 0; i < EmpireObjectCount; ++i) {
        EmpireObjectRecord *const object = &objects[i];
        if (object->inUse == 0) continue;
        if (object->cityTypeCountdown != 0) --object->cityTypeCountdown;
        if (object->kind == EmpireObjectCity &&
            (object->cityType == EmpireCityPharaohTrade || object->cityType == EmpireCityPharaoh)) {
            ++cityCount;
        }
    }
    if (cityCount != 1) {
        for (int32_t i = 0; i < EmpireObjectCount; ++i) {
            EmpireObjectRecord *const object = &objects[i];
            if (object->inUse != 0 && object->kind == EmpireObjectCity &&
                (object->cityType == EmpireCityPharaohTrade || object->cityType == EmpireCityPharaoh) &&
                object->cityTypeCountdown == 0) {
                object->cityType = object->cityType == EmpireCityPharaohTrade ? EmpireCityEgyptianTrade : EmpireCityEgyptian;
            }
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x00443710. */
int32_t EmpireCountFoodKinds(
    const EmpireObjectRecord *objects)
{
    int32_t counts[EmpireResourceCount] = { 0 };
    for (int32_t i = 0; i < EmpireObjectCount; ++i) {
        const EmpireObjectRecord *const object = &objects[i];
        int32_t slots;
        if (object->inUse == 0 || object->kind != EmpireObjectCity) continue;
        if (object->cityType == EmpireCityOurs) {
            slots = 8;
        } else if (object->cityType > EmpireCityForeign || object->routeId == 0) {
            continue;
        } else {
            slots = EmpireCitySoldResourceSlots;
        }
        for (int32_t slot = 0; slot < slots; ++slot) {
            const uint8_t resource = object->soldResources[slot];
            if (resource > 0 && resource < 9) ++counts[resource];
        }
    }
    int32_t kinds = 0;
    for (int32_t resource = ResourceNone;
         resource < EmpireResourceCount; ++resource) {
        if (counts[resource] != 0) ++kinds;
    }
    return kinds;
}

/* Complete C translation of Pharaoh.exe 0x00409820. */
bool EmpireEditorFoodKindsValid(
    const EmpireObjectRecord *objects)
{
    return EmpireCountFoodKinds(objects) < 5;
}

/* Complete C translation of Pharaoh.exe 0x00447430. */
int32_t EmpireRouteFindForCity(
    const EmpireObjectRecord *objects,
    const EmpireCityRecord *cities,
    EmpireRouteRecord *routes, int32_t cityId,
    uint8_t *oursFirst)
{
    int32_t ours = 0;
    while (ours < EmpireObjectCount &&
           (objects[ours].inUse == 0 || objects[ours].kind != EmpireObjectCity ||
            objects[ours].cityType != EmpireCityOurs)) {
        ++ours;
    }
    if (ours >= EmpireObjectCount) return -1;

    const int32_t theirs = cities[cityId].mapObject;
    for (int32_t i = 0; i < EmpireRouteCount; ++i) {
        EmpireRouteRecord *const route = &routes[i];
        if (route->pointCount < 2) route->inUse = 0;
        if (route->inUse != 0 &&
            (route->firstObject == theirs || route->lastObject == theirs) &&
            (route->firstObject == ours || route->lastObject == ours)) {
            *oursFirst = route->firstObject == ours;
            return i;
        }
    }
    return -1;
}

uint32_t EmpireRouteIsSea(
    const EmpireRouteRecord *routes, int32_t routeKind)
{
    if (routeKind >= 0 && routeKind < 50)
        return routes[routeKind].kind == EmpireRouteSea;
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004477D0. */
int32_t EmpireRouteTravelMonths(
    const EmpireRouteRecord *route)
{
    const int32_t distance = (int32_t)((uint32_t)route->pathLength *
        (uint32_t)route->step);
    const int32_t months = distance / 400;
    return months < 1 ? 1 : months;
}

uint8_t EmpireObjectTradeAmount(
    const EmpireObjectRecord *objects, int32_t objectIndex,
    int32_t resourceKind)
{
    const EmpireObjectRecord *const object = &objects[objectIndex];
    const uint8_t amount = object->tradeAmounts[resourceKind];
    if (object->kind == EmpireObjectCity && object->cityType != EmpireCityOurs && amount < 41)
        return amount;
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00442800. Unsigned arithmetic
 * preserves the native DWORD wrap before each signed comparison. */
void EmpireCheckScrollBoundariesBorrowed(
    const EmpireScrollBorrowedBounds *b)
{
    int32_t x=*b->x;
    if(x<0){x=0;*b->x=0;}
    uint32_t extent=(uint32_t)*b->horizontalInset*2u;
    extent-=(uint32_t)*b->windowWidth;
    int32_t bound=(int32_t)((uint32_t)*b->contentWidth+extent);
    if(bound<=x)*b->x=(int32_t)((uint32_t)bound-1u);
    int32_t y=*b->y;
    if(y<0){y=0;*b->y=0;}
    extent=(uint32_t)*b->bottomInset;
    extent-=(uint32_t)*b->windowHeight;
    extent+=(uint32_t)*b->topInset;
    bound=(int32_t)((uint32_t)*b->contentHeight+extent);
    if(bound<=y)*b->y=(int32_t)((uint32_t)bound-1u);
}

/* Existing normalized API delegates to the same complete442800 algorithm. */
void EmpireCheckScrollBoundaries(EmpireScrollBounds *b)
{
    const EmpireScrollBorrowedBounds borrowed={
        &b->x,&b->y,&b->contentWidth,&b->contentHeight,&b->horizontalInset,
        &b->topInset,&b->bottomInset,&b->windowWidth,&b->windowHeight
    };
    EmpireCheckScrollBoundariesBorrowed(&borrowed);
}

/* Complete C translation of Pharaoh.exe 0x00442730. */
void EmpireScrollMap(
    const EmpireScrollBorrowedBounds *bounds, int32_t direction)
{
    if (direction == WalkerDirectionArrived) return;
    switch (direction) {
    case WalkerDirectionTop: *bounds->y -= 20; break;
    case WalkerDirectionTopRight: *bounds->y -= 20; *bounds->x += 20; break;
    case WalkerDirectionRight: *bounds->x += 20; break;
    case WalkerDirectionBottomRight: *bounds->y += 20; *bounds->x += 20; break;
    case WalkerDirectionBottom: *bounds->y += 20; break;
    case WalkerDirectionBottomLeft: *bounds->y += 20; *bounds->x -= 20; break;
    case WalkerDirectionLeft: *bounds->x -= 20; break;
    case WalkerDirectionTopLeft: *bounds->y -= 20; *bounds->x -= 20; break;
    default: break;
    }
    EmpireCheckScrollBoundariesBorrowed(bounds);
}
