#pragma once
#include "map/SurfaceTiles.h"

typedef struct MapBuildingTilesContext {
    MapSurfaceContext *surface;
    const SunTemplePartDefinition *sunParts;
    uint32_t *rows; /* 0x00BC9738, live after children */
    uint32_t *columns; /* 0x00BC973C, live after children */
    uint8_t *nativeA9010c; /* 0x00A9010C, native byte grid */
    uint8_t *nativeAdc36c; /* 0x00ADC36C, native byte grid */
    uint16_t *nativeA9cc1c; /* 0x00A9CC1C, native WORD grid, distinct from pointer units */
} MapBuildingTilesContext;

uint32_t MapBuildingTilesTopLeft(MapBuildingTilesContext *c,
    int32_t x,int32_t y); /* 0047C7B0 */
void MapClearBuildingTiles(MapBuildingTilesContext *c,
    int32_t building,int32_t x,int32_t y); /* 0047C480 */

/* Native 0x005D034C, 0x005D03EC and 0x005D043C, by house type - 10. */
typedef struct HouseImageData {
    uint32_t normalVariants[20],imageGroups[20],mergedVariants[20];
} HouseImageData;
extern const HouseImageData houseImageInitialData;
void HouseChangeTypeImage(MapSurfaceContext *c,
    const HouseImageData *data,int32_t building,int16_t kind); /* 0046CEA0 */
