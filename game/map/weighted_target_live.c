#include "pharaoh/map/weighted_target_live.h"
#include "pharaoh/core/memory_fill.h"
static int32_t add32(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
/* The wrapped prefix scan deliberately does not stop at the previous cost. */
static int32_t take_cheapest(const PharaohAnimalRoutingContext *c,int32_t tail,int32_t *previous)
{
    const int32_t head=*c->queue_head;
    int32_t chosen=head,best=c->distance[c->queue[head]];
    if(best>*previous){
        const int32_t end=head<tail?tail:PHARAOH_ANIMAL_ROUTING_QUEUE_LENGTH;
        int32_t i;
        for(i=head+1;i<end;++i){
            int32_t cost=c->distance[c->queue[i]];
            if(cost<best){best=cost;chosen=i;if(best<=*previous)break;}
        }
        if(head>=tail && best>*previous){
            for(i=0;i<tail;++i){
                int32_t cost=c->distance[c->queue[i]];
                if(cost<best){best=cost;chosen=i;}
            }
        }
        *previous=best;
    }
    const int32_t tile=c->queue[chosen];
    if(chosen!=head)c->queue[chosen]=c->queue[head];
    return tile;
}
/* 0x0051A9D0 */
int32_t pharaoh_map_find_weighted_target_live(const PharaohAnimalRoutingContext *c,
    int32_t x,int32_t y,const int32_t *targets,int32_t count,int32_t building_id,int32_t max_steps)
{
    static const int32_t neighbors[4]={-228,1,228,-1};
    int32_t tail=1,previous=0,steps=0;
    pharaoh_memory_fill_bytes((uint32_t *)c->distance,0x32c40,0);
    const int32_t source=(int32_t)((uint32_t)*c->grid_origin+(uint32_t)y*228u+(uint32_t)x);
    *c->source=source;
    *c->search_count=add32(*c->search_count,1);
    *c->weighted_count=add32(*c->weighted_count,1);
    c->distance[source]=1;
    c->queue[0]=*c->source;
    *c->queue_head=0;
    *c->queue_tail=1;
    do {
        const int32_t tile=building_id!=0?c->queue[*c->queue_head]:take_cheapest(c,tail,&previous);
        /* Native unsigned countdown over count entries; a match at a negative
         * index (count above INT32_MAX) returns 0. */
        for(uint32_t left=(uint32_t)count;left!=0;--left)
            if(targets[left-1u]==tile)return (int32_t)(left-1u)<0?0:(int32_t)left;
        if(building_id==0){steps=add32(steps,1);if(steps>max_steps)return 0;}
        const int32_t base=add32(c->distance[tile],1);
        for(int32_t i=0;i<4;++i){
            const int32_t next=add32(tile,neighbors[i]);
            if(c->distance[next]!=0)continue;
            const uint32_t allowed=pharaoh_map_no_fighting_enemy(c->fighting,next);
            if(allowed!=0){
                const int8_t terrain=c->citizen_routes[next];
                int32_t cost=base;
                if(building_id!=0){
                    if(terrain!=0 && terrain!=2 && !(terrain==1 && c->building_grid[next]==building_id)){
                        tail=*c->queue_tail;continue;
                    }
                }else{
                    if(terrain<0 || terrain>=5){tail=*c->queue_tail;continue;}
                    cost=add32(base,terrain==3?40:terrain==1?10:0);
                }
                c->distance[next]=cost;
                tail=*c->queue_tail;
                c->queue[tail]=next;
                tail=add32(tail,1);
                *c->queue_tail=tail;
                if(tail>=PHARAOH_ANIMAL_ROUTING_QUEUE_LENGTH){tail=0;*c->queue_tail=0;}
            }else tail=*c->queue_tail;
        }
        int32_t head=add32(*c->queue_head,1);
        *c->queue_head=head;
        if(head>=PHARAOH_ANIMAL_ROUTING_QUEUE_LENGTH){head=0;*c->queue_head=0;}
        if(head==tail)return 0;
    }while(1);
}
