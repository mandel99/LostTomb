#pragma once
#include "building/TypeQueries.h"
typedef struct NearbyServiceContext {
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    const BuildingModelRecord *models; /* 0x00705EA4 */
    const int16_t *buildingGrid; /* 0x00B4E6FC */
    const int32_t *width,*height,*origin; /* 0x00BCA2D0/D4/D8 */
    int32_t *resultX,*resultY; /* 0x00D3B4E4/E0 */
    int32_t *cursor; /* 0x00BC9768 */
    int32_t *maximum; /* 0x009AB9E4 */
} NearbyServiceContext;
int32_t BuildingReduceNearbyServiceValue(const NearbyServiceContext *,int32_t,int32_t); /* 0x00483000 */
