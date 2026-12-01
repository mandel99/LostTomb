#ifndef PHARAOH_MAP_ROUTE_EXTENSIONS_H
#define PHARAOH_MAP_ROUTE_EXTENSIONS_H
#include "pharaoh/map/animal_routing.h"
#include "pharaoh/map/water_routing.h"
uint32_t pharaoh_map_reachable_unrestricted(const PharaohAnimalRoutingContext *,int32_t,int32_t,int32_t,int32_t); /* 0x005186D0 */
uint32_t pharaoh_water_routing_fill_eight(const PharaohWaterRoutingContext *,int32_t,int32_t); /* 0x0051D160 */
uint32_t pharaoh_map_reachable_land_cost_six(const PharaohAnimalRoutingContext *,int32_t,int32_t,int32_t,int32_t); /* 0x0051D420 */
int32_t pharaoh_map_find_land_cost_six_target(const PharaohAnimalRoutingContext *,int32_t,int32_t,const int32_t *,int32_t); /* 0x0051D6D0 */
typedef struct PharaohRouteBacktrackContext {
    const int32_t *distance; /* 0x00EED760 */
    int32_t *source; /* 0x00EAE004 */
    const int32_t *origin; /* 0x00BCA2D8 */
    const int32_t *direction_steps; /* 0x005F80FC, eight mutable data words */
    uint8_t *scratch; /* 0x00F533C8, 500 bytes */
    uint8_t (*routes)[500]; /* 0x00C8AD38 */
} PharaohRouteBacktrackContext;
int32_t pharaoh_map_backtrack_directional(const PharaohRouteBacktrackContext *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x0051D980 */
#endif
