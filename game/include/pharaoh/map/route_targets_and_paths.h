#ifndef PHARAOH_MAP_ROUTE_TARGETS_AND_PATHS_H
#define PHARAOH_MAP_ROUTE_TARGETS_AND_PATHS_H
#include <stdint.h>
#include <stddef.h>
#include "pharaoh/map/animal_routing.h"
#include "pharaoh/map/terrain_queries.h"
#include "pharaoh/core/memory_fill.h"

typedef struct PharaohRoutePathBindings {
    const int32_t *distance; /* 0x00EED760 */
    const int32_t *origin; /* 0x00BCA2D8 */
    int32_t *source; /* 0x00EAE004 */
    const int32_t *neighbors; /* 0x005F80FC, eight signed offsets; table bound from image */
    uint8_t *reverse_path; /* 0x00F533C8, 500 bytes */
    uint8_t (*routes)[500]; /* 0x00C8AD38, 1000 slots */
    const uint32_t *terrain; /* 0x00AF598C */
    const uint32_t *random_state; /* 0x00D3B374 */
    const uint8_t *tile_random; /* 0x00ACF85C */
} PharaohRoutePathBindings;

/* 0x00519E30 */
int32_t pharaoh_map_route_find_road(const PharaohAnimalRoutingContext *c,int32_t x,int32_t y,const int32_t *targets,int32_t count);
/* 0x0051B220 */
int32_t pharaoh_map_route_find_citizen_fallback(const PharaohAnimalRoutingContext *c,int32_t x,int32_t y,const int32_t *targets,int32_t count);
/* 0x005190A0 */
int32_t pharaoh_map_route_find_land_fallback(const PharaohAnimalRoutingContext *c,int32_t x,int32_t y,const int32_t *targets,int32_t count);
/* 0x0051B400 */
int32_t pharaoh_map_route_build_land(const PharaohRoutePathBindings *c,int32_t directions,int32_t slot,int32_t to_x,int32_t to_y,int32_t x,int32_t y);
/* 0x0051DC10 */
int32_t pharaoh_map_route_build_water(const PharaohRoutePathBindings *c,int32_t slot,int32_t to_x,int32_t to_y,int32_t x,int32_t y,int32_t mode);
#endif
