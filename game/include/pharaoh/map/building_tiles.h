#ifndef PHARAOH_MAP_BUILDING_TILES_H
#define PHARAOH_MAP_BUILDING_TILES_H
#include "pharaoh/map/surface_tiles.h"

typedef struct PharaohMapBuildingTilesContext {
    PharaohMapSurfaceContext *surface;
    const PharaohSunTemplePartDefinition *sun_parts;
    uint32_t *rows; /* 0x00BC9738, live after children */
    uint32_t *columns; /* 0x00BC973C, live after children */
    uint8_t *native_a9010c; /* 0x00A9010C, native byte grid */
    uint8_t *native_adc36c; /* 0x00ADC36C, native byte grid */
    uint16_t *native_a9cc1c; /* 0x00A9CC1C, native WORD grid, distinct from pointer units */
} PharaohMapBuildingTilesContext;

uint32_t pharaoh_map_building_tiles_top_left(PharaohMapBuildingTilesContext *c,
    int32_t x,int32_t y); /* 0047C7B0 */
void pharaoh_map_clear_building_tiles(PharaohMapBuildingTilesContext *c,
    int32_t building,int32_t x,int32_t y); /* 0047C480 */

/* Native 0x005D034C, 0x005D03EC and 0x005D043C, by house type - 10. */
typedef struct PharaohHouseImageData {
    uint32_t normal_variants[20],image_groups[20],merged_variants[20];
} PharaohHouseImageData;
extern const PharaohHouseImageData pharaoh_house_image_initial_data;
void pharaoh_house_change_type_image(PharaohMapSurfaceContext *c,
    const PharaohHouseImageData *data,int32_t building,int16_t kind); /* 0046CEA0 */
#endif
