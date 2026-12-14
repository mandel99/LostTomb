#include "map/NativeLeafQueries.h"
#include "walker/WalkerMotionIds.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"
#include "map/OrientationIds.h"

_Static_assert(sizeof(NativeDockPlayer)==0x49d8,"native player stride");
_Static_assert(sizeof(WalkerQueryRecord)==388,"walker stride");
_Static_assert(offsetof(WalkerQueryRecord,reserved07a)==0x7a,"dock cursor BYTE");
_Static_assert(offsetof(BuildingTypeRecord,industryOrientation)==0xaa,"dock orientation BYTE");
_Static_assert(offsetof(BuildingTypeRecord,runtimeValueB4)==0xb4,"dock ship WORD");

static uint32_t Difference(int32_t a,int32_t b)
{return a>b?(uint32_t)a-(uint32_t)b:(a<b?(uint32_t)b-(uint32_t)a:0u);}

int32_t MapDistanceWithPenalty(const WaterTargetContext *c,
    int32_t x1,int32_t y1,int32_t x2,int32_t y2,int32_t region1,int32_t region2)
{
    uint32_t penalty=Difference(region1,region2);
    if(region1==-1)penalty=0;
    const uint32_t dx=Difference(x1,x2);*c->differenceX=dx;
    const uint32_t dy=Difference(y1,y2);*c->differenceY=dy;
    return (int32_t)(((int32_t)dx<(int32_t)dy?dy:dx)+penalty);
}

int32_t MapFindPermittedNeighbor(const WaterTargetContext *c,int32_t x,int32_t y,int32_t row)
{
    const uint32_t base=*c->origin+(uint32_t)y*228u+(uint32_t)x;
    for(uint32_t i=0;i<24;++i){
        const uint32_t delta=(uint32_t)c->perimeterOffsets[row][i];
        if(delta==0)return 0;
        const uint32_t flags=c->terrain[base+delta]&TerrainMaskNotClear;
        if((flags&0x40u)!=0||flags==0){
            const uint32_t px=(uint32_t)c->coordinateOffsets[row][i][0]+(uint32_t)x;
            const uint32_t py=(uint32_t)c->coordinateOffsets[row][i][1]+(uint32_t)y;
            *c->resultX=px;*c->resultY=py;return 1;
        }
    }
    return 0;
}

int32_t DockClaimPosition(const WaterTargetContext *c,int32_t id)
{
    int32_t candidate=0;
    if(*c->dockCount<=0)return 0;
    uint32_t index=c->walkers[id].reserved07a;
    if(index>=10)return 0;
    const volatile int16_t *list=&c->players[*c->currentPlayer].dockIds[index];
    do{
        candidate=*list;
        if(candidate>0){
            const int16_t owner=c->buildings[candidate].runtimeValueB4;
            if(owner==0||owner==id)break;
        }
        ++index;++list;
    }while(index<10);
    /* Native accepts the last positive candidate after occupied exhaustion. */
    if(candidate<=0)return 0;
    volatile BuildingTypeRecord *b=&c->buildings[candidate];
    const uint8_t orientation=b->industryOrientation;
    uint32_t x=(uint32_t)(int32_t)b->x;
    x+=orientation==1?3u:(orientation==OrientationTop||orientation==2?1u:UINT32_MAX);
    *c->resultX=x;
    /* Native captures Y only after X publication. */
    uint32_t y=(uint32_t)(int32_t)b->y;
    y+=orientation==0?UINT32_MAX:(orientation==2?3u:1u);
    b->runtimeValueB4=(int16_t)id;*c->resultY=y;
    return candidate;
}

typedef struct WaterPoint { uint32_t x,y; } WaterPoint;

static WaterPoint PublishPoint(const WaterTargetContext *c,int32_t id,uint32_t negative,uint32_t positive)
{
    const volatile BuildingTypeRecord *b=&c->buildings[id];
    const uint8_t orientation=b->industryOrientation;
    WaterPoint p={(uint32_t)(int32_t)b->x,(uint32_t)(int32_t)b->y};
    p.x+=orientation==1?positive:(orientation==OrientationTop||orientation==2?1u:0u-negative);
    p.y+=orientation==0?0u-negative:(orientation==2?positive:1u);
    *c->resultX=p.x;*c->resultY=p.y;return p;
}

int32_t DockFindWaitingPosition(const WaterTargetContext *c,int32_t id)
{
    if(*c->dockCount<=0)return 0;
    uint32_t base=*c->origin,start=c->walkers[id].reserved07a,player=*c->currentPlayer;
    if(start<10){
        const volatile int16_t *list=&c->players[player].dockIds[start];
        for(uint32_t i=start;i<10;++i,++list){
            const int32_t candidate=*list;if(candidate<=0)continue;
            const WaterPoint p=PublishPoint(c,candidate,2,4);
            base=*c->origin;
            if(c->walkerHeads[base+p.y*228u+p.x]==0)return candidate;
            player=*c->currentPlayer;
        }
        /* Fallback borrows the last cached player/base, not a fresh global. */
        list=&c->players[player].dockIds[start];
        for(uint32_t i=start;i<10;++i,++list){
            const int32_t candidate=*list;if(candidate<=0)continue;
            const WaterPoint p=PublishPoint(c,candidate,3,5);
            if(c->walkerHeads[base+p.y*228u+p.x]==0)return candidate;
        }
    }
    return 0;
}

