#include "pharaoh/simulation/industry_queries.h"

enum {
    MONTHS_PER_YEAR = 12,
    HARVESTS_PER_CROP = 4,
    RESOURCE_LIMESTONE = 25,
    RESOURCE_GRANITE = 26,
    GROUP_LIMESTONE_QUARRY = 119,
    GROUP_GRANITE_QUARRY = 192,
    GROUP_SANDSTONE_QUARRY = 194,
    FARM_BARLEY = 100,
    FARM_FLAX = 101,
    FARM_GRAIN = 102,
    FARM_LETTUCE = 103,
    FARM_POMEGRANATES = 104,
    FARM_CHICKPEAS = 105,
    REED_GATHERER = 195,
    FARM_FIGS = 196,
    FARM_HENNA = 224
};

int32_t pharaoh_farm_next_harvest_month(
    const PharaohIndustryQueryContext *c, int32_t building)
{
    int32_t crop = -1, nearest = MONTHS_PER_YEAR, month = -1, i;
    if (c->is_farm(c->user_data, building)) {
        /* Crop row of the farm types (jump table 0x00489314/0x0048933C). */
        switch (c->buildings[building].building_type) {
        case FARM_BARLEY: crop = 0; break;
        case FARM_FLAX: crop = 1; break;
        case FARM_GRAIN: crop = 2; break;
        case FARM_LETTUCE: crop = 3; break;
        case FARM_POMEGRANATES: crop = 4; break;
        case FARM_CHICKPEAS: crop = 5; break;
        case REED_GATHERER: crop = 8; break;
        case FARM_FIGS: crop = 7; break;
        case FARM_HENNA: crop = 9; break;
        default: break;
        }
    }
    if (c->is_on_floodplain(c->user_data, building)) return c->flood_season_month;
    for (i = 0; i < HARVESTS_PER_CROP; ++i) {
        int32_t harvest = c->farm_harvest_months[crop * HARVESTS_PER_CROP + i];
        int32_t ahead;
        if (harvest == -1) break;
        ahead = harvest - c->current_month;
        if (ahead <= 0) ahead += MONTHS_PER_YEAR;
        if (ahead < nearest) { nearest = ahead; month = harvest; }
    }
    return month;
}

int32_t pharaoh_building_is_floodplain_farm(
    const PharaohIndustryQueryContext *c, int32_t building)
{
    return c->is_farm(c->user_data, building) &&
        c->is_on_floodplain(c->user_data, building);
}

void pharaoh_draw_quarry(const PharaohQuarryDrawContext *c, int32_t resource)
{
    int32_t group = resource == RESOURCE_LIMESTONE ? GROUP_LIMESTONE_QUARRY :
        (resource == RESOURCE_GRANITE ? GROUP_GRANITE_QUARRY :
            GROUP_SANDSTONE_QUARRY);
    c->draw_raw_producer(c->user_data, c->quarry_help, resource, group, 0);
}
