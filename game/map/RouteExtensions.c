#include "map/RouteExtensions.h"
#include "map/TerrainFlags.h"
#include "map/TerrainQueries.h"
#include "core/MemoryFill.h"
static int32_t Offset(int32_t origin,int32_t x,int32_t y)
{ return (int32_t)((uint32_t)origin+(uint32_t)x+228u*(uint32_t)y); }
static int32_t Ring(int32_t *p)
{ int32_t n=*p+1; *p=n; if(n>0xcb0f) *p=n=0; return n; }
static int32_t LandSearch(const AnimalRoutingContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy,const int32_t *targets,int32_t count,int multiple,int restricted)
{
    static const int32_t steps[]={-228,1,228,-1};
    MemoryFillBytes((uint32_t *)c->distance,0x32c40,0);
    int32_t start=Offset(*c->gridOrigin,x,y);
    *c->source=start;
    *c->searchCount=(int32_t)((uint32_t)*c->searchCount+1u);
    c->distance[start]=1; c->queue[0]=*c->source; *c->queueHead=0; *c->queueTail=1;
    int32_t head=0,tail=1,dest=multiple?0:Offset(*c->gridOrigin,dx,dy);
    do {
        int32_t tile=c->queue[head];
        if(multiple) {
            for(uint32_t left=(uint32_t)count;left!=0;--left)
                if(targets[left-1u]==tile) return (int32_t)(left-1u)<0?0:(int32_t)left;
        } else if(tile==dest) break;
        int32_t d=c->distance[tile]+1;
        for(int i=0;i<4;i++) {
            int32_t n=tile+steps[i];
            if(c->distance[n]) continue;
            if(restricted) {
                if(!MapNoFightingFriendly(c->fighting,n)) {tail=*c->queueTail;continue;}
                int32_t cost=c->landRoutes[n];
                if(!((cost>=0||cost==-3||(cost==-1&&(c->terrain[n]&TerrainFlagRubble)))&&(cost<=4||cost==6))) {tail=*c->queueTail;continue;}
            }
            c->distance[n]=d; c->queue[*c->queueTail]=n; tail=Ring(c->queueTail);
        }
        head=Ring(c->queueHead);
    } while(head!=tail);
    return multiple?0:c->distance[dest]!=0;
}
uint32_t MapReachableUnrestricted(const AnimalRoutingContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy)
{ return (uint32_t)LandSearch(c,x,y,dx,dy,0,0,0,0); }
uint32_t MapReachableLandCostSix(const AnimalRoutingContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy)
{ return (uint32_t)LandSearch(c,x,y,dx,dy,0,0,0,1); }
int32_t MapFindLandCostSixTarget(const AnimalRoutingContext *c,int32_t x,int32_t y,const int32_t *targets,int32_t count)
{ return LandSearch(c,x,y,0,0,targets,count,1,1); }
uint32_t WaterRoutingFillEight(const WaterRoutingContext *c,int32_t x,int32_t y)
{
    static const int32_t steps[]={-228,1,228,-1,-227,229,227,-229};
    MemoryFillBytes(c->distance,0x32c40,0);
    uint32_t start=(uint32_t)Offset(*c->origin,x,y); *c->start=start;
    if(c->routingTiles[start]==0xff) return 0;
    c->distance[start]=1; c->queue[0]=*c->start; *c->queueHead=0; *c->queueTail=1;
    for(int32_t iter=0;iter<50000;iter++) {
        uint32_t tile=c->queue[*c->queueHead],d=c->distance[tile]+1;
        for(int i=0;i<8;i++) {
            uint32_t n=tile+(uint32_t)steps[i];
            if(c->distance[n]==0&&c->routingTiles[n]!=0xff) {
                c->distance[n]=d; c->queue[*c->queueTail]=n;
                uint32_t t=*c->queueTail+1; *c->queueTail=t; if(t>0xcb0f) *c->queueTail=0;
            }
        }
        uint32_t h=*c->queueHead+1; *c->queueHead=h; if(h>0xcb0f) *c->queueHead=0;
        if(*c->queueHead==*c->queueTail) break;
    }
    return 1;
}
int32_t MapBacktrackDirectional(const RouteBacktrackContext *c,int32_t slot,int32_t tx,int32_t ty,int32_t x,int32_t y,int32_t biasSteps)
{
    static const int32_t dx[]={0,1,1,1,0,-1,-1,-1},dy[]={-1,-1,0,1,1,1,0,-1};
    static const int32_t steps[]={-228,-227,1,229,228,227,-1,-229};
    int32_t tile=Offset(*c->origin,x,y),cx=x,cy=y,count=0,previous=-1;
    *c->source=tile;
    int32_t best=c->distance[tile];
    if(best<=0) return 0;
    while(best>1) {
        best=c->distance[tile];
        int32_t preferred=MapGeneralDirection(count<=biasSteps?x:cx,count<=biasSteps?y:cy,tx,ty)&255;
        int32_t chosen=-1;
        for(int32_t i=0;i<8;i++) {
            if(i==previous) continue;
            int32_t v=c->distance[tile+c->directionSteps[i]];
            if(!v) continue;
            if(count<=biasSteps ? (v<=best&&i==preferred) : (v<best||(v==best&&(i==preferred||chosen==-1)))) {best=v;chosen=i;}
        }
        if(chosen<0) return 0;
        cx+=dx[chosen];cy+=dy[chosen];tile+=steps[chosen];
        previous=(chosen+4)&7; c->scratch[count++]=(uint8_t)previous;
        if(count>=500) return 0;
    }
    for(int32_t i=0;i<count;i++) c->routes[slot][i]=c->scratch[count-1-i];
    return count;
}
