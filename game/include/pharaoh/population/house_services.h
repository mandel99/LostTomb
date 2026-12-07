#ifndef PHARAOH_POPULATION_HOUSE_SERVICES_H
#define PHARAOH_POPULATION_HOUSE_SERVICES_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/map/tile_adjacency.h"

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
/* Building desirability BYTE +0xBE: the best map desirability under the
   footprint, +10 beside water (+0xC0) and the elevation bonus. */
typedef struct PharaohBuildingDesirabilityContext {
    uint8_t *buildings;               /* 0x007999D8, stride 0x108 */
    const int32_t *highest_building;  /* 0x0078D790 */
    const int8_t *desirability;       /* 0x00AC2D4C */
    const uint8_t *elevation;         /* 0x00AB623C */
    const PharaohMapTileAreaOffset (*footprints)[6]; /* 0x005CC8C0 */
} PharaohBuildingDesirabilityContext;

/* Native 0x004539E0. */
void pharaoh_buildings_update_desirability(
    const PharaohBuildingDesirabilityContext *c);

#endif
