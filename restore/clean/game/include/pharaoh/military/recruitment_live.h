#ifndef PHARAOH_RECRUITMENT_LIVE_H
#define PHARAOH_RECRUITMENT_LIVE_H
#include "pharaoh/military/formation_counts.h"
#include "pharaoh/walker/create.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/map/road_access.h"
typedef struct PharaohRecruitmentLiveContext {
    PharaohFormationCountRecord *formations;
    PharaohBuildingTypeRecord *buildings;
    PharaohWalkerQueryRecord *walkers;
    PharaohWalkerCreateContext *create;
    PharaohRoadAccessContext *road;
    const PharaohFormationCountContext *counts;
    int32_t *result_x,*result_y,*distance_dx,*distance_dy;
    const int32_t *grid_origin;
    void *user_data;
    int32_t (*find_academy)(void *,int32_t); /* 004B75C0 */
    int32_t (*training_bonus_eax)(void *,int32_t); /* 004C4160, full EAX */
} PharaohRecruitmentLiveContext;
int32_t pharaoh_recruiter_create_soldier_live(const PharaohRecruitmentLiveContext *,int32_t); /* 004B70C0 */
#endif
