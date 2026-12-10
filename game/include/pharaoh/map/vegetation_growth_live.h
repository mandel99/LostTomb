#ifndef PHARAOH_VEGETATION_GROWTH_LIVE_H
#define PHARAOH_VEGETATION_GROWTH_LIVE_H
#include "pharaoh/building/type_queries.h"
#include "pharaoh/runtime/random_generator.h"
#include <stdint.h>
typedef struct PharaohVegetationGrowthLive {
    /* Player records 0x49D8 bytes apart. */
    const uint8_t *players; /* 0x00EA1870 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *row_count; /* 0x00BCA2D4 */
    const int32_t *row_tile; /* 0x00BC9804 */
    const int32_t *row_begin; /* 0x00BC9F24 */
    const int32_t *row_end; /* 0x00BC9B94 */
    const uint32_t *terrain; /* 0x00AF598C */
    uint8_t *growth; /* 0x00A43EAC */
    /* 4000 entries. */
    int32_t *candidate_tiles; /* 0x0096E6B4 */
    uint8_t *water_found; /* 0x00978D98 */
    uint8_t *water_present; /* 0x00978D99 */
    uint8_t *land_found; /* 0x00978D9A */
    uint8_t *land_present; /* 0x00978D9B */
    const int32_t *land_base; /* 0x00978D88 */
    const int32_t *water_base; /* 0x00978D8C */
    const int32_t *land_extra; /* 0x00978D90 */
    const int32_t *water_extra; /* 0x00978D94 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *highest_building; /* 0x0078D790 */
    PharaohRandomGeneratorContext rng; /* D3B364, D3B1C8, D3B1C4 */
    void *user;
    void (*set_image)(void *,int32_t); /* 0x00486600 */
    int32_t (*route)(void *,int32_t,int32_t,const int32_t *,int32_t); /* 0x005190A0 */
} PharaohVegetationGrowthLive;
void pharaoh_map_vegetation_grow_live(const PharaohVegetationGrowthLive *); /* 004860D0 */
/* Static initializer 0x00486090 of the vegetation search globals. */
typedef struct PharaohVegetationSearchGlobals {
    int32_t *land_base; /* 0x00978D88 */
    int32_t *water_base; /* 0x00978D8C */
    int32_t *land_extra; /* 0x00978D90 */
    int32_t *water_extra; /* 0x00978D94 */
    uint8_t *water_found; /* 0x00978D98 */
    uint8_t *water_present; /* 0x00978D99 */
    uint8_t *land_found; /* 0x00978D9A */
    uint8_t *land_present; /* 0x00978D9B */
} PharaohVegetationSearchGlobals;
void pharaoh_vegetation_search_static_init(const PharaohVegetationSearchGlobals *g); /* 0x00486090 */
#endif
