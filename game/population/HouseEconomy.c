#include "population/HouseEconomy.h"
#include "commerce/ResourceIds.h"
#include <stddef.h>
#include "building/BuildingTypeIds.h"
#include "building/BuildingRecord.h"


static void DemandCount(volatile int32_t *counter)
{ *counter=(int32_t)((uint32_t)*counter+1u); }
static uint32_t DemandUnmet(volatile int32_t *counter)
{ DemandCount(counter);return 0; }
static volatile CityRecord *DemandPlayer(const HouseEconomyContext *c)
{ return &c->players[*c->currentPlayer]; }

/* Whole existing HouseChecks53/HouseEvolution algorithm. Wrapped addition
 * precedes signed division, including the native minimum-one adjustment. */
static int32_t GoodsRequired(int32_t q,uint8_t size)
{
    if(size==1&&q>0){q=(int32_t)((uint32_t)q+2u)/4;if(q<1)q=1;}
    return q;
}
static uint32_t FoodIndex(uint32_t resource)
{
    static const int8_t slots[19]={0,1,2,3,4,5,6,7,-1,-1,-1,-1,9,-1,8,-1,10,-1,11};
    return resource-1u<19u?(uint32_t)(int32_t)slots[resource-1u]:UINT32_MAX;
}
static uint16_t FoodStock(volatile BuildingRecord *h,uint32_t slot)
{
    if(slot==UINT32_MAX)return h->houseStockBeforeInventory;
    return (uint16_t)h->marketStock[slot];
}
static uint32_t FoodVarieties(const HouseEconomyContext *c,
    volatile BuildingRecord *h)
{
    const int32_t total=*c->foodCount;uint32_t count=0;
    if(total>0)for(uint32_t i=0;i<(uint32_t)total;++i){
        const uint32_t resource=(uint32_t)c->foods[i];
        if(resource&&FoodStock(h,FoodIndex(resource)))++count;
    }
    return count;
}

/* Whole00453B40. Cache the requirements before any player counter stores;
 * latch the player only after the three early water/culture failures. */
uint32_t HouseCheckRequirements(const HouseEconomyContext *c,
    int32_t building,uint32_t nextLevel)
{
    volatile BuildingRecord *h=&c->buildings[building];
    int32_t level=h->subtype;
    if(nextLevel)level=(int32_t)((uint32_t)level+1u);
    const uint8_t size=h->size;
    const volatile HouseModel *m=&c->models[level];
    const int32_t religion=m->religion,water=m->water,dentist=m->dentist;
    const int32_t courthouse=m->courthouse,health=m->health;
    const int32_t entertainment=m->entertainment,education=m->education,foods=m->foodTypes;
    const int32_t pottery=GoodsRequired(m->pottery,size),linen=GoodsRequired(m->linen,size);
    const int32_t jewelry=GoodsRequired(m->jewelry,size),beer=GoodsRequired(m->beer,size);
    if(!h->waterAccessState){
        if(water>=2)return DemandUnmet(&DemandPlayer(c)->housesMissingWater);
        if(water==1&&!h->hasWellAccess)return DemandUnmet(&DemandPlayer(c)->housesMissingWell);
    }
    int32_t value=h->houseEntertainment;
    if(value<entertainment)return DemandUnmet(value?&DemandPlayer(c)->housesMissingMoreEntertainment:
        &DemandPlayer(c)->housesMissingEntertainment);
    value=(int8_t)h->houseEducationLevel;
    if(value<education)return DemandUnmet(value?&DemandPlayer(c)->housesMissingMoreEducation:
        &DemandPlayer(c)->housesMissingEducation);
    volatile CityRecord *p=DemandPlayer(c);
    if(education==2){DemandCount(&p->housesRequiringSchool);DemandCount(&p->housesRequiringLibrary);}
    else if(education==1)DemandCount(&p->housesRequiringSchool);
    value=h->houseGodCount;
    if(value<religion){
        if(religion==1)return DemandUnmet(&p->housesMissingReligion);
        if(religion==2)return DemandUnmet(&p->housesMissingSecondReligion);
        if(religion==3)return DemandUnmet(&p->housesMissingThirdReligion);
    }else if(religion>0)DemandCount(&p->housesRequiringReligion);
    if(h->houseDentistAccess<dentist)return DemandUnmet(&p->housesMissingDentist);
    if(dentist==1)DemandCount(&p->housesRequiringDentist);
    value=h->houseCourthouseAccess;
    if(value<courthouse)return DemandUnmet(value?&p->housesMissingCourthouse:&p->housesMissingAnyCourthouse);
    if(courthouse==2){DemandCount(&p->housesRequiringCourthouse);DemandCount(&p->housesRequiringMoreCourthouse);}
    else if(courthouse==1)DemandCount(&p->housesRequiringCourthouse);
    value=(int8_t)h->houseHealthLevel;
    if(value<health)return DemandUnmet(health>=2?&p->housesMissingMoreHealth:&p->housesMissingHealth);
    if(health>0)DemandCount(&p->housesRequiringHealth);
    if((int32_t)FoodVarieties(c,h)<foods)return DemandUnmet(&p->housesMissingFood);
    if(h->housePottery<pottery)return 0;
    if(beer&&h->houseBeer<=0)return 0;
    if(h->houseLinen<linen)return 0;
    if(h->houseJewelry<jewelry)return 0;
    if(jewelry>=2&&p->luxuryKindsAvailable<2)return DemandUnmet(&p->housesMissingSecondLuxury);
    return 1;
}

