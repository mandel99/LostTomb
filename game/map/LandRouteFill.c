#include "map/LandRouteFill.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"
#include "core/MemoryFill.h"

static int32_t SignedBits(uint32_t bits)
{
    return bits<=INT32_MAX?(int32_t)bits:
        (int32_t)((int64_t)bits-INT64_C(0x100000000));
}
static uint32_t RoadUnder(const ConstructionRouteQueries *q,uint32_t tile)
{
    return (uint32_t)MapCanPlaceRoadUnderCanal(q->terrain,q->imageIds,
        *q->canalImage,*q->orientation,SignedBits(tile));
}

uint32_t MapConstructionCheckedDistances(
    const LandRouteFillContext *c,int32_t x,int32_t y,int32_t mode)
{
    const ConstructionRouteContext *const r=c->route;
    const ConstructionRouteQueries *const q=r->queries;
    MemoryFillBytes(r->distances,0x32c40,0);
    uint32_t tile=(uint32_t)*r->mapOrigin+(uint32_t)y*228u+(uint32_t)x;
    const uint8_t cost=r->routing[tile];
    *r->start=tile;
    const uint32_t flags=q->terrain[tile];
    if(cost==255 || (flags&TerrainMaskLandRouteBlocked)!=0){
        if(mode==0) return 0;
        if((flags&TerrainFlagCanal)==0){
            if((flags&TerrainFlagBuilding)==0) return 0;
            const int16_t type=q->buildings[q->buildingIds[tile]].buildingType;
            if(type!=WaterLift && type!=Roadblock) return 0;
        }
    }
    if(cost==2) return 0;
    if(flags&TerrainFlagCanal){
        if(RoadUnder(q,tile)!=0 && mode==0 &&
            RoadUnder(q,*r->start)==0) return 0;
        tile=*r->start;
    }
    if(r->routing[tile]==251){
        if(mode!=0 || MapCanPlaceRoadOnCanalObject(q,tile)==0) return 0;
        tile=*r->start;
    }
    if((flags&TerrainFlagRoad)!=0 && mode!=0 &&
        MapCanPlaceCanalOnRoad(q,tile)==0) return 0;
    if(MapGridSizeReachesOutside(c->geometry,
        SignedBits((uint32_t)*c->worldX+(uint32_t)x),
        SignedBits((uint32_t)*c->worldY+(uint32_t)y),3)) return 0;

    ++*r->calls;
    MemoryFillBytes((uint32_t *)(void *)r->marks,0xcb10,0);
    r->distances[*r->start]=1;r->queue[0]=*r->start;
    *r->head=0;*r->tail=1;
    static const uint32_t delta[4]={UINT32_C(0xffffff1c),1,228,UINT32_MAX};
    uint32_t head=0;
    do {
        const uint32_t origin=r->queue[head],distance=r->distances[origin]+1u;
        for(int32_t d=0;d<4;++d){
            const uint32_t next=origin+delta[d];
            if(r->distances[next]!=0) continue;
            uint32_t blocked=0;
            if((q->terrain[next]&TerrainFlagCanal)!=0 && RoadUnder(q,next)!=0){
                if(mode==0 && RoadUnder(q,next)==0){
                    r->distances[next]=UINT32_MAX;blocked=1;
                }
            }else{
                const uint8_t nextCost=r->routing[next];
                if(nextCost==251){
                    if(mode!=0) blocked=1;
                    else if(MapCanPlaceRoadOnCanalObject(q,next)==0){
                        r->distances[next]=UINT32_MAX;blocked=1;
                    }
                }else if(nextCost==2 || nextCost==255) blocked=1;
                else {
                    const uint32_t nextFlags=q->terrain[next];
                    if(nextFlags&TerrainMaskLandRouteBlocked) blocked=1;
                    else if(nextFlags&TerrainFlagBuilding){
                        /* Native north alone requires mode1 for type138.
                         * East/south/west admit that type in every mode. */
                        uint32_t admitted=0;
                        if(d!=0 || mode==1)
                            admitted=q->buildings[q->buildingIds[next]].buildingType==Roadblock;
                        if(!admitted && (nextCost!=(d==0 || d==2?250:252) || mode!=1))
                            blocked=1;
                    }
                }
            }
            if((q->terrain[next]&TerrainFlagRoad)!=0 && mode!=0 &&
                MapCanPlaceCanalOnRoad(q,next)==0){
                r->distances[next]=UINT32_MAX;continue;
            }
            if(blocked) continue;
            const int32_t index=SignedBits(next);
            if(MapGridSizeReachesOutside(c->geometry,index%228,index/228,3))
                continue;
            r->distances[next]=distance;
            if(r->routing[next]==254) r->distances[next]=distance+4u;
            uint32_t tail=*r->tail;
            r->queue[tail]=next;*r->tail=++tail;
            if(SignedBits(tail)>51983) *r->tail=0;
        }
        head=*r->head+1u;*r->head=head;
        if(SignedBits(head)>51983){head=0;*r->head=0;}
    }while(head!=*r->tail);
    return 1;
}
