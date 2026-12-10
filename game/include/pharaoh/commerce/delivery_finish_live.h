#ifndef PHARAOH_DELIVERY_FINISH_LIVE_H
#define PHARAOH_DELIVERY_FINISH_LIVE_H
#include "pharaoh/building/type_queries.h"
#include "pharaoh/commerce/delivery_destination_live.h"
typedef struct PharaohDeliveryFinishLive {
    PharaohBuildingTypeRecord *buildings; /*0x007999D8*/
    PharaohDeliveryDestinationLive *destination;
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
} PharaohDeliveryFinishLive;
void pharaoh_delivery_finish_live(PharaohDeliveryFinishLive *,int32_t,uint32_t,uint32_t); /*0048AEF0*/
#endif
