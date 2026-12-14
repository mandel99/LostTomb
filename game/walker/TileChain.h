#pragma once

#include "walker/RecordQueries.h"

typedef struct WalkerTileChainContext {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    int16_t *gridHeads; /* 0x00B350DC */
} WalkerTileChainContext;

void WalkerAttachToTile(WalkerTileChainContext *context,
    int32_t walkerId); /* 004B52F0 */
void WalkerDetachFromTile(WalkerTileChainContext *context,
    int32_t walkerId); /* 004B5420 */
void WalkerRefreshTileOrdinal(WalkerTileChainContext *context,
    int32_t walkerId); /* 004B53B0, zero callees */
