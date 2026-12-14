#pragma once

#include <stdint.h>

#include "map/RoadAccess.h"
#include "walker/Create.h"
#include "walker/RecordQueries.h"

typedef struct RecruiterSpawnContext {
    BuildingTypeRecord *buildings;       /* 0x007999D8 */
    WalkerQueryRecord *walkers;          /* 0x00BCD5F8 */
    WalkerCreateContext *walkerCreate;  /* 0x004B4800 */
    RoadAccessContext *roadAccess;      /* 0x00480180 */
    const int32_t *highestBuildingId;         /* 0x0078D790 */
    const int32_t *soldiersAvailable;          /* 0x00BCB9AC */
    int32_t *resultX;                          /* 0x00D3B4E4 */
    int32_t *resultY;                          /* 0x00D3B4E0 */
} RecruiterSpawnContext;

/* Complete typed C translation of Pharaoh.exe 0x004B7400: while soldiers are
   available, a staffed tower (type 0xAD) on the recruiter's road network
   without a sentry receives one (walker type 0x2A, action 0x0C). */
int32_t RecruiterCreateTowerSentry(RecruiterSpawnContext *c,
    int32_t recruiterId);
