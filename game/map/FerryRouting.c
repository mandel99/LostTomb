#include "map/FerryRouting.h"
#include "map/TerrainFlags.h"
#include "scenario/SceneRouting.h"
#include "map/TileAdjacency.h"
#include "map/TerrainQueries.h"
#include "core/MemoryFill.h"
#include "map/OrientationIds.h"
#include "walker/WalkerMotionIds.h"

static int32_t SignedBits(uint32_t value)
{
    return value<=INT32_MAX?(int32_t)value:
        (int32_t)((int64_t)value-INT64_C(0x100000000));
}

uint32_t MapShorePattern(const FerryMapContext *c,int32_t x,int32_t y)
{
    const uint32_t orientation=*c->orientation;
    if(orientation==OrientationLeft) y=SignedBits((uint32_t)y-1);
    else if(orientation==OrientationBottom){x=SignedBits((uint32_t)x-1);y=SignedBits((uint32_t)y-1);}
    else if(orientation==OrientationRight) x=SignedBits((uint32_t)x-1);
    const uint32_t tile=*c->origin+(uint32_t)y*228+(uint32_t)x;
    for(uint32_t pattern=0;pattern<4;++pattern){
        uint32_t matches=0;
        for(uint32_t side=0;side<4;++side){
            const uint32_t wanted=c->shorePatterns[pattern][side];
            const uint32_t at=tile+(uint32_t)c->cornerOffsets[side];
            if((wanted!=0)==((c->terrain[at]&TerrainFlagWater)!=0)) ++matches;
        }
        if(matches==4) return pattern;
    }
    return 999;
}

uint32_t MapWaterTileNextTo(FerryMapContext *c,int32_t x,int32_t y,uint32_t size)
{
    const uint32_t tile=*c->origin+(uint32_t)y*228+(uint32_t)x;
    for(uint32_t i=0;i<24;++i){
        const int32_t delta=c->ringOffsets[size*24+i];
        if(delta==0) return 0;
        const uint32_t at=tile+(uint32_t)delta;
        const uint32_t flags=c->terrain[at];
        if((flags&TerrainFlagWater)!=0 && (flags&TerrainFlagBuilding)==0){
            *c->currentTile=at;
            MapAdjacentTerrainAny(c->adjacentFlags,c->terrain,
                SignedBits(at),TerrainFlagWater);
            if(MapAdjacentFlagsCount(c->adjacentFlags)>=8){
                *c->resultX=SignedBits((uint32_t)c->ringXy[size*24+i][0]+(uint32_t)x);
                *c->resultY=SignedBits((uint32_t)c->ringXy[size*24+i][1]+(uint32_t)y);
                return 1;
            }
        }
    }
    return 0;
}

uint32_t MapFerryWaterDistances(FerryMapContext *c,int32_t x,int32_t y,int32_t endX,int32_t endY)
{
    static const int32_t directions[4]={-228,1,228,-1};
    static const int32_t nearby[8]={-228,-227,1,229,228,227,-1,-229};
    MemoryFillBytes(c->distances,0x32c40,0);
    const uint32_t start=*c->origin+(uint32_t)y*228+(uint32_t)x;
    *c->activeTile=start;
    const uint32_t end=*c->origin+(uint32_t)endY*228+(uint32_t)endX;
    if(c->waterCost[start]==255) return 0;
    c->distances[start]=1;c->queue[0]=*c->activeTile;
    *c->queueHead=0;*c->queueTail=1;
    uint32_t head=0,tail=1,processed=0;
    for(;;){
        if(++processed>50000) return 1;
        const uint32_t tile=c->queue[head],next=c->distances[tile]+1;
        for(uint32_t i=0;i<4;++i){
            const uint32_t destination=tile+(uint32_t)directions[i];
            if(c->distances[destination]!=0) continue;
            if(destination!=*c->activeTile && destination!=end){
                if(c->waterCost[destination]==255) continue;
                const uint32_t flags=c->terrain[destination];
                if((flags&TerrainFlagFloodplain)!=0 || (flags&TerrainFlagRoad)!=0) continue;
                uint32_t j;
                for(j=0;j<8;++j){
                    const uint32_t around=destination+(uint32_t)nearby[j];
                    const uint32_t adjacent=c->terrain[around];
                    if((adjacent&TerrainFlagRoad)!=0) break;
                    if(around==*c->activeTile || around==end) goto accept;
                    if(c->waterCost[around]==255 || (adjacent&TerrainFlagFloodplain)!=0) break;
                }
                if(j<8) continue;
            }
accept:
            c->distances[destination]=next;
            tail=*c->queueTail;c->queue[tail]=destination;
            ++tail;*c->queueTail=tail;
            if(SignedBits(tail)>51983){tail=0;*c->queueTail=0;}
        }
        head=*c->queueHead+1;*c->queueHead=head;
        if(SignedBits(head)>51983) *c->queueHead=0;
        head=*c->queueHead;
        if(head==tail) return 1;
    }
}

