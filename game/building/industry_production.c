/* Industry production progress. */
#include "pharaoh/building/industry_production.h"
#include "pharaoh/commerce/resource_ids.h"
#include "pharaoh/building/building_type_ids.h"

#include "pharaoh/building/model_types.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/scenario/player_record.h"

#include <stddef.h>
#include "pharaoh/building/building_state_ids.h"

/* model_workers views the laborers of the building model rows; the native reads the low WORD. */
static int16_t model_laborers(const PharaohIndustryProductionContext *c, int32_t type)
{
    const PharaohBuildingModelRecord *rows = (const PharaohBuildingModelRecord *)(const void *)
        (c->model_workers - offsetof(PharaohBuildingModelRecord, laborers));
    return (int16_t)rows[type].laborers;
}

static int festival_group2(const PharaohIndustryProductionContext *c,
    const PharaohIndustryProductionOperations *o, int32_t *god)
{
    const PharaohScenarioPlayerRuntime *p = (const PharaohScenarioPlayerRuntime *)(const void *)c->players
        + *c->current_player;
    const int16_t festival = p->temple_complex_enabled;
    *god = p->temple_complex_building_id;
    return festival != 0 && o->god_group(o->user_data, *god) == 2;
}

void pharaoh_industry_production_update(const PharaohIndustryProductionContext *c,
    const PharaohIndustryProductionOperations *o)
{
    o->prepare_farms(o->user_data);
    for (int32_t id = 1; id <= *c->highest_building; ++id) {
        PharaohBuildingTypeRecord *b = (PharaohBuildingTypeRecord *)(void *)c->buildings + id;
        const int16_t type = b->building_type;
        int32_t god;

        if (b->state != BuildingStateInUse || b->resource_id == ResourceNone) {
            if (type == BuildingCarpentersGuild && b->state != BuildingStateUnused && b->num_workers > 0
                    && (b->subtype == 0 || b->storage_link_amount > 0)) {
                b->industry_progress = (int16_t)(b->industry_progress + b->num_workers);
                if (b->industry_progress > 400) {
                    b->industry_progress = 400;
                }
            }
            continue;
        }
        if (o->is_floodplain_farm(o->user_data, id) != 0) {
            if (b->runtime_value_a6 != 0 && o->resource_blocked(o->user_data, id) == 0) {
                b->num_workers = model_laborers(c, type);
            } else {
                b->num_workers = 0;
            }
        }
        if (b->houses_covered < 1 && o->is_floodplain_farm(o->user_data, id) == 0) {
            continue;
        }
        if (b->num_workers <= 0 || (b->subtype != 0 && b->storage_link_amount < 100)) {
            continue;
        }
        if (b->secondary_resource_model != 0 && b->secondary_input_stock < (type != BuildingBrickworks ? 100 : 25)) {
            continue;
        }
        if (b->industry_curse_days != 0) {
            --b->industry_curse_days;
            continue;
        }
        if (b->industry_timer_a9 != 0) {
            --b->industry_timer_a9;
        }
        if (o->production_paused(o->user_data, id) == 0) {
            b->industry_progress = (int16_t)(b->industry_progress + b->num_workers);
        }
        switch (type) {
        case BuildingShipwright: case BuildingClayPit: case BuildingWeaver: case BuildingJeweler: case BuildingGoldMine: case BuildingGemstoneMine: case BuildingCopperMine:
            if (festival_group2(c, o, &god)) {
                b->industry_progress = (int16_t)(b->industry_progress + b->num_workers / 2);
            }
            break;
        case BuildingStoneQuarry: case BuildingLimestoneQuarry: case BuildingCarpentersGuild: case BuildingBricklayersGuild: case BuildingStonemasonsGuild: case BuildingBrickworks: case BuildingGraniteQuarry: case BuildingSandstoneQuarry:
        case BuildingArtisansGuild:
            if (festival_group2(c, o, &god) && o->temple_upgrade_present(o->user_data, god, 1) != 0) {
                b->industry_progress = (int16_t)(b->industry_progress + b->num_workers / 2);
            }
            break;
        default:
            break;
        }
        if (o->is_farm(o->user_data, id) == 0) {
            const int32_t limit = b->subtype != 0 ? 400 : 200;
            if (b->industry_progress > limit) {
                b->industry_progress = (int16_t)(limit);
            }
        }
    }
}
