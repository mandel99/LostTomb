#include "commerce/BuyerLoad.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"
#include <string.h>
#include <stddef.h>
#include "commerce/ResourceIds.h"
#include "walker/WalkerMotionIds.h"
_Static_assert(offsetof(WalkerQueryRecord,buyerAmounts)==0xbc &&
    offsetof(WalkerQueryRecord,leadingWalkerId)==0x68 &&
    offsetof(WalkerQueryRecord,carrierStockIndex)==0x7a &&
    offsetof(WalkerQueryRecord,buildingId)==0x5a,"native buyer layout");
/* Jump-table mapping from supplied Ghidra (table bytes absent). */
static const int32_t resources[12]={Grain,Meat,Lettuce,Chickpeas,Pomegranates,Figs,Fish,GameMeat,Beer,Pottery,Linen,LuxuryGoods};
static int32_t ResourceFor(int32_t category)
{
    return (uint32_t)category<12u?resources[category]:-1;
}
static uint8_t CategoryFor(int32_t resource)
{
    for (uint8_t i=0;i<12u;++i) if(resources[i]==resource) return i;
    return UINT8_MAX;
}
static int IsGranary(const BuyerLoadContext *c,int32_t source)
{
    int16_t type=c->buildings[source].buildingType;
    return type==Granary || type==GranaryUp;
}
static int IsStockpiled(const BuyerLoadContext *c,int32_t resource)
{
    int32_t flag;
    /* Native default resource -1 reads the DWORD immediately before the array. */
    const uint8_t *p=(const uint8_t *)&c->players[*c->currentPlayer];
    memcpy(&flag,p+offsetof(ScenarioPlayerRuntime,resourceStockpiled)+resource*4,sizeof flag);
    return flag!=0;
}
static uint32_t Spawn(const BuyerLoadContext *c,int32_t resource,int32_t loads,
    int32_t walker,int32_t source,int32_t predecessor,int food)
{
    uint8_t category=CategoryFor(resource);
    int32_t amount=(int32_t)((uint32_t)loads*100u);
    if(food && IsGranary(c,source)) {
        (void)GranaryRemoveResource(c->granaries,c->granaryBanks,
            (int32_t)*c->currentPlayer,source,resource,amount);
    } else {
        (void)StorageWithdraw(c->storage,(int32_t)*c->currentPlayer,source,resource,amount);
    }
    /* Native always creates the first carrier, even for zero/negative loads. */
    int32_t cap=food?8:4;
    int32_t count=loads>cap?cap:loads<1?1:loads;
    WalkerQueryRecord *buyer=&c->walkers[walker];
    for(int32_t i=0;i<count;++i) {
        int32_t id=WalkerCreate(c->create,(uint8_t)*c->currentPlayer,DeliveryBoy,buyer->x,buyer->y,WalkerDirectionTop);
        WalkerQueryRecord *carrier=&c->walkers[id];
        carrier->leadingWalkerId=(int16_t)predecessor;
        carrier->carrierStockIndex=category;
        carrier->buildingId=buyer->buildingId;
        predecessor=id;
    }
    return 1;
}
/* 0x00496660 */
uint32_t BuyerSpawnGoodsCarriers(const BuyerLoadContext *c,int32_t resource,int32_t loads,int32_t walker,int32_t bazaar,int32_t source,int32_t predecessor)
{
    (void)bazaar;
    return Spawn(c,resource,loads,walker,source,predecessor,0);
}
/* 0x004968A0 */
uint32_t BuyerSpawnFoodCarriers(const BuyerLoadContext *c,int32_t resource,int32_t loads,int32_t walker,int32_t bazaar,int32_t source,int32_t predecessor)
{
    (void)bazaar;
    return Spawn(c,resource,loads,walker,source,predecessor,1);
}
static void AddAmount(WalkerQueryRecord *walker,int32_t slot,int32_t loads)
{
    walker->buyerAmounts[slot]=(int32_t)((uint32_t)walker->buyerAmounts[slot]+(uint32_t)loads*100u);
}
/* 0x00496C70 */
uint32_t BuyerLoadFood(const BuyerLoadContext *c,int32_t walker,int32_t bazaar,int32_t source,int32_t category,int32_t committed,int32_t slot)
{
    int32_t resource=ResourceFor(category);
    if(IsStockpiled(c,resource)) return 0;
    int32_t loads=(int32_t)(IsGranary(c,source)?
        BuyerFoodLoadsGranary(c->bazaars,walker,resource,bazaar,source,committed,category):
        BuyerFoodLoadsStorageyard(c->buildings,c->bazaars,resource,bazaar,source,committed,category));
    if(loads<=0) return 0;
    int32_t predecessor=BuyerAssertNoPredecessor(c->walkers,walker);
    (void)BuyerSpawnFoodCarriers(c,resource,loads,walker,bazaar,source,predecessor);
    AddAmount(&c->walkers[walker],slot,loads);
    return 1;
}
/* 0x00496DE0 */
uint32_t BuyerLoadGoods(const BuyerLoadContext *c,int32_t walker,int32_t bazaar,int32_t source,int32_t category,int32_t committed,int32_t slot)
{
    int32_t resource=ResourceFor(category);
    if(IsStockpiled(c,resource)) return 0;
    int32_t loads=(int32_t)BuyerGoodsLoadsStorageyard(c->buildings,c->bazaars,resource,bazaar,source,committed,category);
    if(loads<=0) return 0;
    int32_t predecessor=BuyerAssertNoPredecessor(c->walkers,walker);
    (void)BuyerSpawnGoodsCarriers(c,resource,loads,walker,bazaar,source,predecessor);
    AddAmount(&c->walkers[walker],slot,loads);
    return 1;
}
uint32_t BuyerLoadFoodCallback(void *c,int32_t w,int32_t b,int32_t s,int32_t k,int32_t a,int32_t i)
{ return BuyerLoadFood(c,w,b,s,k,a,i); }
uint32_t BuyerLoadGoodsCallback(void *c,int32_t w,int32_t b,int32_t s,int32_t k,int32_t a,int32_t i)
{ return BuyerLoadGoods(c,w,b,s,k,a,i); }
