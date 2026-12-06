#ifndef PHARAOH_FORMATION_SPAWN_LIVE_H
#define PHARAOH_FORMATION_SPAWN_LIVE_H
#include "pharaoh/military/formation_counts.h"
#include "pharaoh/military/native_orders.h"
#include "pharaoh/walker/create.h"
#include "pharaoh/building/type_queries.h"
typedef struct PharaohFormationSpawnContext {
    const PharaohFormationCountRecord *formations; /* 0x00BCB9C8 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const uint8_t *players; /* 0x00EA1870, stride 0x49D8 */
    const PharaohNativeOrderRouteContext *route;
    PharaohWalkerCreateContext *create;
    const PharaohFormationCountContext *counts;
} PharaohFormationSpawnContext;
/* 0x00472790 */
void pharaoh_formation_spawn_members(const PharaohFormationSpawnContext *c, int32_t count,
    int32_t formation_id, int32_t fallback_x, int32_t fallback_y);
#endif
