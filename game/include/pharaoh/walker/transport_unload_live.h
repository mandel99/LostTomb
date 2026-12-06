#ifndef PHARAOH_TRANSPORT_UNLOAD_LIVE_H
#define PHARAOH_TRANSPORT_UNLOAD_LIVE_H
#include "pharaoh/map/road_access.h"
#include "pharaoh/walker/tile_chain.h"
typedef struct PharaohTransportUnloadLive {
    PharaohWalkerQueryRecord *walkers;
    const PharaohBuildingTypeRecord *buildings;
    int32_t (*passengers)[11]; /* 0x009784DC */
    const int32_t *grid_origin; /* 0x00BCA2D8 */
    PharaohRoadAccessContext *road;
    PharaohWalkerTileChainContext *tile_chain;
} PharaohTransportUnloadLive;
void pharaoh_transport_unload_live(const PharaohTransportUnloadLive *,int32_t,int32_t); /* 0x004A38A0 */
#endif
