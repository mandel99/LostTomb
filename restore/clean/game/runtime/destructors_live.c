#include "pharaoh/runtime/destructors_live.h"
typedef struct FloodFrame {
    PharaohFloodListsContext *c;
    PharaohFloodList *list;
} FloodFrame;
static void flood_body(void *frame)
{
    FloodFrame *f=frame;
    pharaoh_flood_list_clear(f->c,f->list);
}
static void flood_cleanup(void *frame)
{
    /* 56B670 calls 5404A0 on +0x10; its complete body is RET. */
    (void)frame;
}
void pharaoh_flood_list_destroy_live(PharaohFloodListsContext *c, PharaohFloodList *list,
    const PharaohLifecycleGuardLive *guard)
{
    FloodFrame f={c,list};
    guard->run(guard->user_data,flood_body,flood_cleanup,&f);
}
typedef struct SoundFrame {
    const PharaohSoundDestructorLive *c;
    PharaohSoundFileTable *receiver;
    int32_t stage;
} SoundFrame;
static void sound_base_destroy(SoundFrame *f)
{
    f->stage=-1;
    pharaoh_sound_file_table_destroy(f->receiver,f->c->live_table_bytes,f->c->memory);
}
static void sound_body(void *frame)
{
    SoundFrame *f=frame;
    (void)f->c->shutdown(f->c->user_data,f->receiver);
    sound_base_destroy(f);
}
static void sound_cleanup(void *frame)
{
    SoundFrame *f=frame;
    /* 56E168: base destruction only while shutdown is outstanding. */
    if(f->stage==0) sound_base_destroy(f);
}
void pharaoh_sound_manager_destroy_live(const PharaohSoundDestructorLive *c,
    PharaohSoundFileTable *receiver)
{
    SoundFrame f={c,receiver,0};
    c->guard->run(c->guard->user_data,sound_body,sound_cleanup,&f);
}
