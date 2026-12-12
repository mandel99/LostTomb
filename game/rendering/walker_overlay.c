#include "pharaoh/rendering/walker_overlay.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/rendering/overlay_ids.h"
#include <string.h>
#include <stddef.h>

_Static_assert(offsetof(PharaohWalkerQueryRecord,building_id)==0x5a &&
    offsetof(PharaohWalkerQueryRecord,reserved_066)==0x66 &&
    offsetof(PharaohBuildingTypeRecord,problem_overlay_flags)==0x100,
    "native walker overlay field offsets");
static const PharaohScenarioPlayerRuntime *player(const PharaohWalkerOverlayContext *c)
{return &c->players[*c->current_player];}

/* Whole mixed Unit00560 actor predicate, native004387D0. Both descendants
 *004C5120 and TempleUpgradePresent use existing actual typed C owners. The
 * default/overlay51 returns precede all walker-array accesses in the EXE. */
int32_t pharaoh_walker_matches_overlay(const PharaohWalkerOverlayContext *c,int32_t id)
{
    const uint32_t mode=(uint32_t)*c->overlay;
    if(mode==OverlayHideCliffs) return 1;
    switch(mode) {
    case OverlayReligion:case OverlayFire:case OverlayDamage:case OverlayCrime:case OverlayEntertainment:case OverlayJuggler:case OverlayMusician:case OverlayDancer:case OverlaySenetPlayers:
    case OverlayZookeepers:case OverlayEducation:case OverlayScribalSchools:case OverlayLibrary:case OverlayWaterCrossings:case OverlayDentist:case OverlayPhysician:case OverlayApothecary:case OverlayMortuary:
    case OverlayTaxIncome:case OverlayBazaarAccess:case OverlayLabor:case OverlayNative:case OverlayProblems:case OverlayDisease:case OverlayWater:case OverlayEmptyHousing:case OverlayMalaria:case OverlayCityDefenses:case OverlayMagistrate:break;
    default:return 0;
    }
    const PharaohWalkerQueryRecord *w=&c->walkers[id];
    const uint8_t type=w->type;
    switch(mode) {
    case OverlayReligion:return type==WalkerTypePriest;
    case OverlayFire:return type==WalkerTypeFireMarshal;
    case OverlayDamage:return type==WalkerTypeArchitect;
    case OverlayCrime:
        switch(type) {
        case WalkerTypeConstable:case WalkerTypeMagistrate:case WalkerTypeProtester:case WalkerTypeCriminal:case WalkerTypeTombRobber:case WalkerTypeArcher:case WalkerTypeInfantry:case WalkerTypeCharioteer:case WalkerTypeStandardBearer:return 1;
        case WalkerTypePriest: {
            const int32_t building=w->building_id;
            const int32_t selected=player(c)->temple_complex_building_id;
            if(player(c)->temple_complex_enabled==0) return 0;
            const int32_t first=pharaoh_building_group_index(c->buildings,selected);
            if(pharaoh_building_group_index(c->buildings,building)!=first) return 0;
            const int32_t category=pharaoh_building_group_index(c->buildings,selected);
            uint32_t desired;
            if(category==1) desired=1;
            else if(category==3) desired=2;
            else return 0;
            return pharaoh_temple_upgrade_present(c->buildings,player(c)->temple_complex_building_id,desired)!=0;
        }
        default:return 0;
        }
    case OverlayEntertainment:return (type>=WalkerTypeJuggler && type<=WalkerTypeSenetPlayer) || type==WalkerTypeZookeeper;
    case OverlayJuggler:return type==WalkerTypeJuggler;
    case OverlayMusician:return type==WalkerTypeMusician;
    case OverlayDancer:return type==WalkerTypeDancer;
    case OverlaySenetPlayers:return type==WalkerTypeSenetPlayer;
    case OverlayZookeepers:return type==WalkerTypeZookeeper;
    case OverlayEducation:return type==WalkerTypeLibrarian || type==WalkerTypeTeacher;
    case OverlayScribalSchools:case OverlayWaterCrossings:return type==WalkerTypeTeacher;
    case OverlayLibrary:return type==WalkerTypeLibrarian;
    case OverlayDentist:return type==WalkerTypeDentist;
    case OverlayPhysician:return type==WalkerTypePhysician;
    case OverlayApothecary:case OverlayMalaria:return type==WalkerTypeHerbalist;
    case OverlayMortuary:return type==WalkerTypeEmbalmer;
    case OverlayTaxIncome:return type==WalkerTypeTaxCollector;
    case OverlayBazaarAccess:
        if(type==WalkerTypeBazaarTrader || type==WalkerTypeBazaarBuyer || type==WalkerTypeDeliveryBoy || type==WalkerTypeFishingBoat) return 1;
        if(type!=WalkerTypeDeliveryMan) return 0;
        return w->counting_action_00b>=1 && w->counting_action_00b<=8;
    case OverlayLabor:return type==WalkerTypeCitizen;
    case OverlayNative:return type==WalkerTypeIndigenousNative || type==WalkerTypeMissionary;
    case OverlayProblems:
        if(type==WalkerTypeDeliveryMan) return w->action_state==CartPusherActionWaiting && w->reserved_066[0]!=0;
        if(type==WalkerTypeCitizen) {
            uint32_t flags=(uint32_t)c->buildings[w->building_id].problem_overlay_flags;
            return (flags&0x1000u)!=0;
        }
        return type==WalkerTypeFrog || type==WalkerTypeMummy || type==WalkerTypeLocust;
    case OverlayDisease:return type==WalkerTypePhysician || type==WalkerTypePlaguedCitizen;
    case OverlayWater:return type==WalkerTypeWaterCarrier;
    case OverlayEmptyHousing:return type==WalkerTypeImmigrant || type==WalkerTypeEmigrant;
    case OverlayCityDefenses:
        if((type>=WalkerTypeArcher && type<=WalkerTypeStandardBearer) || (type>=WalkerTypeIndigenousNative && type<=WalkerTypeBallista) || type==WalkerTypeTransport || type==WalkerTypeWarship ||
            type==WalkerTypeConstable || type==WalkerTypeEnemyTransport || type==WalkerTypeEnemyWarship || type==WalkerTypeBedouinInfantry || type==WalkerTypeEgyptianWarship || type==WalkerTypeEgyptianTransport) return 1;
        if(type==WalkerTypePriest) {
            const int32_t building_type=c->buildings[w->building_id].building_type;
            if(building_type!=BuildingTempleSeth && building_type!=BuildingTempleComplexSeth) return 0;
            if(player(c)->temple_complex_enabled==0) return 0;
            return pharaoh_temple_upgrade_present(c->buildings,player(c)->temple_complex_building_id,2)!=0;
        }
        return 0;
    case OverlayMagistrate:return type==WalkerTypeMagistrate;
    default:return 0;
    }
}
static int32_t matches(void *data,int32_t id)
{return pharaoh_walker_matches_overlay(data,id);}
void pharaoh_minimap_bind_walker_overlay(PharaohMinimapWalkers *m,PharaohWalkerOverlayContext *c)
{m->walker_matches_overlay=matches;m->user_data=c;}
