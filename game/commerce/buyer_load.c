#include "pharaoh/commerce/buyer_load.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/building/building_type_ids.h"
#include <string.h>
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,buyer_amounts)==0xbc &&
    offsetof(PharaohWalkerQueryRecord,leading_walker_id)==0x68 &&
    offsetof(PharaohWalkerQueryRecord,carrier_stock_index)==0x7a &&
    offsetof(PharaohWalkerQueryRecord,building_id)==0x5a,"native buyer layout");
/* Jump-table mapping from supplied Ghidra (table bytes absent). */
static const int32_t resources[12]={1,2,3,4,5,6,7,8,15,13,17,19};
static int32_t resource_for(int32_t category)
{
    return (uint32_t)category<12u?resources[category]:-1;
}
static uint8_t category_for(int32_t resource)
{
    for (uint8_t i=0;i<12u;++i) if(resources[i]==resource) return i;
    return UINT8_MAX;
}
static int is_granary(const PharaohBuyerLoadContext *c,int32_t source)
{
    int16_t type=c->buildings[source].building_type;
    return type==BuildingGranary || type==BuildingGranaryUp;
}
static int is_stockpiled(const PharaohBuyerLoadContext *c,int32_t resource)
{
    int32_t flag;
    /* Native default resource -1 reads the DWORD immediately before the array. */
    const uint8_t *p=(const uint8_t *)&c->players[*c->current_player];
    memcpy(&flag,p+offsetof(PharaohScenarioPlayerRuntime,resource_stockpiled)+resource*4,sizeof flag);
    return flag!=0;
}
static uint32_t spawn(const PharaohBuyerLoadContext *c,int32_t resource,int32_t loads,
    int32_t walker,int32_t source,int32_t predecessor,int food)
{
    uint8_t category=category_for(resource);
    int32_t amount=(int32_t)((uint32_t)loads*100u);
    if(food && is_granary(c,source)) {
        (void)pharaoh_granary_remove_resource(c->granaries,c->granary_banks,
            (int32_t)*c->current_player,source,resource,amount);
    } else {
        (void)pharaoh_storage_withdraw(c->storage,(int32_t)*c->current_player,source,resource,amount);
    }
    /* Native always creates the first carrier, even for zero/negative loads. */
    int32_t cap=food?8:4;
    int32_t count=loads>cap?cap:loads<1?1:loads;
    PharaohWalkerQueryRecord *buyer=&c->walkers[walker];
    for(int32_t i=0;i<count;++i) {
        int32_t id=pharaoh_walker_create(c->create,(uint8_t)*c->current_player,WalkerTypeDeliveryBoy,buyer->x,buyer->y,0);
        PharaohWalkerQueryRecord *carrier=&c->walkers[id];
        carrier->leading_walker_id=(int16_t)predecessor;
        carrier->carrier_stock_index=category;
        carrier->building_id=buyer->building_id;
        predecessor=id;
    }
    return 1;
}
/* 0x00496660 */
uint32_t pharaoh_buyer_spawn_goods_carriers(const PharaohBuyerLoadContext *c,int32_t resource,int32_t loads,int32_t walker,int32_t bazaar,int32_t source,int32_t predecessor)
{
    (void)bazaar;
    return spawn(c,resource,loads,walker,source,predecessor,0);
}
/* 0x004968A0 */
uint32_t pharaoh_buyer_spawn_food_carriers(const PharaohBuyerLoadContext *c,int32_t resource,int32_t loads,int32_t walker,int32_t bazaar,int32_t source,int32_t predecessor)
{
    (void)bazaar;
    return spawn(c,resource,loads,walker,source,predecessor,1);
}
static void add_amount(PharaohWalkerQueryRecord *walker,int32_t slot,int32_t loads)
{
    walker->buyer_amounts[slot]=(int32_t)((uint32_t)walker->buyer_amounts[slot]+(uint32_t)loads*100u);
}
/* 0x00496C70 */
uint32_t pharaoh_buyer_load_food(const PharaohBuyerLoadContext *c,int32_t walker,int32_t bazaar,int32_t source,int32_t category,int32_t committed,int32_t slot)
{
    int32_t resource=resource_for(category);
    if(is_stockpiled(c,resource)) return 0;
    int32_t loads=(int32_t)(is_granary(c,source)?
        pharaoh_buyer_food_loads_granary(c->bazaars,walker,resource,bazaar,source,committed,category):
        pharaoh_buyer_food_loads_storageyard(c->buildings,c->bazaars,resource,bazaar,source,committed,category));
    if(loads<=0) return 0;
    int32_t predecessor=pharaoh_buyer_assert_no_predecessor(c->walkers,walker);
    (void)pharaoh_buyer_spawn_food_carriers(c,resource,loads,walker,bazaar,source,predecessor);
    add_amount(&c->walkers[walker],slot,loads);
    return 1;
}
/* 0x00496DE0 */
uint32_t pharaoh_buyer_load_goods(const PharaohBuyerLoadContext *c,int32_t walker,int32_t bazaar,int32_t source,int32_t category,int32_t committed,int32_t slot)
{
    int32_t resource=resource_for(category);
    if(is_stockpiled(c,resource)) return 0;
    int32_t loads=(int32_t)pharaoh_buyer_goods_loads_storageyard(c->buildings,c->bazaars,resource,bazaar,source,committed,category);
    if(loads<=0) return 0;
    int32_t predecessor=pharaoh_buyer_assert_no_predecessor(c->walkers,walker);
    (void)pharaoh_buyer_spawn_goods_carriers(c,resource,loads,walker,bazaar,source,predecessor);
    add_amount(&c->walkers[walker],slot,loads);
    return 1;
}
uint32_t pharaoh_buyer_load_food_callback(void *c,int32_t w,int32_t b,int32_t s,int32_t k,int32_t a,int32_t i)
{ return pharaoh_buyer_load_food(c,w,b,s,k,a,i); }
uint32_t pharaoh_buyer_load_goods_callback(void *c,int32_t w,int32_t b,int32_t s,int32_t k,int32_t a,int32_t i)
{ return pharaoh_buyer_load_goods(c,w,b,s,k,a,i); }
