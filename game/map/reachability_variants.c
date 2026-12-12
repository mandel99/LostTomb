#include "pharaoh/map/reachability_variants.h"
#include "pharaoh/map/terrain_flags.h"
#include "pharaoh/core/memory_fill.h"

typedef enum PharaohReachCostRule {
    REACH_NONNEGATIVE, REACH_ROAD, REACH_EXCLUDE_THREE,
    REACH_ROAD_OR_FIVE, REACH_EXTENDED, REACH_EXTENDED_EXCLUDE_THREE,
    REACH_EXTENDED_TARGET, REACH_OPEN_TERRAIN
} PharaohReachCostRule;

static int32_t tile_offset(int32_t origin,int32_t x,int32_t y)
{
    return (int32_t)((uint32_t)origin+(uint32_t)y*228u+(uint32_t)x);
}

static int cost_allowed(const PharaohAnimalRoutingContext *c,
                        PharaohReachCostRule rule,int32_t tile,int32_t cost)
{
    switch (rule) {
    case REACH_NONNEGATIVE: return cost>=0;
    case REACH_ROAD: return cost>=0 && cost<=2;
    case REACH_EXCLUDE_THREE: return cost>=0 && cost!=3;
    case REACH_ROAD_OR_FIVE: return cost>=0 && (cost<=2 || cost==5);
    case REACH_OPEN_TERRAIN:
        return cost>=0 || (cost==-1 && (c->terrain[tile]&TerrainMaskWaterFloodplain)!=0 && c->building_grid[tile]==0);
    default:
        if (!(cost>=0 || cost==-3 || (cost==-1 && (c->terrain[tile]&TerrainFlagRubble)!=0))) return 0;
        if (rule==REACH_EXTENDED_TARGET) return cost!=1 && cost!=3 && (cost<=4 || cost==6);
        if (rule==REACH_EXTENDED_EXCLUDE_THREE && cost==3) return 0;
        return cost<=4;
    }
}

static int32_t advance_ring(int32_t *index)
{
    int32_t next=(int32_t)((uint32_t)*index+1u);
    *index=next;
    if (next>0xcb0f) *index=next=0;
    return next;
}

static int32_t search(const PharaohAnimalRoutingContext *c,const int8_t *cost_grid,
                      PharaohReachCostRule rule,int32_t x,int32_t y,
                      int32_t dest_x,int32_t dest_y,const int32_t *targets,
                      int32_t count,int multiple,int check_fighting)
{
    static const int32_t steps[4]={-228,1,228,-1};
    pharaoh_memory_fill_bytes((uint32_t *)c->distance,0x32c40u,0);
    int32_t source=tile_offset(*c->grid_origin,x,y);
    *c->source=source;
    *c->search_count=(int32_t)((uint32_t)*c->search_count+1u);
    c->distance[source]=1;
    c->queue[0]=*c->source;
    *c->queue_head=0;
    *c->queue_tail=1;
    int32_t head=0,tail=1;
    int32_t destination=multiple?0:tile_offset(*c->grid_origin,dest_x,dest_y);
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
        int32_t next_distance=(int32_t)((uint32_t)c->distance[tile]+1u);
        for (int32_t direction=0;direction<4;++direction) {
            int32_t next=tile+steps[direction];
            if (c->distance[next]!=0) continue;
            if (check_fighting && !pharaoh_map_no_fighting_friendly(c->fighting,next)) {
                tail=*c->queue_tail;
                continue;
            }
            int32_t cost=cost_grid[next];
            if (!cost_allowed(c,rule,next,cost)) {
                if (check_fighting) tail=*c->queue_tail;
                continue;
            }
            c->distance[next]=next_distance;
            c->queue[*c->queue_tail]=next;
            tail=advance_ring(c->queue_tail);
        }
        head=advance_ring(c->queue_head);
    } while (head!=tail);
    return multiple?0:(c->distance[destination]!=0);
}

/* 0x0051B040 */
uint32_t pharaoh_map_reachable_citizen(const PharaohAnimalRoutingContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy)
{ return (uint32_t)search(c,c->citizen_routes,REACH_NONNEGATIVE,x,y,dx,dy,0,0,0,0); }
/* 0x0051A030 */
uint32_t pharaoh_map_reachable_secondary_road(const PharaohSecondaryRoadContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy)
{ return (uint32_t)search(c->routing,c->cost,REACH_ROAD,x,y,dx,dy,0,0,0,0); }
/* 0x00519840 */
uint32_t pharaoh_map_reachable_land_road(const PharaohAnimalRoutingContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy)
{ return (uint32_t)search(c,c->land_routes,REACH_ROAD,x,y,dx,dy,0,0,0,0); }
/* 0x00519390 */
uint32_t pharaoh_map_reachable_land_exclude_three(const PharaohAnimalRoutingContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy)
{ return (uint32_t)search(c,c->land_routes,REACH_EXCLUDE_THREE,x,y,dx,dy,0,0,0,1); }
/* 0x005195E0 */
uint32_t pharaoh_map_reachable_land_road_or_five(const PharaohAnimalRoutingContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy)
{ return (uint32_t)search(c,c->land_routes,REACH_ROAD_OR_FIVE,x,y,dx,dy,0,0,0,1); }
/* 0x00517F20 */
uint32_t pharaoh_map_reachable_land_extended(const PharaohAnimalRoutingContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy)
{ return (uint32_t)search(c,c->land_routes,REACH_EXTENDED,x,y,dx,dy,0,0,0,1); }
/* 0x00518880 */
uint32_t pharaoh_map_reachable_land_extended_exclude_three(const PharaohAnimalRoutingContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy)
{ return (uint32_t)search(c,c->land_routes,REACH_EXTENDED_EXCLUDE_THREE,x,y,dx,dy,0,0,0,1); }
/* 0x00519BE0 */
uint32_t pharaoh_map_reachable_land_open_terrain(const PharaohAnimalRoutingContext *c,int32_t x,int32_t y,int32_t dx,int32_t dy)
{ return (uint32_t)search(c,c->land_routes,REACH_OPEN_TERRAIN,x,y,dx,dy,0,0,0,0); }
/* 0x0051A220 */
int32_t pharaoh_map_find_secondary_road_target(const PharaohSecondaryRoadContext *c,int32_t x,int32_t y,const int32_t *targets,int32_t count)
{ return search(c->routing,c->cost,REACH_ROAD,x,y,0,0,targets,count,1,0); }
/* 0x00518DD0 */
int32_t pharaoh_map_find_land_extended_target(const PharaohAnimalRoutingContext *c,int32_t x,int32_t y,const int32_t *targets,int32_t count)
{ return search(c,c->land_routes,REACH_EXTENDED_TARGET,x,y,0,0,targets,count,1,1); }
