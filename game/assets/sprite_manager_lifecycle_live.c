#include "pharaoh/assets/sprite_manager_lifecycle_live.h"
/* Element constructor 0x005404E0, verified from PE. */
static void library_construct(void *context,void *element)
{
    PharaohSpriteManagerLibraryLive *r=element;
    (void)context;
    r->allocation_word=0; r->name_first_byte=0;
    r->native_cc28=0; r->native_cc2c=0; r->native_cc30=0;
}
/* Element destructor 0x00540500, verified from PE. */
static void library_destroy(void *context,void *element)
{
    const PharaohSpriteManagerLifecycleLive *c=context;
    PharaohSpriteManagerLibraryLive *r=element;
    if(r->allocation_word!=0) {
        c->release_allocation(c->user_data,r->allocation_word);
        r->allocation_word=0;
    }
    r->name_first_byte=0; r->native_cc28=0; r->native_cc2c=0; r->native_cc30=0;
}
typedef struct SpriteFrame {
    const PharaohSpriteManagerLifecycleLive *c;
    PharaohSpriteManagerLive *object;
    int32_t stage;
} SpriteFrame;
static void destroy_elements(SpriteFrame *f)
{
    f->stage=-1;
    pharaoh_crt_ehvec_dtor(f->c->vector,f->object->libraries,0xcc3c,30,
        library_destroy,(void *)f->c);
}
static void construct_body(void *frame)
{
    SpriteFrame *f=frame;
    pharaoh_crt_ehvec_ctor(f->c->vector,f->object->libraries,0xcc3c,30,
        library_construct,library_destroy,(void *)f->c);
    f->stage=0;
    f->object->alternate_pixel_word=0;
    f->object->scratch_pixel_word=0;
    f->c->reset_libraries(f->c->user_data,f->object);
}
static void destroy_body(void *frame)
{
    SpriteFrame *f=frame;
    f->c->reset_libraries(f->c->user_data,f->object);
    destroy_elements(f);
}
static void cleanup(void *frame)
{
    SpriteFrame *f=frame;
    /* Unwind handlers 0x0056B770 and 0x0056B7A0 destroy the full array. */
    if(f->stage==0) destroy_elements(f);
}
PharaohSpriteManagerLive *pharaoh_sprite_manager_construct_live(
    const PharaohSpriteManagerLifecycleLive *c, PharaohSpriteManagerLive *object)
{
    SpriteFrame f={c,object,-1};
    c->guard->run(c->guard->user_data,construct_body,cleanup,&f);
    return object;
}
void pharaoh_sprite_manager_destroy_live(
    const PharaohSpriteManagerLifecycleLive *c, PharaohSpriteManagerLive *object)
{
    SpriteFrame f={c,object,0};
    c->guard->run(c->guard->user_data,destroy_body,cleanup,&f);
}
