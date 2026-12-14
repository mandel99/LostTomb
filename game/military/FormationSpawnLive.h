#pragma once
#include "military/FormationCounts.h"
#include "military/NativeOrders.h"
#include "walker/Create.h"
#include "building/TypeQueries.h"
#include "scenario/PlayerRecord.h"
#include "military/FormationRecord.h"
typedef struct FormationSpawnContext {
    const FormationRecord *formations; /* 0x00BCB9C8 */
    const BuildingRecord *buildings; /* 0x007999D8 */
    WalkerRecord *walkers; /* 0x00BCD5F8 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const CityRecord *players; /* 0x00EA1870 */
    const NativeOrderRouteContext *route;
    WalkerCreateContext *create;
    const FormationCountContext *counts;
} FormationSpawnContext;
/* 0x00472790 */
void FormationSpawnMembers(const FormationSpawnContext *c, int32_t count,
    int32_t formationId, int32_t fallbackX, int32_t fallbackY);
