#include "assets/SpriteManagerLifecycleLive.h"
/* Element constructor 0x005404E0, verified from PE. */
static void LibraryConstruct(void *context,void *element)
{
    SpriteManagerLibraryLive *r=element;
    (void)context;
    r->allocationWord=0; r->nameFirstByte=0;
    r->nativeCc28=0; r->nativeCc2c=0; r->nativeCc30=0;
}
/* Element destructor 0x00540500, verified from PE. */
static void LibraryDestroy(void *context,void *element)
{
    const SpriteManagerLifecycleLive *c=context;
    SpriteManagerLibraryLive *r=element;
    if(r->allocationWord!=0) {
        c->releaseAllocation(c->userData,r->allocationWord);
        r->allocationWord=0;
    }
    r->nameFirstByte=0; r->nativeCc28=0; r->nativeCc2c=0; r->nativeCc30=0;
}
typedef struct SpriteFrame {
    const SpriteManagerLifecycleLive *c;
    SpriteManagerLive *object;
    int32_t stage;
} SpriteFrame;
static void DestroyElements(SpriteFrame *f)
{
    f->stage=-1;
    CrtEhvecDtor(f->c->vector,f->object->libraries,0xcc3c,30,
        LibraryDestroy,(void *)f->c);
}
static void ConstructBody(void *frame)
{
    SpriteFrame *f=frame;
    CrtEhvecCtor(f->c->vector,f->object->libraries,0xcc3c,30,
        LibraryConstruct,LibraryDestroy,(void *)f->c);
    f->stage=0;
    f->object->alternatePixelWord=0;
    f->object->scratchPixelWord=0;
    f->c->resetLibraries(f->c->userData,f->object);
}
static void DestroyBody(void *frame)
{
    SpriteFrame *f=frame;
    f->c->resetLibraries(f->c->userData,f->object);
    DestroyElements(f);
}
static void Cleanup(void *frame)
{
    SpriteFrame *f=frame;
    /* Unwind handlers 0x0056B770 and 0x0056B7A0 destroy the full array. */
    if(f->stage==0) DestroyElements(f);
}
SpriteManagerLive *SpriteManagerConstructLive(
    const SpriteManagerLifecycleLive *c, SpriteManagerLive *object)
{
    SpriteFrame f={c,object,-1};
    c->guard->run(c->guard->userData,ConstructBody,Cleanup,&f);
    return object;
}
void SpriteManagerDestroyLive(
    const SpriteManagerLifecycleLive *c, SpriteManagerLive *object)
{
    SpriteFrame f={c,object,0};
    c->guard->run(c->guard->userData,DestroyBody,Cleanup,&f);
}
