#include "runtime/DestructorsLive.h"
typedef struct FloodFrame {
    FloodListsContext *c;
    FloodList *list;
} FloodFrame;
static void FloodBody(void *frame)
{
    FloodFrame *f=frame;
    FloodListClear(f->c,f->list);
}
static void FloodCleanup(void *frame)
{
    /* 56B670 calls 5404A0 on +0x10; its complete body is RET. */
    (void)frame;
}
void FloodListDestroyLive(FloodListsContext *c, FloodList *list,
    const LifecycleGuardLive *guard)
{
    FloodFrame f={c,list};
    guard->run(guard->userData,FloodBody,FloodCleanup,&f);
}
typedef struct SoundFrame {
    const SoundDestructorLive *c;
    SoundFileTable *receiver;
    int32_t stage;
} SoundFrame;
static void SoundBaseDestroy(SoundFrame *f)
{
    f->stage=-1;
    SoundFileTableDestroy(f->receiver,f->c->liveTableBytes,f->c->memory);
}
static void SoundBody(void *frame)
{
    SoundFrame *f=frame;
    (void)f->c->shutdown(f->c->userData,f->receiver);
    SoundBaseDestroy(f);
}
static void SoundCleanup(void *frame)
{
    SoundFrame *f=frame;
    /* 56E168: base destruction only while shutdown is outstanding. */
    if(f->stage==0) SoundBaseDestroy(f);
}
void SoundManagerDestroyLive(const SoundDestructorLive *c,
    SoundFileTable *receiver)
{
    SoundFrame f={c,receiver,0};
    c->guard->run(c->guard->userData,SoundBody,SoundCleanup,&f);
}
