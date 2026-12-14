#include "walker/ServiceDispatchLive.h"
#include "walker/WalkerActionIds.h"
#include "map/ServiceVisit.h"
#include "walker/WalkerTypeIds.h"

_Static_assert(sizeof(WalkerQueryRecord)==0x184 && offsetof(WalkerQueryRecord,reserved066)==0x66,"walker layout");
_Static_assert(sizeof(BuildingTypeRecord)==0x108 && offsetof(BuildingTypeRecord,housesCovered)==0x18 && offsetof(BuildingTypeRecord,runtimeValueA8)==0xa8,"building layout");

static void DecayOrRaise(WalkerQueryRecord *w,int32_t v)
{
    const uint8_t before=w->reserved066[0];
    w->reserved066[0]=v>(int32_t)before ? (uint8_t)v :
        (before>10 ? (uint8_t)(before-10) : 0);
}
static void CrimeService(const WalkerServiceDispatch *c,WalkerQueryRecord *w,int32_t amount)
{
    HouseServiceCrime(c->house,w->x,w->y,amount);
    w->reserved066[0]=*c->crimeMetric;
}
/* 0x004BAA10: native returns zero in full EAX even after service visits. */
int32_t WalkerDispatchServiceLive(const WalkerServiceDispatch *c,int32_t id)
{
    WalkerQueryRecord *w=&c->walkers[id];
    int32_t count=0;
    int32_t home,kind,complexId,group,homeGroup;
    uint8_t type=w->type;
    switch(type) {
    case 0x28: return 0;
    case 5: count=HouseServiceLaborSeeker(c->house,w->x,w->y); break;
    case 7:
        count=HouseServiceTax(c->house,w->x,w->y);
        w->reserved066[0]=(uint8_t)*c->taxMetric; break;
    case 0x1a: count=HouseServiceMarket(c->house,w->buildingId,w->x,w->y); break;
    case 0x57: count=HouseServiceWater(c->house,w->x,w->y); break;
    case 0x20:
        count=HouseServicePhysician(c->house,w->x,w->y);
        HouseServicePhysicianHealth(c->house,w->x,w->y,*c->physicianAmount); break;
    case 0x1d: count=HouseServiceSchool(c->house,w->x,w->y); break;
    case 0x1e: count=HouseServiceLibrary(c->house,w->x,w->y); break;
    case 0x1f: count=HouseServiceDentist(c->house,w->x,w->y); break;
    case 0x21:
        count=HouseServiceApothecary(c->house,w->x,w->y);
        DecayOrRaise(w,(int32_t)HouseServiceApothecaryHealth(c->house,w->x,w->y,*c->apothecaryAmount)); break;
    case 0x62: CityHealthPlagueSpread(c->disease,w->x,w->y); break;
    case 0x22: count=HouseServiceMortuary(c->house,w->x,w->y); break;
    case 0x40: count=(int32_t)HouseServiceMissionary(c->house,w->x,w->y); break;
    case 0x1b:
        home=w->buildingId;
        complexId=c->players[*c->currentPlayer].templeBuilding;
        kind=c->buildings[home].buildingType;
        if(kind>=0x3c && kind<=0x45)
            count=HouseServiceReligion(c->house,w->x,w->y,(kind-0x3c)%5);
        if(c->players[*c->currentPlayer].templeCount==0) break;
        group=BuildingGroupIndex(c->buildings,complexId);
        homeGroup=BuildingGroupIndex(c->buildings,home);
        if(group!=homeGroup) break;
        group=BuildingGroupIndex(c->buildings,complexId);
        if(group==1) {
            if(TempleUpgradePresent(c->buildings,c->players[*c->currentPlayer].templeBuilding,1))
                CrimeService(c,w,*c->templeCrime1);
        } else if(group==3) {
            if(TempleUpgradePresent(c->buildings,c->players[*c->currentPlayer].templeBuilding,2))
                CrimeService(c,w,*c->templeCrime3);
        } else if(group==4) {
            if(TempleUpgradePresent(c->buildings,c->players[*c->currentPlayer].templeBuilding,10))
                (void)HouseServiceBast(c->house,w->x,w->y);
        }
        break;
    case 8:
        count=MapReduceWallAndBuildingValues(c->wall,w->x,w->y);
        DecayOrRaise(w,*c->wallMax); break;
    case 0xa:
        count=BuildingReduceNearbyServiceValue(c->nearby,w->x,w->y);
        w->reserved066[0]=(uint8_t)count; break;
    case 0x58: CrimeService(c,w,*c->crime58); break;
    case 0x59:
        HouseServiceCrime(c->house,w->x,w->y,*c->crime59);
        HouseServiceMagistrate(c->house,w->x,w->y);
        w->reserved066[0]=*c->crimeMetric; break;
    case 0xf: count=HouseServiceJuggler(c->house,w->x,w->y); break;
    case 0x10: case 0x11:
        home=(w->actionState==EntertainerActionRoaming || w->actionState==EntertainerActionReturning)?w->buildingId:w->entertainmentBuildingId;
        kind=c->buildings[home].runtimeValueA8 ? 2 : 1;
        count=type==Musician ? c->musicianWithMode(c->house,w->x,w->y,kind) :
                          c->dancerWithMode(c->house,w->x,w->y,kind); break;
    case 0x12: count=HouseServiceSenet(c->house,w->x,w->y); break;
    case 0x69: count=HouseServiceZoo(c->house,w->x,w->y); break;
    default: break;
    }
    home=w->buildingId;
    type=w->type;
    if(home!=0) {
        /* Native ADD WORD wraps before the signed upper clamp. */
        uint16_t bits=(uint16_t)((uint16_t)c->buildings[home].housesCovered+(uint16_t)count);
        int32_t signedCount=bits<0x8000u ? (int32_t)bits : (int32_t)bits-65536;
        c->buildings[home].housesCovered=(int16_t)signedCount;
        if(c->buildings[home].housesCovered>300) c->buildings[home].housesCovered=300;
    }
    MapServiceVisitIncrement(c->serviceGrid,c->serviceChannels[type],w->gridOffset);
    return 0;
}
