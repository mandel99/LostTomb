#pragma once
#include "map/AnimalRouting.h"
/* 0x00519A30: four-neighbor distance fill over signed land-route costs 0..2.
   Native callers guarantee a bordered grid; distance zero means unvisited. */
void MapRoutingEntertainerDistances(const AnimalRoutingContext *c,
    int32_t x, int32_t y);
