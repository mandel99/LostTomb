#ifndef PHARAOH_FORMATION_CREATE_LIVE_H
#define PHARAOH_FORMATION_CREATE_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/walker/create.h"
typedef struct PharaohFormationCreateLive {
    PharaohFormationTotalsRecord *formations; /* 0x00BCB9C8 */
    PharaohWalkerQueryRecord *walkers;
    const PharaohBuildingTypeRecord *buildings;
    PharaohWalkerCreateContext *create;
    int32_t *legion_count,*last_legion_id,*kind13_count;
    const uint32_t *reserved_legion_ids[3]; /* 006FDCE4, 006FDCF0, 006FDCFC */
    const int32_t *current_player;
} PharaohFormationCreateLive;
int32_t pharaoh_formation_create_legion_live(const PharaohFormationCreateLive *,int32_t); /* 0x004B6E10 */
#endif
