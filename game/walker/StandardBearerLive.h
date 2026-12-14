#pragma once
#include "walker/RecordQueries.h"
#include "military/LegionOrders.h"
#include "military/FormationRecord.h"

typedef struct StandardBearerLive {
    void *userData;
    void (*detachTile)(void *, int32_t walker); /* 0x004B5420 */
    void (*attachTile)(void *, int32_t walker); /* 0x004B52F0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *gridStart; /* 0x00BCA2D8 */
    const int32_t *flagImage; /* 0x00F565CC */
    const int32_t *poleImage; /* 0x00F5680C */
    const FormationRecord *formations; /* 0x00BCB9C8, stride 0x90 */
    WalkerRecord *walkers; /* 0x00BCD5F8 */
} StandardBearerLive;
void WalkerStandardBearerActionLive(const StandardBearerLive *c); /* 0x00490B50 */
