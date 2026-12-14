#include "map/RouteTargetsAndPaths.h"
#include "map/TerrainFlags.h"
#include <string.h>

/* 0x00519E30 */
int32_t MapRouteFindRoad(const AnimalRoutingContext *c,int32_t x,int32_t y,const int32_t *targets,int32_t count)
{
    static const int32_t steps[4]={-228,1,228,-1};
    MemoryFillBytes((uint32_t *)c->distance,0x32c40u,0);
    int32_t source=(int32_t)((uint32_t)*c->gridOrigin+(uint32_t)y*228u+(uint32_t)x);
    *c->source=source;
    *c->searchCount=(int32_t)((uint32_t)*c->searchCount+1u);
    c->distance[source]=1;
    c->queue[0]=*c->source;
    *c->queueHead=0;
    *c->queueTail=1;
    int32_t head=0,tail=1;
    do {
        int32_t tile=c->queue[head];
        if (count!=0) {
            int32_t i=(int32_t)((uint32_t)count-1u);
            do {
                if (targets[i]==tile) return i<0?0:(int32_t)((uint32_t)i+1u);
            } while (i--!=0);
        }
        int32_t distance=(int32_t)((uint32_t)c->distance[tile]+1u);
        for (int32_t i=0;i<4;i++) {
            int32_t next=tile+steps[i];
            if (c->distance[next]!=0) continue;
            int32_t cost=c->landRoutes[next];
            if (cost<0 || cost>2) continue;
            c->distance[next]=distance;
            tail=*c->queueTail;
            c->queue[tail]=next;
            *c->queueTail=++tail;
            if (tail>0xcb0f) *c->queueTail=tail=0;
        }
        head=*c->queueHead+1;
        *c->queueHead=head;
        if (head>0xcb0f) *c->queueHead=head=0;
    } while (head!=tail);
    return 0;
}

/* 0x0051B220 */
int32_t MapRouteFindCitizenFallback(const AnimalRoutingContext *c,int32_t x,int32_t y,const int32_t *targets,int32_t count)
{
    static const int32_t steps[4]={-228,1,228,-1};
    MemoryFillBytes((uint32_t *)c->distance,0x32c40u,0);
    int32_t source=(int32_t)((uint32_t)*c->gridOrigin+(uint32_t)y*228u+(uint32_t)x);
    *c->source=source;
    *c->searchCount=(int32_t)((uint32_t)*c->searchCount+1u);
    c->distance[source]=1;
    c->queue[0]=*c->source;
    *c->queueHead=0;
    *c->queueTail=1;
    int32_t head=0,tail=1;
    do {
        int32_t tile=c->queue[head];
        if (count!=0) {
            int32_t i=(int32_t)((uint32_t)count-1u);
            do {
                if (targets[i]==tile) return i<0?0:(int32_t)((uint32_t)i+1u);
            } while (i--!=0);
        }
        int32_t distance=(int32_t)((uint32_t)c->distance[tile]+1u);
        for (int32_t i=0;i<4;i++) {
            int32_t next=tile+steps[i];
            if (c->distance[next]!=0) continue;
            int32_t cost=c->citizenRoutes[next];
            if (cost<0) continue;
            c->distance[next]=distance;
            tail=*c->queueTail;
            c->queue[tail]=next;
            *c->queueTail=++tail;
            if (tail>0xcb0f) *c->queueTail=tail=0;
        }
        head=*c->queueHead+1;
        *c->queueHead=head;
        if (head>0xcb0f) *c->queueHead=head=0;
    } while (head!=tail);
    return 0;
}