typedef struct HouseRequirements {
    int32_t entertainment,water,religion,education,dentist,courthouse,health,foods;
    int32_t pottery,linen,jewelry,beer;
} HouseRequirements;
static HouseRequirements LocalHouseRequirements(const volatile HouseModel *m,
    volatile BuildingRecord *h)
{
    HouseRequirements q;const uint8_t size=h->size;
    q.entertainment=m->entertainment;q.water=m->water;q.religion=m->religion;
    q.education=m->education;q.dentist=m->dentist;q.courthouse=m->courthouse;
    q.health=m->health;q.foods=m->foodTypes;
    q.pottery=GoodsRequired(m->pottery,size);q.linen=GoodsRequired(m->linen,size);
    q.jewelry=GoodsRequired(m->jewelry,size);q.beer=GoodsRequired(m->beer,size);
    return q;
}
static uint32_t HouseUnmetReason(const HouseEconomyContext *c,
    volatile BuildingRecord *h,const HouseRequirements *q,uint32_t foods,int next)
{
    const uint32_t offset=next?30u:0u;
    if(q->water==1&&!h->waterAccessState&&!h->hasWellAccess)return 1u+offset;
    if(q->water==2&&!h->waterAccessState)return 2u+offset;
    const int32_t entertainment=h->houseEntertainment;
    if(entertainment<q->entertainment){
        if(!entertainment)return 3u+offset;
        return (q->entertainment<10?4u:q->entertainment<25?5u:q->entertainment<50?6u:q->entertainment<80?7u:8u)+offset;
    }
    if((int32_t)foods<q->foods&&q->foods>=1&&q->foods<=3)return (uint32_t)q->foods+8u+offset;
    if((int8_t)h->houseEducationLevel<q->education){
        if(q->education==1)return 14u+offset;
        if(q->education==2){if(h->houseSchoolAccess)return 15u+offset;if(h->houseLibraryAccess)return 16u+offset;}
        else if(q->education==3&&!next)return 17;
    }
    if(h->houseCourthouseAccess<q->courthouse)return 18u+offset;
    if(h->housePottery<q->pottery)return 19u+offset;
    if(h->houseGodCount<q->religion&&q->religion>=1&&q->religion<=3)return (uint32_t)q->religion+19u+offset;
    if(h->houseDentistAccess<q->dentist)return 23u+offset;
    if((int8_t)h->houseHealthLevel<q->health){
        if(q->health==1)return 24u+offset;
        return (h->housePhysicianAccess?25u:26u)+offset;
    }
    if(h->houseBeer<q->beer)return 29u+offset;
    if(h->houseLinen<q->linen)return 27u+offset;
    if(h->houseJewelry<q->jewelry)return next?68u:72u;
    if(q->jewelry>1&&DemandPlayer(c)->luxuryKindsAvailable<2)return next?74u:70u;
    return 0;
}

