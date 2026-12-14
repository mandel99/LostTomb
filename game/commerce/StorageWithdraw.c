#include "commerce/StorageWithdraw.h"
#include "building/BuildingTypeIds.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"

_Static_assert(sizeof(BuildingTypeRecord)==264 &&
    offsetof(BuildingTypeRecord,gridOffset)==12 &&
    offsetof(BuildingTypeRecord,buildingType)==16 &&
    offsetof(BuildingTypeRecord,subtype)==18 &&
    offsetof(BuildingTypeRecord,nextStorageBuildingId)==58 &&
    offsetof(BuildingTypeRecord,storageLinkAmount)==60,
    "native storage record fields");

/* The player's record is 0x49D8 bytes, 0x1276 DWORDs, after player 0's. */
#define PlayerDwords 0x1276u

int32_t StorageWithdraw(StorageWithdrawContext *c,
    int32_t player,int32_t buildingId,int32_t resource,int32_t amount)
{
    int32_t remaining=amount;
    if(amount<=0) return 0;
    const int16_t type=c->buildings[buildingId].buildingType;
    if(type!=StorageYard && type!=StorageYardUp) return amount;
    int more;
    do {
        int32_t node=buildingId,chosen=0,best=401;
        for(int32_t i=0;i<8;++i){
            node=c->buildings[node].nextStorageBuildingId;
            if(node<=0) continue;
            const BuildingTypeRecord *const b=&c->buildings[node];
            if(b->subtype!=resource) continue;
            const int32_t stock=b->storageLinkAmount;
            if(stock>0 && stock<best){best=stock;chosen=node;}
        }
        if(chosen==0) return remaining;
        BuildingTypeRecord *const b=&c->buildings[chosen];
        const int32_t stock=b->storageLinkAmount;
        more=0;
        if(stock<=remaining){
            remaining-=stock;
            b->storageLinkAmount=0;
            b->subtype=0;
            c->withdrawn[(uint32_t)player*PlayerDwords+(uint32_t)resource]+=(uint32_t)stock;
            c->stored[(uint32_t)player*PlayerDwords+(uint32_t)resource]-=(uint32_t)stock;
            more=remaining>0;
        }else{
            b->storageLinkAmount=(int16_t)(stock-remaining);
            c->withdrawn[(uint32_t)player*PlayerDwords+(uint32_t)resource]+=(uint32_t)remaining;
            c->stored[(uint32_t)player*PlayerDwords+(uint32_t)resource]-=(uint32_t)remaining;
            remaining=0;
        }
        uint32_t image;
        if(b->storageLinkAmount>0){
            image=resource<31?*c->pileImageFirst+(uint32_t)resource*4-4:
                *c->extendedPileImageFirst+(uint32_t)resource*4-124;
            image+=(uint32_t)StorageImageLevel(b->storageLinkAmount);
        }else image=*c->emptyImage;
        c->tileImages[(uint32_t)b->gridOffset]=image;
    }while(more);
    return remaining;
}

int32_t StorageWithdrawCity(StorageWithdrawContext *c,
    int32_t player,int32_t resource,int32_t amount)
{
    int16_t *const cityCursor=c->cityCursor+(uint32_t)player*(PlayerDwords*2u);
    int32_t cursor=*cityCursor,remaining=amount;
    for(int32_t i=1;i<4000;++i){
        if(remaining<=0) break;
        if(++cursor>=4000) cursor=1;
        const BuildingTypeRecord *const b=&c->buildings[cursor];
        if(b->state!=BuildingStateInUse || (b->buildingType!=StorageYard && b->buildingType!=StorageYardUp))
            continue;
        *cityCursor=(int16_t)cursor;
        remaining=StorageWithdraw(c,player,cursor,resource,remaining);
    }
    return amount-remaining;
}
