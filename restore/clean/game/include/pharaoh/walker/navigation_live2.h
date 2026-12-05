#ifndef PHARAOH_NAVIGATION_LIVE2_H
#define PHARAOH_NAVIGATION_LIVE2_H
#include "pharaoh/building/type_queries.h"
#include "pharaoh/walker/model_types.h"
typedef struct PharaohWalkerNavigationLive2 {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const uint8_t *marks; /* 0x00EBAB20 (0x004800B0) */
    const int32_t *origin,*width,*height; /* 0x00BCA2D8 0x00BCA2D0 0x00BCA2D4 */
    int32_t *result_tile,*result_x,*result_y; /* 0x00BC9768 0x00D3B4E4 0x00D3B4E0 */
    const uint8_t *formation_targets; /* 0x00BCBA54, stride 0x90 */
    int32_t *best_distance,*distance_x,*distance_y; /* 0x00BCD5EC 0x00D3B4FC 0x00D3B4F8 */
    const PharaohFigureModelRecord *models; /* 0x007090CC */
    void *user_data;
    void (*move)(void *,int32_t,int32_t); /* 0x004A5DA0 */
} PharaohWalkerNavigationLive2;
int32_t pharaoh_walker_find_roam_tile(PharaohWalkerNavigationLive2 *c,int32_t id); /*00497A30*/
int32_t pharaoh_walker_find_nearest_enemy_candidate(PharaohWalkerNavigationLive2 *c,int32_t x,int32_t y,int32_t radius,int32_t id); /*004999E0*/
void pharaoh_walker_update_boat_speed(PharaohWalkerNavigationLive2 *c,int32_t id,int32_t timed); /*004A5680*/
#endif
