#include "map/RouteWalk.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"
#include "walker/WalkerMotionIds.h"

static int32_t SignedBits(uint32_t bits)
{
    return bits<=INT32_MAX?(int32_t)bits:
        (int32_t)((int64_t)bits-INT64_C(0x100000000));
}
static uint32_t RoadUnder(const ConstructionRouteQueries *q,uint32_t tile)
{
    return (uint32_t)MapCanPlaceRoadUnderCanal(q->terrain,q->imageIds,
        *q->groupF56b84,*q->orientation,SignedBits(tile));
}

uint32_t MapPlaceRoutedBuilding(const RouteWalkContext *c,
    int32_t targetX,int32_t targetY,int32_t x,int32_t y,int32_t mode)
{
    const ConstructionRouteQueries *const q=c->queries;
    *c->tiles->placedCount=0;
    uint32_t tile=(uint32_t)*c->mapOrigin+(uint32_t)y*228u+(uint32_t)x,count=1;
    *c->currentTile=tile;
    for(;;){
        const int32_t distance=SignedBits(c->distances[tile]);
        if(distance<=0 && q->buildings[q->buildingIds[tile]].buildingType!=Roadblock)
            return 0;
        switch(mode){
        case 0:
            if((q->terrain[tile]&TerrainFlagCanal)!=0 && RoadUnder(q,tile)==0) return 0;
            MapSetRoadTile(c->tiles,x,y,1);break;
        case 2: ++*c->tiles->placedCount;break;
        case 3:
            if((q->terrain[tile]&TerrainFlagRoad)!=0 &&
                MapCanPlaceCanalOnRoad(q,tile)==0) return 0;
            MapSetCanalTile(c->tiles,x,y,1,1);break;
        default:break;
        }
        const uint8_t direction=(uint8_t)MapGeneralDirection(x,y,targetX,targetY);
        if(direction==WalkerDirectionArrived) return 1;
        int32_t i,step=0;
        for(i=0;i<4;++i){
            step=c->preferredDirections[direction][i];
            tile=*c->currentTile+(uint32_t)c->tileDeltas[step];
            const int32_t next=SignedBits(c->distances[tile]);
            if(next>0 && next<distance &&
                ((q->terrain[tile]&TerrainFlagCanal)==0 || RoadUnder(q,tile)!=0)) break;
        }
        if(i==4) return 0;
        x=SignedBits((uint32_t)x+(uint32_t)c->coordinateDeltas[step].x);
        y=SignedBits((uint32_t)y+(uint32_t)c->coordinateDeltas[step].y);
        *c->currentTile=tile;
        if(++count>=400u) return 0;
    }
}
