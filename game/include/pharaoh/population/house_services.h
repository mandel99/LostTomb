#ifndef PHARAOH_POPULATION_HOUSE_SERVICES_H
#define PHARAOH_POPULATION_HOUSE_SERVICES_H

#include <stddef.h>
#include <stdint.h>

typedef struct PharaohServiceBuilding {
    uint8_t in_use, house_size, size, adjacent_to_water;
    int32_t grid_offset;
    int8_t desirability;
} PharaohServiceBuilding;

/* House service access BYTEs of the building records: +0x6C..+0x7D and the
   zoo +0x86 decay; +0x80 entertainment, +0x81 education, +0x82 health and
   +0x83 god count are derived from them. */
typedef struct PharaohHouseCultureContext {
    uint8_t *buildings;               /* 0x007999D8, stride 0x108 */
    const int32_t *highest_building;  /* 0x0078D790 */
    const int32_t *venue_coverage;    /* 0x0078D5F0, five DWORDs */
} PharaohHouseCultureContext;

/* Native 0x00454E20. */
void pharaoh_house_decay_culture(const PharaohHouseCultureContext *c);
/* Native 0x00454FA0. */
void pharaoh_house_calculate_culture(const PharaohHouseCultureContext *c);
void pharaoh_buildings_update_desirability(PharaohServiceBuilding *buildings,
    size_t count, const int8_t *desirability, const uint8_t *elevation,
    int32_t (*square_offset)(void *, int32_t, int32_t), void *user_data);

#endif
