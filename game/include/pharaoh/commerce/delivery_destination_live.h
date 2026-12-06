#ifndef PHARAOH_DELIVERY_DESTINATION_LIVE_H
#define PHARAOH_DELIVERY_DESTINATION_LIVE_H
#include "pharaoh/walker/record_queries.h"
typedef struct PharaohDeliveryDestinationLive {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    void *user_data;
    uint32_t (*industry_city)(void *,int32_t,int32_t,uint32_t,uint32_t); /* 0x0045F7B0 */
    uint32_t (*industry_delivery)(void *,uint32_t,uint32_t,uint32_t); /* 0x0045EAB0 */
    uint32_t (*storage_delivery)(void *,uint32_t,uint32_t,uint32_t,uint32_t); /* 0x0045ACF0 */
    uint32_t (*food_delivery)(void *,uint32_t,uint32_t,uint32_t,uint32_t); /* 0x0045D9E0 */
} PharaohDeliveryDestinationLive;
uint32_t pharaoh_delivery_choose_destination_live(PharaohDeliveryDestinationLive *c,uint32_t walker_id,uint32_t mode); /* 0x0048AE50 */
#endif
