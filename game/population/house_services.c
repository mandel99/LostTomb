#include "pharaoh/population/house_services.h"

#include <string.h>

enum {
    CULTURE_BUILDING_STRIDE = 0x108,
    CULTURE_IN_USE = 0x00, CULTURE_HOUSE_SIZE = 0x05,
    CULTURE_JUGGLER = 0x6c, CULTURE_MUSICIAN = 0x6d, CULTURE_PHYSICIAN = 0x6e,
    CULTURE_DANCER = 0x6f, CULTURE_SENET = 0x71, CULTURE_SCHOOL = 0x72,
    CULTURE_LIBRARY = 0x73, CULTURE_MORTUARY = 0x78, CULTURE_TEMPLE = 0x79,
    CULTURE_ENTERTAINMENT = 0x80, CULTURE_EDUCATION = 0x81,
    CULTURE_HEALTH = 0x82, CULTURE_GODS = 0x83, CULTURE_ZOO = 0x86,
    CULTURE_GODS_COUNT = 5
};

/* The native decay order of the access BYTEs. */
static const uint8_t culture_decay_offsets[] = {
    0x6c, 0x6d, 0x6f, 0x71, 0x86, 0x70, 0x72, 0x73, 0x75, 0x76, 0x6e, 0x77,
    0x78, 0x79, 0x7a, 0x7b, 0x7c, 0x7d
};

static uint8_t *culture_house(const PharaohHouseCultureContext *c, int32_t id)
{
    uint8_t *const b = c->buildings + id * CULTURE_BUILDING_STRIDE;
    return b[CULTURE_IN_USE] == 1 && b[CULTURE_HOUSE_SIZE] != 0 ? b : NULL;
}

/* Complete C translation of Pharaoh.exe 0x00454E20. */
void pharaoh_house_decay_culture(const PharaohHouseCultureContext *c)
{
    int32_t id;
    size_t k;
    for (id = 1; id <= *c->highest_building; ++id) {
        uint8_t *const b = culture_house(c, id);
        if (b == NULL) continue;
        for (k = 0; k < sizeof culture_decay_offsets; ++k) {
            uint8_t *const v = &b[culture_decay_offsets[k]];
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
        uint8_t *const b = culture_house(c, id);
        uint32_t sum;
        int8_t entertainment;
        if (b == NULL) continue;
        sum = (uint32_t)c->venue_coverage[0] + (uint32_t)c->venue_coverage[1] +
            (uint32_t)c->venue_coverage[2] + (uint32_t)c->venue_coverage[3] +
            (uint32_t)c->venue_coverage[4];
        b[CULTURE_EDUCATION] = 0;
        b[CULTURE_HEALTH] = 0;
        b[CULTURE_GODS] = 0;
        entertainment = (int8_t)(uint8_t)(((int32_t)sum / 5) / 5);
        if (b[CULTURE_JUGGLER] != 0) entertainment = (int8_t)(uint8_t)(entertainment + 10);
        if (b[CULTURE_MUSICIAN] != 0) entertainment = (int8_t)(uint8_t)(entertainment + 20);
        if (b[CULTURE_DANCER] != 0) entertainment = (int8_t)(uint8_t)(entertainment + 30);
        if (b[CULTURE_SENET] != 0) entertainment = (int8_t)(uint8_t)(entertainment + 40);
        if (b[CULTURE_ZOO] != 0)
            entertainment = entertainment > 60 ? (int8_t)100
                : (int8_t)(uint8_t)(entertainment + 40);
        if (entertainment > 100) entertainment = 100;
        b[CULTURE_ENTERTAINMENT] = (uint8_t)entertainment;
        if (b[CULTURE_SCHOOL] != 0 || b[CULTURE_LIBRARY] != 0)
            b[CULTURE_EDUCATION] =
                b[CULTURE_SCHOOL] != 0 && b[CULTURE_LIBRARY] != 0 ? 2 : 1;
        for (god = 0; god < CULTURE_GODS_COUNT; ++god)
            if (b[CULTURE_TEMPLE + god] != 0) ++b[CULTURE_GODS];
        if (b[CULTURE_PHYSICIAN] != 0) ++b[CULTURE_HEALTH];
        if (b[CULTURE_MORTUARY] != 0) ++b[CULTURE_HEALTH];
    }
}

/* Complete C translation of Pharaoh.exe 0x004539E0. */
void pharaoh_buildings_update_desirability(
    const PharaohBuildingDesirabilityContext *c)
{
    int32_t id;
    for (id = 1; id <= *c->highest_building; ++id) {
        uint8_t *const b = c->buildings + id * CULTURE_BUILDING_STRIDE;
        int32_t grid_offset, size;
        uint8_t level;
        if (b[CULTURE_IN_USE] != 1) continue;
        memcpy(&grid_offset, b + 0x0c, sizeof grid_offset);
        size = b[0x03];
        if (size == 1) {
            b[0xbe] = (uint8_t)c->desirability[grid_offset];
        } else {
            int32_t value = -9999, row, col;
            for (row = 0; row < size; ++row)
                for (col = 0; col < size; ++col) {
                    const int32_t candidate = c->desirability[
                        (uint32_t)grid_offset + c->footprints[row][col].grid_offset];
                    if (candidate > value) value = candidate;
                }
            b[0xbe] = (uint8_t)value;
        }
        if (b[0xc0] != 0) b[0xbe] = (uint8_t)(b[0xbe] + 10);
        level = c->elevation[grid_offset];
        if (level == 1) b[0xbe] = (uint8_t)(b[0xbe] + 10);
        else if (level == 2) b[0xbe] = (uint8_t)(b[0xbe] + 12);
        else if (level == 3) b[0xbe] = (uint8_t)(b[0xbe] + 14);
        else if (level == 4) b[0xbe] = (uint8_t)(b[0xbe] + 16);
        else if (level >= 5) b[0xbe] = (uint8_t)(b[0xbe] + 18);
    }
}
