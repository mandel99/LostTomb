#include "pharaoh/map/vegetation_growth_live.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/core/percentage_adjust.h"
#include <stddef.h>
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/building/building_state_ids.h"
_Static_assert(sizeof(PharaohBuildingTypeRecord)==0x108,"building stride");
_Static_assert(offsetof(PharaohBuildingTypeRecord,road_access_x)==0x26 && offsetof(PharaohBuildingTypeRecord,num_workers)==0x40,"building offsets");
_Static_assert(offsetof(PharaohRandomGeneratorValues,seed_1)==0x20,"random state offset");
static const PharaohScenarioPlayerRuntime *player(const PharaohVegetationGrowthLive*c){return (const PharaohScenarioPlayerRuntime *)(const void *)c->players+*c->current_player;}
static uint32_t shift(uint32_t v){return (v>>1)|(((v^(v>>4))&1u)<<30);}
static uint32_t roll(const PharaohVegetationGrowthLive*c){
    PharaohRandomGeneratorValues*v=c->rng.values;
    int32_t i=*c->rng.pool_index;c->rng.pool[i]=v->random_1_7_bit;
    *c->rng.pool_index=(int32_t)((uint32_t)i+1u);if(*c->rng.pool_index>=100)*c->rng.pool_index=0;
    uint32_t a=v->seed_1,b=v->seed_2;for(int n=0;n<31;n++){a=shift(a);b=shift(b);}
    v->seed_1=a;v->random_1_3_bit=a&7;v->seed_2=b;v->random_2_15_bit=b&0x7fff;
    v->random_2_3_bit=b&7;v->random_1_15_bit=a&0x7fff;v->random_2_7_bit=b&0x7f;v->random_1_7_bit=a&0x7f;
    return (a&0x7fff)%10;
}
static void search(const PharaohVegetationGrowthLive*c,int32_t front,int32_t back){
    for(int32_t id=1;id<=*c->highest_building;id++){
        const PharaohBuildingTypeRecord*b=c->buildings+id;
        if(b->state!=BuildingStateInUse||b->num_workers==0)continue;
        if(b->building_type==BuildingWoodCutter&&!*c->water_found){
            if(c->route(c->user,b->road_access_x,b->road_access_y,c->candidate_tiles,front))*c->water_found=1;
        }else if(b->building_type==BuildingReedGatherer&&!*c->land_found){
            /* Native passes the decremented index, not the first populated slot. */
            if(c->route(c->user,b->road_access_x,b->road_access_y,c->candidate_tiles+back,3999-back))*c->land_found=1;
        }
    }
}
void pharaoh_map_vegetation_grow_live(const PharaohVegetationGrowthLive*c){
    const PharaohScenarioPlayerRuntime*p=player(c);int32_t front=0,back=3999,percent=100;
    *c->water_found=0;*c->water_present=0;*c->land_found=0;*c->land_present=0;
    if(p->temple_complex_enabled!=0&&pharaoh_building_group_index(c->buildings,p->temple_complex_building_id)==0){
        if(pharaoh_temple_upgrade_present(c->buildings,player(c)->temple_complex_building_id,2))percent=125;
    }
    for(int32_t row=0;row<*c->row_count;row++){
        int32_t tile=c->row_tile[row],n=c->row_end[row]-c->row_begin[row];
        for(int32_t j=0;j<n;j++,tile++){
            uint32_t t=c->terrain[tile];int water=(t&1)!=0;
            if(water||(t&0x40000u)){
                if(c->growth[tile]==255){if(water){if(!*c->water_found)c->candidate_tiles[front++]=tile;}
                    else if(!*c->land_found)c->candidate_tiles[back--]=tile;
                }else{
                    uint32_t r=roll(c);int32_t value=(int32_t)(r+(uint32_t)(water?*c->water_base:*c->land_base)+(uint32_t)(water?*c->water_extra:*c->land_extra));
                    int32_t delta=pharaoh_adjust_by_percentage(value,percent);
                    c->growth[tile]=(uint8_t)(c->growth[tile]+(uint8_t)delta);
                    c->set_image(c->user,tile);
                }
                if(water)*c->water_present=1;else *c->land_present=1;
            }
            if(front==back){search(c,front,back);front=0;back=3999;}
        }
    }
    if(front!=0||back<3999)search(c,front,back);
}

void pharaoh_vegetation_search_static_init(const PharaohVegetationSearchGlobals *g)
{
    *g->land_base = 25;
    *g->water_base = 35;
    *g->land_extra = 0;
    *g->water_extra = 0;
    *g->water_found = 0;
    *g->land_found = 0;
    *g->water_present = 0;
    *g->land_present = 0;
}
