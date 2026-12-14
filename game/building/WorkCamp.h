#pragma once

#include <stdint.h>

#include "city/Labor.h"
#include "religion/GodEffects.h"
#include "simulation/FloodCanals.h"
#include "simulation/IndustryQueries.h"
#include "walker/RecordQueries.h"
#include "scenario/PlayerRecord.h"

typedef struct WorkCampContext {
    BuildingTypeRecord *buildings;
    WalkerQueryRecord *walkers;
    WalkerCreateContext *walkerCreate;
    RoadAccessContext *roadAccess;     /* resultX/resultY = 0x00D3B4E4/0x00D3B4E0 */
    const IndustryQueryContext *industry;
    GodEffectContext *patrol;           /* 0x004B1DF0 */
    const LaborBuildingModel *models;   /* 0x00705EB8, stride 40 */
    const CityRecord *players;         /* 0x00EA1870 */
    const uint32_t *currentPlayer;
} WorkCampContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void WorkCampSpawnFloodplainWalker(WorkCampContext *c, int32_t buildingId); /* 0x00467220 */
void WorkCampSpawnLaborers(WorkCampContext *c, int32_t buildingId);          /* 0x004BED70 */
