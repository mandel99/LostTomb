#include "map/ReachabilityVariants.h"
#include "map/TerrainFlags.h"
#include "core/MemoryFill.h"
#include "walker/WalkerMotionIds.h"

typedef enum ReachCostRule {
    ReachNonnegative, ReachRoad, ReachExcludeThree,
    ReachRoadOrFive, ReachExtended, ReachExtendedExcludeThree,
    ReachExtendedTarget, ReachOpenTerrain
} ReachCostRule;

static int32_t LocalTileOffset(int32_t origin,int32_t x,int32_t y)
{
    return (int32_t)((uint32_t)origin+(uint32_t)y*228u+(uint32_t)x);
}

static int CostAllowed(const AnimalRoutingContext *c,
                        ReachCostRule rule,int32_t tile,int32_t cost)
{
    switch (rule) {
    case ReachNonnegative: return cost>=0;
    case ReachRoad: return cost>=0 && cost<=2;
    case ReachExcludeThree: return cost>=0 && cost!=3;
    case ReachRoadOrFive: return cost>=0 && (cost<=2 || cost==5);
    case ReachOpenTerrain:
        return cost>=0 || (cost==-1 && (c->terrain[tile]&TerrainMaskWaterFloodplain)!=0 && c->buildingGrid[tile]==0);
    default:
        if (!(cost>=0 || cost==-3 || (cost==-1 && (c->terrain[tile]&TerrainFlagRubble)!=0))) return 0;
        if (rule==ReachExtendedTarget) return cost!=1 && cost!=3 && (cost<=4 || cost==6);
        if (rule==ReachExtendedExcludeThree && cost==3) return 0;
        return cost<=4;
    }
}

static int32_t AdvanceRing(int32_t *index)
{
    int32_t next=(int32_t)((uint32_t)*index+1u);
    *index=next;
    if (next>0xcb0f) *index=next=0;
    return next;
}

static int32_t Search(const AnimalRoutingContext *c,const int8_t *costGrid,
                      ReachCostRule rule,int32_t x,int32_t y,
                      int32_t destX,int32_t destY,const int32_t *targets,
                      int32_t count,int multiple,int checkFighting)
{
    static const int32_t steps[4]={-228,1,228,-1};
    MemoryFillBytes((uint32_t *)c->distance,0x32c40u,0);
    int32_t source=LocalTileOffset(*c->gridOrigin,x,y);
    *c->source=source;
    *c->searchCount=(int32_t)((uint32_t)*c->searchCount+1u);
    c->distance[source]=1;
    c->queue[0]=*c->source;
    *c->queueHead=0;
    *c->queueTail=1;
    int32_t head=0,tail=1;
    int32_t destination=multiple?0:LocalTileOffset(*c->gridOrigin,destX,destY);
    do {
        int32_t tile=c->queue[head];
        if (multiple) {
            if (count!=0) {
                int32_t index=(int32_t)((uint32_t)count-1u);
                do {
                    if (targets[index]==tile) return index<0?0:(int32_t)((uint32_t)index+1u);
                    if (index==0) break;
                    index=(int32_t)((uint32_t)index-1u);
                } while (1);
            }
        } else if (tile==destination) break;
        int32_t nextDistance=(int32_t)((uint32_t)c->distance[tile]+1u);
        for (int32_t direction=WalkerDirectionTop;direction<4;++direction) {
            int32_t next=tile+steps[direction];
            if (c->distance[next]!=0) continue;
            if (checkFighting && !MapNoFightingFriendly(c->fighting,next)) {
                tail=*c->queueTail;
                continue;
            }
            int32_t cost=costGrid[next];
            if (!CostAllowed(c,rule,next,cost)) {
                if (checkFighting) tail=*c->queueTail;
                continue;
            }
            c->distance[next]=nextDistance;
            c->queue[*c->queueTail]=next;
            tail=AdvanceRing(c->queueTail);
        }
        head=AdvanceRing(c->queueHead);
    } while (head!=tail);
    return multiple?0:(c->distance[destination]!=0);
}

/* 0x0051B040 */
uint32_t MapReachableCitizen(const AnimalRoutingContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy)
{ return (uint32_t)Search(c,c->citizenRoutes,ReachNonnegative,x,y,dx,dy,0,0,0,0); }
/* 0x0051A030 */
uint32_t MapReachableSecondaryRoad(const SecondaryRoadContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy)
{ return (uint32_t)Search(c->routing,c->cost,ReachRoad,x,y,dx,dy,0,0,0,0); }
/* 0x00519840 */
uint32_t MapReachableLandRoad(const AnimalRoutingContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy)
{ return (uint32_t)Search(c,c->landRoutes,ReachRoad,x,y,dx,dy,0,0,0,0); }
/* 0x00519390 */
uint32_t MapReachableLandExcludeThree(const AnimalRoutingContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy)
{ return (uint32_t)Search(c,c->landRoutes,ReachExcludeThree,x,y,dx,dy,0,0,0,1); }
/* 0x005195E0 */
uint32_t MapReachableLandRoadOrFive(const AnimalRoutingContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy)
{ return (uint32_t)Search(c,c->landRoutes,ReachRoadOrFive,x,y,dx,dy,0,0,0,1); }
/* 0x00517F20 */
uint32_t MapReachableLandExtended(const AnimalRoutingContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy)
{ return (uint32_t)Search(c,c->landRoutes,ReachExtended,x,y,dx,dy,0,0,0,1); }
/* 0x00518880 */
uint32_t MapReachableLandExtendedExcludeThree(const AnimalRoutingContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy)
{ return (uint32_t)Search(c,c->landRoutes,ReachExtendedExcludeThree,x,y,dx,dy,0,0,0,1); }
/* 0x00519BE0 */
uint32_t MapReachableLandOpenTerrain(const AnimalRoutingContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy)
{ return (uint32_t)Search(c,c->landRoutes,ReachOpenTerrain,x,y,dx,dy,0,0,0,0); }
/* 0x0051A220 */
int32_t MapFindSecondaryRoadTarget(const SecondaryRoadContext *c,int32_t x,int32_t y,const int32_t *targets,int32_t count)
{ return Search(c->routing,c->cost,ReachRoad,x,y,0,0,targets,count,1,0); }
/* 0x00518DD0 */
int32_t MapFindLandExtendedTarget(const AnimalRoutingContext *c,int32_t x,int32_t y,const int32_t *targets,int32_t count)
{ return Search(c,c->landRoutes,ReachExtendedTarget,x,y,0,0,targets,count,1,1); }
