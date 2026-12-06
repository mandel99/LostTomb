#include "pharaoh/simulation/flood_list_process.h"
_Static_assert(offsetof(PharaohFloodList,cursor_tile)==0x18 &&
    offsetof(PharaohFloodSortedLink,item)==0xc && offsetof(PharaohFloodTile,sorted_link)==4,"native flood links");
static PharaohFloodTile *next_tile(const PharaohFloodTile *tile)
{
    const PharaohFloodSortedLink *link=tile->sorted_link;
    return link->next?link->next->item:0;
}
/* 0x004BD850 */
void pharaoh_flood_list_process(PharaohFloodList *list,const PharaohFloodProcessOperations *o,uint32_t mode,uint32_t percent,uint8_t all)
{
    int32_t count=list->count;
    if(!count) return;
    if(!list->cursor_tile) {
        list->cursor_tile=list->head_link?list->head_link->item:0;
        if(list->cursor_tile && percent) {
            uint32_t p=(int32_t)percent<0?0:percent;
            int32_t skip=(int32_t)(p*(uint32_t)count)/100;
            while(skip!=0 && list->cursor_tile) {
                list->cursor_tile=next_tile(list->cursor_tile);
                skip=(int32_t)((uint32_t)skip-1u);
            }
        }
    }
    if(!list->cursor_tile) return;
    if(!all) {
        count=(int32_t)((uint32_t)o->scaled_count(o->user_data,count,o->scale,o->divisor)+1u);
        if(count<1) count=1;
    }
    while(list->cursor_tile && count!=0) {
        PharaohFloodTile *tile=list->cursor_tile;
        if(tile->is_floodplain) o->process_tile(o->user_data,tile,mode);
        /* Native re-reads cursor after callback, not the saved tile. */
        list->cursor_tile=next_tile(list->cursor_tile);
        count=(int32_t)((uint32_t)count-1u);
    }
}
void pharaoh_flood_list_process_callback(void *o,PharaohFloodList *list,uint32_t mode,uint32_t percent,uint8_t all)
{ pharaoh_flood_list_process(list,o,mode,percent,all); }
