#ifndef PHARAOH_VEGETATION_GROWTH_LIVE_H
#define PHARAOH_VEGETATION_GROWTH_LIVE_H
#include "pharaoh/building/type_queries.h"
#include "pharaoh/runtime/random_generator.h"
#include <stdint.h>
typedef struct PharaohVegetationGrowthLive {
    const uint8_t *players; /* EA1870; 49D8 stride */
    const int32_t *current_player; /* EAAC28 */
    const int32_t *row_count; /* BCA2D4 */
    const int32_t *row_tile,*row_begin,*row_end; /* BC9804, BC9F24, BC9B94 */
    const uint32_t *terrain; /* AF598C */
    uint8_t *growth; /* A43EAC */
    int32_t *candidate_tiles; /* 96E6B4, 4000 entries */
    uint8_t *water_found,*water_present,*land_found,*land_present; /* 978D98..9B */
    const int32_t *land_base,*water_base,*land_extra,*water_extra; /* 978D88,8C,90,94 */
    const PharaohBuildingTypeRecord *buildings; /* 7999D8 */
    const int32_t *highest_building; /* 78D790 */
    PharaohRandomGeneratorContext rng; /* D3B364, D3B1C8, D3B1C4 */
    void *user;
    void (*set_image)(void *,int32_t); /* 486600 */
    int32_t (*route)(void *,int32_t,int32_t,const int32_t *,int32_t); /* 5190A0 */
} PharaohVegetationGrowthLive;
void pharaoh_map_vegetation_grow_live(const PharaohVegetationGrowthLive *); /* 004860D0 */
#endif
