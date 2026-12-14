#include "runtime/CrtEhControlLive.h"

typedef struct FatalFrame {
    const CrtEhControlLive *c;
    void (*callback)(void);
    int inconsistency;
} FatalFrame;
static void FatalBody(void *p) {
    FatalFrame *f=p;
    f->callback();
}
static int32_t AcceptAll(void *p,const CrtEhRecord *r) {
    (void)p; (void)r; return 1;
}
static void FatalFinish(void *p) {
    FatalFrame *f=p;
    if(f->inconsistency) CrtTerminateLive(f->c);
    else f->c->host->abort(f->c->host->context);
}
static void FatalOuterBody(void *p) {
    FatalFrame *f=p;
    const EhGuardLive *g=f->c->guard;
    const CrtEhHost *h=f->c->host;
    f->callback=f->inconsistency?*h->inconsistencyHandler:*h->terminateHandler;
    if(f->callback) g->run(g->userData,FatalBody,AcceptAll,NULL,NULL,f);
}
static void FatalRun(const CrtEhControlLive *c,int inconsistency) {
    FatalFrame f={c,NULL,inconsistency};
    const EhGuardLive *g=c->guard;
    g->run(g->userData,FatalOuterBody,NULL,NULL,FatalFinish,&f);
}
/* 005637EE: callback is guarded by catch-all; abort is outer finally. */
void CrtTerminateLive(const CrtEhControlLive *c) { FatalRun(c,0); }
/* 00563844: same two scopes; outer finally calls terminate. */
void CrtInconsistencyLive(const CrtEhControlLive *c) { FatalRun(c,1); }

typedef struct DestroyFrame {
    const CrtEhControlLive *c;
    void *object,*function;
    uint8_t throwNotAllowed;
} DestroyFrame;
static void DestroyBody(void *p) {
    DestroyFrame *f=p;
    const CrtEhHost *h=f->c->host;
    h->callMember0(h->context,f->object,f->function);
}
static int32_t DestroyFilter(void *p,const CrtEhRecord *r) {
    (void)r; return ((DestroyFrame *)p)->throwNotAllowed!=0;
}
static void DestroyCaught(void *p) {
    CrtTerminateLive(((DestroyFrame *)p)->c);
}
/* 0056400A: throwInfo is assumed nonnull for a nonnull record, as in PE. */
void CrtDestructExceptionObjectLive(const CrtEhControlLive *c,
    CrtEhRecord *record,uint8_t throwNotAllowed) {
    if(record && record->throwInfo->unwindFunction) {
        DestroyFrame f={c,record->object,record->throwInfo->unwindFunction,throwNotAllowed};
        const EhGuardLive *g=c->guard;
        /* Native accepted handler is nonreturning; invoke it in the handler,
           after global unwind, not inside the filter. */
        g->run(g->userData,DestroyBody,DestroyFilter,DestroyCaught,NULL,&f);
    }
}

typedef struct UnwindFrame {
    const CrtEhControlLive *c;
    CrtEhRegistration *frame;
    const CrtEhFuncInfo *info;
    int32_t state;
} UnwindFrame;
static void UnwindBody(void *p) {
    UnwindFrame *f=p;
    const CrtEhHost *h=f->c->host;
    void *action=f->info->unwindMap[f->state].action;
    if(action) h->callSettingFrame(h->context,action,f->frame,0x103);
}
static int32_t UnwindFilter(void *p,const CrtEhRecord *r) {
    if(r->code==CrtEhExceptionCode)
        CrtTerminateLive(((UnwindFrame *)p)->c);
    return 0;
}
/* 00563BE1: state is local until target reached; reread map after each action. */
void CrtFrameUnwindToStateLive(const CrtEhControlLive *c,
    CrtEhRegistration *frame,void *dispatcher,const CrtEhFuncInfo *info,
    int32_t targetState) {
    UnwindFrame f={c,frame,info,frame->state};
    const EhGuardLive *g=c->guard;
    (void)dispatcher;
    while(f.state!=targetState) {
        if(f.state<0 || f.state>=info->maxState) CrtInconsistencyLive(c);
        g->run(g->userData,UnwindBody,UnwindFilter,NULL,NULL,&f);
        f.state=info->unwindMap[f.state].toState;
    }
    frame->state=f.state;
}

typedef struct CatchFrame {
    const CrtEhControlLive *c;
    CrtEhRecord *record,*savedRecord;
    CrtEhRegistration *frame;
    void *savedContext,*handler,*result;
    const CrtEhFuncInfo *info;
    int32_t depth;
    uint32_t code,*prefix,savedPrefix;
} CatchFrame;
static void CatchBody(void *p) {
    CatchFrame *f=p;
    const CrtEhHost *h=f->c->host;
    f->result=h->callCatchBlock2(h->context,f->frame,f->info,f->handler,f->depth,f->code);
}
static int32_t RethrowFilter(void *p,const CrtEhRecord *r) {
    (void)p;
    return r->code==CrtEhExceptionCode && r->parameterCount==3 &&
        r->magic==CrtEhMagic && !r->throwInfo;
}
static void CatchRethrow(void *p) { ((CatchFrame *)p)->result=NULL; }
static void CatchFinish(void *p) {
    CatchFrame *f=p;
    const CrtEhHost *h=f->c->host;
    *f->prefix=f->savedPrefix;
    *h->currentException=f->savedRecord;
    *h->currentContext=f->savedContext;
    if(f->record->code==CrtEhExceptionCode && f->record->parameterCount==3 &&
       f->record->magic==CrtEhMagic && f->result) {
        int32_t abnormal=CrtAbnormalTermination(
            f->c->currentUnwindGuard(h->context),UINT32_C(0x005617C8));
        CrtDestructExceptionObjectLive(f->c,f->record,(uint8_t)abnormal);
    }
}
/* 00563D10: restore prefix, exception and context on both normal/exceptional exit.
   Native initializes result to handler; recognized rethrow clears it before finally. */
void *CrtCallCatchBlockLive(const CrtEhControlLive *c,
    CrtEhRecord *record,CrtEhRegistration *frame,void *exceptionContext,
    const CrtEhFuncInfo *info,void *handler,int32_t catchDepth,uint32_t code,
    uint32_t *prefixWord) {
    const CrtEhHost *h=c->host;
    const EhGuardLive *g=c->guard;
    CatchFrame f={c,record,*h->currentException,frame,*h->currentContext,handler,handler,
                  info,catchDepth,code,prefixWord,*prefixWord};
    *h->currentException=record;
    *h->currentContext=exceptionContext;
    /* Outer finally; inner scope catches only the native rethrow record. */
    g->run(g->userData,CatchBody,RethrowFilter,CatchRethrow,CatchFinish,&f);
    return f.result;
}
