#include "pharaoh/walker/service_dispatch_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/map/service_visit.h"
#include "pharaoh/walker/walker_type_ids.h"

_Static_assert(sizeof(PharaohWalkerQueryRecord)==0x184 && offsetof(PharaohWalkerQueryRecord,reserved_066)==0x66,"walker layout");
_Static_assert(sizeof(PharaohBuildingTypeRecord)==0x108 && offsetof(PharaohBuildingTypeRecord,houses_covered)==0x18 && offsetof(PharaohBuildingTypeRecord,runtime_value_a8)==0xa8,"building layout");

static void decay_or_raise(PharaohWalkerQueryRecord *w,int32_t v)
{
    const uint8_t before=w->reserved_066[0];
    w->reserved_066[0]=v>(int32_t)before ? (uint8_t)v :
        (before>10 ? (uint8_t)(before-10) : 0);
}
static void crime_service(const PharaohWalkerServiceDispatch *c,PharaohWalkerQueryRecord *w,int32_t amount)
{
    pharaoh_house_service_crime(c->house,w->x,w->y,amount);
    w->reserved_066[0]=*c->crime_metric;
}
/* 0x004BAA10: native returns zero in full EAX even after service visits. */
int32_t pharaoh_walker_dispatch_service_live(const PharaohWalkerServiceDispatch *c,int32_t id)
{
    PharaohWalkerQueryRecord *w=&c->walkers[id];
    int32_t count=0;
    int32_t home,kind,complex_id,group,home_group;
    uint8_t type=w->type;
    switch(type) {
    case 0x28: return 0;
    case 5: count=pharaoh_house_service_labor_seeker(c->house,w->x,w->y); break;
    case 7:
        count=pharaoh_house_service_tax(c->house,w->x,w->y);
        w->reserved_066[0]=(uint8_t)*c->tax_metric; break;
    case 0x1a: count=pharaoh_house_service_market(c->house,w->building_id,w->x,w->y); break;
    case 0x57: count=pharaoh_house_service_water(c->house,w->x,w->y); break;
    case 0x20:
        count=pharaoh_house_service_physician(c->house,w->x,w->y);
        pharaoh_house_service_physician_health(c->house,w->x,w->y,*c->physician_amount); break;
    case 0x1d: count=pharaoh_house_service_school(c->house,w->x,w->y); break;
    case 0x1e: count=pharaoh_house_service_library(c->house,w->x,w->y); break;
    case 0x1f: count=pharaoh_house_service_dentist(c->house,w->x,w->y); break;
    case 0x21:
        count=pharaoh_house_service_apothecary(c->house,w->x,w->y);
        decay_or_raise(w,(int32_t)pharaoh_house_service_apothecary_health(c->house,w->x,w->y,*c->apothecary_amount)); break;
    case 0x62: pharaoh_city_health_plague_spread(c->disease,w->x,w->y); break;
    case 0x22: count=pharaoh_house_service_mortuary(c->house,w->x,w->y); break;
    case 0x40: count=(int32_t)pharaoh_house_service_missionary(c->house,w->x,w->y); break;
    case 0x1b:
        home=w->building_id;
        complex_id=c->players[*c->current_player].temple_building;
        kind=c->buildings[home].building_type;
        if(kind>=0x3c && kind<=0x45)
            count=pharaoh_house_service_religion(c->house,w->x,w->y,(kind-0x3c)%5);
        if(c->players[*c->current_player].temple_count==0) break;
        group=pharaoh_building_group_index(c->buildings,complex_id);
        home_group=pharaoh_building_group_index(c->buildings,home);
        if(group!=home_group) break;
        group=pharaoh_building_group_index(c->buildings,complex_id);
        if(group==1) {
            if(pharaoh_temple_upgrade_present(c->buildings,c->players[*c->current_player].temple_building,1))
                crime_service(c,w,*c->temple_crime_1);
        } else if(group==3) {
            if(pharaoh_temple_upgrade_present(c->buildings,c->players[*c->current_player].temple_building,2))
                crime_service(c,w,*c->temple_crime_3);
        } else if(group==4) {
            if(pharaoh_temple_upgrade_present(c->buildings,c->players[*c->current_player].temple_building,10))
                (void)pharaoh_house_service_bast(c->house,w->x,w->y);
        }
        break;
    case 8:
        count=pharaoh_map_reduce_wall_and_building_values(c->wall,w->x,w->y);
        decay_or_raise(w,*c->wall_max); break;
    case 0xa:
        count=pharaoh_building_reduce_nearby_service_value(c->nearby,w->x,w->y);
        w->reserved_066[0]=(uint8_t)count; break;
    case 0x58: crime_service(c,w,*c->crime_58); break;
    case 0x59:
        pharaoh_house_service_crime(c->house,w->x,w->y,*c->crime_59);
        pharaoh_house_service_magistrate(c->house,w->x,w->y);
        w->reserved_066[0]=*c->crime_metric; break;
    case 0xf: count=pharaoh_house_service_juggler(c->house,w->x,w->y); break;
    case 0x10: case 0x11:
        home=(w->action_state==EntertainerActionRoaming || w->action_state==EntertainerActionReturning)?w->building_id:w->entertainment_building_id;
        kind=c->buildings[home].runtime_value_a8 ? 2 : 1;
        count=type==WalkerTypeMusician ? c->musician_with_mode(c->house,w->x,w->y,kind) :
                          c->dancer_with_mode(c->house,w->x,w->y,kind); break;
    case 0x12: count=pharaoh_house_service_senet(c->house,w->x,w->y); break;
    case 0x69: count=pharaoh_house_service_zoo(c->house,w->x,w->y); break;
    default: break;
    }
    home=w->building_id;
    type=w->type;
    if(home!=0) {
        /* Native ADD WORD wraps before the signed upper clamp. */
        uint16_t bits=(uint16_t)((uint16_t)c->buildings[home].houses_covered+(uint16_t)count);
        int32_t signed_count=bits<0x8000u ? (int32_t)bits : (int32_t)bits-65536;
        c->buildings[home].houses_covered=(int16_t)signed_count;
        if(c->buildings[home].houses_covered>300) c->buildings[home].houses_covered=300;
    }
    pharaoh_map_service_visit_increment(c->service_grid,c->service_channels[type],w->grid_offset);
    return 0;
}
