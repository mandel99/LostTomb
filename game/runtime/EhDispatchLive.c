#include "runtime/EhDispatchLive.h"
#include "runtime/EhTryRangeLive.h"
#include <stddef.h>
uint32_t CrtInternalCxxFrameHandler(const EhSearchLive *c,
    CrtEhRecord *record, CrtEhRegistration *frame, void *context,
    void *dispatcher, const CrtEhFuncInfo *info, int32_t catchDepth,
    CrtEhRegistration *marker, uint32_t recursive){
    if(info->magic!=CrtEhMagic)CrtInconsistencyLive(c->control);
    if(record->flags&0x66u){
        if(info->maxState!=0&&catchDepth==0)CrtFrameUnwindToStateLive(c->control,frame,dispatcher,info,-1);
    }else if(info->tryBlockCount!=0){
        if(record->code==CrtEhExceptionCode&&record->magic>CrtEhMagic&&record->throwInfo->forwardCompat!=NULL){
            return record->throwInfo->forwardCompat(record,frame,context,dispatcher,info,catchDepth,marker,(uint8_t)recursive);
        }
        CrtFindHandlerLive(c,record,frame,context,dispatcher,info,(uint8_t)recursive,catchDepth,marker);
    }
    return 1;
}
void CrtCatchIt(const CrtEhControlLive *c, CrtEhRecord *record,
    CrtEhRegistration *frame, void *context, void *dispatcher,
    const CrtEhFuncInfo *info, const CrtEhHandlerType *handler,
    const CrtEhCatchableType *conversion, const CrtEhTryBlock *entry,
    int32_t catchDepth, CrtEhRegistration *marker){
    if(conversion)CrtBuildCatchObjectLive(c,record,(uint8_t *)(void *)(frame+1),handler,conversion); /* frame base follows the registration */
    c->host->unwindNestedFrames(c->host->context,marker?marker:frame,record);
    CrtFrameUnwindToStateLive(c,frame,dispatcher,info,entry->tryLow);
    frame->state=(int32_t)((uint32_t)entry->tryHigh+1u);
    void *target=CrtCallCatchBlockLive(c,record,frame,context,info,handler->handler,catchDepth,0x100u,(uint32_t *)frame-1);
    if(target)c->host->jumpToContinuation(c->host->context,target,frame);
}
void CrtFindForeignHandler(const CrtEhControlLive *c, CrtEhRecord *record,
    CrtEhRegistration *frame, void *context, void *dispatcher,
    const CrtEhFuncInfo *info, int32_t state, int32_t catchDepth,
    CrtEhRegistration *marker){
    if(*c->host->seTranslator&&c->host->callSeTranslator(c->host->context,record,frame,context,dispatcher,info,catchDepth,marker))return;
    uint32_t start,end;
    const CrtEhTryBlock *entry=CrtGetRangeOfTrys(c,info,catchDepth,state,&start,&end);
    for(;start<end;++start,++entry){
        if(entry->tryLow<=state&&state<=entry->tryHigh){
            /* Last handler is tested as a catch-all. Native requires nonempty handler table. */
            const CrtEhHandlerType *handler=entry->handlers+entry->catchCount-1;
            if(!handler->type||handler->type->name[0]=='\0')
                CrtCatchIt(c,record,frame,context,dispatcher,info,handler,NULL,entry,catchDepth,marker);
        }
    }
}
