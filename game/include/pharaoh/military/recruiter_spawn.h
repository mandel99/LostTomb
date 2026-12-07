#ifndef PHARAOH_MILITARY_RECRUITER_SPAWN_H
#define PHARAOH_MILITARY_RECRUITER_SPAWN_H

#include <stdint.h>

#include "pharaoh/map/road_access.h"
#include "pharaoh/walker/create.h"
#include "pharaoh/walker/record_queries.h"

typedef struct PharaohRecruiterSpawnContext {
    PharaohBuildingTypeRecord *buildings;       /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers;          /* 0x00BCD5F8 */
    PharaohWalkerCreateContext *walker_create;  /* 0x004B4800 */
    PharaohRoadAccessContext *road_access;      /* 0x00480180 */
    const int32_t *highest_building_id;         /* 0x0078D790 */
    const int32_t *soldiers_available;          /* 0x00BCB9AC */
    int32_t *result_x;                          /* 0x00D3B4E4 */
    int32_t *result_y;                          /* 0x00D3B4E0 */
} PharaohRecruiterSpawnContext;

/* Complete typed C translation of Pharaoh.exe 0x004B7400: while soldiers are
   available, a staffed tower (type 0xAD) on the recruiter's road network
   without a sentry receives one (walker type 0x2A, action 0x0C). */
int32_t pharaoh_recruiter_create_tower_sentry(PharaohRecruiterSpawnContext *c,
    int32_t recruiter_id);

#endif
