#include "pharaoh/runtime/placement_construct_live.h"
#include "pharaoh/runtime/graphics_startup.h"
#include "pharaoh/runtime/platform_measure_speed.h"

/* 0x004E50F0: first five words, then interleaved pairs. */
static void record_construct(void *context, void *element)
{
    PharaohProjectionRecord *r=element;
    (void)context;
    r->map_x=0; r->map_y=0; r->preserved_word_2=0;
    r->preserved_word_3=0; r->map_tile_offset=0;
    r->difference_step=0; r->sum_scale=0;
    r->sum_step=0; r->reverse_difference_scale=0;
    r->reverse_difference_step=0; r->reverse_sum_scale=0;
    r->reverse_sum_step=0; r->difference_scale=0;
}
static void record_destroy(void *context, void *element)
{
    (void)context; (void)element;
    pharaoh_actor_walking_no_operation();
}
static void seed_temporary(PharaohProjectionRecord *r, const uint32_t *tail)
{
    r->map_tile_offset=tail[0]; r->difference_step=tail[1];
    r->sum_step=tail[2]; r->reverse_difference_step=tail[3];
    r->reverse_sum_step=tail[4]; r->sum_scale=tail[5];
    r->reverse_difference_scale=tail[6]; r->reverse_sum_scale=tail[7];
    r->difference_scale=tail[8];
}
static void make_rect(PharaohProjectionRecord *r,int32_t x,int32_t y,
                      int32_t a,int32_t b)
{
    PharaohGraphicsWindowRect rect;
    (void)pharaoh_graphics_window_rect_initialize(&rect,x,y,a,b);
    r->map_x=(uint32_t)rect.left; r->map_y=(uint32_t)rect.top;
    r->preserved_word_2=(uint32_t)rect.right;
    r->preserved_word_3=(uint32_t)rect.bottom;
}
PharaohPlacementBaseLive *pharaoh_placement_base_construct_live(
    const PharaohPlacementConstructLive *c, PharaohPlacementBaseLive *object)
{
    PharaohProjectionRecord temp;
    pharaoh_crt_ehvec_ctor(c->vector,&object->projection,0x34,1,
                           record_construct,record_destroy,0);
    object->vtable_word=c->base_vtable;
    seed_temporary(&temp,c->base_stack_tail);
    make_rect(&temp,0,0,1,7);
    pharaoh_projection_record_copy(&object->projection,&temp);
    record_destroy(0,&temp);
    for (unsigned i=0;i<3;i++) object->names[i]=c->base_names[i];
    object->projection_count=1; object->native_08=0;
    return object;
}
typedef struct HouseFrame {
    const PharaohPlacementConstructLive *c;
    PharaohPlacementHousesLive *object;
    int32_t stage;
    PharaohProjectionRecord temp;
} HouseFrame;
static void house_body(void *frame)
{
    HouseFrame *f=frame;
    const PharaohPlacementConstructLive *c=f->c;
    PharaohPlacementHousesLive *o=f->object;
    (void)pharaoh_placement_base_construct_live(c,&o->base);
    f->stage=0;
    pharaoh_crt_ehvec_ctor(c->vector,o->projection,0x34,2,
                          record_construct,record_destroy,0);
    f->stage=1;
    o->base.vtable_word=c->house_vtable;
    for(unsigned i=0;i<10;i++) o->names[i]=c->house_names[i];
    seed_temporary(&f->temp,c->house_stack_tail);
    make_rect(&f->temp,0,0,6,0);
    f->stage=2;
    pharaoh_projection_record_copy(&o->projection[0],&f->temp);
    f->stage=1;
    record_destroy(0,&f->temp);
    make_rect(&f->temp,2,6,1,1);
    f->stage=3;
    pharaoh_projection_record_copy(&o->projection[1],&f->temp);
    f->stage=1;
    record_destroy(0,&f->temp);
    o->base.projection_count=3;
}
static void house_cleanup(void *frame)
{
    HouseFrame *f=frame;
    /* 0x56B6EE/6F6 -> no-op temp destructor; 0x56B6D8 -> array;
       0x56B6D0 -> base destructor. Stage 2/3 both unwind to 1. */
    if(f->stage>=2) record_destroy(0,&f->temp);
    if(f->stage>=1) {
        f->stage=0;
        pharaoh_crt_ehvec_dtor(f->c->vector,f->object->projection,0x34,2,
                              record_destroy,0);
    }
    if(f->stage>=0) {
        f->stage=-1;
        f->object->base.vtable_word=f->c->base_vtable;
        pharaoh_crt_ehvec_dtor(f->c->vector,&f->object->base.projection,0x34,1,
                              record_destroy,0);
    }
}
PharaohPlacementHousesLive *pharaoh_placement_houses_construct_live(
    const PharaohPlacementConstructLive *c, PharaohPlacementHousesLive *object)
{
    HouseFrame f;
    f.c=c; f.object=object; f.stage=-1;
    c->guard->run(c->guard->user_data,house_body,house_cleanup,&f);
    return object;
}
