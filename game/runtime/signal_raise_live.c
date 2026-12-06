#include "pharaoh/runtime/signal_raise_live.h"
/* 00569C9A; handler tokens are resolved by the native ABI adapter. */
int32_t pharaoh_crt_raise_live(PharaohSignalRaiseContext *c,int32_t signal){
    uint32_t *slot;
    switch(signal){
    case 2:slot=c->handler_2;break;
    case 15:slot=c->handler_15;break;
    case 21:slot=c->handler_21;break;
    case 22:slot=c->handler_22;break;
    case 4:case 8:case 11:slot=&pharaoh_crt_signal_record_find(c->records,*c->record_count,signal)->handler;break;
    default:return -1;
    }
    uint32_t handler=*slot;
    if(handler==1)return 0;
    if(!handler)c->terminate(c->user,3);
    uint32_t old_exception=0;
    int32_t old_fpe=0;
    if(signal==4||signal==8||signal==11){old_exception=*c->exception_info;*c->exception_info=0;}
    if(signal==8){
        old_fpe=*c->fpe_code;*c->fpe_code=0x8c;
        int32_t start=*c->fpe_start,end=(int32_t)((uint32_t)start+(uint32_t)*c->fpe_count);
        for(int32_t i=start;i<end;++i)c->records[i].handler=0;
        c->invoke_two(c->user,handler,8,*c->fpe_code);
    }else{
        *slot=0;c->invoke_one(c->user,handler,signal);
    }
    if(signal==4||signal==8||signal==11)*c->exception_info=old_exception;
    if(signal==8)*c->fpe_code=old_fpe;
    return 0;
}