/* Whole00454190: store the reason BYTE; incidental EAX is not an API result. */
void HouseUpdateEvolveText(const HouseEconomyContext *c,int32_t building)
{
    volatile BuildingRecord *h=&c->buildings[building];
    const int32_t level=h->subtype,desire=h->houseDesirability;
    const volatile HouseModel *m=&c->models[level];
    const int32_t mode=desire<=m->devolveDesirability?-1:desire>=m->evolveDesirability;
    HouseRequirements q=LocalHouseRequirements(m,h);
    const uint32_t foods=FoodVarieties(c,h);uint32_t reason;
    if(mode==-1){h->houseEvolveText=0;return;}
    reason=HouseUnmetReason(c,h,&q,foods,0);
    if(reason){h->houseEvolveText=(uint8_t)reason;return;}
    if(level>=19){h->houseEvolveText=60;return;}
    q=LocalHouseRequirements(m+1,h);
    if(!mode){h->houseEvolveText=*c->negativeInfluence?62:30;return;}
    reason=HouseUnmetReason(c,h,&q,foods,1);
    if(reason){h->houseEvolveText=(uint8_t)reason;return;}
    h->houseEvolveText=61;if(h->houseNoSpaceToExpand==1)h->houseEvolveText=64;
}

/* Whole existing SupplyGood/SupplyHouse algorithms from BuildingServiceEffects. */
static void MarketSupplyGood(volatile BuildingRecord *h,
    uint32_t quantity,
    volatile int16_t *destination,volatile int16_t *source,volatile int16_t *timer)
{
    if(h->size>1)quantity*=4u;
    if(!quantity)return;
    *timer=10;const int32_t available=*source;if(available<=0)return;
    const int32_t have=*destination;const uint32_t demand=quantity*2u-(uint32_t)have;
    if((int32_t)demand<=0)return;
    if((int32_t)demand>available){*destination=(int16_t)((uint32_t)have+(uint32_t)available);*source=0;}
    else{*destination=(int16_t)((uint32_t)have+demand);*source=(int16_t)((uint32_t)*source-demand);}
}
uint32_t HouseMarketSupply(const HouseEconomyContext *c,int32_t house,uint32_t market)
{
    if(house<=0)return 0;
    volatile BuildingRecord *h=&c->buildings[house];
    if(!h->houseSize)return 0;
    const int32_t population=h->housePopulation;if(population<=0)return 0;
    int32_t level=h->subtype;if(level<19)++level;
    const volatile HouseModel *model=&c->models[level];
    uint32_t wanted=(uint32_t)model->foodTypes;
    if((int32_t)wanted>0&&(int32_t)wanted<4)++wanted;
    const int32_t count=*c->foodCount;
    volatile BuildingRecord *m=&c->buildings[market];
    if(count>0)for(uint32_t i=0;i<(uint32_t)count;++i){
        const uint32_t resource=(uint32_t)c->foods[i];if(!resource)continue;
        const uint32_t slot=FoodIndex(resource);
        const int32_t available=m->marketStock[slot+1u];if(available<=0||!wanted)continue;
        const int32_t have=(int16_t)FoodStock(h,slot);
        uint32_t demand=(uint32_t)population*6u-(uint32_t)have;
        if((int32_t)demand>population*2)demand=(uint32_t)population*2u;
        if((int32_t)demand<=0)continue;
        if(slot<=7u){
            if(slot!=0u&&slot!=6u)demand>>=1;
            if(available>=(int32_t)demand){
                h->marketStock[slot]=(int16_t)((uint32_t)have+demand);
                m->marketStock[slot+1u]=(int16_t)((uint32_t)m->marketStock[slot+1u]-demand);
            }else{
                h->marketStock[slot]=(int16_t)((uint32_t)have+(uint32_t)available);
                m->marketStock[slot+1u]=0;
            }
        }
        --wanted;
    }
    MarketSupplyGood(h,(uint32_t)model->beer,&h->houseBeer,&m->marketStock[9],&m->bazaarBeerSupply);
    MarketSupplyGood(h,(uint32_t)model->pottery,&h->housePottery,&m->marketStock[10],&m->bazaarPotterySupply);
    MarketSupplyGood(h,(uint32_t)model->linen,&h->houseLinen,&m->marketStock[11],&m->bazaarLinenSupply);
    MarketSupplyGood(h,(uint32_t)model->jewelry,&h->houseJewelry,&m->marketStock[12],&m->bazaarJewelrySupply);
    return 1;
}

