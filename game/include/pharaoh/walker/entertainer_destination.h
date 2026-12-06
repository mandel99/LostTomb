#ifndef PHARAOH_WALKER_ENTERTAINER_DESTINATION_H
#define PHARAOH_WALKER_ENTERTAINER_DESTINATION_H
#include "pharaoh/building/type_queries.h"
#include "pharaoh/map/entertainer_distances.h"

typedef struct PharaohEntertainerDestinationContext {
    PharaohWalkerQueryRecord *walkers;        /* 0x00BCD5F8 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *highest_building_id;       /* 0x0078D790 */
    int32_t *small_list_count;                /* 0x0078D7F0 */
    int32_t *candidate_count;                 /* 0x0096E6B0 */
    int32_t *candidate_tiles;                 /* 0x0096E6B4, 4000 slots */
    int32_t *candidate_buildings;             /* 0x00972534, 4000 slots */
    const int32_t *grid_origin;              /* 0x00BCA2D8 */
    const PharaohAnimalRoutingContext *routing;
    void *user_data;
    int32_t (*add_route_to_closest)(void *, int32_t walker_id,
        const int32_t *tiles, int32_t count); /* 0x004B28F0: 1-based choice */
} PharaohEntertainerDestinationContext;
/* 0x00467450 */
int32_t pharaoh_entertainer_determine_destination(const PharaohEntertainerDestinationContext *c,
    int32_t walker_id);
#endif
