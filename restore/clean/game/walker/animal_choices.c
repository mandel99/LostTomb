#include "pharaoh/walker/animal_choices.h"
#include "pharaoh/map/reachability_variants.h"
int32_t pharaoh_animal_find_candidate(const PharaohAnimalCandidateContext *c,int32_t x,int32_t y,int32_t index,int32_t from_x,int32_t from_y,int8_t kind)
{
    const PharaohAnimalRoutingContext *r=c->routing;
    for(int32_t n=0;n<16;n++) {
        int32_t dx=(int32_t)((uint32_t)x+(uint32_t)c->offsets[index][0]);
        int32_t dy=(int32_t)((uint32_t)y+(uint32_t)c->offsets[index][1]);
        int32_t tile=(int32_t)((uint32_t)*r->grid_origin+(uint32_t)dx+228u*(uint32_t)dy);
        uint32_t ok;
        uint8_t climate=*c->climate, amphibious;
        if(kind) amphibious=pharaoh_animal_is_amphibious_climate((uint8_t)kind,climate,0,c->prey_table,c->predator_table);
        else {
            int16_t predator=*c->predator_kind;
            /* Existing owner has an 8-bit kind; the native index is signed 16-bit. */
            if(predator>=-128&&predator<=127) amphibious=pharaoh_animal_is_amphibious_climate(0,climate,(int8_t)predator,c->prey_table,c->predator_table);
            else amphibious=c->predator_table[(2*(int32_t)climate+predator)*48];
        }
        if(amphibious) {
            ok=pharaoh_map_reachable_land_open_terrain(r,from_x,from_y,dx,dy);
            if(!ok)ok=pharaoh_map_reachable_land_extended(r,from_x,from_y,dx,dy);
        } else ok=pharaoh_map_routing_animal_can_travel(r,from_x,from_y,dx,dy);
        if(ok&&c->occupied[tile]==0&&(uint8_t)pharaoh_editor_terrain_kind_result(r->terrain_kind,r->terrain[tile],kind))return index;
        ++index;if(index>=16)index=0;
    }
    return -1;
}
void pharaoh_animal_choose_action(const PharaohAnimalActionContext *c,int32_t walker_id)
{
    int32_t weights[4];
    switch(c->walkers[walker_id].action_state) {
    case 8:case 25:weights[0]=50;weights[1]=50;weights[2]=0;weights[3]=0;break;
    case 19:weights[0]=75;weights[1]=5;weights[2]=20;weights[3]=0;break;
    case 26:weights[0]=90;weights[1]=1;weights[2]=9;weights[3]=0;break;
    default:weights[0]=29;weights[1]=70;weights[2]=0;weights[3]=1;break;
    }
    const PharaohRandomGeneratorContext *r=c->random;
    PharaohRandomGeneratorValues *v=r->values;
    int32_t index=*r->pool_index;
    r->pool[index]=v->random_1_7_bit;
    *r->pool_index=++index;if(index>=100)*r->pool_index=0;
    uint32_t a=v->seed_1,b=v->seed_2;
    for(int i=0;i<31;i++) {
        a=(a>>1)|(((a^(a>>4))&1u)<<30);
        b=(b>>1)|(((b^(b>>4))&1u)<<30);
    }
    v->seed_1=a;v->random_1_3_bit=a&7u;
    v->seed_2=b;v->random_2_15_bit=b&0x7fffu;
    v->random_1_15_bit=a&0x7fffu;v->random_2_7_bit=b&127u;v->random_2_3_bit=b&7u;
    int32_t roll=(int32_t)(v->random_1_15_bit%100u);
    v->random_1_7_bit=a&127u;
    int32_t sum=0,i=0;
    for(;i<4;i++){sum+=weights[i];if(roll<sum)break;}
    c->set_action(walker_id,c->actions[i]);
}
