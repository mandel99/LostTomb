#include "map/WeightedTargetLive.h"
#include "core/MemoryFill.h"
static int32_t Add32(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
/* The wrapped prefix scan deliberately does not stop at the previous cost. */
static int32_t TakeCheapest(const AnimalRoutingContext *c,int32_t tail,int32_t *previous)
{
    const int32_t head=*c->queueHead;
    int32_t chosen=head,best=c->distance[c->queue[head]];
    if(best>*previous){
        const int32_t end=head<tail?tail:AnimalRoutingQueueLength;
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
int32_t MapFindWeightedTargetLive(const AnimalRoutingContext *c,
    int32_t x,int32_t y,const int32_t *targets,int32_t count,int32_t buildingId,int32_t maxSteps)
{
    static const int32_t neighbors[4]={-228,1,228,-1};
    int32_t tail=1,previous=0,steps=0;
    MemoryFillBytes((uint32_t *)c->distance,0x32c40,0);
    const int32_t source=(int32_t)((uint32_t)*c->gridOrigin+(uint32_t)y*228u+(uint32_t)x);
    *c->source=source;
    *c->searchCount=Add32(*c->searchCount,1);
    *c->weightedCount=Add32(*c->weightedCount,1);
    c->distance[source]=1;
    c->queue[0]=*c->source;
    *c->queueHead=0;
    *c->queueTail=1;
    do {
        const int32_t tile=buildingId!=0?c->queue[*c->queueHead]:TakeCheapest(c,tail,&previous);
        /* Native unsigned countdown over count entries; a match at a negative
         * index (count above INT32_MAX) returns 0. */
        for(uint32_t left=(uint32_t)count;left!=0;--left)
            if(targets[left-1u]==tile)return (int32_t)(left-1u)<0?0:(int32_t)left;
        if(buildingId==0){steps=Add32(steps,1);if(steps>maxSteps)return 0;}
        const int32_t base=Add32(c->distance[tile],1);
        for(int32_t i=0;i<4;++i){
            const int32_t next=Add32(tile,neighbors[i]);
            if(c->distance[next]!=0)continue;
            const uint32_t allowed=MapNoFightingEnemy(c->fighting,next);
            if(allowed!=0){
                const int8_t terrain=c->citizenRoutes[next];
                int32_t cost=base;
                if(buildingId!=0){
                    if(terrain!=0 && terrain!=2 && !(terrain==1 && c->buildingGrid[next]==buildingId)){
                        tail=*c->queueTail;continue;
                    }
                }else{
                    if(terrain<0 || terrain>=5){tail=*c->queueTail;continue;}
                    cost=Add32(base,terrain==3?40:terrain==1?10:0);
                }
                c->distance[next]=cost;
                tail=*c->queueTail;
                c->queue[tail]=next;
                tail=Add32(tail,1);
                *c->queueTail=tail;
                if(tail>=AnimalRoutingQueueLength){tail=0;*c->queueTail=0;}
            }else tail=*c->queueTail;
        }
        int32_t head=Add32(*c->queueHead,1);
        *c->queueHead=head;
        if(head>=AnimalRoutingQueueLength){head=0;*c->queueHead=0;}
        if(head==tail)return 0;
    }while(1);
}
