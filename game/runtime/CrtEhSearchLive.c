#include "runtime/CrtEhSearchLive.h"
#include "runtime/CrtStartupLeaves.h"
static int CppRecord(const CrtEhRecord *r) {
    return r->code==CrtEhExceptionCode && r->parameterCount==3 && r->magic==CrtEhMagic;
}
/* 00563B84 semantics: comparison takes the throw-info attributes, not a
   scalar mask. Avoid a mismatched existing C prototype. */
static int Matches(const CrtEhHandlerType *h,const CrtEhCatchableType *t,const CrtEhThrowInfo *info) {
    if(!h->type || !h->type->name[0]) return 1;
    if(h->type!=t->type && StringCompare(h->type->name,t->type->name)!=0) return 0;
    if((t->properties&2u) && !(h->adjectives&8u)) return 0;
    if((info->attributes&1u) && !(h->adjectives&1u)) return 0;
    return !(info->attributes&2u) || (h->adjectives&2u);
}
void CrtFindHandlerLive(const EhSearchLive *c,CrtEhRecord *r,CrtEhRegistration *frame,void *context,void *dispatcher,const CrtEhFuncInfo *info,uint8_t recursive,int32_t depth,CrtEhRegistration *marker) {
    const CrtEhHost *host=c->control->host;
    int32_t state=frame->state;
    uint8_t rethrow=0;
    if(state < -1 || state>=info->maxState) CrtInconsistencyLive(c->control);
    if(CppRecord(r) && !r->throwInfo) {
        r=*host->currentException;
        if(!r) return;
        context=*host->currentContext;
        rethrow=1;
        if(!CrtValidateRead(r,1)) CrtInconsistencyLive(c->control);
        if(CppRecord(r) && !r->throwInfo) CrtInconsistencyLive(c->control);
    }
    if(!CppRecord(r)) {
        if(recursive) CrtTerminateLive(c->control);
        else c->foreign(c->user,r,frame,context,dispatcher,info,state,depth,marker);
        return;
    }
    uint32_t first,last;
    const CrtEhTryBlock *entry=c->range(c->user,info,depth,state,&first,&last);
    for(;first<last;++first,++entry) {
        if(state<entry->tryLow || state>entry->tryHigh) continue;
        const CrtEhHandlerType *handler=entry->handlers;
        int found=0;
        for(int32_t n=entry->catchCount;n>0 && !found;--n,++handler) {
            const CrtEhCatchableTypeArray *array=r->throwInfo->catchableTypes;
            /* Trailing variable-length native pointer array. */
            const CrtEhCatchableType *const *types=(const CrtEhCatchableType *const *)((const uint8_t *)array+offsetof(CrtEhCatchableTypeArray,types));
            for(int32_t k=array->count;k>0;--k,++types) {
                if(Matches(handler,*types,r->throwInfo)) {
                    c->catchIt(c->user,r,frame,context,dispatcher,info,handler,*types,entry,depth,marker,rethrow);
                    found=1;
                    break;
                }
            }
        }
    }
    if(recursive) CrtDestructExceptionObjectLive(c->control,r,1);
}
typedef struct CatchObjectFrame {
    const CrtEhControlLive *c;
    CrtEhRecord *r;
    uint8_t *destination;
    const CrtEhHandlerType *handler;
    const CrtEhCatchableType *conversion;
} CatchObjectFrame;
static void BuildObject(void *p) {
    CatchObjectFrame *f=p;
    const CrtEhCatchableType *t=f->conversion;
    const CrtEhHost *h=f->c->host;
    const int reference=(f->handler->adjectives&8u)!=0;
    const int simple=(t->properties&1u)!=0;
    const int constructor=!reference && !simple && t->copyFunction!=NULL;
    if(!CrtValidateRead(f->r->object,1) || !CrtValidateWrite(f->destination,1)) {
        CrtInconsistencyLive(f->c); return;
    }
    if(reference) {
        uintptr_t v=(uintptr_t)f->r->object;
        MemoryMoveCrt00562880(f->destination,&v,sizeof(uintptr_t));
        v=CrtAdjustPointerToBase(v,&t->thisDisplacement);
        MemoryMoveCrt00562880(f->destination,&v,sizeof(uintptr_t));
    } else if(simple) {
        MemoryMoveCrt00562880(f->destination,f->r->object,(uint32_t)t->sizeOrOffset);
        if(t->sizeOrOffset==4) {
            uint32_t v;
            MemoryMoveCrt00562880(&v,f->destination,4);
            if(v) {
                v=(uint32_t)CrtAdjustPointerToBase(v,&t->thisDisplacement);
                MemoryMoveCrt00562880(f->destination,&v,4);
            }
        }
    } else if(!constructor) {
        uint32_t n=(uint32_t)t->sizeOrOffset;
        uintptr_t v=CrtAdjustPointerToBase((uintptr_t)f->r->object,&t->thisDisplacement);
        MemoryMoveCrt00562880(f->destination,(const void *)v,n);
    } else {
        /* Native validates execution address before reloading the object and copy function. */
        if(!CrtValidateExecute((void (*)(void))t->copyFunction)) {
            CrtInconsistencyLive(f->c); return;
        }
        const int virtualBase=(t->properties&4u)!=0;
        uintptr_t v=CrtAdjustPointerToBase((uintptr_t)f->r->object,&t->thisDisplacement);
        if(virtualBase) h->callMember2(h->context,f->destination,t->copyFunction,v,1);
        else h->callMember1(h->context,f->destination,t->copyFunction,v);
    }
}
static int32_t Accept(void *p,const CrtEhRecord *r) {(void)p;(void)r;return 1;}
static void TerminateCatch(void *p) {CrtTerminateLive(((CatchObjectFrame *)p)->c);}
void CrtBuildCatchObjectLive(const CrtEhControlLive *c,CrtEhRecord *r,uint8_t *destFrameBase,const CrtEhHandlerType *handler,const CrtEhCatchableType *conversion) {
    if(!handler->type || !handler->type->name[0] || !handler->catchObjectDisplacement) return;
    CatchObjectFrame f={c,r,destFrameBase+handler->catchObjectDisplacement,handler,conversion};
    c->guard->run(c->guard->userData,BuildObject,Accept,TerminateCatch,NULL,&f);
}
