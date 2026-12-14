#include "walker/CartImageLive.h"
#include "commerce/ResourceIds.h"
#include "walker/WalkerTypeIds.h"
static int SpecialResource(uint8_t resource)
{
    switch(resource){case Bricks:case PlainStone:case Limestone:case Granite:case Sandstone:case Marble:return 1;default:return 0;}
}
/* 0x0048B4A0 */
void WalkerCartImageLive(const CartImageContext *c,int32_t walkerId)
{
    WalkerQueryRecord *w=&c->walkers[walkerId];
    const int16_t amount=(int16_t)w->destinationPayload074;
    const uint8_t resource=w->resourceId;
    int32_t offset=amount==0?-1:amount<=200?0:amount<=400?8:16;
    if(SpecialResource(resource) && offset!=-1)offset=0;
    if(w->type==Docker){
        const uint8_t state=w->actionState;
        if(state==0x10 || state==0x0c || (state==7 && (w->actionStateBefore6_7==0x10 || w->actionStateBefore6_7==0x0c)))goto empty;
        offset=0;
    }else if(offset<0)goto empty;
    const int32_t group=CartResourceSpriteGroup(resource);
    w->cartImageId=(int32_t)((uint32_t)c->groups[group].baseImage+(uint32_t)offset);
    return;
empty:
    w->cartImageId=(SpecialResource(resource) || (resource==ResourceNone && SpecialResource(w->carrierStockIndex)))?*c->specialImage:*c->defaultImage;
}
