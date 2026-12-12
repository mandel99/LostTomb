#include "pharaoh/population/house_services.h"

#include <string.h>

#include "pharaoh/building/type_queries.h"
#include "pharaoh/building/building_state_ids.h"

enum { CULTURE_GODS_COUNT = 5 };

/* The native decay order of the access BYTEs. */
static PharaohBuildingTypeRecord *culture_house(const PharaohHouseCultureContext *c, int32_t id)
{
    PharaohBuildingTypeRecord *const b = (PharaohBuildingTypeRecord *)(void *)c->buildings + id;
    return b->state == BuildingStateInUse && b->house_size != 0 ? b : NULL;
}

/* Complete C translation of Pharaoh.exe 0x00454E20. */
void pharaoh_house_decay_culture(const PharaohHouseCultureContext *c)
{
    int32_t id;
    size_t k;
    for (id = 1; id <= *c->highest_building; ++id) {
        PharaohBuildingTypeRecord *const b = culture_house(c, id);
        if (b == NULL) continue;
        uint8_t *const cells[] = {
            &b->house_booth_access, &b->house_bandstand_access, &b->house_pavilion_access,
            &b->house_senet_access, &b->house_zoo_access, &b->house_courthouse_access,
            &b->house_school_access, &b->house_library_access, &b->house_dentist_access,
            &b->house_apothecary_access, &b->house_physician_access, &b->house_water_service,
            &b->house_mortuary_access, &b->house_god_access[0], &b->house_god_access[1],
            &b->house_god_access[2], &b->house_god_access[3], &b->house_god_access[4] };
        for (k = 0; k < sizeof cells / sizeof cells[0]; ++k) {
            uint8_t *const v = cells[k];
            *v = *v > 1 ? (uint8_t)(*v - 1) : 0;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x00454FA0: the base entertainment
   is the average venue coverage over five, as a signed BYTE. */
void pharaoh_house_calculate_culture(const PharaohHouseCultureContext *c)
{
    int32_t id, god;
    for (id = 1; id <= *c->highest_building; ++id) {
        PharaohBuildingTypeRecord *const b = culture_house(c, id);
        uint32_t sum;
        int8_t entertainment;
        if (b == NULL) continue;
        sum = (uint32_t)c->venue_coverage[0] + (uint32_t)c->venue_coverage[1] +
            (uint32_t)c->venue_coverage[2] + (uint32_t)c->venue_coverage[3] +
            (uint32_t)c->venue_coverage[4];
        b->house_education_level = 0;
        b->house_health_level = 0;
        b->house_god_count = 0;
        entertainment = (int8_t)(uint8_t)(((int32_t)sum / 5) / 5);
        if (b->house_booth_access != 0) entertainment = (int8_t)(uint8_t)(entertainment + 10);
        if (b->house_bandstand_access != 0) entertainment = (int8_t)(uint8_t)(entertainment + 20);
        if (b->house_pavilion_access != 0) entertainment = (int8_t)(uint8_t)(entertainment + 30);
        if (b->house_senet_access != 0) entertainment = (int8_t)(uint8_t)(entertainment + 40);
        if (b->house_zoo_access != 0)
            entertainment = entertainment > 60 ? (int8_t)100
                : (int8_t)(uint8_t)(entertainment + 40);
        if (entertainment > 100) entertainment = 100;
        b->house_entertainment = (uint8_t)entertainment;
        if (b->house_school_access != 0 || b->house_library_access != 0)
            b->house_education_level =
                b->house_school_access != 0 && b->house_library_access != 0 ? 2 : 1;
        for (god = 0; god < CULTURE_GODS_COUNT; ++god)
            if (b->house_god_access[god] != 0) ++b->house_god_count;
        if (b->house_physician_access != 0) ++b->house_health_level;
        if (b->house_mortuary_access != 0) ++b->house_health_level;
    }
}

/* Complete C translation of Pharaoh.exe 0x004539E0. */
void pharaoh_buildings_update_desirability(
    const PharaohBuildingDesirabilityContext *c)
{
    int32_t id;
    for (id = 1; id <= *c->highest_building; ++id) {
        PharaohBuildingTypeRecord *const b = (PharaohBuildingTypeRecord *)(void *)c->buildings + id;
        int32_t grid_offset, size;
        uint8_t level;
        if (b->state != BuildingStateInUse) continue;
        grid_offset = b->grid_offset;
        size = b->size;
        if (size == 1) {
            b->house_desirability = (int8_t)(uint8_t)c->desirability[grid_offset];
        } else {
            int32_t value = -9999, row, col;
            for (row = 0; row < size; ++row)
                for (col = 0; col < size; ++col) {
                    const int32_t candidate = c->desirability[
                        (uint32_t)grid_offset + c->footprints[row][col].grid_offset];
                    if (candidate > value) value = candidate;
                }
            b->house_desirability = (int8_t)(uint8_t)value;
        }
        if (b->render_native_c0 != 0) b->house_desirability = (int8_t)(uint8_t)(b->render_native_be + 10);
        level = c->elevation[grid_offset];
        if (level == 1) b->house_desirability = (int8_t)(uint8_t)(b->render_native_be + 10);
        else if (level == 2) b->house_desirability = (int8_t)(uint8_t)(b->render_native_be + 12);
        else if (level == 3) b->house_desirability = (int8_t)(uint8_t)(b->render_native_be + 14);
        else if (level == 4) b->house_desirability = (int8_t)(uint8_t)(b->render_native_be + 16);
        else if (level >= 5) b->house_desirability = (int8_t)(uint8_t)(b->render_native_be + 18);
    }
}
