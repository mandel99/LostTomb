#include "runtime/SignalRaiseLive.h"
/* 00569C9A; handler tokens are resolved by the native ABI adapter. */
int32_t CrtRaiseLive(SignalRaiseContext *c,int32_t signal){
    uint32_t *slot;
    switch(signal){
    case 2:slot=c->handler2;break;
    case 15:slot=c->handler15;break;
    case 21:slot=c->handler21;break;
    case 22:slot=c->handler22;break;
    case 4:case 8:case 11:slot=&CrtSignalRecordFind(c->records,*c->recordCount,signal)->handler;break;
    default:return -1;
    }
    uint32_t handler=*slot;
    if(handler==1)return 0;
    if(!handler)c->terminate(c->user,3);
    uint32_t oldException=0;
    int32_t oldFpe=0;
    if(signal==4||signal==8||signal==11){oldException=*c->exceptionInfo;*c->exceptionInfo=0;}
    if(signal==8){
        oldFpe=*c->fpeCode;*c->fpeCode=0x8c;
        int32_t start=*c->fpeStart,end=(int32_t)((uint32_t)start+(uint32_t)*c->fpeCount);
        for(int32_t i=start;i<end;++i)c->records[i].handler=0;
        c->invokeTwo(c->user,handler,8,*c->fpeCode);
    }else{
        *slot=0;c->invokeOne(c->user,handler,signal);
    }
    if(signal==4||signal==8||signal==11)*c->exceptionInfo=oldException;
    if(signal==8)*c->fpeCode=oldFpe;
    return 0;
}
