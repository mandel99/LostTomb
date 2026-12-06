#include "pharaoh/runtime/eh_dispatch_live.h"
#include <stddef.h>
uint32_t pharaoh_crt_internal_cxx_frame_handler(const PharaohCrtEhHost *host,
    PharaohCrtEhRecord *record, PharaohCrtEhRegistration *frame, void *context,
    void *dispatcher, const PharaohCrtEhFuncInfo *info, int32_t catch_depth,
    PharaohCrtEhRegistration *marker, uint32_t recursive){
    if(info->magic!=PHARAOH_CRT_EH_MAGIC)pharaoh_crt_inconsistency(host);
    if(record->flags&0x66u){
        if(info->max_state!=0&&catch_depth==0)pharaoh_crt_frame_unwind_to_state(host,frame,dispatcher,info,-1);
    }else if(info->try_block_count!=0){
        if(record->code==PHARAOH_CRT_EH_EXCEPTION_CODE&&record->magic>PHARAOH_CRT_EH_MAGIC&&record->throw_info->forward_compat!=NULL){
            return record->throw_info->forward_compat(record,frame,context,dispatcher,info,catch_depth,marker,(uint8_t)recursive);
        }
        pharaoh_crt_find_handler(host,record,frame,context,dispatcher,info,(uint8_t)recursive,catch_depth,marker);
    }
    return 1;
}
void pharaoh_crt_catch_it(const PharaohCrtEhHost *host, PharaohCrtEhRecord *record,
    PharaohCrtEhRegistration *frame, void *context, void *dispatcher,
    const PharaohCrtEhFuncInfo *info, const PharaohCrtEhHandlerType *handler,
    const PharaohCrtEhCatchableType *conversion, const PharaohCrtEhTryBlock *entry,
    int32_t catch_depth, PharaohCrtEhRegistration *marker){
    if(conversion)pharaoh_crt_build_catch_object(host,record,frame,handler,conversion);
    host->unwind_nested_frames(host->context,marker?marker:frame,record);
    pharaoh_crt_frame_unwind_to_state(host,frame,dispatcher,info,entry->try_low);
    frame->state=(int32_t)((uint32_t)entry->try_high+1u);
    void *target=pharaoh_crt_call_catch_block(host,record,frame,context,info,handler->handler,catch_depth,0x100u);
    if(target)host->jump_to_continuation(host->context,target,frame);
}
void pharaoh_crt_find_foreign_handler(const PharaohCrtEhHost *host, PharaohCrtEhRecord *record,
    PharaohCrtEhRegistration *frame, void *context, void *dispatcher,
    const PharaohCrtEhFuncInfo *info, int32_t state, int32_t catch_depth,
    PharaohCrtEhRegistration *marker){
    if(*host->se_translator&&host->call_se_translator(host->context,record,frame,context,dispatcher,info,catch_depth,marker))return;
    uint32_t start,end;
    const PharaohCrtEhTryBlock *entry=pharaoh_crt_get_range_of_trys(host,info,catch_depth,state,&start,&end);
    for(;start<end;++start,++entry){
        if(entry->try_low<=state&&state<=entry->try_high){
            /* Last handler is tested as a catch-all. Native requires nonempty handler table. */
            const PharaohCrtEhHandlerType *handler=entry->handlers+entry->catch_count-1;
            if(!handler->type||handler->type->name[0]=='\0')
                pharaoh_crt_catch_it(host,record,frame,context,dispatcher,info,handler,NULL,entry,catch_depth,marker);
        }
    }
}
