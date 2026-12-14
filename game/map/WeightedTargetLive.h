#pragma once
#include "map/AnimalRouting.h"
/* 0x0051A9D0; one-based target index. Native bordered grid and valid target count required. */
int32_t MapFindWeightedTargetLive(const AnimalRoutingContext *c,
    int32_t x,int32_t y,const int32_t *targets,int32_t count,int32_t buildingId,int32_t maxSteps);
