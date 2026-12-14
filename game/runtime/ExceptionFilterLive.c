#include "runtime/ExceptionFilterLive.h"
#include "runtime/CrtStartupLeaves.h"
/* 0056870B. The native tail jump to terminate has no ordinary return. */
int32_t CrtUnhandledExceptionFilterLive(const UnhandledFilterLive *c,UnhandledExceptionPointers *p){
    const CrtEhRecord *r=p->record;
    if(r->code==CrtEhExceptionCode && r->parameterCount==3 && r->magic==CrtEhMagic)
        return c->terminate(c->user);
    UnhandledExceptionFilter f=*c->previous;
    if(f && CrtValidateExecute((void (*)(void))f))return (*c->previous)(p);
    return 0;
}

/* Batch 20: 0x005677B8 */
int32_t CrtExceptionFilterLive(const ExceptionFilterLive *c,uint32_t code,uint32_t info){
    CrtSignalLookupRecord *r=CrtSignalLookupRecordFind(c->records,*c->recordCount,(int32_t)code);
    if(!r||!r->valueB)return c->unhandled(c->user,info);
    uint32_t handler=r->valueB;
    if(handler==5){r->valueB=0;return 1;}
    if(handler==1)return -1;
    uint32_t old=*c->exceptionInfo;*c->exceptionInfo=info;
    if(r->valueA==8){
        int32_t start=*c->fpeStart,end=(int32_t)((uint32_t)start+(uint32_t)*c->fpeCount);
        for(int32_t i=start;i<end;++i)c->records[i].valueB=0;
        int32_t saved=*c->fpeCode;
        switch((uint32_t)r->key){
        case 0xc000008e:*c->fpeCode=0x83;break;
        case 0xc0000090:*c->fpeCode=0x81;break;
        case 0xc0000091:*c->fpeCode=0x84;break;
        case 0xc0000093:*c->fpeCode=0x85;break;
        case 0xc000008d:*c->fpeCode=0x82;break;
        case 0xc000008f:*c->fpeCode=0x86;break;
        case 0xc0000092:*c->fpeCode=0x8a;break;
        default:break;
        }
        c->invokeTwo(c->user,handler,8,*c->fpeCode);*c->fpeCode=saved;
    }else {int32_t sig=(int32_t)r->valueA;r->valueB=0;c->invokeOne(c->user,handler,sig);}
    *c->exceptionInfo=old;return -1;
}
