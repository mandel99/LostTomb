#include "pharaoh/runtime/crt_eh_search_live.h"
#include "pharaoh/runtime/crt_startup_leaves.h"
static int cpp_record(const PharaohCrtEhRecord *r) {
    return r->code==PHARAOH_CRT_EH_EXCEPTION_CODE && r->parameter_count==3 && r->magic==PHARAOH_CRT_EH_MAGIC;
}
/* 00563B84 semantics: comparison takes the throw-info attributes, not a
   scalar mask. Avoid a mismatched existing C prototype. */
static int matches(const PharaohCrtEhHandlerType *h,const PharaohCrtEhCatchableType *t,const PharaohCrtEhThrowInfo *info) {
    if(!h->type || !h->type->name[0]) return 1;
    if(h->type!=t->type && pharaoh_string_compare(h->type->name,t->type->name)!=0) return 0;
    if((t->properties&2u) && !(h->adjectives&8u)) return 0;
    if((info->attributes&1u) && !(h->adjectives&1u)) return 0;
    return !(info->attributes&2u) || (h->adjectives&2u);
}
void pharaoh_crt_find_handler_live(const PharaohEhSearchLive *c,PharaohCrtEhRecord *r,PharaohCrtEhRegistration *frame,void *context,void *dispatcher,const PharaohCrtEhFuncInfo *info,uint8_t recursive,int32_t depth,PharaohCrtEhRegistration *marker) {
    const PharaohCrtEhHost *host=c->control->host;
    int32_t state=frame->state;
    uint8_t rethrow=0;
    if(state < -1 || state>=info->max_state) pharaoh_crt_inconsistency_live(c->control);
    if(cpp_record(r) && !r->throw_info) {
        r=*host->current_exception;
        if(!r) return;
        context=*host->current_context;
        rethrow=1;
        if(!pharaoh_crt_validate_read(r,1)) pharaoh_crt_inconsistency_live(c->control);
        if(cpp_record(r) && !r->throw_info) pharaoh_crt_inconsistency_live(c->control);
    }
    if(!cpp_record(r)) {
        if(recursive) pharaoh_crt_terminate_live(c->control);
        else c->foreign(c->user,r,frame,context,dispatcher,info,state,depth,marker);
        return;
    }
    uint32_t first,last;
    const PharaohCrtEhTryBlock *entry=c->range(c->user,info,depth,state,&first,&last);
    for(;first<last;++first,++entry) {
        if(state<entry->try_low || state>entry->try_high) continue;
        const PharaohCrtEhHandlerType *handler=entry->handlers;
        int found=0;
        for(int32_t n=entry->catch_count;n>0 && !found;--n,++handler) {
            const PharaohCrtEhCatchableTypeArray *array=r->throw_info->catchable_types;
            /* Trailing variable-length native pointer array. */
            const PharaohCrtEhCatchableType *const *types=(const PharaohCrtEhCatchableType *const *)((const uint8_t *)array+offsetof(PharaohCrtEhCatchableTypeArray,types));
            for(int32_t k=array->count;k>0;--k,++types) {
                if(matches(handler,*types,r->throw_info)) {
                    c->catch_it(c->user,r,frame,context,dispatcher,info,handler,*types,entry,depth,marker,rethrow);
                    found=1;
                    break;
                }
            }
        }
    }
    if(recursive) pharaoh_crt_destruct_exception_object_live(c->control,r,1);
}
typedef struct CatchObjectFrame {
    const PharaohCrtEhControlLive *c;
    PharaohCrtEhRecord *r;
    uint8_t *destination;
    const PharaohCrtEhHandlerType *handler;
    const PharaohCrtEhCatchableType *conversion;
} CatchObjectFrame;
static void build_object(void *p) {
    CatchObjectFrame *f=p;
    const PharaohCrtEhCatchableType *t=f->conversion;
    const PharaohCrtEhHost *h=f->c->host;
    const int reference=(f->handler->adjectives&8u)!=0;
    const int simple=(t->properties&1u)!=0;
    const int constructor=!reference && !simple && t->copy_function!=NULL;
    if(!pharaoh_crt_validate_read(f->r->object,1) || !pharaoh_crt_validate_write(f->destination,1)) {
        pharaoh_crt_inconsistency_live(f->c); return;
    }
    if(reference) {
        uintptr_t v=(uintptr_t)f->r->object;
        pharaoh_memory_move_crt_00562880(f->destination,&v,sizeof(uintptr_t));
        v=pharaoh_crt_adjust_pointer_to_base(v,&t->this_displacement);
        pharaoh_memory_move_crt_00562880(f->destination,&v,sizeof(uintptr_t));
    } else if(simple) {
        pharaoh_memory_move_crt_00562880(f->destination,f->r->object,(uint32_t)t->size_or_offset);
        if(t->size_or_offset==4) {
            uint32_t v;
            pharaoh_memory_move_crt_00562880(&v,f->destination,4);
            if(v) {
                v=(uint32_t)pharaoh_crt_adjust_pointer_to_base(v,&t->this_displacement);
                pharaoh_memory_move_crt_00562880(f->destination,&v,4);
            }
        }
    } else if(!constructor) {
        uint32_t n=(uint32_t)t->size_or_offset;
        uintptr_t v=pharaoh_crt_adjust_pointer_to_base((uintptr_t)f->r->object,&t->this_displacement);
        pharaoh_memory_move_crt_00562880(f->destination,(const void *)v,n);
    } else {
        /* Native validates execution address before reloading the object and copy function. */
        if(!pharaoh_crt_validate_execute((void (*)(void))t->copy_function)) {
            pharaoh_crt_inconsistency_live(f->c); return;
        }
        const int virtual_base=(t->properties&4u)!=0;
        uintptr_t v=pharaoh_crt_adjust_pointer_to_base((uintptr_t)f->r->object,&t->this_displacement);
        if(virtual_base) h->call_member2(h->context,f->destination,t->copy_function,v,1);
        else h->call_member1(h->context,f->destination,t->copy_function,v);
    }
}
static int32_t accept(void *p,const PharaohCrtEhRecord *r) {(void)p;(void)r;return 1;}
static void terminate_catch(void *p) {pharaoh_crt_terminate_live(((CatchObjectFrame *)p)->c);}
void pharaoh_crt_build_catch_object_live(const PharaohCrtEhControlLive *c,PharaohCrtEhRecord *r,uint8_t *dest_frame_base,const PharaohCrtEhHandlerType *handler,const PharaohCrtEhCatchableType *conversion) {
    if(!handler->type || !handler->type->name[0] || !handler->catch_object_displacement) return;
    CatchObjectFrame f={c,r,dest_frame_base+handler->catch_object_displacement,handler,conversion};
    c->guard->run(c->guard->user_data,build_object,accept,terminate_catch,NULL,&f);
}
