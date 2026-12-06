#ifndef PHARAOH_MAP_REACHABILITY_VARIANTS_H
#define PHARAOH_MAP_REACHABILITY_VARIANTS_H
#include "pharaoh/map/animal_routing.h"

/* The extra signed cost grid at 0x00EBAB20 is distinct from land/citizen.
 * All routines require the original bordered 228*228 tile arrays.
 * Coordinates and candidate counts must be valid native inputs. */
typedef struct PharaohSecondaryRoadContext {
    const PharaohAnimalRoutingContext *routing;
    const int8_t *cost; /* 0x00EBAB20, 0xCB10 signed bytes */
} PharaohSecondaryRoadContext;
/* 0x0051B040 */
uint32_t pharaoh_map_reachable_citizen(const PharaohAnimalRoutingContext *,int32_t x,int32_t y,int32_t dest_x,int32_t dest_y);
/* 0x0051A030 */
uint32_t pharaoh_map_reachable_secondary_road(const PharaohSecondaryRoadContext *,int32_t x,int32_t y,int32_t dest_x,int32_t dest_y);
/* 0x00519840 */
uint32_t pharaoh_map_reachable_land_road(const PharaohAnimalRoutingContext *,int32_t x,int32_t y,int32_t dest_x,int32_t dest_y);
/* 0x00519390 */
uint32_t pharaoh_map_reachable_land_exclude_three(const PharaohAnimalRoutingContext *,int32_t x,int32_t y,int32_t dest_x,int32_t dest_y);
/* 0x005195E0 */
uint32_t pharaoh_map_reachable_land_road_or_five(const PharaohAnimalRoutingContext *,int32_t x,int32_t y,int32_t dest_x,int32_t dest_y);
/* 0x00517F20 */
uint32_t pharaoh_map_reachable_land_extended(const PharaohAnimalRoutingContext *,int32_t x,int32_t y,int32_t dest_x,int32_t dest_y);
/* 0x00518880 */
uint32_t pharaoh_map_reachable_land_extended_exclude_three(const PharaohAnimalRoutingContext *,int32_t x,int32_t y,int32_t dest_x,int32_t dest_y);
/* 0x00519BE0 */
uint32_t pharaoh_map_reachable_land_open_terrain(const PharaohAnimalRoutingContext *,int32_t x,int32_t y,int32_t dest_x,int32_t dest_y);
/* 0x0051A220: one-based target index, reverse index tie-break. */
int32_t pharaoh_map_find_secondary_road_target(const PharaohSecondaryRoadContext *,int32_t x,int32_t y,const int32_t *targets,int32_t count);
/* 0x00518DD0: one-based target index, reverse index tie-break. */
int32_t pharaoh_map_find_land_extended_target(const PharaohAnimalRoutingContext *,int32_t x,int32_t y,const int32_t *targets,int32_t count);
#endif
