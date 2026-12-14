#pragma once
#include "map/RoadAccess.h"
#include "walker/TileChain.h"
typedef struct TransportUnloadLiveState {
    WalkerQueryRecord *walkers;
    const BuildingTypeRecord *buildings;
    int32_t (*passengers)[11]; /* 0x009784DC */
    const int32_t *gridOrigin; /* 0x00BCA2D8 */
    RoadAccessContext *road;
    WalkerTileChainContext *tileChain;
} TransportUnloadLiveState;
void TransportUnloadLive(const TransportUnloadLiveState *,int32_t,int32_t); /* 0x004A38A0 */
