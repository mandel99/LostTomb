#pragma once
#include "building/TypeQueries.h"
#include "commerce/DeliveryDestinationLive.h"
typedef struct DeliveryFinishLiveState {
    BuildingTypeRecord *buildings; /*0x007999D8*/
    DeliveryDestinationLive *destination;
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
} DeliveryFinishLiveState;
void DeliveryFinishLive(DeliveryFinishLiveState *,int32_t,uint32_t,uint32_t); /*0048AEF0*/
