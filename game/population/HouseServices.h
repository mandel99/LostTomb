#pragma once

#include <stddef.h>
#include <stdint.h>

#include "map/TileAdjacency.h"
#include "building/BuildingRecord.h"

/* House service access BYTEs of the building records: +0x6C..+0x7D and the
   zoo +0x86 decay; +0x80 entertainment, +0x81 education, +0x82 health and
   +0x83 god count are derived from them. */
typedef struct HouseCultureContext {
    BuildingRecord *buildings;               /* 0x007999D8, stride 0x108 */
    const int32_t *highestBuilding;  /* 0x0078D790 */
    const int32_t *venueCoverage;    /* 0x0078D5F0, five DWORDs */
} HouseCultureContext;

/* Native 0x00454E20. */
void HouseDecayCulture(const HouseCultureContext *c);
/* Native 0x00454FA0. */
void HouseCalculateCulture(const HouseCultureContext *c);
/* Building desirability BYTE +0xBE: the best map desirability under the
   footprint, +10 beside water (+0xC0) and the elevation bonus. */
typedef struct BuildingDesirabilityContext {
    BuildingRecord *buildings;               /* 0x007999D8, stride 0x108 */
    const int32_t *highestBuilding;  /* 0x0078D790 */
    const int8_t *desirability;       /* 0x00AC2D4C */
    const uint8_t *elevation;         /* 0x00AB623C */
    const MapTileAreaOffset (*footprints)[6]; /* 0x005CC8C0 */
} BuildingDesirabilityContext;

/* Native 0x004539E0. */
void BuildingsUpdateDesirability(
    const BuildingDesirabilityContext *c);
