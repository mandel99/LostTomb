#include "simulation/FloodListProcess.h"
_Static_assert(offsetof(FloodList,cursorTile)==0x18 &&
    offsetof(FloodSortedLink,item)==0xc && offsetof(FloodTile,sortedLink)==4,"native flood links");
static FloodTile *NextTile(const FloodTile *tile)
{
    const FloodSortedLink *link=tile->sortedLink;
    return link->next?link->next->item:0;
}
/* 0x004BD850 */
void FloodListProcess(FloodList *list,const FloodProcessOperations *o,uint32_t mode,uint32_t percent,uint8_t all)
{
    int32_t count=list->count;
    if(!count) return;
    if(!list->cursorTile) {
        list->cursorTile=list->headLink?list->headLink->item:0;
        if(list->cursorTile && percent) {
            uint32_t p=(int32_t)percent<0?0:percent;
            int32_t skip=(int32_t)(p*(uint32_t)count)/100;
            while(skip!=0 && list->cursorTile) {
                list->cursorTile=NextTile(list->cursorTile);
                skip=(int32_t)((uint32_t)skip-1u);
            }
        }
    }
    if(!list->cursorTile) return;
    if(!all) {
        count=(int32_t)((uint32_t)o->scaledCount(o->userData,count,o->scale,o->divisor)+1u);
        if(count<1) count=1;
    }
    while(list->cursorTile && count!=0) {
        FloodTile *tile=list->cursorTile;
        if(tile->isFloodplain) o->processTile(o->userData,tile,mode);
        /* Native re-reads cursor after callback, not the saved tile. */
        list->cursorTile=NextTile(list->cursorTile);
        count=(int32_t)((uint32_t)count-1u);
    }
}
void FloodListProcessCallback(void *o,FloodList *list,uint32_t mode,uint32_t percent,uint8_t all)
{ FloodListProcess(list,o,mode,percent,all); }
