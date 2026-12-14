#include "commerce/EmpireCityInit.h"

#include "core/MemoryFill.h"
#include "commerce/EmpireQueries.h"
#include "commerce/ResourceIds.h"

/* Complete typed translation of Pharaoh.exe 0x00444720. */
void EmpireObjectsInitCities(
    EmpireCityInitContext *context)
{
    int32_t objectIndex;
    int32_t cityIndex = 1;

    MemoryFillBytes((uint32_t *)(void *)context->cities,
        EmpireCityCount * (uint32_t)sizeof(*context->cities), 0);

    for (objectIndex = 0;
         objectIndex < EmpireObjectCount; ++objectIndex) {
        EmpireObjectRecord *const object =
            &context->objects[objectIndex];
        EmpireCityRecord *city;
        int32_t resource;

        if (object->inUse == 0 || object->kind != EmpireObjectCity) continue;
        if (cityIndex >= EmpireCityCount) return;

        city = &context->cities[cityIndex++];
        city->inUse = 1;
        city->kind = object->cityType;
        city->nameId = object->nameId;
        if (object->routeId > 0x13) object->routeId = 0x13;
        city->routeId = object->routeId;
        city->isOpen = object->isOpen;
        city->costToOpen = object->costToOpen;
        city->isSeaTrade = (uint8_t)EmpireRouteIsSea(
            context->routes, city->routeId);

        for (resource = Grain; resource < EmpireResourceCount;
             ++resource) {
            uint8_t amount;

            city->sells[resource] = 0;
            city->buys[resource] = 0;
            if (city->kind == EmpireCityOurs || city->kind == EmpireCityPharaohTrade || city->kind == EmpireCityEgyptianTrade ||
                city->kind == EmpireCityForeignTrade) {
                /* 0x004447DD/0x004447F4 test EAX and store 1. */
                if (EmpireObjectCitySellsResource(
                        context->objects, objectIndex,
                        (uint32_t)resource) != 0)
                    city->sells[resource] = 1;
                if (EmpireObjectCityBuysResource(
                        context->objects, objectIndex,
                        (uint32_t)resource) != 0)
                    city->buys[resource] = 1;
            }

            amount = EmpireObjectTradeAmount(
                context->objects, objectIndex, resource);
            (*context->tradeAmountDefaults)[city->routeId]
                .resource[resource] = amount == 1 ? 15 :
                    amount == 2 ? 25 : amount == 3 ? 40 : 0;
            (*context->tradeAmounts)[city->routeId]
                .resource[resource] = 0;
        }

        city->unreadDefault = 10;
        city->traderEntryDelay = 4;
        city->traderBlocked = 0;
        /* 0x004448A1-0x004448A9: three trader slots cleared again after the
           block clear 0x0040F8F0. */
        city->traderWalkers[0] = 0;
        city->traderWalkers[1] = 0;
        city->traderWalkers[2] = 0;
        city->mapObject = (int16_t)objectIndex;
    }
}
