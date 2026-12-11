#include "pharaoh/building/farm_harvest.h"

enum {
    PHARAOH_BUILDING_IN_USE = 1,
    PHARAOH_BUILDING_BARLEY_FARM = 100,
    PHARAOH_BUILDING_FLAX_FARM = 101,
    PHARAOH_BUILDING_GRAIN_FARM = 102,
    PHARAOH_BUILDING_LETTUCE_FARM = 103,
    PHARAOH_BUILDING_POMEGRANATES_FARM = 104,
    PHARAOH_BUILDING_CHICKPEAS_FARM = 105,
    PHARAOH_BUILDING_GRANARY = 71,
    PHARAOH_BUILDING_GRANARY_UP = 191,
    PHARAOH_BUILDING_REED_GATHERER = 195,
    PHARAOH_BUILDING_FIG_FARM = 196,
    PHARAOH_BUILDING_HENNA_FARM = 224,
    PHARAOH_FLOOD_IMMINENT = 1,
    PHARAOH_WALKER_DEAD = 2,
    PHARAOH_WALKER_LABORER = 85,
    PHARAOH_WALKER_ON_FERRY = 6,
    PHARAOH_WALKER_WAIT_FOR_FERRY = 7,
    PHARAOH_WARNING_BUILD_GRANARY = 0xcc,
    PHARAOH_WARNING_BUILD_GRANARIES = 0xcd
};

/* Pharaoh.exe 0x00488400: the loads a farm delivers on harvest day. */
int32_t pharaoh_farm_harvest_loads(
    PharaohFarmHarvestContext *context, int32_t building_id)
{
    PharaohBuildingTypeRecord *building;
    int32_t crop = -1;
    uint8_t floodplain;
    int32_t loads;

    if (context->day != 0 && context->day != 7) return 0;
    building = &context->buildings[building_id];
    if (context->operations.is_farm(context->user_data, building_id)) {
        /* Crop row of the farm types (jump table 0x00488584/0x004885AC). */
        switch (building->building_type) {
        case PHARAOH_BUILDING_BARLEY_FARM: crop = 0; break;
        case PHARAOH_BUILDING_FLAX_FARM: crop = 1; break;
        case PHARAOH_BUILDING_GRAIN_FARM: crop = 2; break;
        case PHARAOH_BUILDING_LETTUCE_FARM: crop = 3; break;
        case PHARAOH_BUILDING_POMEGRANATES_FARM: crop = 4; break;
        case PHARAOH_BUILDING_CHICKPEAS_FARM: crop = 5; break;
        case PHARAOH_BUILDING_FIG_FARM: crop = 7; break;
        case PHARAOH_BUILDING_REED_GATHERER: crop = 8; break;
        case PHARAOH_BUILDING_HENNA_FARM: crop = 9; break;
        default: break;
        }
    }
    floodplain = context->operations.is_on_floodplain(
        context->user_data, building_id);
    if (floodplain) {
        if (context->flood_state != PHARAOH_FLOOD_IMMINENT) return 0;
    } else if (!context->crop_harvest_enabled[crop] || context->day != 0) {
        return 0;
    }

    loads = (int32_t)((uint32_t)context->operations.growth_percentage(
        context->user_data, building_id) << 3);
    context->operations.start_new_production(context->user_data, building_id);
    context->operations.place_farm(context->user_data, building_id, 0);
    context->operations.reduce_fertility(context->user_data, building_id,
        context->operations.has_water_access(context->user_data, building_id) ?
            50 : 80);
    if (floodplain) {
        int32_t walker_id;
        if (context->osiris_double_farm_yield != 0) {
            loads = (int32_t)((uint32_t)loads + (uint32_t)loads);
            *context->osiris_double_yield_used = 1;
        }
        building->runtime_value_a7 = 0; /* farm labor days */
        building->num_workers = 0;
        walker_id = building->runtime_value_b4; /* assigned laborer */
        if (walker_id != 0) {
            const PharaohWalkerQueryRecord *walker = &context->walkers[walker_id];
            if (walker->state != PHARAOH_WALKER_DEAD &&
                walker->type == PHARAOH_WALKER_LABORER &&
                walker->action_state != PHARAOH_WALKER_ON_FERRY &&
                walker->action_state != PHARAOH_WALKER_WAIT_FOR_FERRY) {
                context->operations.laborer_find_work(
                    context->user_data, walker_id);
            }
            building->runtime_value_b4 = 0;
        }
    }
    return loads;
}

/* Complete typed orchestration translation of Pharaoh.exe 0x00489510,
 * migrated from the prior LostTomb C owner. */
static int32_t farm_storage_expected(PharaohFarmStorageContext *context,
    int32_t building_id)
{
    const uint32_t produce = (uint32_t)context->operations.expected_produce(
        context->user_data, building_id, 1);
    const uint32_t growth = (uint32_t)context->operations.growth_percentage(
        context->user_data, building_id);
    return (int32_t)((produce + growth) * UINT32_C(8));
}

void pharaoh_farm_warn_food_storage(PharaohFarmStorageContext *context)
{
    int32_t produced = 0;
    int32_t stored = 0;
    int32_t building_id;

    /* Native 0x00489510 walks every building record; granaries add their
       first food word, floodplain food farms their expected harvest. */
    for (building_id = 1; building_id < PHARAOH_BUILDING_RECORD_COUNT;
         ++building_id) {
        const PharaohBuildingTypeRecord *building =
            &context->buildings[building_id];
        if (building->state != PHARAOH_BUILDING_IN_USE) continue;
        if (context->operations.is_floodplain_farm(
                context->user_data, (int32_t)building_id)) {
            int32_t amount = farm_storage_expected(context, building_id);
            /* The native recomputes the amount when it is not below 800. */
            if (amount < 800) amount = 800;
            else if ((amount = farm_storage_expected(context, building_id)) == 0) continue;
            /* Each crop test asks the farm object again before the type. */
            if (context->operations.is_farm(context->user_data, building_id) &&
                building->building_type == PHARAOH_BUILDING_BARLEY_FARM) continue;
            if (context->operations.is_farm(context->user_data, building_id) &&
                building->building_type == PHARAOH_BUILDING_FLAX_FARM) continue;
            if (context->operations.is_farm(context->user_data, building_id) &&
                building->building_type == PHARAOH_BUILDING_HENNA_FARM) continue;
            if (context->osiris_double_farm_yield != 0)
                amount = (int32_t)((uint32_t)amount + (uint32_t)amount);
            produced = (int32_t)((uint32_t)produced + (uint32_t)amount);
        } else if (building->building_type == PHARAOH_BUILDING_GRANARY ||
                   building->building_type == PHARAOH_BUILDING_GRANARY_UP) {
            stored = (int32_t)((uint32_t)stored +
                (uint32_t)building->granary_food_56[0]);
        }
    }
    {
        const int32_t gap = (int32_t)((uint32_t)produced - (uint32_t)stored);
        if (gap > 3200)
            context->operations.show_warning(
                context->user_data, PHARAOH_WARNING_BUILD_GRANARIES);
        else if (gap > 50)
            context->operations.show_warning(
                context->user_data, PHARAOH_WARNING_BUILD_GRANARY);
    }
}

void *pharaoh_farm_object_construct(void *farm)
{
    return farm;
}

void *pharaoh_farm_object_static_init(void *farm)
{
    return pharaoh_farm_object_construct(farm);
}
