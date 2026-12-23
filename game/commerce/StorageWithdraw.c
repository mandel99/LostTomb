#include "commerce/ResourceIds.h"
#include "commerce/StorageWithdraw.h"
#include "building/BuildingTypeIds.h"
#include <stddef.h>
#include "scenario/PlayerRecord.h"
#include "building/BuildingStateIds.h"

_Static_assert(sizeof(BuildingRecord)==264 &&
    offsetof(BuildingRecord,gridOffset)==12 &&
    offsetof(BuildingRecord,buildingType)==16 &&
    offsetof(BuildingRecord,subtype)==18 &&
    offsetof(BuildingRecord,nextStorageBuildingId)==58 &&
    offsetof(BuildingRecord,storedAmount)==60,
    "native storage record fields");

/* The context binds player 0's arrays; native adds the player's record. */
#define Withdrawn(c,player) (CityRecordsOfField((c)->withdrawn,storageSpace)[(uint32_t)(player)].storageSpace)
#define Stored(c,player) (CityRecordsOfField((c)->stored,resourcesStored)[(uint32_t)(player)].resourcesStored)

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
            const BuildingRecord *const b=&c->buildings[node];
            if(b->subtype!=resource) continue;
            const int32_t stock=b->storedAmount;
            if(stock>0 && stock<best){best=stock;chosen=node;}
        }
        if(chosen==0) return remaining;
        BuildingRecord *const b=&c->buildings[chosen];
        const int32_t stock=b->storedAmount;
        more=0;
        if(stock<=remaining){
            remaining-=stock;
            b->storedAmount=0;
            b->subtype=0;
            Withdrawn(c,player)[resource]+=(uint32_t)stock;
            Stored(c,player)[resource]-=(uint32_t)stock;
            more=remaining>0;
        }else{
            b->storedAmount=(int16_t)(stock-remaining);
            Withdrawn(c,player)[resource]+=(uint32_t)remaining;
            Stored(c,player)[resource]-=(uint32_t)remaining;
            remaining=0;
        }
        uint32_t image;
        if(b->storedAmount>0){
            image=resource<Oil?*c->pileImageFirst+(uint32_t)resource*4-4:
                *c->extendedPileImageFirst+(uint32_t)resource*4-124;
            image+=(uint32_t)StorageImageLevel(b->storedAmount);
        }else image=*c->emptyImage;
        c->tileImages[(uint32_t)b->gridOffset]=image;
    }while(more);
    return remaining;
}

int32_t StorageWithdrawCity(StorageWithdrawContext *c,
    int32_t player,int32_t resource,int32_t amount)
{
    int16_t *const cityCursor=&CityRecordsOfField(c->cityCursor,
        storageCityCursor)[(uint32_t)player].storageCityCursor;
    int32_t cursor=*cityCursor,remaining=amount;
    for(int32_t i=1;i<4000;++i){
        if(remaining<=0) break;
        if(++cursor>=4000) cursor=1;
        const BuildingRecord *const b=&c->buildings[cursor];
        if(b->state!=BuildingStateInUse || (b->buildingType!=StorageYard && b->buildingType!=StorageYardUp))
            continue;
        *cityCursor=(int16_t)cursor;
        remaining=StorageWithdraw(c,player,cursor,resource,remaining);
    }
    return amount-remaining;
}