int32_t MapWaterPath4dir(FerryMapContext *c,int32_t route,int32_t targetX,int32_t targetY,int32_t x,int32_t y,int32_t variation,uint32_t *output)
{
    const uint32_t preference=*c->randomSecond7&3;
    uint32_t tile=*c->origin+(uint32_t)y*228+(uint32_t)x;
    *c->activeTile=tile;
    uint32_t level=c->distances[tile],count=0,opposite=UINT32_MAX;
    if(SignedBits(level)<=0) return 0;
    while(SignedBits(level)>1){
        uint32_t current=c->distances[tile];
        const uint32_t choice=variation==1?(c->tileRandom[tile]&3):preference;
        (void)MapGeneralDirection(x,y,targetX,targetY);
        int32_t best=-1;
        for(uint32_t direction=WalkerDirectionTop;direction<8;direction+=2){
            if(direction==opposite) continue;
            const uint32_t neighbor=c->distances[tile+(uint32_t)c->directionOffsets[direction]];
            if(neighbor!=0 && (SignedBits(neighbor)<SignedBits(current) ||
                (neighbor==current && preference==choice))){best=(int32_t)direction;current=neighbor;}
        }
        if(best==-1) return 0;
        if(best==0){y=SignedBits((uint32_t)y-1);tile-=228;}
        else if(best==2){x=SignedBits((uint32_t)x+1);++tile;}
        else if(best==4){y=SignedBits((uint32_t)y+1);tile+=228;}
        else{x=SignedBits((uint32_t)x-1);--tile;}
        opposite=(uint32_t)best+4;if(opposite>=8) opposite-=8;
        c->temporaryPath[count]=(uint8_t)opposite;
        if(++count>=500) return 0;
        level=current;
    }
    if(route<1000){
        for(uint32_t i=0;i<count;++i)c->routeSlots[(uint32_t)route*500+i]=c->temporaryPath[count-i-1];
    }else if(output!=NULL){
        for(uint32_t i=0;i<count;++i)output[i]=c->temporaryPath[count-i-1];
    }
    return (int32_t)count;
}

void FerryUpdateTiles(FerryContext *f,int32_t building,uint8_t enabled,int32_t marker)
{
    const BuildingRecord *const b=&f->buildings[building];
    const int32_t linked=b->linkedFerryBuildingId;
    if(linked<=0) return;
    FerryMapContext *const c=f->map;
    const int32_t x=b->x,y=b->y;
    (void)MapShorePattern(c,x,y);
    uint32_t route[1000];
    for(uint32_t i=0;i<250;++i)route[i]=UINT32_MAX;
    const int32_t linkX=f->buildings[linked].x,linkY=f->buildings[linked].y;
    const uint32_t size=b->size;
    const int32_t oldX=*c->resultX,oldY=*c->resultY;
    (void)MapWaterTileNextTo(c,x,y,size);
    const int32_t startX=*c->resultX,startY=*c->resultY;
    (void)MapWaterTileNextTo(c,linkX,linkY,size);
    const int32_t endY=*c->resultY,endX=*c->resultX;
    (void)MapFerryWaterDistances(c,startX,startY,endX,endY);
    const int32_t count=MapWaterPath4dir(c,1001,startX,startY,endX,endY,0,route);
    *c->resultX=oldX;*c->resultY=oldY;
    if(count==0) return;
    uint32_t row=*c->origin+(uint32_t)startY*228,column=(uint32_t)startX;
    const uint8_t cost=enabled!=0?(marker==1?1:3):255;
    uint32_t tile=row+column,flags=c->terrain[tile];
    if(enabled!=0){c->terrain[tile]=flags|TerrainFlagRoad;c->landRouting[tile]=cost;}
    else{c->landRouting[tile]=255;c->terrain[tile]=flags&~TerrainFlagRoad;}
    for(int32_t i=0;i<count;++i){
        if(route[i]==0) row-=228;
        else if(route[i]==2) ++column;
        else if(route[i]==4) row+=228;
        else --column;
        tile=row+column;flags=c->terrain[tile];
        c->terrain[tile]=enabled!=0?flags|TerrainFlagRoad:flags&~TerrainFlagRoad;
        c->landRouting[tile]=cost;
    }
}

static void UpdateSceneFerry(void *user,int32_t building,uint8_t enabled,int32_t marker)
{
    FerryUpdateTiles(user,building,enabled,marker);
}
static void ReleaseSceneFerry(void *user,int32_t building)
{
    FerryQueuesRelease(user,building);
}
void FerryBindSceneRouting(SceneRouting *scene,FerryContext *ferry)
{
    scene->ferryUserData=ferry;
    scene->updateFerryTiles=UpdateSceneFerry;
    scene->detachFerry=ReleaseSceneFerry;
}
