#ifndef PHARAOH_MAP_ENTERTAINER_DISTANCES_H
#define PHARAOH_MAP_ENTERTAINER_DISTANCES_H
#include "pharaoh/map/animal_routing.h"
/* 0x00519A30: four-neighbor distance fill over signed land-route costs 0..2.
   Native callers guarantee a bordered grid; distance zero means unvisited. */
void pharaoh_map_routing_entertainer_distances(const PharaohAnimalRoutingContext *c,
    int32_t x, int32_t y);
#endif
