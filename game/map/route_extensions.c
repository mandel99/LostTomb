#include "pharaoh/map/route_extensions.h"
#include "pharaoh/map/terrain_flags.h"
#include "pharaoh/map/terrain_queries.h"
#include "pharaoh/core/memory_fill.h"
static int32_t offset(int32_t origin,int32_t x,int32_t y)
{ return (int32_t)((uint32_t)origin+(uint32_t)x+228u*(uint32_t)y); }
static int32_t ring(int32_t *p)
{ int32_t n=*p+1; *p=n; if(n>0xcb0f) *p=n=0; return n; }
static int32_t land_search(const PharaohAnimalRoutingContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy,const int32_t *targets,int32_t count,int multiple,int restricted)
{
    static const int32_t steps[]={-228,1,228,-1};
    pharaoh_memory_fill_bytes((uint32_t *)c->distance,0x32c40,0);
    int32_t start=offset(*c->grid_origin,x,y);
    *c->source=start;
    *c->search_count=(int32_t)((uint32_t)*c->search_count+1u);
    c->distance[start]=1; c->queue[0]=*c->source; *c->queue_head=0; *c->queue_tail=1;
    int32_t head=0,tail=1,dest=multiple?0:offset(*c->grid_origin,dx,dy);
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
                if(!pharaoh_map_no_fighting_friendly(c->fighting,n)) {tail=*c->queue_tail;continue;}
                int32_t cost=c->land_routes[n];
                if(!((cost>=0||cost==-3||(cost==-1&&(c->terrain[n]&TerrainFlagRubble)))&&(cost<=4||cost==6))) {tail=*c->queue_tail;continue;}
            }
            c->distance[n]=d; c->queue[*c->queue_tail]=n; tail=ring(c->queue_tail);
        }
        head=ring(c->queue_head);
    } while(head!=tail);
    return multiple?0:c->distance[dest]!=0;
}
uint32_t pharaoh_map_reachable_unrestricted(const PharaohAnimalRoutingContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy)
{ return (uint32_t)land_search(c,x,y,dx,dy,0,0,0,0); }
uint32_t pharaoh_map_reachable_land_cost_six(const PharaohAnimalRoutingContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy)
{ return (uint32_t)land_search(c,x,y,dx,dy,0,0,0,1); }
int32_t pharaoh_map_find_land_cost_six_target(const PharaohAnimalRoutingContext *c,int32_t x,int32_t y,const int32_t *targets,int32_t count)
{ return land_search(c,x,y,0,0,targets,count,1,1); }
uint32_t pharaoh_water_routing_fill_eight(const PharaohWaterRoutingContext *c,int32_t x,int32_t y)
{
    static const int32_t steps[]={-228,1,228,-1,-227,229,227,-229};
    pharaoh_memory_fill_bytes(c->distance,0x32c40,0);
    uint32_t start=(uint32_t)offset(*c->origin,x,y); *c->start=start;
    if(c->routing_tiles[start]==0xff) return 0;
    c->distance[start]=1; c->queue[0]=*c->start; *c->queue_head=0; *c->queue_tail=1;
    for(int32_t iter=0;iter<50000;iter++) {
        uint32_t tile=c->queue[*c->queue_head],d=c->distance[tile]+1;
        for(int i=0;i<8;i++) {
            uint32_t n=tile+(uint32_t)steps[i];
            if(c->distance[n]==0&&c->routing_tiles[n]!=0xff) {
                c->distance[n]=d; c->queue[*c->queue_tail]=n;
                uint32_t t=*c->queue_tail+1; *c->queue_tail=t; if(t>0xcb0f) *c->queue_tail=0;
            }
        }
        uint32_t h=*c->queue_head+1; *c->queue_head=h; if(h>0xcb0f) *c->queue_head=0;
        if(*c->queue_head==*c->queue_tail) break;
    }
    return 1;
}
int32_t pharaoh_map_backtrack_directional(const PharaohRouteBacktrackContext *c,int32_t slot,int32_t tx,int32_t ty,int32_t x,int32_t y,int32_t bias_steps)
{
    static const int32_t dx[]={0,1,1,1,0,-1,-1,-1},dy[]={-1,-1,0,1,1,1,0,-1};
    static const int32_t steps[]={-228,-227,1,229,228,227,-1,-229};
    int32_t tile=offset(*c->origin,x,y),cx=x,cy=y,count=0,previous=-1;
    *c->source=tile;
    int32_t best=c->distance[tile];
    if(best<=0) return 0;
    while(best>1) {
        best=c->distance[tile];
        int32_t preferred=pharaoh_map_general_direction(count<=bias_steps?x:cx,count<=bias_steps?y:cy,tx,ty)&255;
        int32_t chosen=-1;
        for(int32_t i=0;i<8;i++) {
            if(i==previous) continue;
            int32_t v=c->distance[tile+c->direction_steps[i]];
            if(!v) continue;
            if(count<=bias_steps ? (v<=best&&i==preferred) : (v<best||(v==best&&(i==preferred||chosen==-1)))) {best=v;chosen=i;}
        }
        if(chosen<0) return 0;
        cx+=dx[chosen];cy+=dy[chosen];tile+=steps[chosen];
        previous=(chosen+4)&7; c->scratch[count++]=(uint8_t)previous;
        if(count>=500) return 0;
    }
    for(int32_t i=0;i<count;i++) c->routes[slot][i]=c->scratch[count-1-i];
    return count;
}
