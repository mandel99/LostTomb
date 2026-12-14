#include "population/ServiceProvision.h"
#include "population/HouseEconomy.h"
#include "building/BuildingTypeIds.h"
#include <stddef.h>

_Static_assert(sizeof(NativeHouseServiceRecord)==264,"native building stride");
_Static_assert(offsetof(NativeHouseServiceRecord,houseSize)==5,"occupied house BYTE");
_Static_assert(offsetof(NativeHouseServiceRecord,population)==0x1c,"population WORD");
_Static_assert(offsetof(NativeHouseServiceRecord,juggler)==0x6c,"coverage BYTEs");
_Static_assert(offsetof(NativeHouseServiceRecord,religion)==0x79,"deity BYTEs");
_Static_assert(offsetof(NativeHouseServiceRecord,zoo)==0x86,"zoo BYTE");
_Static_assert(offsetof(NativeHouseServiceRecord,bastFlag)==0x87,"Bast BYTE");
_Static_assert(offsetof(NativeHouseServiceRecord,missionaryFlag)==0xc2,"missionary BYTE");
_Static_assert(offsetof(NativeHouseServiceRecord,crime)==0xe4,"crime DWORD");
_Static_assert(offsetof(NativeHouseServiceRecord,apothecaryHealth)==0xe8,"health DWORD");
_Static_assert(offsetof(NativeHouseServiceRecord,physicianHealth)==0xfc,"physician DWORD");
_Static_assert(sizeof(HouseServiceModel)==88,"model stride");

enum ServiceEffect { Stamp,Health,Bast,Crime,MissionaryVisit,Tax,Market };

/* Whole effects reused from ActorServices/HouseServices/BuildingServiceEffects
 * and TaxCollector C. Select actual algorithms directly, without callbacks. */
static uint32_t ServiceCellEffect(const HouseServiceContext *c,int32_t id,
    enum ServiceEffect effect,uint32_t field,uint32_t amount)
{
    volatile NativeHouseServiceRecord *h;
    if(effect==Market)return HouseMarketSupply(c->marketContext,id,field);
    if(effect==Stamp||effect==Tax){
        if(id<=0)return 0;
        h=&c->buildings[id];
        if(!h->houseSize||h->population<=0)return 0;
        if(effect==Tax){
            const int32_t metric=c->models[h->subtype].taxMetric;
            if(metric>*c->maximumTaxMetric)*c->maximumTaxMetric=metric;
            h->taxCoverage=50;
        }else if(field!=UINT32_MAX){*((volatile uint8_t *)h+field)=96;}
        return 1;
    }
    if(effect==MissionaryVisit){
        if(id>0){h=&c->buildings[id];if(h->type==NativeHut||h->type==NativeMeeting)h->missionaryFlag=0;}
        return 0;
    }
    if(id==0)return 0;
    h=&c->buildings[id];
    if(effect==Crime){
        uint32_t value=(uint32_t)h->crime;
        if((int32_t)value>*c->maximumCrime)*c->maximumCrime=(int32_t)value;
        value-=amount;h->crime=(int32_t)value;
        const int32_t minimum=c->models[h->subtype].minimumCrime;
        if((int32_t)value<minimum)h->crime=minimum;
        if(h->crime>1000)h->crime=1000;
        return 0;
    }
    if(h->type>=10&&h->type<=29&&h->state){
        if(effect==Bast)h->bastFlag=0;
        else{
            volatile int32_t *health=(volatile int32_t *)((volatile uint8_t *)h+field);
            const uint32_t value=(uint32_t)*health-amount;
            *health=(int32_t)value;if((int32_t)value<0)*health=0;
        }
    }
    return 0;
}

/* Reuse the whole ordinary RestoreHouseServiceScan algorithm. Native loops
 * publish endpoint coordinates before cells; cursor publication varies. */
static int32_t ServiceScan(const HouseServiceContext *c,int32_t x,int32_t y,
    uint32_t radius,enum ServiceEffect effect,uint32_t field,uint32_t amount,uint32_t publication)
{
    uint32_t left=(uint32_t)x-radius,top=(uint32_t)y-radius;
    uint32_t right=(uint32_t)x+radius,bottom=(uint32_t)y+radius;
    uint32_t width,height,tile,gap,rows,cells,scan,count=0;
    if((int32_t)left<0)left=0;if((int32_t)top<0)top=0;
    width=(uint32_t)*c->mapWidth;if((int32_t)right>=(int32_t)width)right=width-1u;
    height=(uint32_t)*c->mapHeight;if((int32_t)bottom>=(int32_t)height)bottom=height-1u;
    *c->row=top;tile=*c->gridBase+top*228u+left;gap=227u+left-right;*c->cursor=tile;
    if((int32_t)top>(int32_t)bottom)return 0;
    rows=bottom-top+1u;*c->row=bottom+1u;
    do{
        *c->column=left;
        if((int32_t)left<=(int32_t)right){
            cells=right-left+1u;scan=tile;tile+=cells;
            if(publication&1u)*c->cursor=tile;
            *c->column=right+1u;
            do{
                count+=ServiceCellEffect(c,c->buildingGrid[scan],effect,field,amount);
                ++scan;
            }while(--cells);
        }
        tile+=gap;if(publication&2u)*c->cursor=tile;
    }while(--rows);
    if(!(publication&2u))*c->cursor=tile;
    return (int32_t)count;
}

/* Whole004833C0. */
int32_t HouseServiceJuggler(const HouseServiceContext *c,int32_t x,int32_t y)
{
    return ServiceScan(c,x,y,2,Stamp,offsetof(NativeHouseServiceRecord,juggler),0,2);
}

