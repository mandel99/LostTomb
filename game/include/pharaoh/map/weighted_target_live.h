#ifndef PHARAOH_MAP_WEIGHTED_TARGET_LIVE_H
#define PHARAOH_MAP_WEIGHTED_TARGET_LIVE_H
#include "pharaoh/map/animal_routing.h"
/* 0x0051A9D0; one-based target index. Native bordered grid and valid target count required. */
int32_t pharaoh_map_find_weighted_target_live(const PharaohAnimalRoutingContext *c,
    int32_t x,int32_t y,const int32_t *targets,int32_t count,int32_t building_id,int32_t max_steps);
#endif
