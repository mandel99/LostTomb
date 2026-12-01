#ifndef PHARAOH_COMMERCE_BUYER_DESTINATION_H
#define PHARAOH_COMMERCE_BUYER_DESTINATION_H
#include "pharaoh/map/road_access.h"
#include "pharaoh/walker/record_queries.h"
typedef struct PharaohBuyerDestinationContext {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohRoadAccessContext *road;
} PharaohBuyerDestinationContext;
uint32_t pharaoh_buyer_set_destination(const PharaohBuyerDestinationContext *,int32_t walker,int32_t building); /* 0x00495C10 */
#endif
