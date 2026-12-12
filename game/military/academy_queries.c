#include "pharaoh/military/academy_queries.h"

#include "pharaoh/building/type_queries.h"
#include "pharaoh/building/building_state_ids.h"

static int32_t absolute(int32_t value) { return value < 0 ? -value : value; }

enum {
    ACADEMY_TYPE_MILITARY = 0x5e,
    ACADEMY_TYPE_0B9 = 0xb9,
    ACADEMY_TYPE_0BA = 0xba,
    ACADEMY_NO_DISTANCE = 10000
};

/* Complete C translation of Pharaoh.exe 0x004B75C0. */
int32_t pharaoh_find_closest_academy(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    const PharaohBuildingModelRecord *models,
    const PharaohArmyFormation *formations, int32_t formation_id,
    int32_t *distance_x, int32_t *distance_y)
{
    const PharaohBuildingTypeRecord *fort =
        &buildings[formations[formation_id].building_id];
    int32_t best_id = 0;
    int32_t best_distance = ACADEMY_NO_DISTANCE;
    for (int32_t building_id = 1; building_id < PHARAOH_BUILDING_RECORD_COUNT;
         ++building_id) {
        const PharaohBuildingTypeRecord *building = &buildings[building_id];
        const int16_t type = building->building_type;
        if (building->state != BuildingStateInUse ||
            (type != ACADEMY_TYPE_MILITARY && type != ACADEMY_TYPE_0B9 &&
             type != ACADEMY_TYPE_0BA) ||
            (int32_t)building->num_workers < models[type].laborers) continue;
        const int32_t dx = absolute((int32_t)fort->x - building->x);
        const int32_t dy = absolute((int32_t)fort->y - building->y);
        *distance_x = dx;
        *distance_y = dy;
        const int32_t distance = dx >= dy ? dx : dy;
        if (distance < best_distance) {
            best_distance = distance;
            best_id = building_id;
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
