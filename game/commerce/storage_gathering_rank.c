/* Storage resources to fetch first. */
#include "pharaoh/commerce/storage_gathering_rank.h"
#include "pharaoh/building/building_type_ids.h"

#include <stddef.h>
#include <string.h>
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/commerce/storage_queries.h"


void pharaoh_storage_gathering_rank(const PharaohStorageGatheringContext *c,
    const PharaohStorageGatheringOperations *o, int32_t building, int32_t *first_resource,
    int32_t *second_resource, int32_t *first_percent, int32_t *second_percent,
    int32_t *first_source, int32_t *second_source)
{
    const PharaohBuildingTypeRecord *b = (const PharaohBuildingTypeRecord *)(const void *)c->buildings + building;
    /* storage_policies is the first storage's resource_state. */
    const PharaohBuildingStorageRecord *storage = (const PharaohBuildingStorageRecord *)(const void *)
        (c->storage_policies - offsetof(PharaohBuildingStorageRecord, resource_state)) + b->storage_id;
    const int32_t saved_x = *c->road_x, saved_y = *c->road_y;
    const int16_t type = b->building_type;
    const int granary = type == BuildingGranary || type == BuildingGranaryUp;
    const int32_t count = granary ? *c->granary_count : *c->yard_count;
    const int32_t *list = granary ? c->granary_resources : c->yard_resources;
    int32_t values[36], percent = 100;
    int gather = 0;

    if (count <= 0) {
        return;
    }
    for (int32_t i = 0; i < count; ++i) {
        const int32_t r = list[i];
        int16_t capacity;
        values[r] = 100;
        if (storage->resource_state[r] != 2) {
            continue;
        }
        gather = 1;
        capacity = storage->get_amount[r];
        if (type == BuildingStorageYard) {
            if (o->storage_amount(o->user_data, building, r) >= capacity) {
                percent = 100;
            } else if (r > 0) {
                percent = (int32_t)((uint32_t)o->storage_amount(o->user_data, building, r) * 100u)
                    / capacity;
            }
        } else {
            const int16_t amount = b->resource_stock[r];
            if (amount >= capacity) {
                percent = 100;
            } else if (r > 0) {
                percent = (int32_t)((uint32_t)(int32_t)amount * 100u) / capacity;
            }
        }
        values[r] = percent;
    }
    if (!gather) {
        return;
    }
    for (int32_t i = 0; i < count; ++i) {
        const int32_t r = list[i];
        const int32_t source = o->gathering_source(o->user_data, building, r, 0);
        int32_t stop;
        stop = ((const PharaohScenarioPlayerRuntime *)(const void *)c->players +
            *c->current_player)->resource_stockpiled[r];
        if (stop != 0 || source == 0) {
            continue;
        }
        percent = values[r];
        if (percent < *first_percent) {
            *second_percent = *first_percent;
            *second_resource = *first_resource;
            *second_source = *first_source;
            *first_percent = percent;
            *first_resource = r;
            *first_source = source;
        } else if (percent < *second_percent) {
            *second_percent = percent;
            *second_resource = r;
            *second_source = source;
        }
    }
    *c->road_x = saved_x;
    *c->road_y = saved_y;
}
