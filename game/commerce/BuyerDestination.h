#pragma once
#include "map/RoadAccess.h"
#include "walker/RecordQueries.h"
typedef struct BuyerDestinationContext {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    RoadAccessContext *road;
} BuyerDestinationContext;
uint32_t BuyerSetDestination(const BuyerDestinationContext *,int32_t walker,int32_t building); /* 0x00495C10 */
