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

static int32_t farm_crop_of_type(int32_t type)
{
    switch (type) {
    case PHARAOH_BUILDING_BARLEY_FARM: return 0;
    case PHARAOH_BUILDING_FLAX_FARM: return 1;
    case PHARAOH_BUILDING_GRAIN_FARM: return 2;
    case PHARAOH_BUILDING_LETTUCE_FARM: return 3;
    case PHARAOH_BUILDING_POMEGRANATES_FARM: return 4;
    case PHARAOH_BUILDING_CHICKPEAS_FARM: return 5;
    case PHARAOH_BUILDING_FIG_FARM: return 7;
    case PHARAOH_BUILDING_REED_GATHERER: return 8;
    case PHARAOH_BUILDING_HENNA_FARM: return 9;
    default: return -1;
    }
}

static void return_harvest_laborer(PharaohFarmHarvestContext *context,
    PharaohFarmHarvestBuilding *building)
{
    const int32_t walker_id = building->laborer_id;
    if (walker_id != 0) {
        PharaohFarmHarvestWalker *walker = &context->walkers[walker_id];
        if (walker->state != PHARAOH_WALKER_DEAD &&
            walker->type == PHARAOH_WALKER_LABORER &&
            walker->action_state != PHARAOH_WALKER_ON_FERRY &&
            walker->action_state != PHARAOH_WALKER_WAIT_FOR_FERRY) {
            context->operations.laborer_find_work(
                context->user_data, walker_id);
        }
        building->laborer_id = 0;
    }
}

/* Complete typed orchestration translation of Pharaoh.exe 0x00488400,
 * migrated from the prior LostTomb C owner. */
int32_t pharaoh_farm_harvest_loads(
    PharaohFarmHarvestContext *context, int32_t building_id)
{
    PharaohFarmHarvestBuilding *building;
    int32_t crop;
    int32_t floodplain;
    int32_t loads;

    if (context->day != 0 && context->day != 7) return 0;
    building = &context->buildings[building_id];
    crop = context->operations.is_farm(context->user_data, building_id) ?
        farm_crop_of_type(building->type) : -1;
    floodplain = context->operations.is_on_floodplain(
        context->user_data, building_id);
    if (floodplain) {
        if (context->flood_state != PHARAOH_FLOOD_IMMINENT) return 0;
    } else if (!context->operations.harvest_enabled(
                   context->user_data, crop) || context->day != 0) {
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
        if (context->osiris_double_farm_yield != 0) {
            loads = (int32_t)((uint32_t)loads + (uint32_t)loads);
            *context->osiris_double_yield_used = 1;
        }
        building->labor_days_first = 0;
        building->num_workers = 0;
        return_harvest_laborer(context, building);
    }
    return loads;
}

/* Complete typed orchestration translation of Pharaoh.exe 0x00489510,
 * migrated from the prior LostTomb C owner. */
void pharaoh_farm_warn_food_storage(PharaohFarmHarvestContext *context)
{
    int32_t produced = 0;
    int32_t stored = 0;
    size_t building_id;

    for (building_id = 1; building_id < context->building_count;
         ++building_id) {
        PharaohFarmHarvestBuilding *building =
            &context->buildings[building_id];
        if (building->state != PHARAOH_BUILDING_IN_USE) continue;
        if (context->operations.is_floodplain_farm(
                context->user_data, (int32_t)building_id)) {
            int32_t amount = (int32_t)(((uint32_t)
                context->operations.expected_produce(context->user_data,
                    (int32_t)building_id, 1) + (uint32_t)
                context->operations.growth_percentage(context->user_data,
                    (int32_t)building_id)) * UINT32_C(8));
            if (amount < 800) amount = 800;
            if (building->type == PHARAOH_BUILDING_BARLEY_FARM ||
                building->type == PHARAOH_BUILDING_FLAX_FARM ||
                building->type == PHARAOH_BUILDING_HENNA_FARM) continue;
            if (context->osiris_double_farm_yield != 0)
                amount = (int32_t)((uint32_t)amount + (uint32_t)amount);
            produced = (int32_t)((uint32_t)produced + (uint32_t)amount);
        } else if (building->type == PHARAOH_BUILDING_GRANARY ||
                   building->type == PHARAOH_BUILDING_GRANARY_UP) {
            stored = (int32_t)((uint32_t)stored +
                (uint32_t)building->granary_resource_none);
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
