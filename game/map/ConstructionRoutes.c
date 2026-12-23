#include "map/ConstructionRoutes.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"
#include "core/MemoryFill.h"
#include "map/FerryRouting.h"
#include <stddef.h>
#include "map/OrientationIds.h"

_Static_assert(sizeof(void *)!=4 || offsetof(FloodTile,isFloodplain)==24,
    "native flood-object BYTE18");

static int32_t SignedBits(uint32_t bits)
{
    return bits<=INT32_MAX?(int32_t)bits:
        (int32_t)((int64_t)bits-INT64_C(0x100000000));
}
static uint32_t RoadUnder(const ConstructionRouteQueries *c,uint32_t tile)
{
    return (uint32_t)MapCanPlaceRoadUnderCanal(c->terrain,c->imageIds,
        *c->canalImage,*c->orientation,SignedBits(tile));
}

/* Complete actual MenuRouteQueries C; retain raw masks and odd scratch slots. */
uint32_t MapAdjacentRoadCount(const ConstructionRouteQueries *c,
    uint32_t tile)
{
    static const int32_t delta[4]={-228,1,228,-1};
    uint32_t flags[4];
    for(int32_t i=0;i<4;++i) flags[i]=c->terrain[tile+(uint32_t)delta[i]];
    for(int32_t i=0;i<4;++i) c->roadFlags[i*2]=flags[i]&(uint32_t)(TerrainFlagRoad|TerrainFlagSubmergedRoad);
    for(int32_t i=0;i<4;++i){
        if(flags[i]&8u){
            const int32_t id=c->buildingIds[tile+(uint32_t)delta[i]];
            const int16_t type=c->buildings[id].buildingType;
            if(type==Roadblock || type==FerryLanding) c->roadFlags[i*2]=1;
        }
    }
    return (c->roadFlags[0]!=0)+(c->roadFlags[2]!=0)+
        (c->roadFlags[4]!=0)+(c->roadFlags[6]!=0);
}

uint8_t MapRoadHasCrossing(const uint32_t *terrain,int32_t tile)
{
    return (uint8_t)MapDiagonalPairHasMask(terrain,tile,
        TerrainFlagRoad|TerrainFlagSubmergedRoad);
}

uint32_t MapCanPlaceRoadOnCanalObject(
    const ConstructionRouteQueries *c,uint32_t tile)
{
    if(c->terrain[tile]&TerrainFlagCanal) return RoadUnder(c,tile);
    const FloodTile *const object=c->floodTiles[tile];
    if(object==0 || object->isFloodplain!=0) return 1;
    const uint32_t image=(uint32_t)c->imageIds[tile]-(uint32_t)*c->floodplainImage;
    uint32_t side;
    if(image==52 || image==48) side=0;
    else if(image==54 || image==50) side=1;
    else return 0;
    if(*c->orientation==OrientationRight || *c->orientation==OrientationLeft) side^=1u;
    if(side){
        if(c->terrain[tile-228u]&TerrainFlagRoad) return 0;
        if(SignedBits(c->distances[tile-228u])>0) return 0;
        if(c->terrain[tile+228u]&TerrainFlagRoad) return 0;
        return SignedBits(c->distances[tile+228u])<=0;
    }
    if(c->terrain[tile+1u]&TerrainFlagRoad) return 0;
    if(SignedBits(c->distances[tile+1u])>0) return 0;
    if(c->terrain[tile-1u]&TerrainFlagRoad) return 0;
    return SignedBits(c->distances[tile-1u])<=0;
}

uint32_t MapCanPlaceCanalOnRoad(
    const ConstructionRouteQueries *c,uint32_t tile)
{
    const int32_t id=c->buildingIds[tile];
    if(id!=0 && c->buildings[id].buildingType==Roadblock) return 1;
    const uint32_t flags=c->terrain[tile];
    uint32_t image;
    volatile int32_t base;
    if(flags&TerrainFlagFloodplain){image=(uint32_t)c->imageIds[tile];base=*c->floodplainRoadImage;}
    else if(c->propertyFlags[tile]&128u){
        image=(uint32_t)c->imageIds[tile];base=*c->plazaRoadImage;
        if(SignedBits(image-(uint32_t)base)>=3) return 0;
        if(MapAdjacentRoadCount(c,tile)>2) return 0;
        return MapRoadHasCrossing(c->terrain,SignedBits(tile))==0;
    }else{
        const uint8_t buildable=MapTileIsBuildableForEditorAt(
            c->terrain,c->heightValues,SignedBits(tile));
        base=*c->pavedRoadImage; /* actual read precedes possible replacement */
        image=(uint32_t)c->imageIds[tile];
        if(buildable==0) base=*c->dirtRoadImage;
    }
    uint32_t side;
    switch(image-(uint32_t)base){
    case 0:case 2:case 8:case 10:side=1;break;
    case 1:case 3:case 9:case 11:side=0;break;
    default:return 0;
    }
    if(*c->orientation==OrientationRight || *c->orientation==OrientationLeft) side^=1u;
    if(side){
        if(c->terrain[tile-228u]&TerrainFlagCanal) return 0;
        return (c->terrain[tile+228u]&TerrainFlagCanal)==0;
    }
    if(c->terrain[tile+1u]&TerrainFlagCanal) return 0;
    return (c->terrain[tile-1u]&TerrainFlagCanal)==0;
}

static void Enqueue(const ConstructionRouteContext *c,uint32_t tile)
{
    uint32_t tail=*c->tail;
    c->queue[tail]=tile;
    ++tail;*c->tail=tail;
    if(SignedBits(tail)>51983) *c->tail=0;
}
static uint32_t AdvanceHead(const ConstructionRouteContext *c)
{
    uint32_t head=*c->head+1u;*c->head=head;
    if(SignedBits(head)>51983){head=0;*c->head=0;}
    return head;
}

