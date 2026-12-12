#include "pharaoh/map/route_targets_and_paths.h"
#include "pharaoh/map/terrain_flags.h"
#include <string.h>

/* 0x00519E30 */
int32_t pharaoh_map_route_find_road(const PharaohAnimalRoutingContext *c,int32_t x,int32_t y,const int32_t *targets,int32_t count)
{
    static const int32_t steps[4]={-228,1,228,-1};
    pharaoh_memory_fill_bytes((uint32_t *)c->distance,0x32c40u,0);
    int32_t source=(int32_t)((uint32_t)*c->grid_origin+(uint32_t)y*228u+(uint32_t)x);
    *c->source=source;
    *c->search_count=(int32_t)((uint32_t)*c->search_count+1u);
    c->distance[source]=1;
    c->queue[0]=*c->source;
    *c->queue_head=0;
    *c->queue_tail=1;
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
            int32_t cost=c->land_routes[next];
            if (cost<0 || cost>2) continue;
            c->distance[next]=distance;
            tail=*c->queue_tail;
            c->queue[tail]=next;
            *c->queue_tail=++tail;
            if (tail>0xcb0f) *c->queue_tail=tail=0;
        }
        head=*c->queue_head+1;
        *c->queue_head=head;
        if (head>0xcb0f) *c->queue_head=head=0;
    } while (head!=tail);
    return 0;
}

/* 0x0051B220 */
int32_t pharaoh_map_route_find_citizen_fallback(const PharaohAnimalRoutingContext *c,int32_t x,int32_t y,const int32_t *targets,int32_t count)
{
    static const int32_t steps[4]={-228,1,228,-1};
    pharaoh_memory_fill_bytes((uint32_t *)c->distance,0x32c40u,0);
    int32_t source=(int32_t)((uint32_t)*c->grid_origin+(uint32_t)y*228u+(uint32_t)x);
    *c->source=source;
    *c->search_count=(int32_t)((uint32_t)*c->search_count+1u);
    c->distance[source]=1;
    c->queue[0]=*c->source;
    *c->queue_head=0;
    *c->queue_tail=1;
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
            int32_t cost=c->citizen_routes[next];
            if (cost<0) continue;
            c->distance[next]=distance;
            tail=*c->queue_tail;
            c->queue[tail]=next;
            *c->queue_tail=++tail;
            if (tail>0xcb0f) *c->queue_tail=tail=0;
        }
        head=*c->queue_head+1;
        *c->queue_head=head;
        if (head>0xcb0f) *c->queue_head=head=0;
    } while (head!=tail);
    return 0;
}

/* 0x005190A0 */
int32_t pharaoh_map_route_find_land_fallback(const PharaohAnimalRoutingContext *c,int32_t x,int32_t y,const int32_t *targets,int32_t count)
{
    static const int32_t steps[4]={-228,1,228,-1};
    pharaoh_memory_fill_bytes((uint32_t *)c->distance,0x32c40u,0);
    if (count<=0) return 0;
    for (int32_t i=0;i<count;i++) c->distance[targets[i]]=-1-i;
    int32_t source=(int32_t)((uint32_t)*c->grid_origin+(uint32_t)y*228u+(uint32_t)x);
    *c->source=source;
    *c->search_count=(int32_t)((uint32_t)*c->search_count+1u);
    c->distance[source]=1;
    c->queue[0]=*c->source;
    *c->queue_head=0;
    *c->queue_tail=1;
    int32_t head=0,tail=1;
    do {
        int32_t tile=c->queue[head];
        int32_t distance=(int32_t)((uint32_t)c->distance[tile]+1u);
        for (int32_t i=0;i<4;i++) {
            int32_t next=tile+steps[i];
            if (c->distance[next]>0) continue;
            if (pharaoh_map_no_fighting_friendly(c->fighting,next)==0) {
                tail=*c->queue_tail;
                continue;
            }
            int32_t cost=c->land_routes[next];
            if (!((cost>=0||cost==-3||(cost==-1&&(c->terrain[next]&TerrainFlagRubble)!=0)) && cost<=4 && cost!=3)) {
                tail=*c->queue_tail;
                continue;
            }
            int32_t old=c->distance[next];
            int32_t index=(int32_t)(UINT32_MAX-(uint32_t)old);
            /* West branch tests marker before writing; other three write first. */
            if (i==3 && index>=0) return index+1;
            c->distance[next]=distance;
            if (index>=0) return index+1;
            tail=*c->queue_tail;
            c->queue[tail]=next;
            *c->queue_tail=++tail;
            if (tail>0xcb0f) *c->queue_tail=tail=0;
        }
        head=*c->queue_head+1;
        *c->queue_head=head;
        if (head>0xcb0f) *c->queue_head=head=0;
    } while (head!=tail);
    return 0;
}

/* 0x0051B400 */
int32_t pharaoh_map_route_build_land(const PharaohRoutePathBindings *c,int32_t directions,int32_t slot,int32_t to_x,int32_t to_y,int32_t x,int32_t y)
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
        int32_t preferred=pharaoh_map_general_direction(x,y,to_x,to_y)&0xff;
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
        c->reverse_path[count++]=(uint8_t)exclude;
        if (count>=500) return 0;
    }
    for (int32_t i=0;i<count;i++) c->routes[slot][i]=c->reverse_path[count-1-i];
    return count;
}

/* 0x0051DC10 */
int32_t pharaoh_map_route_build_water(const PharaohRoutePathBindings *c,int32_t slot,int32_t to_x,int32_t to_y,int32_t x,int32_t y,int32_t mode)
{
    static const int32_t steps[8]={-228,-227,1,229,228,227,-1,-229};
    uint32_t random=*c->random_state&3u;
    int32_t tile=(int32_t)((uint32_t)*c->origin+(uint32_t)y*228u+(uint32_t)x);
    *c->source=tile;
    int32_t best=c->distance[tile];
    if (best<=0) return 0;
    int32_t count=0,exclude=-1;
    while (best>1) {
        best=c->distance[tile];
        uint32_t land=(c->terrain[tile]>>16)&1u;
        uint32_t tie=mode==1?c->tile_random[tile]&3u:random;
        /* Native calls direction helper but discards EAX; x,y stay unchanged. */
        (void)pharaoh_map_general_direction(x,y,to_x,to_y);
        int32_t chosen=-1;
        for (int32_t d=0;d<8;d++) {
            if (d==exclude) continue;
            int32_t next=tile+c->neighbors[d];
            int32_t value=c->distance[next];
            uint32_t next_land=(c->terrain[next]>>16)&1u;
            if (value==0) continue;
            if (value<best||(value==best&&((land!=0&&next_land==0)||random==tie))) {
                chosen=d;
                best=value;
                land=next_land;
            }
        }
        if (chosen==-1) return 0;
        tile+=steps[chosen];
        exclude=(chosen+4)&7;
        c->reverse_path[count++]=(uint8_t)exclude;
        if (count>=500) return 0;
    }
    for (int32_t i=0;i<count;i++) c->routes[slot][i]=c->reverse_path[count-1-i];
    return count;
}