/* 0x005190A0 */
int32_t MapRouteFindLandFallback(const AnimalRoutingContext *c,int32_t x,int32_t y,const int32_t *targets,int32_t count)
{
    static const int32_t steps[4]={-228,1,228,-1};
    MemoryFillBytes((uint32_t *)c->distance,0x32c40u,0);
    if (count<=0) return 0;
    for (int32_t i=0;i<count;i++) c->distance[targets[i]]=-1-i;
    int32_t source=(int32_t)((uint32_t)*c->gridOrigin+(uint32_t)y*228u+(uint32_t)x);
    *c->source=source;
    *c->searchCount=(int32_t)((uint32_t)*c->searchCount+1u);
    c->distance[source]=1;
    c->queue[0]=*c->source;
    *c->queueHead=0;
    *c->queueTail=1;
    int32_t head=0,tail=1;
    do {
        int32_t tile=c->queue[head];
        int32_t distance=(int32_t)((uint32_t)c->distance[tile]+1u);
        for (int32_t i=0;i<4;i++) {
            int32_t next=tile+steps[i];
            if (c->distance[next]>0) continue;
            if (MapNoFightingFriendly(c->fighting,next)==0) {
                tail=*c->queueTail;
                continue;
            }
            int32_t cost=c->landRoutes[next];
            if (!((cost>=0||cost==-3||(cost==-1&&(c->terrain[next]&TerrainFlagRubble)!=0)) && cost<=4 && cost!=3)) {
                tail=*c->queueTail;
                continue;
            }
            int32_t old=c->distance[next];
            int32_t index=(int32_t)(UINT32_MAX-(uint32_t)old);
            /* West branch tests marker before writing; other three write first. */
            if (i==3 && index>=0) return index+1;
            c->distance[next]=distance;
            if (index>=0) return index+1;
            tail=*c->queueTail;
            c->queue[tail]=next;
            *c->queueTail=++tail;
            if (tail>0xcb0f) *c->queueTail=tail=0;
        }
        head=*c->queueHead+1;
        *c->queueHead=head;
        if (head>0xcb0f) *c->queueHead=head=0;
    } while (head!=tail);
    return 0;
}

/* 0x0051B400 */
int32_t MapRouteBuildLand(const RoutePathBindings *c,int32_t directions,int32_t slot,int32_t toX,int32_t toY,int32_t x,int32_t y)
{
    static const int32_t dx[8]={0,1,1,1,0,-1,-1,-1};
    static const int32_t dy[8]={-1,-1,0,1,1,1,0,-1};
    static const int32_t steps[8]={-228,-227,1,229,228,227,-1,-229};
    int32_t tile=(int32_t)((uint32_t)*c->origin+(uint32_t)y*228u+(uint32_t)x);
    *c->source=tile;
    int32_t best=c->distance[tile];
    if (best<=0) return 0;
    int32_t count=0,exclude=-1,stride=directions==8?1:2;
    while (best>1) {
        best=c->distance[tile];
        int32_t preferred=MapGeneralDirection(x,y,toX,toY)&0xff;
        int32_t chosen=-1;
        for (int32_t d=0;d<8;d+=stride) {
            if (d==exclude) continue;
            int32_t value=c->distance[tile+c->neighbors[d]];
            if (value==0) continue;
            if (value<best||(value==best&&(d==preferred||chosen==-1))) {
                chosen=d;
                best=value;
            }
        }
        if (chosen==-1) return 0;
        tile+=steps[chosen];
        x+=dx[chosen];
        y+=dy[chosen];
        exclude=(chosen+4)&7;
        c->reversePath[count++]=(uint8_t)exclude;
        if (count>=500) return 0;
    }
    for (int32_t i=0;i<count;i++) c->routes[slot][i]=c->reversePath[count-1-i];
    return count;
}

/* 0x0051DC10 */
int32_t MapRouteBuildWater(const RoutePathBindings *c,int32_t slot,int32_t toX,int32_t toY,int32_t x,int32_t y,int32_t mode)
{
    static const int32_t steps[8]={-228,-227,1,229,228,227,-1,-229};
    uint32_t random=*c->randomState&3u;
    int32_t tile=(int32_t)((uint32_t)*c->origin+(uint32_t)y*228u+(uint32_t)x);
    *c->source=tile;
    int32_t best=c->distance[tile];
    if (best<=0) return 0;
    int32_t count=0,exclude=-1;
    while (best>1) {
        best=c->distance[tile];
        uint32_t land=(c->terrain[tile]>>16)&1u;
        uint32_t tie=mode==1?c->tileRandom[tile]&3u:random;
        /* Native calls direction helper but discards EAX; x,y stay unchanged. */
        (void)MapGeneralDirection(x,y,toX,toY);
        int32_t chosen=-1;
        for (int32_t d=0;d<8;d++) {
            if (d==exclude) continue;
            int32_t next=tile+c->neighbors[d];
            int32_t value=c->distance[next];
            uint32_t nextLand=(c->terrain[next]>>16)&1u;
            if (value==0) continue;
            if (value<best||(value==best&&((land!=0&&nextLand==0)||random==tie))) {
                chosen=d;
                best=value;
                land=nextLand;
            }
        }
        if (chosen==-1) return 0;
        tile+=steps[chosen];
        exclude=(chosen+4)&7;
        c->reversePath[count++]=(uint8_t)exclude;
        if (count>=500) return 0;
    }
    for (int32_t i=0;i<count;i++) c->routes[slot][i]=c->reversePath[count-1-i];
    return count;
}
