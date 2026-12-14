#include "ui/ResourceQuantityLive.h"
#include "commerce/ResourceIds.h"
#include "building/BuildingTypeIds.h"
#include "commerce/StorageQueries.h"
void UiResourceQuantityText(ResourceQuantityLive *c,int32_t id,int32_t resource,int32_t index,int32_t *length){
    int32_t entry;
    switch(resource){case Grain:entry=0;break;case Meat:entry=6;break;case Lettuce:entry=4;break;case Figs:entry=2;break;case Pottery:entry=8;break;case Linen:entry=12;break;case LuxuryGoods:entry=10;break;default:entry=14;break;}
    const BuildingTypeRecord *b=&c->buildings[id];int32_t amount;
    switch(b->buildingType){
        case Bazaar:case BazaarUp:amount=b->stockSlots[index];break;
        case Granary:case GranaryUp:amount=b->stockSlots[resource];break;
        case StorageYard:case StorageYardUp:amount=StorageyardResourceAmount(c->buildings,id,resource);break;
        case StorageRoom:amount=StorageyardResourceAmount(c->buildings,BuildingFollowLink(c->buildings,id),resource);break;
        default:if(!b->houseSize){TextSelect(c->selection,0x42,0x7e);return;}amount=b->houseInventory[index];break;
    }
    int32_t n=StatusLogIntegerToText(c->integerText,amount,0,0);*length=(int32_t)((uint32_t)*length+(uint32_t)n);
    for(unsigned i=0;;i++){char ch=c->integerText[i];c->selectedText[i]=ch;if(!ch)break;}
    TextSelect(c->selection,0x42,entry+(amount==1?0x6f:0x6e));
}
