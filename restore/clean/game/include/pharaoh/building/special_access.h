#ifndef PHARAOH_BUILDING_SPECIAL_ACCESS_H
#define PHARAOH_BUILDING_SPECIAL_ACCESS_H
#include <stdint.h>
#include <stddef.h>
#include "pharaoh/map/building_access_queries.h"

typedef struct PharaohSpecialRoadBindings {
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const PharaohRoadAccessMap *roads;
} PharaohSpecialRoadBindings;
typedef struct PharaohProjectionUpdateBindings {
    uint32_t (*update)(void *record, int32_t mode); /* 0x004E5490 */
} PharaohProjectionUpdateBindings;
/* 0x004E7C90 */
uint8_t pharaoh_building_special_road_nearby(const PharaohSpecialRoadBindings *c,int32_t id);
/* 0x004E6610 */
uint32_t pharaoh_projection_update_second(const PharaohProjectionUpdateBindings *c,void *object);
#endif
