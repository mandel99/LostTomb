#include "pharaoh/map/terrain_updates_live.h"
#include "pharaoh/map/terrain_flags.h"
#include "pharaoh/map/terrain_queries.h"
#include "pharaoh/core/memory_fill.h"
#include "pharaoh/building/building_state_ids.h"
#include <stddef.h>
_Static_assert(sizeof(PharaohBuildingTypeRecord)==264 && offsetof(PharaohBuildingTypeRecord,grid_offset)==12,"building layout");
static int16_t read46(const PharaohBuildingTypeRecord *b){return b->damage_risk;}
static void write46(PharaohBuildingTypeRecord *b,int16_t v){b->damage_risk=v;}
int32_t pharaoh_map_reduce_wall_and_building_values(PharaohWallServiceLive *c,int32_t x,int32_t y){
    int32_t x0=x-2,y0=y-2,x1=x+2,y1=y+2,n=0,maximum=1000;
    *c->maximum=1000;
    if(x0<0)x0=0;
    if(y0<0)y0=0;
    if(x1>=*c->width)x1=*c->width-1;
    if(y1>=*c->height)y1=*c->height-1;
    *c->y=y0;*c->tile=*c->origin+228*y0+x0;
    if(y0>y1)return 0;
    int32_t reduction=c->models[0x51].service_reduction;
    const int32_t advance=x0-x1+227;
    do{
        *c->x=x0;
        while(*c->x<=x1){
            int32_t t=*c->tile,id=c->building_ids[t];
            if(id>0){
                id=pharaoh_building_follow_link(c->buildings,id);
                PharaohBuildingTypeRecord *b=&c->buildings[id];
                maximum=*c->maximum;int16_t v=read46(b);
                if(v>maximum){maximum=v;*c->maximum=v;}
                reduction=c->models[0x51].service_reduction;
                v=(int16_t)((uint16_t)v-(uint16_t)reduction);write46(b,v);if(v<0)write46(b,0);
                if(b->house_size&&b->house_population>0)n++;
            }else if(c->terrain[t]&TerrainFlagWall){
                int16_t v=c->wall_values[t];if(v>maximum){maximum=v;*c->maximum=v;}
                v=(int16_t)((uint16_t)v-(uint16_t)reduction);c->wall_values[t]=v;if(v<0)c->wall_values[t]=0;
            }
            *c->x+=1;*c->tile+=1;
        }
        *c->tile+=advance;*c->y+=1;
    }while(*c->y<=y1);
    return n;
}
static void cancel(PharaohUndoTickLive *c){*c->active=0;*c->redraw=1;}
void pharaoh_map_update_undo_timer(PharaohUndoTickLive *c){
    if(*c->active!=1||*c->enabled!=1)return;
    if(*c->ticks<=0||*c->earthquake){cancel(c);pharaoh_memory_fill_bytes((uint32_t *)c->snapshot,0x21d68,0);pharaoh_memory_fill_bytes((uint32_t *)(void *)c->ids,0x41a,0);return;}
    --*c->ticks;
    int32_t kind=*c->kind;
    switch(kind){case 9:case 8:case 5:case 6:case 0xa8:case 0xa9:case 0x52:case 0x53:case 0x26:case 0x27:return;default:break;}
    int32_t count=*c->count;
    if(count<=0){cancel(c);return;}
    if(kind==10)for(int32_t i=0;i<count;i++)if(c->ids[i]&&c->buildings[c->ids[i]].house_population){cancel(c);return;}
    for(int32_t i=0;i<count;i++){
        if(!c->ids[i])continue;
        const PharaohBuildingTypeRecord *b=&c->buildings[c->ids[i]],*s=&c->snapshot[i];
        if(b->state==BuildingStateUndo||b->state==BuildingStateRubble||b->state==BuildingStateDeletedByGame||b->grid_offset!=s->grid_offset||b->building_type!=s->building_type){cancel(c);return;}
    }
}
void pharaoh_map_find_short_water_span(PharaohBridgeSpanLive *c,int32_t x,int32_t y){
    *c->end=0;*c->length=0;*c->step=0;*c->direction=0;
    int32_t t=*c->origin+y*228+x;*c->start=t;
    if(!(c->terrain[t]&TerrainFlagWater)||(c->terrain[t]&TerrainMaskBuildingRoad)||pharaoh_map_cardinal_neighbor_count(c->terrain,t,4)!=3||pharaoh_map_cardinal_neighbor_count(c->terrain,t,0x10000)!=0)return;
    int32_t step,dir;
    if(!(c->terrain[t-228]&TerrainFlagWater)){dir=4;step=228;}
    else if(!(c->terrain[t+1]&TerrainFlagWater)){dir=6;step=-1;}
    else if(!(c->terrain[t+228]&TerrainFlagWater)){dir=0;step=-228;}
    else if(!(c->terrain[t-1]&TerrainFlagWater)){dir=2;step=1;}
    else return;
    *c->direction=dir;*c->step=step;*c->length=1;
    for(int i=0;i<4;i++){
        t+=*c->step;++*c->length;uint32_t next=c->terrain[t+*c->step];
        if(next&1u)return;
        if((c->terrain[t]&TerrainMaskRoadDeepWater)==TerrainMaskRoadDeepWater)return;
        for(int j=0;j<8;j++){uint8_t v=c->marks[t+c->neighbor_offsets[j]];if(v==1||v==3)return;}
        if(!(next&4u)){
            *c->end=t;
            if(pharaoh_map_cardinal_neighbor_count(c->terrain,t,4)!=3||pharaoh_map_cardinal_neighbor_count(c->terrain,t,0x10000)!=0)*c->end=0;
            return;
        }
        if((next&0x48u)||pharaoh_map_diagonal_neighbor_count(c->terrain,t,4)!=4)return;
    }
}
