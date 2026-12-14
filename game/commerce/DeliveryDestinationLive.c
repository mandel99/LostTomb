#include "commerce/DeliveryDestinationLive.h"
#include <stddef.h>
_Static_assert(offsetof(WalkerQueryRecord,resourceId)==0xb && offsetof(WalkerQueryRecord,entertainmentBuildingId)==0x5e,"native walker offsets");
/* 0x0048AE50; reload the resource byte after each unsuccessful callback. */
uint32_t DeliveryChooseDestinationLive(DeliveryDestinationLive *c,uint32_t walkerId,uint32_t mode)
{
    WalkerQueryRecord *w=&c->walkers[walkerId];
    uint32_t id=c->industryCity(c->userData,w->x,w->y,w->resourceId,mode);
    if (!id) id=c->industryDelivery(c->userData,walkerId,w->resourceId,mode);
    if (!id) id=c->storageDelivery(c->userData,0,walkerId,w->resourceId,mode);
    if (!id) id=c->foodDelivery(c->userData,0,walkerId,w->resourceId,mode);
    if (!id) id=c->foodDelivery(c->userData,1,walkerId,w->resourceId,mode);
    /* The existing shared record names this union slot for other walker types. */
    w->entertainmentBuildingId=(int16_t)(uint16_t)id;
    return id;
}
