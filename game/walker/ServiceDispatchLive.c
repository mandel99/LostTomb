#include "walker/ServiceDispatchLive.h"
#include "walker/WalkerActionIds.h"
#include "map/ServiceVisit.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildMenuIds.h"
#include "building/BuildingTypeIds.h"

_Static_assert(sizeof(WalkerRecord)==0x184 && offsetof(WalkerRecord,serviceMetric)==0x66,"walker layout");
_Static_assert(sizeof(BuildingRecord)==0x108 && offsetof(BuildingRecord,housesCovered)==0x18 && offsetof(BuildingRecord,musicianShowDays)==0xa8,"building layout");

static void DecayOrRaise(WalkerRecord *w,int32_t v)
{
    const uint8_t before=w->serviceMetric;
    w->serviceMetric=v>(int32_t)before ? (uint8_t)v :
        (before>10 ? (uint8_t)(before-10) : 0);
}
static void CrimeService(const WalkerServiceDispatch *c,WalkerRecord *w,int32_t amount)
{
    HouseServiceCrime(c->house,w->x,w->y,amount);
    w->serviceMetric=*c->crimeMetric;
}
/* 0x004BAA10: native returns zero in full EAX even after service visits. */
int32_t WalkerDispatchServiceLive(const WalkerServiceDispatch *c,int32_t id)
{
    WalkerRecord *w=&c->walkers[id];
    int32_t count=0;
    int32_t home,kind,complexId,group,homeGroup;
    uint8_t type=w->type;
    switch(type) {
    case Scribe: return 0;
    case Citizen: count=HouseServiceLaborSeeker(c->house,w->x,w->y); break;
    case TaxCollectorWalker:
        count=HouseServiceTax(c->house,w->x,w->y);
        w->serviceMetric=(uint8_t)*c->taxMetric; break;
    case BazaarTrader: count=HouseServiceMarket(c->house,w->buildingId,w->x,w->y); break;
    case WaterCarrier: count=HouseServiceWater(c->house,w->x,w->y); break;
    case PhysicianWalker:
        count=HouseServicePhysician(c->house,w->x,w->y);
        HouseServicePhysicianHealth(c->house,w->x,w->y,c->buildingModels[Physician].serviceReduction); break;
    case Teacher: count=HouseServiceSchool(c->house,w->x,w->y); break;
    case Librarian: count=HouseServiceLibrary(c->house,w->x,w->y); break;
    case DentistWalker: count=HouseServiceDentist(c->house,w->x,w->y); break;
    case Herbalist:
        count=HouseServiceApothecary(c->house,w->x,w->y);
        DecayOrRaise(w,(int32_t)HouseServiceApothecaryHealth(c->house,w->x,w->y,c->buildingModels[Apothecary].serviceReduction)); break;
    case PlaguedCitizen: CityHealthPlagueSpread(c->disease,w->x,w->y); break;
    case Embalmer: count=HouseServiceMortuary(c->house,w->x,w->y); break;
    case Missionary: count=(int32_t)HouseServiceMissionary(c->house,w->x,w->y); break;
    case Priest:
        home=w->buildingId;
        complexId=c->players[*c->currentPlayer].templeComplexBuildingId;
        kind=c->buildings[home].buildingType;
        if(kind>=TempleOsiris && kind<=TempleComplexBast)
            count=HouseServiceReligion(c->house,w->x,w->y,(kind-TempleOsiris)%5);
        if(c->players[*c->currentPlayer].templeComplexPlaced==0) break;
        group=BuildingGroupIndex(c->buildings,complexId);
        homeGroup=BuildingGroupIndex(c->buildings,home);
        if(group!=homeGroup) break;
        group=BuildingGroupIndex(c->buildings,complexId);
        if(group==1) {
            if(TempleUpgradePresent(c->buildings,c->players[*c->currentPlayer].templeComplexBuildingId,1))
                CrimeService(c,w,c->buildingModels[TempleComplexRa].serviceReduction);
        } else if(group==3) {
            if(TempleUpgradePresent(c->buildings,c->players[*c->currentPlayer].templeComplexBuildingId,2))
                CrimeService(c,w,c->buildingModels[TempleComplexSeth].serviceReduction);
        } else if(group==4) {
            if(TempleUpgradePresent(c->buildings,c->players[*c->currentPlayer].templeComplexBuildingId,10))
                (void)HouseServiceBast(c->house,w->x,w->y);
        }
        break;
    case Architect:
        count=MapReduceWallAndBuildingValues(c->wall,w->x,w->y);
        DecayOrRaise(w,*c->wallMax); break;
    case Fireman:
        count=BuildingReduceNearbyServiceValue(c->nearby,w->x,w->y);
        w->serviceMetric=(uint8_t)count; break;
    case Constable: CrimeService(c,w,c->buildingModels[PoliceStation].serviceReduction); break;
    case Magistrate:
        HouseServiceCrime(c->house,w->x,w->y,c->buildingModels[Courthouse].serviceReduction);
        HouseServiceMagistrate(c->house,w->x,w->y);
        w->serviceMetric=*c->crimeMetric; break;
    case Juggler: count=HouseServiceJuggler(c->house,w->x,w->y); break;
    case Musician: case Dancer:
        home=(w->actionState==EntertainerActionRoaming || w->actionState==EntertainerActionReturning)?w->buildingId:w->entertainmentBuildingId;
        kind=c->buildings[home].musicianShowDays ? SubmenuFarms : 1;
        count=type==Musician ? c->musicianWithMode(c->house,w->x,w->y,kind) :
                          c->dancerWithMode(c->house,w->x,w->y,kind); break;
    case SenetPlayer: count=HouseServiceSenet(c->house,w->x,w->y); break;
    case Zookeeper: count=HouseServiceZoo(c->house,w->x,w->y); break;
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
