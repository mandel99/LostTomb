/* Nearest storage source for monument and building supply. */
#include "pharaoh/commerce/storage_source.h"
#include "pharaoh/building/building_type_ids.h"

#include <string.h>
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/building/building_state_ids.h"

enum {
    GRANARY = 0x47,
    YARD = 0x48,
    YARD_PARTS = 8,
    FULL_LOAD = 400,
    FAR = 10000
};

static int32_t stockpiled(const PharaohStorageSourceContext *c, int32_t resource)
{
    int32_t value;
    value = ((const PharaohScenarioPlayerRuntime *)(const void *)c->players +
        *c->current_player)->resource_stockpiled[resource];
    return value;
}

static int32_t granary_stock(const PharaohBuildingTypeRecord *b, int32_t resource)
{
    return b->granary_resource_stored[resource];
}

static int32_t distance(const PharaohStorageSourceContext *c, const PharaohBuildingTypeRecord *from,
    const PharaohBuildingTypeRecord *to)
{
    return pharaoh_map_distance_with_penalty(c->distance, from->x, from->y, to->x, to->y,
        to->distance_from_entry, from->distance_from_entry);
}

int32_t pharaoh_storage_find_source(PharaohStorageSourceContext *c, int32_t building_id,
    int32_t resource, int8_t require_stock)
{
    const PharaohBuildingTypeRecord *b = &c->buildings[building_id];
    const int granary_resource = resource >= 1 && resource <= 8;
    int same_network = 1;
    int32_t best = 0, best_distance = FAR;

    if (stockpiled(c, resource) != 0) {
        return 0;
    }
    switch (b->building_type) {
    case GRANARY: case YARD:
        if (c->slots[b->runtime_value_c1].resource_state[resource] != 2) {
            break;
        }
        same_network = 0;
        break;
    case BuildingPyramid: case BuildingSunTemple: case BuildingMausoleum: case BuildingAlexandriaLibrary: case BuildingCaesareum: case BuildingLighthouse:
    case BuildingSmallRoyalTomb: case BuildingAbuSimbel: case BuildingMediumRoyalTomb: case BuildingLargeRoyalTomb: case BuildingGrandRoyalTomb:
        same_network = 0;
        break;
    default:
        break;
    }
    for (int32_t slot = 1; slot <= *c->slot_count; ++slot) {
        const PharaohStorageSourceSlot *s = &c->slots[slot];
        const int32_t id = s->building_id;
        const PharaohBuildingTypeRecord *source;
        const uint8_t state = s->resource_state[resource];

        if (s->in_use == 0 || id == 0) {
            continue;
        }
        source = &c->buildings[id];
        if (source->state != BuildingStateInUse || id == building_id ||
                (same_network && source->road_network_id != b->road_network_id)) {
            continue;
        }
        if (source->building_type == YARD) {
            int32_t total = 0, part = id;
            for (int32_t k = 0; k < YARD_PARTS; ++k) {
                const PharaohBuildingTypeRecord *p;
                part = c->buildings[part].next_part_building_id;
                p = &c->buildings[part];
                /* Yard parts keep their stored loads at +0x3C (0x0045BCBE). */
                if (part > 0 && p->storage_link_amount > 0 && p->subtype == resource) {
                    total += p->storage_link_amount;
                }
            }
            if ((total >= FULL_LOAD || require_stock == 0) && total > 0 &&
                    (state != 2 || require_stock != 0)) {
                const int32_t d = distance(c, source, b);
                if (d < best_distance) {
                    best_distance = d;
                    best = id;
                }
            }
        } else if (granary_resource && source->building_type == GRANARY &&
                granary_stock(source, resource) >= FULL_LOAD && state != 2) {
            const int32_t d = distance(c, source, b);
            if (d < best_distance) {
                best_distance = d;
                best = id;
            }
        }
    }
    if (best > 0) {
        *c->result_y = c->buildings[best].road_access_y;
        *c->result_x = c->buildings[best].road_access_x;
        return best;
    }
    return 0;
}
