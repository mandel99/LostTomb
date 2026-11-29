#include "pharaoh/simulation/disease.h"

/* Complete C translation of Pharaoh.exe 0x0042FCA0. */
int32_t pharaoh_city_health_find_plague_house(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t highest_id)
{
    int32_t id;
    int32_t selected = 0;
    int32_t greatest_risk = 0;
    for (id = 1; id <= highest_id; ++id) {
        const PharaohBuildingTypeRecord *building = &buildings[id];
        if (building->state != 0u && building->house_population != 0 &&
            building->house_size != 0u &&
            greatest_risk < building->house_plague_risk) {
            selected = id;
            greatest_risk = building->house_plague_risk;
        }
    }
    return selected;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004E85D0. */
void pharaoh_city_health_change(int32_t *health, int32_t amount)
{
    *health = (int32_t)((uint32_t)*health + (uint32_t)amount);
    if (*health > 100) *health = 100;
    if (*health < 0) *health = 0;
}
