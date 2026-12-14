#pragma once
#include "runtime/CrtEhControlLive.h"
/* Existing clean name-record signature does not describe the native third
   pointer argument. Use the actual typed native handler/type/throw records. */
typedef struct EhSearchLive {
    const CrtEhControlLive *control;
    void *user;
    const CrtEhTryBlock *(*range)(void *,const CrtEhFuncInfo *,int32_t,int32_t,uint32_t *,uint32_t *); /* 0056172C */
    void (*catchIt)(void *,CrtEhRecord *,CrtEhRegistration *,void *,void *,const CrtEhFuncInfo *,const CrtEhHandlerType *,const CrtEhCatchableType *,const CrtEhTryBlock *,int32_t,CrtEhRegistration *,uint8_t); /* 0x00563C95 */
    void (*foreign)(void *,CrtEhRecord *,CrtEhRegistration *,void *,void *,const CrtEhFuncInfo *,int32_t,int32_t,CrtEhRegistration *); /* 0x00563ADC */
} EhSearchLive;
void CrtFindHandlerLive(const EhSearchLive *c,CrtEhRecord *r,CrtEhRegistration *frame,void *context,void *dispatcher,const CrtEhFuncInfo *info,uint8_t recursive,int32_t depth,CrtEhRegistration *marker); /* 00563935 */
/* destFrameBase is native registration + 0x0C; it may be a parent frame,
   not a local C object. Guard must perform native unwind/termination. */
void CrtBuildCatchObjectLive(const CrtEhControlLive *c,CrtEhRecord *r,uint8_t *destFrameBase,const CrtEhHandlerType *handler,const CrtEhCatchableType *conversion); /* 00563E46 */
