#include "pharaoh/runtime/exception_filter_live.h"
#include "pharaoh/runtime/crt_startup_leaves.h"
/* 0056870B. The native tail jump to terminate has no ordinary return. */
int32_t pharaoh_crt_unhandled_exception_filter_live(const PharaohUnhandledFilterLive *c,PharaohUnhandledExceptionPointers *p){
    const PharaohCrtEhRecord *r=p->record;
    if(r->code==PHARAOH_CRT_EH_EXCEPTION_CODE && r->parameter_count==3 && r->magic==PHARAOH_CRT_EH_MAGIC)
        return c->terminate(c->user);
    PharaohUnhandledExceptionFilter f=*c->previous;
    if(f && pharaoh_crt_validate_execute((void (*)(void))f))return (*c->previous)(p);
    return 0;
}

/* Batch 20: 0x005677B8 */
int32_t pharaoh_crt_exception_filter_live(const PharaohExceptionFilterLive *c,uint32_t code,uint32_t info){
    PharaohCrtSignalLookupRecord *r=pharaoh_crt_signal_lookup_record_find(c->records,*c->record_count,(int32_t)code);
    if(!r||!r->value_b)return c->unhandled(c->user,info);
    uint32_t handler=r->value_b;
    if(handler==5){r->value_b=0;return 1;}
    if(handler==1)return -1;
    uint32_t old=*c->exception_info;*c->exception_info=info;
    if(r->value_a==8){
        int32_t start=*c->fpe_start,end=(int32_t)((uint32_t)start+(uint32_t)*c->fpe_count);
        for(int32_t i=start;i<end;++i)c->records[i].value_b=0;
        int32_t saved=*c->fpe_code;
        switch((uint32_t)r->key){
        case 0xc000008e:*c->fpe_code=0x83;break;
        case 0xc0000090:*c->fpe_code=0x81;break;
        case 0xc0000091:*c->fpe_code=0x84;break;
        case 0xc0000093:*c->fpe_code=0x85;break;
        case 0xc000008d:*c->fpe_code=0x82;break;
        case 0xc000008f:*c->fpe_code=0x86;break;
        case 0xc0000092:*c->fpe_code=0x8a;break;
        default:break;
        }
        c->invoke_two(c->user,handler,8,*c->fpe_code);*c->fpe_code=saved;
    }else {int32_t sig=(int32_t)r->value_a;r->value_b=0;c->invoke_one(c->user,handler,sig);}
    *c->exception_info=old;return -1;
}
