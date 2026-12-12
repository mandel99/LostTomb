#include "pharaoh/walker/service_choices_live.h"
#include "pharaoh/map/terrain_flags.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/map/service_visit.h"
#include "pharaoh/runtime/native_leaf_queries.h"
#include "pharaoh/monuments/royal_tomb_queries.h"
#include "pharaoh/walker/walker_type_ids.h"
#include <stddef.h>
static int blocked(int16_t type, uint8_t walker_type) {
    return type==BuildingGatehouse || type==BuildingGatehouseUp || (type==BuildingRoadblock && walker_type!=WalkerTypePlaguedCitizen) || type==BuildingFerryLanding;
}
uint32_t pharaoh_walker_service_choices_live(const PharaohServiceChoicesContext *c,int32_t tile,uint32_t walker) {
    /* 005DC128: original direction offsets, confirmed in EXE. */
    static const int32_t offsets[4]={-228,1,228,-1};
    uint32_t terrain[4], count=0;
    int32_t visits[4],minimum=7;
    uint8_t type=c->walkers[walker].type;
    uint32_t *q=c->choices;
    q[7]=0; q[5]=0;
    terrain[2]=c->terrain[tile+228]; terrain[0]=c->terrain[tile-228];
    q[3]=0; q[1]=0;
    terrain[1]=c->terrain[tile+1]; q[4]=terrain[2]&0x440u;
    terrain[3]=c->terrain[tile-1];
    q[0]=terrain[0]&0x440u; q[2]=terrain[1]&0x440u; q[6]=terrain[3]&0x440u;
    for(int i=0;i<4;i++) {
        if ((terrain[i]&TerrainFlagBuilding) && blocked(c->buildings[c->building_ids[tile+offsets[i]]].building_type,type)) q[i*2]=0;
        count+=(q[i*2]!=0);
    }
    if(count>=3) {
        int32_t service=c->service_by_type[type];
        for(int i=0;i<4;i++) if(q[i*2]) {
            visits[i]=pharaoh_map_service_visit_get(c->service_grid,service,tile+offsets[i]);
            if(visits[i]<=minimum) minimum=visits[i];
        }
        for(int i=0;i<4;i++) if(q[i*2] && visits[i]>minimum) {q[i*2]=0; --count;}
    }
    return count;
}
_Static_assert(offsetof(PharaohBuildingTypeRecord,building_type)==0x10,"building type");
_Static_assert(sizeof(PharaohBuildingTypeRecord)==0x108,"building stride");
int32_t pharaoh_walker_robber_target_live(const PharaohRobberTargetContext *c,int32_t walker) {
    /* 00492F9C dispatch table: zero entries are eligible resources. */
    static const uint8_t eligible[30]={1,0,0,0,0,0,0,1,0,1,0,0,1,0,1,0,1,1,1,1,0,0,1,1,1,1,0,1,0,1};
    int32_t any=0,x,y;
    *c->count=0;
    pharaoh_text_select(c->text,0x133,*c->warning_entry);
    for(int i=0;i<30;i++) if(eligible[i] && c->resource_amounts[i+1]>0) {any=1;break;}
    for(int32_t id=1;id<=*c->highest;++id) {
        PharaohBuildingTypeRecord *b=&c->buildings[id];
        if(!b->state) continue;
        int16_t type=b->building_type;
        int32_t slot=*c->count;
        if(type==BuildingMausoleum && (b->runtime_value_016==-1 || any)) {
            c->building_targets[slot]=id; pharaoh_mausoleum_entry_tile(c->buildings,id,&x,&y);
        } else if(type==BuildingPyramid && any) {
            c->building_targets[slot]=id; pharaoh_pyramid_entry_road_coordinates(c->pyramid,id,&x,&y);
        } else if(b->subtype==0 && (b->runtime_value_016==-1 || any)) {
            switch(type) {
            case BuildingSmallRoyalTomb: c->building_targets[slot]=id; (void)pharaoh_small_royal_tomb_get_access_tile(c->buildings,id,&x,&y); break;
            case BuildingMediumRoyalTomb: c->building_targets[slot]=id; (void)pharaoh_medium_royal_tomb_get_access_tile(c->buildings,id,&x,&y); break;
            case BuildingLargeRoyalTomb: c->building_targets[slot]=id; (void)pharaoh_large_royal_tomb_get_access_tile(c->buildings,id,&x,&y); break;
            case BuildingGrandRoyalTomb: c->building_targets[slot]=id; (void)pharaoh_grand_royal_tomb_get_access_tile(c->buildings,id,&x,&y); break;
            default: continue;
            }
        } else continue;
        slot=*c->count;
        c->tiles[slot]=(int32_t)((uint32_t)*c->grid_origin+(uint32_t)y*228u+(uint32_t)x);
        *c->count=(int32_t)((uint32_t)slot+1u);
    }
    if(*c->count) {
        int32_t i=pharaoh_walker_route_to_closest(c->route,walker,c->tiles,*c->count);
        if(i>0) return c->building_targets[i-1];
    }
    return 0;
}
