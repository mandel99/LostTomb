#include "map/TerrainUpdatesLive.h"
#include "map/TerrainFlags.h"
#include "map/TerrainQueries.h"
#include "core/MemoryFill.h"
#include "building/BuildingStateIds.h"
#include <stddef.h>
#include "building/BuildingTypeIds.h"
#include "walker/WalkerMotionIds.h"
_Static_assert(sizeof(BuildingRecord)==264 && offsetof(BuildingRecord,gridOffset)==12,"building layout");
static int16_t DamageRiskOf(const BuildingRecord *b){return b->damageRisk;}
static void SetDamageRisk(BuildingRecord *b,int16_t v){b->damageRisk=v;}
int32_t MapReduceWallAndBuildingValues(WallServiceLive *c,int32_t x,int32_t y){
    int32_t x0=x-2,y0=y-2,x1=x+2,y1=y+2,n=0,maximum=1000;
    *c->maximum=1000;
    if(x0<0)x0=0;
    if(y0<0)y0=0;
    if(x1>=*c->width)x1=*c->width-1;
    if(y1>=*c->height)y1=*c->height-1;
    *c->y=y0;*c->tile=*c->origin+228*y0+x0;
    if(y0>y1)return 0;
    int32_t reduction=c->models[ArchitectPost].serviceReduction;
    const int32_t advance=x0-x1+227;
    do{
        *c->x=x0;
        while(*c->x<=x1){
            int32_t t=*c->tile,id=c->buildingIds[t];
            if(id>0){
                id=BuildingFollowLink(c->buildings,id);
                BuildingRecord *b=&c->buildings[id];
                maximum=*c->maximum;int16_t v=DamageRiskOf(b);
                if(v>maximum){maximum=v;*c->maximum=v;}
                reduction=c->models[ArchitectPost].serviceReduction;
                v=(int16_t)((uint16_t)v-(uint16_t)reduction);SetDamageRisk(b,v);if(v<0)SetDamageRisk(b,0);
                if(b->houseSize&&b->housePopulation>0)n++;
            }else if(c->terrain[t]&TerrainFlagWall){
                int16_t v=c->wallValues[t];if(v>maximum){maximum=v;*c->maximum=v;}
                v=(int16_t)((uint16_t)v-(uint16_t)reduction);c->wallValues[t]=v;if(v<0)c->wallValues[t]=0;
            }
            *c->x+=1;*c->tile+=1;
        }
        *c->tile+=advance;*c->y+=1;
    }while(*c->y<=y1);
    return n;
}
static void Cancel(UndoTickLive *c){*c->active=0;*c->redraw=1;}
void MapUpdateUndoTimer(UndoTickLive *c){
    if(*c->active!=1||*c->enabled!=1)return;
    if(*c->ticks<=0||*c->earthquake){Cancel(c);MemoryFillBytes((uint32_t *)c->snapshot,0x21d68,0);MemoryFillBytes((uint32_t *)(void *)c->ids,0x41a,0);return;}
    --*c->ticks;
    int32_t kind=*c->kind;
    switch(kind){case ClearLand:case IrrigationDitch:case Road:case MudWall:case BrickWall:case Wall:case SmallBridge:case LargeBridge:case Plaza:case Gardens:return;default:break;}
    int32_t count=*c->count;
    if(count<=0){Cancel(c);return;}
    if(kind==HouseCrudeHut)for(int32_t i=0;i<count;i++)if(c->ids[i]&&c->buildings[c->ids[i]].housePopulation){Cancel(c);return;}
    for(int32_t i=0;i<count;i++){
        if(!c->ids[i])continue;
        const BuildingRecord *b=&c->buildings[c->ids[i]],*s=&c->snapshot[i];
        if(b->state==BuildingStateUndo||b->state==BuildingStateRubble||b->state==BuildingStateDeletedByGame||b->gridOffset!=s->gridOffset||b->buildingType!=s->buildingType){Cancel(c);return;}
    }
}
void MapFindShortWaterSpan(BridgeSpanLive *c,int32_t x,int32_t y){
    *c->end=0;*c->length=0;*c->step=0;*c->direction=WalkerDirectionTop;
    int32_t t=*c->origin+y*228+x;*c->start=t;
    if(!(c->terrain[t]&TerrainFlagWater)||(c->terrain[t]&TerrainMaskBuildingRoad)||MapCardinalNeighborCount(c->terrain,t,TerrainFlagWater)!=3||MapCardinalNeighborCount(c->terrain,t,TerrainFlagFloodplain)!=0)return;
    int32_t step,dir;
    if(!(c->terrain[t-228]&TerrainFlagWater)){dir=WalkerDirectionBottom;step=228;}
    else if(!(c->terrain[t+1]&TerrainFlagWater)){dir=WalkerDirectionLeft;step=-1;}
    else if(!(c->terrain[t+228]&TerrainFlagWater)){dir=WalkerDirectionTop;step=-228;}
    else if(!(c->terrain[t-1]&TerrainFlagWater)){dir=WalkerDirectionRight;step=1;}
    else return;
    *c->direction=dir;*c->step=step;*c->length=1;
    for(int i=0;i<4;i++){
        t+=*c->step;++*c->length;uint32_t next=c->terrain[t+*c->step];
        if(next&TerrainFlagTree)return;
        if((c->terrain[t]&TerrainMaskRoadDeepWater)==TerrainMaskRoadDeepWater)return;
        for(int j=0;j<8;j++){uint8_t v=c->marks[t+c->neighborOffsets[j]];if(v==1||v==3)return;}
        if(!(next&TerrainFlagWater)){
            *c->end=t;
            if(MapCardinalNeighborCount(c->terrain,t,TerrainFlagWater)!=3||MapCardinalNeighborCount(c->terrain,t,TerrainFlagFloodplain)!=0)*c->end=0;
            return;
        }
        if((next&(TerrainFlagBuilding|TerrainFlagRoad))||MapDiagonalNeighborCount(c->terrain,t,TerrainFlagWater)!=4)return;
    }
}
