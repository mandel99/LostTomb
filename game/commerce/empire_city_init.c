#include "pharaoh/commerce/empire_city_init.h"

#include "pharaoh/core/memory_fill.h"
#include "pharaoh/commerce/empire_queries.h"

/* Complete typed translation of Pharaoh.exe 0x00444720. */
void pharaoh_empire_objects_init_cities(
    PharaohEmpireCityInitContext *context)
{
    int32_t object_index;
    int32_t city_index = 1;

    pharaoh_memory_fill_bytes((uint32_t *)(void *)context->cities,
        PHARAOH_EMPIRE_CITY_COUNT * (uint32_t)sizeof(*context->cities), 0);

    for (object_index = 0;
         object_index < PHARAOH_EMPIRE_OBJECT_COUNT; ++object_index) {
        PharaohEmpireObjectRecord *const object =
            &context->objects[object_index];
        PharaohEmpireCityRecord *city;
        int32_t resource;

        if (object->in_use == 0 || object->kind != EmpireObjectCity) continue;
        if (city_index >= PHARAOH_EMPIRE_CITY_COUNT) return;

        city = &context->cities[city_index++];
        city->in_use = 1;
        city->kind = object->city_type;
        city->name_id = object->name_id;
        if (object->route_id > 0x13) object->route_id = 0x13;
        city->route_id = object->route_id;
        city->is_open = object->is_open;
        city->cost_to_open = object->cost_to_open;
        city->is_sea_trade = (uint8_t)pharaoh_empire_route_is_sea(
            context->routes, city->route_id);

        for (resource = 1; resource < PHARAOH_EMPIRE_RESOURCE_COUNT;
             ++resource) {
            uint8_t amount;

            city->sells[resource] = 0;
            city->buys[resource] = 0;
            if (city->kind == EmpireCityOurs || city->kind == EmpireCityPharaohTrade || city->kind == EmpireCityEgyptianTrade ||
                city->kind == EmpireCityForeignTrade) {
                /* 0x004447DD/0x004447F4 test EAX and store 1. */
                if (pharaoh_empire_object_city_sells_resource(
                        context->objects, object_index,
                        (uint32_t)resource) != 0)
                    city->sells[resource] = 1;
                if (pharaoh_empire_object_city_buys_resource(
                        context->objects, object_index,
                        (uint32_t)resource) != 0)
                    city->buys[resource] = 1;
            }

            amount = pharaoh_empire_object_trade_amount(
                context->objects, object_index, resource);
            (*context->trade_amount_defaults)[city->route_id]
                .resource[resource] = amount == 1 ? 15 :
                    amount == 2 ? 25 : amount == 3 ? 40 : 0;
            (*context->trade_amounts)[city->route_id]
                .resource[resource] = 0;
        }

        city->unread_default = 10;
        city->trader_entry_delay = 4;
        city->trader_blocked = 0;
        /* 0x004448A1-0x004448A9: three trader slots cleared again after the
           block clear 0x0040F8F0. */
        city->trader_walkers[0] = 0;
        city->trader_walkers[1] = 0;
        city->trader_walkers[2] = 0;
        city->map_object = (int16_t)object_index;
    }
}
