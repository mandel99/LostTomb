#include "pharaoh/runtime/crt_eh_control_live.h"

typedef struct FatalFrame {
    const PharaohCrtEhControlLive *c;
    void (*callback)(void);
    int inconsistency;
} FatalFrame;
static void fatal_body(void *p) {
    FatalFrame *f=p;
    f->callback();
}
static int32_t accept_all(void *p,const PharaohCrtEhRecord *r) {
    (void)p; (void)r; return 1;
}
static void fatal_finish(void *p) {
    FatalFrame *f=p;
    if(f->inconsistency) pharaoh_crt_terminate_live(f->c);
    else f->c->host->abort(f->c->host->context);
}
static void fatal_outer_body(void *p) {
    FatalFrame *f=p;
    const PharaohEhGuardLive *g=f->c->guard;
    const PharaohCrtEhHost *h=f->c->host;
    f->callback=f->inconsistency?*h->inconsistency_handler:*h->terminate_handler;
    if(f->callback) g->run(g->user_data,fatal_body,accept_all,NULL,NULL,f);
}
static void fatal_run(const PharaohCrtEhControlLive *c,int inconsistency) {
    FatalFrame f={c,NULL,inconsistency};
    const PharaohEhGuardLive *g=c->guard;
    g->run(g->user_data,fatal_outer_body,NULL,NULL,fatal_finish,&f);
}
/* 005637EE: callback is guarded by catch-all; abort is outer finally. */
void pharaoh_crt_terminate_live(const PharaohCrtEhControlLive *c) { fatal_run(c,0); }
/* 00563844: same two scopes; outer finally calls terminate. */
void pharaoh_crt_inconsistency_live(const PharaohCrtEhControlLive *c) { fatal_run(c,1); }

typedef struct DestroyFrame {
    const PharaohCrtEhControlLive *c;
    void *object,*function;
    uint8_t throw_not_allowed;
} DestroyFrame;
static void destroy_body(void *p) {
    DestroyFrame *f=p;
    const PharaohCrtEhHost *h=f->c->host;
    h->call_member0(h->context,f->object,f->function);
}
static int32_t destroy_filter(void *p,const PharaohCrtEhRecord *r) {
    (void)r; return ((DestroyFrame *)p)->throw_not_allowed!=0;
}
static void destroy_caught(void *p) {
    pharaoh_crt_terminate_live(((DestroyFrame *)p)->c);
}
/* 0056400A: throw_info is assumed nonnull for a nonnull record, as in PE. */
void pharaoh_crt_destruct_exception_object_live(const PharaohCrtEhControlLive *c,
    PharaohCrtEhRecord *record,uint8_t throw_not_allowed) {
    if(record && record->throw_info->unwind_function) {
        DestroyFrame f={c,record->object,record->throw_info->unwind_function,throw_not_allowed};
        const PharaohEhGuardLive *g=c->guard;
        /* Native accepted handler is nonreturning; invoke it in the handler,
           after global unwind, not inside the filter. */
        g->run(g->user_data,destroy_body,destroy_filter,destroy_caught,NULL,&f);
    }
}

typedef struct UnwindFrame {
    const PharaohCrtEhControlLive *c;
    PharaohCrtEhRegistration *frame;
    const PharaohCrtEhFuncInfo *info;
    int32_t state;
} UnwindFrame;
static void unwind_body(void *p) {
    UnwindFrame *f=p;
    const PharaohCrtEhHost *h=f->c->host;
    void *action=f->info->unwind_map[f->state].action;
    if(action) h->call_setting_frame(h->context,action,f->frame,0x103);
}
static int32_t unwind_filter(void *p,const PharaohCrtEhRecord *r) {
    if(r->code==PHARAOH_CRT_EH_EXCEPTION_CODE)
        pharaoh_crt_terminate_live(((UnwindFrame *)p)->c);
    return 0;
}
/* 00563BE1: state is local until target reached; reread map after each action. */
void pharaoh_crt_frame_unwind_to_state_live(const PharaohCrtEhControlLive *c,
    PharaohCrtEhRegistration *frame,void *dispatcher,const PharaohCrtEhFuncInfo *info,
    int32_t target_state) {
    UnwindFrame f={c,frame,info,frame->state};
    const PharaohEhGuardLive *g=c->guard;
    (void)dispatcher;
    while(f.state!=target_state) {
        if(f.state<0 || f.state>=info->max_state) pharaoh_crt_inconsistency_live(c);
        g->run(g->user_data,unwind_body,unwind_filter,NULL,NULL,&f);
        f.state=info->unwind_map[f.state].to_state;
    }
    frame->state=f.state;
}

typedef struct CatchFrame {
    const PharaohCrtEhControlLive *c;
    PharaohCrtEhRecord *record,*saved_record;
    PharaohCrtEhRegistration *frame;
    void *saved_context,*handler,*result;
    const PharaohCrtEhFuncInfo *info;
    int32_t depth;
    uint32_t code,*prefix,saved_prefix;
} CatchFrame;
static void catch_body(void *p) {
    CatchFrame *f=p;
    const PharaohCrtEhHost *h=f->c->host;
    f->result=h->call_catch_block2(h->context,f->frame,f->info,f->handler,f->depth,f->code);
}
static int32_t rethrow_filter(void *p,const PharaohCrtEhRecord *r) {
    (void)p;
    return r->code==PHARAOH_CRT_EH_EXCEPTION_CODE && r->parameter_count==3 &&
        r->magic==PHARAOH_CRT_EH_MAGIC && !r->throw_info;
}
static void catch_rethrow(void *p) { ((CatchFrame *)p)->result=NULL; }
static void catch_finish(void *p) {
    CatchFrame *f=p;
    const PharaohCrtEhHost *h=f->c->host;
    *f->prefix=f->saved_prefix;
    *h->current_exception=f->saved_record;
    *h->current_context=f->saved_context;
    if(f->record->code==PHARAOH_CRT_EH_EXCEPTION_CODE && f->record->parameter_count==3 &&
       f->record->magic==PHARAOH_CRT_EH_MAGIC && f->result) {
        int32_t abnormal=pharaoh_crt_abnormal_termination(
            f->c->current_unwind_guard(h->context),UINT32_C(0x005617C8));
        pharaoh_crt_destruct_exception_object_live(f->c,f->record,(uint8_t)abnormal);
    }
}
/* 00563D10: restore prefix, exception and context on both normal/exceptional exit.
   Native initializes result to handler; recognized rethrow clears it before finally. */
void *pharaoh_crt_call_catch_block_live(const PharaohCrtEhControlLive *c,
    PharaohCrtEhRecord *record,PharaohCrtEhRegistration *frame,void *exception_context,
    const PharaohCrtEhFuncInfo *info,void *handler,int32_t catch_depth,uint32_t code,
    uint32_t *prefix_word) {
    const PharaohCrtEhHost *h=c->host;
    const PharaohEhGuardLive *g=c->guard;
    CatchFrame f={c,record,*h->current_exception,frame,*h->current_context,handler,handler,
                  info,catch_depth,code,prefix_word,*prefix_word};
    *h->current_exception=record;
    *h->current_context=exception_context;
    /* Outer finally; inner scope catches only the native rethrow record. */
    g->run(g->user_data,catch_body,rethrow_filter,catch_rethrow,catch_finish,&f);
    return f.result;
}
