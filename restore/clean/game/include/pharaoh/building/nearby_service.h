#ifndef PHARAOH_BUILDING_NEARBY_SERVICE_H
#define PHARAOH_BUILDING_NEARBY_SERVICE_H
#include "pharaoh/building/type_queries.h"
typedef struct PharaohNearbyServiceContext {
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const PharaohBuildingModelRecord *models; /* 0x00705EA4 */
    const int16_t *building_grid; /* 0x00B4E6FC */
    const int32_t *width,*height,*origin; /* 0x00BCA2D0/D4/D8 */
    int32_t *result_x,*result_y; /* 0x00D3B4E4/E0 */
    int32_t *cursor; /* 0x00BC9768 */
    int32_t *maximum; /* 0x009AB9E4 */
} PharaohNearbyServiceContext;
int32_t pharaoh_building_reduce_nearby_service_value(const PharaohNearbyServiceContext *,int32_t,int32_t); /* 0x00483000 */
#endif
