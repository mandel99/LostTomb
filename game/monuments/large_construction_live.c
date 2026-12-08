#include "pharaoh/monuments/large_construction_live.h"
#include <stddef.h>
_Static_assert(sizeof(PharaohBuildingTypeRecord)==0x108,"building stride");
_Static_assert(offsetof(PharaohBuildingTypeRecord,royal_tomb_view)==0x90,"view offset");
_Static_assert(offsetof(PharaohBuildingTypeRecord,royal_tomb_closed_image)==0x9c,"image offset");
_Static_assert(offsetof(PharaohBuildingTypeRecord,complex_progress_flags)==0x64,"flags offset");
typedef struct PartLayout {
    uint32_t count,kind,geometry,images,view_words,detail_words,extra_words,low_image,high_image;
} PartLayout;
static uint32_t read32(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void write32(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8));}
static void copy_words(PharaohBuildingTypeRecord *b,uint32_t offset,const uint8_t *p,unsigned n){
    for(unsigned i=0;i<n;++i)write32((uint8_t *)b+offset+4*i,read32(p+4*i));
}
static void initialize_progress(PharaohBuildingTypeRecord *b,int32_t slot,int32_t primary){
    b->sun_temple_variant=slot;b->monument_stage=0;b->royal_tomb_progress=primary;b->monument_worker_id=0;
}
static void construct_parts(PharaohLargeConstructionContext *c,uint8_t *r,int32_t x,int32_t y,int32_t id,uint8_t skip,const PartLayout *l){
    int32_t slot=0;
    if(!skip)slot=pharaoh_construction_monument_register(c->support,id);
    uint32_t dx=read32(r+l->geometry),dy=read32(r+l->geometry+4);
    r[0x4c]=0;write32(r+0x54,1);
    PharaohBuildingTypeRecord *b=&c->buildings[id];
    b->x=(int16_t)((uint32_t)x+dx);b->y=(int16_t)((uint32_t)y+dy);
    b->grid_offset=(int32_t)((uint32_t)*c->map_origin+228u*((uint32_t)y+dy)+dx+(uint32_t)x);
    b->subtype=(int16_t)((uint16_t)r[l->geometry+12]|((uint16_t)r[l->geometry+13]<<8));b->size=r[l->geometry+8];b->runtime_value_038=0;
    initialize_progress(b,slot,1);
    /* The e5/ec variants store flags before the closed image. */
    if(l->kind==0xe5||l->kind==0xec)b->complex_progress_flags=1;
    b->royal_tomb_closed_image=r[l->high_image];
    if(l->kind!=0xe5&&l->kind!=0xec)b->complex_progress_flags=1;
    b->royal_tomb_view=read32(r+0x58);b->royal_tomb_chamber_kind=(int32_t)read32(r+l->images);
    b->royal_tomb_completed_image=r[l->low_image];b->royal_tomb_stock=0;
    copy_words(b,0x6c,r+l->detail_words,6);copy_words(b,0x84,r+l->extra_words,3);
    pharaoh_map_building_undo_capture(c->undo,id);
    write32(r+8,0);
    int32_t prev=id;
    /* The primary plus count-1 children make count parts; the native then
       updates count consecutive IDs starting at the primary. */
    for(uint32_t i=1;i<l->count;++i){
        const uint8_t *g=r+l->geometry+52*i;
        int32_t child=pharaoh_building_allocate(c->allocation,*c->player,l->kind,
            (int32_t)((uint32_t)x+read32(g)),(int32_t)((uint32_t)y+read32(g+4)),0,(int32_t)((uint32_t)prev+1));
        b=&c->buildings[child];b->runtime_value_038=(int16_t)prev;
        c->buildings[prev].next_part_building_id=(int16_t)child;b->next_part_building_id=0;
        b->subtype=(int16_t)((uint16_t)g[12]|((uint16_t)g[13]<<8));b->size=g[8];initialize_progress(b,slot,0);
        if(l->kind==0xea)b->royal_tomb_closed_image=r[l->high_image+i];
        b->royal_tomb_view=read32(r+l->view_words+4*i);b->complex_progress_flags=0;
        if(l->kind==0xec)b->royal_tomb_closed_image=r[l->high_image+i];
        b->royal_tomb_chamber_kind=(int32_t)read32(r+l->images+4*i);
        if(l->kind==0xeb)b->royal_tomb_closed_image=r[l->high_image+i];
        b->royal_tomb_completed_image=r[l->low_image+i];b->royal_tomb_stock=0;
        if(l->kind==0xe5)b->royal_tomb_closed_image=r[l->high_image+i];
        copy_words(b,0x6c,r+l->detail_words+24*i,6);copy_words(b,0x84,r+l->extra_words+12*i,3);
        pharaoh_map_building_undo_capture(c->undo,child);prev=child;
    }
    for(uint32_t i=0;i<l->count;++i)c->update_map(c->user,r,(int32_t)((uint32_t)id+i));
    pharaoh_map_refresh_all_tiles(c->surface);
}
/* Four separate native layout descriptors. Counts are secondary-part loop limits. */
void pharaoh_monument_construct_e5(PharaohLargeConstructionContext *c,void *r,int32_t x,int32_t y,int32_t id,uint8_t skip){
    static const PartLayout l={0xa7,0xe5,0x1e5c,0x2f4,0x58,0x590,0x1538,0x1d0c,0x1db3};construct_parts(c,r,x,y,id,skip,&l);
}
void pharaoh_monument_construct_ec(PharaohLargeConstructionContext *c,void *r,int32_t x,int32_t y,int32_t id,uint8_t skip){
    static const PartLayout l={0x201,0xec,0x5c88,0x85c,0x58,0x1060,0x4078,0x5884,0x5a85};construct_parts(c,r,x,y,id,skip,&l);
}
void pharaoh_monument_construct_eb(PharaohLargeConstructionContext *c,void *r,int32_t x,int32_t y,int32_t id,uint8_t skip){
    static const PartLayout l={0x1b5,0xeb,0x4ee0,0x72c,0x58,0xe00,0x36f8,0x4b74,0x4d29};construct_parts(c,r,x,y,id,skip,&l);
}
void pharaoh_monument_construct_ea(PharaohLargeConstructionContext *c,void *r,int32_t x,int32_t y,int32_t id,uint8_t skip){
    static const PartLayout l={0x9e,0xea,0x1cbc,0x2d0,0x58,0x548,0x1418,0x1b80,0x1c1e};construct_parts(c,r,x,y,id,skip,&l);
}
