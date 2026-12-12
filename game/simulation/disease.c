#include "pharaoh/simulation/disease.h"
#include "pharaoh/building/building_type_ids.h"

#include <stddef.h>
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/building/building_state_ids.h"


_Static_assert(offsetof(PharaohBuildingTypeRecord, native_f0)==0xf0 &&
    offsetof(PharaohBuildingTypeRecord, house_plague_risk)==0xfc,
    "native disease fields");

/* Complete C translation of Pharaoh.exe 0x0042FCA0. */
int32_t pharaoh_city_health_find_plague_house(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t highest_id)
{
    int32_t id;
    int32_t selected = 0;
    int32_t greatest_risk = 0;
    for (id = 1; id <= highest_id; ++id) {
        const PharaohBuildingTypeRecord *building = &buildings[id];
        if (building->state != BuildingStateUnused && building->house_population != 0 &&
            building->house_size != 0u &&
            greatest_risk < building->house_plague_risk) {
            selected = id;
            greatest_risk = building->house_plague_risk;
        }
    }
    return selected;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004E85D0. */
void pharaoh_city_health_change(int32_t *health, int32_t amount)
{
    *health = (int32_t)((uint32_t)*health + (uint32_t)amount);
    if (*health > 100) *health = 100;
    if (*health < 0) *health = 0;
}

/* Complete typed translations of the disease branch at 0x0042FF20 through
   0x004302B0. Native map rows have a fixed 228-tile stride. */
void pharaoh_city_health_plague_spread(PharaohDiseaseUpdateContext *c,
    int32_t x, int32_t y)
{
    int32_t left=x-2,right=x+2,top=y-2,bottom=y+2,row,column,tile,gap,id;
    PharaohBuildingTypeRecord *b;
    if(left<0)left=0;if(top<0)top=0;
    if(right>=*c->map_width)right=*c->map_width-1;
    if(bottom>=*c->map_height)bottom=*c->map_height-1;
    *c->scan_y=top;tile=*c->map_origin+top*228+left;gap=227+left-right;*c->scan_tile=tile;
    if(top>bottom)return;
    do{
        *c->scan_x=left;
        if(left<=right)do{
            id=c->building_grid[tile];b=&c->buildings[id];
            if(id!=0&&b->state!=BuildingStateUnused&&b->building_type>=BuildingHouseCrudeHut&&b->building_type<=BuildingHousePalatialEstate&&
                b->house_population!=0&&((const uint8_t *)(const void *)b)[0x87]==0u){
                c->infect_house(c->user_data,id);tile=*c->scan_tile;
            }
            column=*c->scan_x+1;++tile;*c->scan_x=column;*c->scan_tile=tile;
        }while(column<=right);
        row=*c->scan_y+1;tile+=gap;*c->scan_y=row;*c->scan_tile=tile;
    }while(row<=bottom);
}

void HouseSpreadMalaria(PharaohDiseaseUpdateContext *c,int32_t building_id)
{
    c->infect_house(c->user_data,building_id);
    *c->malaria_house=building_id;*c->malaria_pending=1;
}

/* The native returns AL (0 or 1); its only caller, 0x004E826D, ignores it. */
void pharaoh_city_health_spread_plague(PharaohDiseaseUpdateContext *c,
    int32_t building_id)
{
    PharaohBuildingTypeRecord *source=&c->buildings[building_id],*b;
    int32_t radius,left,right,top,bottom,row,column,tile,gap,id,dx,dy;
    uint32_t month;
    c->infect_house(c->user_data,building_id);*c->disease_pending=1;*c->disease_house=building_id;
    radius=(100-*(const int32_t *)((const uint8_t *)c->city_health+*c->current_player*sizeof(PharaohScenarioPlayerRuntime)))/20;
    month=*c->current_month;
    if(month==9u||month==10u||month==11u)++radius;
    if(radius<1)return;if(radius>4)radius=4;
    left=source->x-radius;right=source->x+radius;top=source->y-radius;bottom=source->y+radius;
    if(left<0)left=0;if(top<0)top=0;
    if(right>=*c->map_width)right=*c->map_width-1;
    if(bottom>=*c->map_height)bottom=*c->map_height-1;
    tile=*c->map_origin+top*228+left;gap=227+left-right;
    for(row=top;row<=bottom;++row){
        for(column=left;column<=right;++column,++tile){
            id=c->building_grid[tile];b=&c->buildings[id];
            if(id!=0&&b->state!=BuildingStateUnused&&b->house_size!=0u&&b->house_population!=0){
                dx=column-source->x;if(dx<0)dx=-dx;dy=row-source->y;if(dy<0)dy=-dy;
                b->native_f0=dx>dy?dx:dy;
            }
        }
        tile+=gap;
    }
}

void pharaoh_city_health_decrease_plague_distance(PharaohDiseaseUpdateContext *c)
{
    int32_t id=1;PharaohBuildingTypeRecord *b;uint32_t value;
    if(*c->highest_building_id<1)return;
    do{
        b=&c->buildings[id];
        /* 0x00430265: state, house size and population gate the countdown at +0xEC. */
        if(b->state!=BuildingStateUnused&&b->house_size!=0u&&b->house_population!=0){
            value=(uint32_t)b->house_plague_distance;
            if(value!=0u){b->house_plague_distance=(int32_t)--value;if(value==0u)c->infect_house(c->user_data,id);}
        }
        ++id;
    }while(id<=*c->highest_building_id);
}

void pharaoh_city_health_post_disease_messages(PharaohDiseaseUpdateContext *c)
{
    int32_t *flags[3]={c->plague_pending,c->malaria_pending,c->disease_pending};
    int32_t *sources[3]={c->plague_house,c->malaria_house,c->disease_house};
    static const int32_t messages[3]={0x147,0x146,0x148};
    int32_t i,id;PharaohBuildingTypeRecord *b;
    for(i=0;i<3;++i)if(*flags[i]!=0){
        id=*sources[i];b=&c->buildings[id];*c->message_popup=1;
        c->publish_message(c->user_data,messages[i],b->building_type,b->grid_offset,0,0);
        *flags[i]=0;
    }
}