int32_t WaterFindAvailableBuilding(const WaterTargetContext *c,int32_t id)
{
    for(int32_t building=1;building<4000;++building){
        const volatile BuildingTypeRecord *b=&c->buildings[building];
        if(b->state!=BuildingStateInUse)continue;
        const int16_t type=b->buildingType;
        if(type!=FishingWharf&&type!=TransportWharf&&type!=WarshipWharf)continue;
        const int16_t owner=b->runtimeValueB4;
        if(owner!=0&&owner!=id)continue;
        (void)PublishPoint(c,building,1,2);return building;
    }
    return 0;
}

int32_t WaterFindNearestWaypoint(const WaterTargetContext *c,int32_t id)
{
    uint32_t count=0,chosen=0;
    int32_t best=10000;
    for(uint32_t i=0;i<8;++i)if(c->pointX[i]>0)++count;
    if(count==0)return 0;
    for(uint32_t i=0;i<8;++i){
        const int16_t rawX=c->pointX[i];if(rawX<=0)continue;
        const int32_t px=rawX,py=c->pointY[i],y=c->walkers[id].y,x=c->walkers[id].x;
        const uint32_t dx=Difference(x,px);*c->differenceX=dx;
        const uint32_t dy=Difference(y,py);*c->differenceY=dy;
        const int32_t distance=(int32_t)((int32_t)dx<(int32_t)dy?dy:dx);
        if(distance<best){best=distance;chosen=i;}
    }
    if(best>=10000)return 0;
    /* Exact BYTE loads from WORD coordinates, not widened WORD reads. */
    const uint8_t x=*(const volatile uint8_t *)&c->pointX[chosen];
    const uint8_t y=*(const volatile uint8_t *)&c->pointY[chosen];
    *c->resultX=x;*c->resultY=y;return 1;
}

static uint8_t TerrainLow(const WaterTargetContext *c,uint32_t tile)
{return *(const volatile uint8_t *)&c->terrain[tile];}

/* Whole current/old two radius-five water scans, with distinct initial gates. */
static int32_t WaterSearch(const WaterTargetContext *c,int32_t id,int cross)
{
    uint32_t tile=(uint32_t)c->walkers[id].gridOffset;
    if(cross){if((TerrainLow(c,tile)&4u)!=0&&c->walkerHeads[tile]==id)return 0;}
    else if(c->walkerHeads[tile]==id)return 1;
    const int32_t x=c->walkers[id].x,y=c->walkers[id].y;
    for(uint32_t radius=1;radius<=5;++radius){
        uint32_t left=(uint32_t)x-radius,right=(uint32_t)x+radius;
        uint32_t top=(uint32_t)y-radius,bottom=(uint32_t)y+radius;
        if((int32_t)left<0)left=0;if((int32_t)top<0)top=0;
        const uint32_t width=(uint32_t)*c->width,height=(uint32_t)*c->height;
        if((int32_t)right>=(int32_t)width)right=width-1u;
        if((int32_t)bottom>=(int32_t)height)bottom=height-1u;
        uint32_t base;
        if(cross){*c->resultY=top;base=*c->origin;}
        else{base=*c->origin;*c->resultY=top;}
        tile=base+top*228u+left;
        const uint32_t rowSkip=left-right+227u;
        uint32_t row=top;
        while((int32_t)row<=(int32_t)bottom){
            uint32_t column=left;*c->resultX=column;
            while((int32_t)column<=(int32_t)right){
                if((TerrainLow(c,tile)&4u)!=0){
                    const int32_t head=c->walkerHeads[tile];
                    if(!cross){if(head==0)return 0;}
                    else if((head==0||head==id)&&(TerrainLow(c,tile-456u)&4u)!=0&&
                        (TerrainLow(c,tile+2u)&4u)!=0&&(TerrainLow(c,tile+456u)&4u)!=0&&
                        (TerrainLow(c,tile-2u)&4u)!=0)return 1;
                }
                ++column;++tile;*c->resultX=column;
            }
            row=*c->resultY+1u;tile+=rowSkip;*c->resultY=row;
        }
    }
    return cross?0:1;
}

int32_t WaterSpaceBlocked(const WaterTargetContext *c,int32_t id)
{return WaterSearch(c,id,0);}
int32_t WaterFindUnoccupiedCross(const WaterTargetContext *c,int32_t id)
{return WaterSearch(c,id,1);}

uint32_t MapNoFightingEnemy(const WaterTargetContext *c,int32_t tile)
{
    int32_t id=c->walkerHeads[tile];if(id<=0)return 1;
    do{
        if(c->walkers[id].reserved00d==0&&c->walkers[id].actionState==WalkerActionFighting)return 0;
        id=c->walkers[id].nextWalkerIdOnSameTile;
    }while(id!=0);
    return 1;
}

uint32_t MapNoFightingFriendly(const WaterTargetContext *c,int32_t tile)
{
    int32_t id=c->walkerHeads[tile];if(id<=0)return 1;
    do{
        if(c->walkers[id].reserved00d==1&&c->walkers[id].actionState==WalkerActionFighting)return 0;
        const int32_t next=c->walkers[id].nextWalkerIdOnSameTile;
        if(id==next)return 1;id=next;
    }while(id!=0);
    return 1;
}
