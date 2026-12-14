#pragma once
#include <stdint.h>
#include <stddef.h>
#include "map/BuildingAccessQueries.h"

typedef struct SpecialRoadBindings {
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const RoadAccessMap *roads;
} SpecialRoadBindings;
typedef struct ProjectionUpdateBindings {
    uint32_t (*update)(void *record, int32_t mode); /* 0x004E5490 */
} ProjectionUpdateBindings;
/* 0x004E7C90 */
uint8_t BuildingSpecialRoadNearby(const SpecialRoadBindings *c,int32_t id);
/* 0x004E6610 */
uint32_t ProjectionUpdateSecond(const ProjectionUpdateBindings *c,void *object);