/* Whole004834D0. */
int32_t HouseServiceMusician(const HouseServiceContext *c,int32_t x,int32_t y)
{
    return ServiceScan(c,x,y,2,Stamp,offsetof(NativeHouseServiceRecord,musician),0,2);
}

/* Whole004835E0. */
int32_t HouseServiceDancer(const HouseServiceContext *c,int32_t x,int32_t y)
{
    return ServiceScan(c,x,y,2,Stamp,offsetof(NativeHouseServiceRecord,dancer),0,2);
}

/* Whole004836F0. */
int32_t HouseServiceSenet(const HouseServiceContext *c,int32_t x,int32_t y)
{
    return ServiceScan(c,x,y,2,Stamp,offsetof(NativeHouseServiceRecord,senet),0,2);
}

/* Whole00483800. */
int32_t HouseServiceZoo(const HouseServiceContext *c,int32_t x,int32_t y)
{
    return ServiceScan(c,x,y,2,Stamp,offsetof(NativeHouseServiceRecord,zoo),0,2);
}

/* Whole00484120. */
int32_t HouseServiceSchool(const HouseServiceContext *c,int32_t x,int32_t y)
{
    return ServiceScan(c,x,y,2,Stamp,offsetof(NativeHouseServiceRecord,school),0,2);
}

/* Whole00484230. */
int32_t HouseServiceLibrary(const HouseServiceContext *c,int32_t x,int32_t y)
{
    return ServiceScan(c,x,y,2,Stamp,offsetof(NativeHouseServiceRecord,library),0,2);
}

/* Whole00484340. */
int32_t HouseServiceDentist(const HouseServiceContext *c,int32_t x,int32_t y)
{
    return ServiceScan(c,x,y,2,Stamp,offsetof(NativeHouseServiceRecord,dentist),0,2);
}

/* Whole00484450. */
int32_t HouseServicePhysician(const HouseServiceContext *c,int32_t x,int32_t y)
{
    return ServiceScan(c,x,y,2,Stamp,offsetof(NativeHouseServiceRecord,physician),0,2);
}

/* Whole00484560. */
int32_t HouseServiceApothecary(const HouseServiceContext *c,int32_t x,int32_t y)
{
    return ServiceScan(c,x,y,2,Stamp,offsetof(NativeHouseServiceRecord,apothecary),0,2);
}

/* Whole00484780. */
int32_t HouseServiceMortuary(const HouseServiceContext *c,int32_t x,int32_t y)
{
    return ServiceScan(c,x,y,2,Stamp,offsetof(NativeHouseServiceRecord,mortuary),0,2);
}

/* Whole00482DD0. */
uint32_t HouseServiceApothecaryHealth(const HouseServiceContext *c,int32_t x,int32_t y,int32_t amount)
{
    (void)ServiceScan(c,x,y,2,Health,offsetof(NativeHouseServiceRecord,apothecaryHealth),(uint32_t)amount,2);return 0;
}

/* Whole00482EF0. */
void HouseServicePhysicianHealth(const HouseServiceContext *c,int32_t x,int32_t y,int32_t amount)
{
    (void)ServiceScan(c,x,y,2,Health,offsetof(NativeHouseServiceRecord,physicianHealth),(uint32_t)amount,0);
}

/* Whole00483160. */
uint32_t HouseServiceBast(const HouseServiceContext *c,int32_t x,int32_t y)
{
    (void)ServiceScan(c,x,y,2,Bast,0,0,2);return 0;
}

/* Whole00483260. */
void HouseServiceCrime(const HouseServiceContext *c,int32_t x,int32_t y,int32_t amount)
{
    *c->maximumCrime=0;
    (void)ServiceScan(c,x,y,2,Crime,0,(uint32_t)amount,3);
}

/* Whole00483E90. */
int32_t HouseServiceWater(const HouseServiceContext *c,int32_t x,int32_t y)
{
    if(*c->waterServiceBlocked>0)return 0;
    return ServiceScan(c,x,y,2,Stamp,offsetof(NativeHouseServiceRecord,water),0,0);
}

/* Whole00483FB0. */
int32_t HouseServiceReligion(const HouseServiceContext *c,int32_t x,int32_t y,int32_t deity)
{
    const uint32_t field=(uint32_t)deity<=4u?(uint32_t)offsetof(NativeHouseServiceRecord,religion)+(uint32_t)deity:UINT32_MAX;
    return ServiceScan(c,x,y,2,Stamp,field,0,2);
}

/* Whole00484670. */
void HouseServiceMagistrate(const HouseServiceContext *c,int32_t x,int32_t y)
{
    (void)ServiceScan(c,x,y,2,Stamp,offsetof(NativeHouseServiceRecord,magistrate),0,0);
}

/* Whole00484890. */
uint32_t HouseServiceMissionary(const HouseServiceContext *c,int32_t x,int32_t y)
{
    (void)ServiceScan(c,x,y,4,MissionaryVisit,0,0,2);return 1;
}

/* Whole00484990. */
int32_t HouseServiceLaborSeeker(const HouseServiceContext *c,int32_t x,int32_t y)
{
    return ServiceScan(c,x,y,2,Stamp,UINT32_MAX,0,2);
}

/* Whole00484A90. */
int32_t HouseServiceTax(const HouseServiceContext *c,int32_t x,int32_t y)
{
    *c->maximumTaxMetric=0;
    return ServiceScan(c,x,y,2,Tax,0,0,0);
}

/* Whole00483910: share the actual clipped-cell scan; fixed complete C effect. */
int32_t HouseServiceMarket(const HouseServiceContext *c,int32_t market,int32_t x,int32_t y)
{
    return ServiceScan(c,x,y,2,Market,(uint32_t)market,0,3);
}
