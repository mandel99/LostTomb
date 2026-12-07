#ifndef PHARAOH_WALKER_MORE_ACTIONS_H
#define PHARAOH_WALKER_MORE_ACTIONS_H
#include "pharaoh/walker/create.h"
#include "pharaoh/building/type_queries.h"

typedef struct PharaohWalkerRoadTurnContext {
    PharaohWalkerQueryRecord *walkers; /* BCD5F8, stride 184 */
    const int32_t *grid_base; /* 0x00BCA2D8 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int32_t *directions; /* 0x005F80FC */
} PharaohWalkerRoadTurnContext;
void pharaoh_walker_choose_road_turn(const PharaohWalkerRoadTurnContext *,int32_t); /* 004B21D0 */

typedef struct PharaohWalkerFireDispatchContext {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *burning_count; /* 0x0078D804 */
    const int16_t *burning_ids; /* 0x0078DD90 */
    /* Distinct from the burning count above. */
    const int32_t *burning_list_count; /* 0x0078D7FC */
    /* Alias of search->best_unassigned_distance. */
    const int32_t *dispatch_count; /* 0x0078D7F8 */
    PharaohFireSearchState *search;
    int16_t *slot_walkers; /* 0x00D04E58 */
} PharaohWalkerFireDispatchContext;
int32_t pharaoh_walker_dispatch_to_fire(const PharaohWalkerFireDispatchContext *,int32_t); /* 0048E5E0 */

typedef struct PharaohFloodWalkerSpawnContext {
    const int32_t *suppressed; /* 605A3C */
    const int16_t *spawn_x,*spawn_y; /* 784B74,784B84, 8 each */
    int32_t *pool_index; /* D3B1C4 */
    uint32_t *pool; /* D3B1C8,100 DWORDs */
    uint32_t *iv1,*iv2; /* D3B384,D3B380 */
    uint32_t *random1_15,*random1_7,*random1_3; /* D3B370,D3B374,D3B378 */
    uint32_t *random2_15,*random2_7,*random2_3; /* D3B364,D3B368,D3B36C */
    PharaohWalkerCreateContext *create;
    PharaohCrtRandom *crt_random; /* 0x00604950 */
    PharaohWalkerQueryRecord *walkers;
} PharaohFloodWalkerSpawnContext;
void pharaoh_flood_spawn_walkers(const PharaohFloodWalkerSpawnContext *); /* 004BBC10 */
#endif