/* Complete MenuRouteFlood reuse: N/E/S/W, actual sentinel/cost differences. */
uint32_t MapConstructionDistances(const ConstructionRouteContext *c,
    int32_t x,int32_t y,int32_t mode)
{
    const ConstructionRouteQueries *const q=c->queries;
    MemoryFillBytes(c->distances,0x32c40,0);
    uint32_t tile=(uint32_t)*c->mapOrigin+(uint32_t)y*228u+(uint32_t)x;
    *c->start=tile;
    uint32_t flags=q->terrain[tile];
    uint32_t rejected=(flags&TerrainMaskLandRouteBlocked)!=0;
    if(!rejected) rejected=c->routing[tile]==255;
    if(!rejected && (flags&TerrainFlagCanal)){
        rejected=RoadUnder(q,tile)==0;tile=*c->start;
    }
    if(rejected){
        if(mode==0) return 0;
        if(!(flags&TerrainFlagCanal)){
            if(!(flags&TerrainFlagBuilding)) return 0;
            const int32_t id=q->buildingIds[tile];
            const int16_t type=q->buildings[id].buildingType;
            if(type!=WaterLift && type!=Roadblock) return 0;
        }
    }
    if(c->routing[tile]==2) return 0;
    if((flags&TerrainFlagCanal) && mode==0){
        if(RoadUnder(q,tile)==0) return 0;
        tile=*c->start;
    }
    if(c->routing[tile]==251){
        if(mode!=0 || MapCanPlaceRoadOnCanalObject(q,tile)==0) return 0;
        tile=*c->start;
    }
    if((flags&TerrainFlagRoad) && mode!=0 && MapCanPlaceCanalOnRoad(q,tile)==0) return 0;
    *c->calls+=1u;
    MemoryFillBytes((uint32_t *)(void *)c->marks,0xcb10,0);
    c->distances[*c->start]=1;c->queue[0]=*c->start;*c->head=0;*c->tail=1;
    static const uint32_t delta[4]={UINT32_C(0xffffff1c),1,228,UINT32_MAX};
    uint32_t head=0;
    do {
        const uint32_t origin=c->queue[head],distance=c->distances[origin]+1u;
        for(int32_t d=0;d<4;++d){
            const uint32_t next=origin+delta[d];
            if(c->distances[next]!=0) continue;
            flags=q->terrain[next];
            uint32_t blocked=0;
            if((flags&TerrainFlagCanal) && RoadUnder(q,next)){
                if(mode==0 && RoadUnder(q,next)==0){
                    c->distances[next]=UINT32_MAX;blocked=1;
                }
            }else{
                const uint8_t cost=c->routing[next];
                if(cost==251){
                    if(mode!=0) blocked=1;
                    else if(MapCanPlaceRoadOnCanalObject(q,next)==0){
                        c->distances[next]=UINT32_MAX;blocked=1;
                    }
                }else if(cost==2 || cost==255) blocked=1;
                else {
                    flags=q->terrain[next];
                    if(flags&TerrainMaskLandRouteBlocked) blocked=1;
                    else if((flags&TerrainFlagBuilding) && (cost!=(d==0?250:252) || mode!=1)) blocked=1;
                }
            }
            if((q->terrain[next]&TerrainFlagRoad) && mode!=0 && MapCanPlaceCanalOnRoad(q,next)==0){
                c->distances[next]=UINT32_MAX;continue;
            }
            if(blocked) continue;
            c->distances[next]=distance;
            if(c->routing[next]==254) c->distances[next]=distance+4u;
            Enqueue(c,next);
        }
        head=AdvanceHead(c);
    } while(head!=*c->tail);
    return 1;
}

uint32_t MapConstructionWallDistances(const ConstructionRouteContext *c,
    int32_t x,int32_t y)
{
    MemoryFillBytes(c->distances,0x32c40,0);
    *c->start=(uint32_t)*c->mapOrigin+(uint32_t)y*228u+(uint32_t)x;
    c->distances[*c->start]=1;c->queue[0]=*c->start;*c->head=0;*c->tail=1;
    static const uint32_t delta[4]={UINT32_C(0xffffff1c),1,228,UINT32_MAX};
    uint32_t head=0;
    do {
        const uint32_t tile=c->queue[head],distance=c->distances[tile]+1u;
        for(int32_t d=0;d<4;++d){
            const uint32_t next=tile+delta[d];
            if(c->distances[next]==0 && c->routing[next]==4){
                c->distances[next]=distance;Enqueue(c,next);
            }
        }
        head=AdvanceHead(c);
    } while(head!=*c->tail);
    return 1;
}

void ConstructionRoutesBindShared(ConstructionRouteContext *c,
    ConstructionRouteQueries *q,const struct FerryMapContext *map)
{
    q->terrain=map->terrain;
    q->orientation=(const int32_t *)(const void *)map->orientation;
    q->distances=map->distances;q->roadFlags=map->adjacentFlags;
    c->queries=q;c->mapOrigin=(const int32_t *)(const void *)map->origin;
    c->routing=map->waterCost;c->distances=map->distances;c->queue=map->queue;
    c->start=map->activeTile;c->head=map->queueHead;c->tail=map->queueTail;
}

void ConstructionRoutesBindGroups(ConstructionRouteQueries *q,
    const int32_t *groups)
{
    /* (native first-image address - F55BB4) / native group stride8. */
    q->canalImage=groups+506;q->floodplainImage=groups+528;
    q->floodplainRoadImage=groups+548;q->plazaRoadImage=groups+437;
    q->pavedRoadImage=groups+530;q->dirtRoadImage=groups+540;
}
