#include "pharaoh/walker/speed_schedule_live.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,wait_ticks)==0x36,"wait counter");
_Static_assert(offsetof(PharaohWalkerQueryRecord,reserved_160)==0x160,"speed phase");
int32_t pharaoh_walker_wait_schedule_live(const PharaohSpeedScheduleContext *c,int32_t walker,int32_t interval) {
    if(interval<=1) return c->advance(c->user_data,walker,1);
    int16_t *ticks=&c->walkers[walker].wait_ticks;
    *ticks=(int16_t)((uint16_t)*ticks+1u);
    int32_t n=*ticks;
    if(n%interval) return c->advance(c->user_data,walker,1);
    if(n>100) *ticks=0;
    return n/interval;
}
void pharaoh_walker_speed_schedule_live(const PharaohSpeedScheduleContext *c,int32_t walker,uint32_t mode) {
    /* Native jump table at 004A610C. Three modes leave phase untouched. */
    if(mode==0 || mode==6 || mode==12 || mode>17) {
        (void)c->advance(c->user_data,walker,mode==0?0:mode==6?1:mode==12?2:3);return;
    }
    uint8_t *phase=&c->walkers[walker].reserved_160[0];
    if(mode==1) {
        if(*phase>2) {(void)c->advance(c->user_data,walker,1);*phase=0;}
        else ++*phase;
        return;
    }
    if(mode==2) {
        if(*phase>1) {*phase=0;(void)c->advance(c->user_data,walker,1);}
        else ++*phase;
        return;
    }
    if(mode==3) {
        if(!*phase) {(void)c->advance(c->user_data,walker,1);*phase=1;}
        else *phase=0;
        return;
    }
    /* Modes 4–17: threshold, step on active phase, step on reset (-1 none). */
    static const struct {uint8_t threshold,active;int8_t reset;} rules[]={
        {2,1,-1},{3,1,-1},{0,0,-1},{3,1,2},{2,1,2},{1,1,2},
        {2,2,1},{3,2,1},{0,0,-1},{3,2,3},{2,2,3},{1,3,2},{2,3,2},{3,3,2}
    };
    unsigned i=mode-4;
    if(*phase<rules[i].threshold) {
        (void)c->advance(c->user_data,walker,rules[i].active);
        ++*phase; /* native reloads after callback */
    } else {
        if(rules[i].reset>=0) (void)c->advance(c->user_data,walker,rules[i].reset);
        *phase=0;
    }
}
