#include "pharaoh/monuments/large_construction_live.h"
#include "pharaoh/building/building_type_ids.h"
#include <stddef.h>
_Static_assert(sizeof(PharaohBuildingTypeRecord)==0x108,"building stride");
_Static_assert(offsetof(PharaohBuildingTypeRecord,royal_tomb_view)==0x90,"view offset");
_Static_assert(offsetof(PharaohBuildingTypeRecord,royal_tomb_closed_image)==0x9c,"image offset");
_Static_assert(offsetof(PharaohBuildingTypeRecord,complex_progress_flags)==0x64,"flags offset");
_Static_assert(offsetof(PharaohBuildingTypeRecord,royal_tomb_neighbour_offsets)==0x6c,"neighbour offsets");
_Static_assert(offsetof(PharaohBuildingTypeRecord,royal_tomb_remaining_work)==0x84,"remaining work");
static void copy_part_words(PharaohBuildingTypeRecord *b,const PharaohRoyalTombArrays *a,uint32_t i){
    for(unsigned j=0;j<6;++j)b->royal_tomb_neighbour_offsets[j]=a->neighbour_offsets[i][j];
    for(unsigned j=0;j<3;++j)b->royal_tomb_remaining_work[j]=a->remaining_work[i][j];
}
static void initialize_progress(PharaohBuildingTypeRecord *b,int32_t slot,int32_t primary){
    b->sun_temple_variant=slot;b->monument_stage=0;b->royal_tomb_progress=primary;b->monument_worker_id=0;
}
/* Projection record words 0..3 of a part: tile x, tile y, size and part index. */
static int16_t part_index(const PharaohProjectionRecord *p){return (int16_t)(uint16_t)p->preserved_word_3;}
static uint8_t part_size(const PharaohProjectionRecord *p){return (uint8_t)p->preserved_word_2;}
static void construct_parts(PharaohLargeConstructionContext *c,const PharaohRoyalTombArrays *a,int32_t x,int32_t y,int32_t id,uint8_t skip,uint32_t kind){
    int32_t slot=0;
    if(!skip)slot=pharaoh_construction_monument_register(c->support,id);
    const PharaohProjectionRecord *p=&a->parts[0];
    uint32_t dx=p->map_x,dy=p->map_y;
    a->head->material_request=0;a->head->idle=1;
    PharaohBuildingTypeRecord *b=&c->buildings[id];
    b->x=(int16_t)((uint32_t)x+dx);b->y=(int16_t)((uint32_t)y+dy);
    b->grid_offset=(int32_t)((uint32_t)*c->map_origin+228u*((uint32_t)y+dy)+dx+(uint32_t)x);
    b->subtype=part_index(p);b->size=part_size(p);b->runtime_value_038=0;
    initialize_progress(b,slot,1);
    /* The small and grand variants store flags before the closed image. */
    if(kind==BuildingSmallRoyalTomb||kind==BuildingGrandRoyalTomb)b->complex_progress_flags=1;
    b->royal_tomb_closed_image=a->closed_image[0];
    if(kind!=BuildingSmallRoyalTomb&&kind!=BuildingGrandRoyalTomb)b->complex_progress_flags=1;
    b->royal_tomb_view=a->view[0];b->royal_tomb_chamber_kind=a->chamber_kind[0];
    b->royal_tomb_completed_image=a->completed_image[0];b->royal_tomb_stock=0;
    copy_part_words(b,a,0);
    pharaoh_map_building_undo_capture(c->undo,id);
    a->head->header.pending=0;
    int32_t prev=id;
    /* The primary plus count-1 children make count parts; the native then
       updates count consecutive IDs starting at the primary. */
    for(uint32_t i=1;i<a->part_count;++i){
        const PharaohProjectionRecord *g=&a->parts[i];
        int32_t child=pharaoh_building_allocate(c->allocation,*c->player,kind,
            (int32_t)((uint32_t)x+g->map_x),(int32_t)((uint32_t)y+g->map_y),0,(int32_t)((uint32_t)prev+1));
        b=&c->buildings[child];b->runtime_value_038=(int16_t)prev;
        c->buildings[prev].next_part_building_id=(int16_t)child;b->next_part_building_id=0;
        b->subtype=part_index(g);b->size=part_size(g);initialize_progress(b,slot,0);
        if(kind==BuildingMediumRoyalTomb)b->royal_tomb_closed_image=a->closed_image[i];
        b->royal_tomb_view=a->view[i];b->complex_progress_flags=0;
        if(kind==BuildingGrandRoyalTomb)b->royal_tomb_closed_image=a->closed_image[i];
        b->royal_tomb_chamber_kind=a->chamber_kind[i];
        if(kind==BuildingLargeRoyalTomb)b->royal_tomb_closed_image=a->closed_image[i];
        b->royal_tomb_completed_image=a->completed_image[i];b->royal_tomb_stock=0;
        if(kind==BuildingSmallRoyalTomb)b->royal_tomb_closed_image=a->closed_image[i];
        copy_part_words(b,a,i);
        pharaoh_map_building_undo_capture(c->undo,child);prev=child;
    }
    for(uint32_t i=0;i<a->part_count;++i)c->update_map(c->user,a->head,(int32_t)((uint32_t)id+i));
    pharaoh_map_refresh_all_tiles(c->surface);
}
/* One entry per royal tomb size; the part count comes from the object layout. */
void pharaoh_monument_construct_e5(PharaohLargeConstructionContext *c,void *r,int32_t x,int32_t y,int32_t id,uint8_t skip){
    const PharaohRoyalTombArrays a=PHARAOH_ROYAL_TOMB_ARRAYS((PharaohSmallRoyalTombObject *)r);construct_parts(c,&a,x,y,id,skip,BuildingSmallRoyalTomb);
}
void pharaoh_monument_construct_ec(PharaohLargeConstructionContext *c,void *r,int32_t x,int32_t y,int32_t id,uint8_t skip){
    const PharaohRoyalTombArrays a=PHARAOH_ROYAL_TOMB_ARRAYS((PharaohGrandRoyalTombObject *)r);construct_parts(c,&a,x,y,id,skip,BuildingGrandRoyalTomb);
}
void pharaoh_monument_construct_eb(PharaohLargeConstructionContext *c,void *r,int32_t x,int32_t y,int32_t id,uint8_t skip){
    const PharaohRoyalTombArrays a=PHARAOH_ROYAL_TOMB_ARRAYS((PharaohLargeRoyalTombObject *)r);construct_parts(c,&a,x,y,id,skip,BuildingLargeRoyalTomb);
}
void pharaoh_monument_construct_ea(PharaohLargeConstructionContext *c,void *r,int32_t x,int32_t y,int32_t id,uint8_t skip){
    const PharaohRoyalTombArrays a=PHARAOH_ROYAL_TOMB_ARRAYS((PharaohMediumRoyalTombObject *)r);construct_parts(c,&a,x,y,id,skip,BuildingMediumRoyalTomb);
}
