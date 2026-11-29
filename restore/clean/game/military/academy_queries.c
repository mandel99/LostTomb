#include "pharaoh/military/academy_queries.h"

#include "pharaoh/building/type_queries.h"

static int32_t absolute(int32_t value) { return value < 0 ? -value : value; }

/* Complete C translation of Pharaoh.exe 0x004B75C0. */
int32_t pharaoh_find_closest_academy(
    const PharaohAcademyQueryBuilding *buildings, size_t building_count,
    const PharaohBuildingModelRecord *models,
    const int16_t *formation_building_ids, int32_t formation_id)
{
    const PharaohAcademyQueryBuilding *fort =
        &buildings[formation_building_ids[formation_id]];
    int32_t best_id = 0;
    int32_t best_distance = 10000;
    size_t building_id;
    for (building_id = 1; building_id < building_count; ++building_id) {
        const PharaohAcademyQueryBuilding *building = &buildings[building_id];
        int32_t dx;
        int32_t dy;
        int32_t distance;
        if (building->state != 1u ||
            (building->type != 0x5e && building->type != 0xb9 &&
             building->type != 0xba) ||
            models[building->type].laborers > building->workers) continue;
        dx = absolute((int32_t)building->x - fort->x);
        dy = absolute((int32_t)building->y - fort->y);
        distance = dx > dy ? dx : dy;
        if (distance < best_distance) {
            best_distance = distance;
            best_id = (int32_t)building_id;
        }
    }
    return best_id;
}

/* Complete logical-byte C translation of Pharaoh.exe 0x004C4160. */
uint8_t pharaoh_city_military_training_bonus(
    const PharaohBuildingTypeRecord *buildings, int32_t academy_active,
    int16_t special_enabled, int32_t special_building_id)
{
    const uint32_t academy_bonus = academy_active != 0 ? 25u : 0u;
    if (special_enabled != 0 &&
        pharaoh_building_group_index(buildings, special_building_id) == 3) {
        return (uint8_t)(academy_bonus + 10u);
    }
    return (uint8_t)academy_bonus;
}
