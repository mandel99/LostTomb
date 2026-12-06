#include "pharaoh/commerce/delivery_destination_live.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,resource_id)==0xb && offsetof(PharaohWalkerQueryRecord,entertainment_building_id)==0x5e,"native walker offsets");
/* 0x0048AE50; reload the resource byte after each unsuccessful callback. */
uint32_t pharaoh_delivery_choose_destination_live(PharaohDeliveryDestinationLive *c,uint32_t walker_id,uint32_t mode)
{
    PharaohWalkerQueryRecord *w=&c->walkers[walker_id];
    uint32_t id=c->industry_city(c->user_data,w->x,w->y,w->resource_id,mode);
    if (!id) id=c->industry_delivery(c->user_data,walker_id,w->resource_id,mode);
    if (!id) id=c->storage_delivery(c->user_data,0,walker_id,w->resource_id,mode);
    if (!id) id=c->food_delivery(c->user_data,0,walker_id,w->resource_id,mode);
    if (!id) id=c->food_delivery(c->user_data,1,walker_id,w->resource_id,mode);
    /* The existing shared record names this union slot for other walker types. */
    w->entertainment_building_id=(int16_t)(uint16_t)id;
    return id;
}
