#pragma once
#include "walker/RecordQueries.h"
typedef struct DeliveryDestinationLive {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    void *userData;
    uint32_t (*industryCity)(void *,int32_t,int32_t,uint32_t,uint32_t); /* 0x0045F7B0 */
    uint32_t (*industryDelivery)(void *,uint32_t,uint32_t,uint32_t); /* 0x0045EAB0 */
    uint32_t (*storageDelivery)(void *,uint32_t,uint32_t,uint32_t,uint32_t); /* 0x0045ACF0 */
    uint32_t (*foodDelivery)(void *,uint32_t,uint32_t,uint32_t,uint32_t); /* 0x0045D9E0 */
} DeliveryDestinationLive;
uint32_t DeliveryChooseDestinationLive(DeliveryDestinationLive *c,uint32_t walkerId,uint32_t mode); /* 0x0048AE50 */
