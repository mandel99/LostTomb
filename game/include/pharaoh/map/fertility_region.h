#ifndef PHARAOH_MAP_FERTILITY_REGION_H
#define PHARAOH_MAP_FERTILITY_REGION_H
#include "pharaoh/simulation/flood_build.h"
#include "pharaoh/map/desirability_rebuild.h"
typedef struct PharaohFertilityRegionContext {
    const int32_t *width,*height,*origin,*row_skip; /* 0x00BCA2D0/D4/D8/DC */
    uint32_t *cursor; /* 0x00BC9768 */
    PharaohFloodTile *const *flood_tiles; /* 0x00D05720 */
    const uint32_t *terrain; /* 0x00AF598C */
    uint32_t *images; /* 0x00B7482C */
    uint8_t *fertility; /* 0x00A5D4CC */
    const uint32_t *image_base; /* 0x00F56C64 */
    const double *flood_scale,*score_scale,*image_scale,*final_scale; /* 0x56F528/670/668/660 */
    const PharaohDesirabilityRingContext *rings;
    PharaohMapSurfaceContext *surface;
} PharaohFertilityRegionContext;
void pharaoh_map_fertility_refresh_region(const PharaohFertilityRegionContext *,int32_t,int32_t,int32_t,int32_t,uint8_t); /* 0x00488E90 */
void pharaoh_map_fertility_refresh_region_callback(void *,int32_t,int32_t,int32_t,int32_t,uint8_t);
#endif
