#pragma once
#include "military/LegionRequests.h"
#include "military/NativeOrders.h"
#include "map/FerryRouting.h"
#include "building/TypeQueries.h"
typedef struct RequestRecallLive {
    LegionRequestContext *legions;
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const NativeOrderLineContext *line;
    FerryMapContext *ferry;
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    int32_t *mapResultX; /* 0x00D3B4E4, the ferry search result */
    int32_t *mapResultY; /* 0x00D3B4E0 */
} RequestRecallLive;
void FormationRecallRequestLive(const RequestRecallLive *,int32_t); /* 0x004B8690 */
