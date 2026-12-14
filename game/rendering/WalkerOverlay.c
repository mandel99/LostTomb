#include "rendering/WalkerOverlay.h"
#include "walker/WalkerActionIds.h"
#include "building/BuildingTypeIds.h"
#include "walker/WalkerTypeIds.h"
#include "rendering/OverlayIds.h"
#include <string.h>
#include <stddef.h>
#include "religion/GodIds.h"

_Static_assert(offsetof(WalkerQueryRecord,buildingId)==0x5a &&
    offsetof(WalkerQueryRecord,reserved066)==0x66 &&
    offsetof(BuildingTypeRecord,problemOverlayFlags)==0x100,
    "native walker overlay field offsets");
static const ScenarioPlayerRuntime *Player(const WalkerOverlayContext *c)
{return &c->players[*c->currentPlayer];}

/* Whole mixed Unit00560 actor predicate, native004387D0. Both descendants
 *004C5120 and TempleUpgradePresent use existing actual typed C owners. The
 * default/overlay51 returns precede all walker-array accesses in the EXE. */
int32_t WalkerMatchesOverlay(const WalkerOverlayContext *c,int32_t id)
{
    const uint32_t mode=(uint32_t)*c->overlay;
    if(mode==OverlayHideCliffs) return 1;
    switch(mode) {
    case OverlayReligion:case OverlayFire:case OverlayDamage:case OverlayCrime:case OverlayEntertainment:case OverlayJuggler:case OverlayMusician:case OverlayDancer:case OverlaySenetPlayers:
    case OverlayZookeepers:case OverlayEducation:case OverlayScribalSchools:case OverlayLibrary:case OverlayWaterCrossings:case OverlayDentist:case OverlayPhysician:case OverlayApothecary:case OverlayMortuary:
    case OverlayTaxIncome:case OverlayBazaarAccess:case OverlayLabor:case OverlayNative:case OverlayProblems:case OverlayDisease:case OverlayWater:case OverlayEmptyHousing:case OverlayMalaria:case OverlayCityDefenses:case OverlayMagistrate:break;
    default:return 0;
    }
    const WalkerQueryRecord *w=&c->walkers[id];
    const uint8_t type=w->type;
    switch(mode) {
    case OverlayReligion:return type==Priest;
    case OverlayFire:return type==Fireman;
    case OverlayDamage:return type==Architect;
    case OverlayCrime:
        switch(type) {
        case Constable:case Magistrate:case Protester:case Criminal:case TombRobber:case Archer:case Infantry:case Charioteer:case StandardBearer:return 1;
        case Priest: {
            const int32_t building=w->buildingId;
            const int32_t selected=Player(c)->templeComplexBuildingId;
            if(Player(c)->templeComplexEnabled==0) return 0;
            const int32_t first=BuildingGroupIndex(c->buildings,selected);
            if(BuildingGroupIndex(c->buildings,building)!=first) return 0;
            const int32_t category=BuildingGroupIndex(c->buildings,selected);
            uint32_t desired;
            if(category==Ra) desired=1;
            else if(category==Seth) desired=2;
            else return 0;
            return TempleUpgradePresent(c->buildings,Player(c)->templeComplexBuildingId,desired)!=0;
        }
        default:return 0;
        }
    case OverlayEntertainment:return (type>=Juggler && type<=SenetPlayer) || type==Zookeeper;
    case OverlayJuggler:return type==Juggler;
    case OverlayMusician:return type==Musician;
    case OverlayDancer:return type==Dancer;
    case OverlaySenetPlayers:return type==SenetPlayer;
    case OverlayZookeepers:return type==Zookeeper;
    case OverlayEducation:return type==Librarian || type==Teacher;
    case OverlayScribalSchools:case OverlayWaterCrossings:return type==Teacher;
    case OverlayLibrary:return type==Librarian;
    case OverlayDentist:return type==DentistWalker;
    case OverlayPhysician:return type==PhysicianWalker;
    case OverlayApothecary:case OverlayMalaria:return type==Herbalist;
    case OverlayMortuary:return type==Embalmer;
    case OverlayTaxIncome:return type==TaxCollectorWalker;
    case OverlayBazaarAccess:
        if(type==BazaarTrader || type==BazaarBuyer || type==DeliveryBoy || type==FishingBoat) return 1;
        if(type!=DeliveryMan) return 0;
        return w->countingAction00b>=1 && w->countingAction00b<=8;
    case OverlayLabor:return type==Citizen;
    case OverlayNative:return type==IndigenousNative || type==Missionary;
    case OverlayProblems:
        if(type==DeliveryMan) return w->actionState==CartPusherActionWaiting && w->reserved066[0]!=0;
        if(type==Citizen) {
            uint32_t flags=(uint32_t)c->buildings[w->buildingId].problemOverlayFlags;
            return (flags&0x1000u)!=0;
        }
        return type==Frog || type==Mummy || type==Locust;
    case OverlayDisease:return type==PhysicianWalker || type==PlaguedCitizen;
    case OverlayWater:return type==WaterCarrier;
    case OverlayEmptyHousing:return type==Immigrant || type==Emigrant;
    case OverlayCityDefenses:
        if((type>=Archer && type<=StandardBearer) || (type>=IndigenousNative && type<=Ballista) || type==Transport || type==Warship ||
            type==Constable || type==EnemyTransport || type==EnemyWarship || type==BedouinInfantry || type==EgyptianWarship || type==EgyptianTransport) return 1;
        if(type==Priest) {
            const int32_t buildingType=c->buildings[w->buildingId].buildingType;
            if(buildingType!=TempleSeth && buildingType!=TempleComplexSeth) return 0;
            if(Player(c)->templeComplexEnabled==0) return 0;
            return TempleUpgradePresent(c->buildings,Player(c)->templeComplexBuildingId,2)!=0;
        }
        return 0;
    case OverlayMagistrate:return type==Magistrate;
    default:return 0;
    }
}
static int32_t Matches(void *data,int32_t id)
{return WalkerMatchesOverlay(data,id);}
void MinimapBindWalkerOverlay(MinimapWalkers *m,WalkerOverlayContext *c)
{m->walkerMatchesOverlay=Matches;m->userData=c;}