/* Whole0045E360. The exhausted branch captures the city total before stores;
 * the partial branch publishes stock, total, then free granary capacity. */
int32_t GranaryRemoveResource(volatile BuildingRecord *buildings,
    volatile CityRecord *players,int32_t player,int32_t building,
    int32_t resource,int32_t amount)
{
    if(amount<=0)return 0;
    volatile BuildingRecord *b=&buildings[building];
    /* marketStock[0] is the market index; each resource follows it */
    volatile int16_t *at=b->marketStock+1+resource;
    const int32_t stock=*at;
    volatile uint32_t *total=players[player].granaryFoodTotals+resource;
    if(stock<=amount){
        const uint32_t remaining=(uint32_t)amount-(uint32_t)stock;
        const uint32_t value=*total-(uint32_t)stock;
        b->marketStock[1]=(int16_t)((uint32_t)b->marketStock[1]+(uint32_t)stock);
        *at=0;*total=value;return (int32_t)remaining;
    }
    *at=(int16_t)((uint32_t)stock-(uint32_t)amount);
    *total=*total-(uint32_t)amount;
    b->marketStock[1]=(int16_t)((uint32_t)b->marketStock[1]+(uint32_t)amount);
    return 0;
}
static int32_t IndustryInputCapacity(int16_t type)
{
    switch(type){
    case SenetHouse:case ScribalSchool:return 300;
    case Mortuary:case Library:return 500;
    case VillagePalace:case TownPalace:case TaxCollector:case TaxCollectorUp:case Courthouse:case VillagePalaceUp:case TownPalaceUp:case CityPalace:return 100000;
    default:return 200;
    }
}
/* Whole00460890. Native returns/adds excess rather than available space. */
int32_t BuildingRecruiterAddInput(volatile BuildingRecord *buildings,
    int32_t building,int32_t amount,int32_t resource)
{
    if(building<1)return 1;
    volatile BuildingRecord *b=&buildings[building];
    const int16_t type=b->buildingType;
    const int32_t limit=IndustryInputCapacity(type);
    volatile int16_t *at=resource==Weapons?&b->storedAmount:&b->secondaryInputStock;
    volatile int16_t *orders=resource==Weapons?&b->destinationWalkerCount:&b->destinationPayloadTotal;
    const int32_t stock=*at;if(stock>=limit)return 0;
    if((int32_t)((uint32_t)stock+(uint32_t)amount)>limit)
        amount=(int32_t)((uint32_t)amount+(uint32_t)stock-(uint32_t)limit);
    *at=(int16_t)((uint32_t)stock+(uint32_t)amount);
    *orders=(int16_t)((uint16_t)*orders-1u);
    return amount;
}
