#pragma once
#include <stddef.h>
#include "runtime/CrtCxxEh.h"
/* Host implements native SEH search/unwind, not a C longjmp substitute.
 * run: call body; on normal completion call unwind once (finally), if nonnull,
 * before removing the native registration. On exception evaluate
 * filter (NULL means continue search), perform native global unwind, then
 * before_local_unwind for a locally accepted exception, then unwind exactly
 * once (also on outward propagation). The scope filter is inactive during
 * finally; preserve the true native unwind context throughout that action. Return 0 on normal completion, 1 on local acceptance; never
 * return on outward propagation. Filters may themselves terminate. For local acceptance
 * the native scope's handler executes before its local finally. */
typedef void (*EhActionLive)(void *);
typedef int32_t (*EhFilterLive)(void *,const CrtEhRecord *);
typedef struct EhGuardLive {
    void *userData;
    int32_t (*run)(void *,EhActionLive,EhFilterLive,
                EhActionLive,EhActionLive,void *);
} EhGuardLive;
typedef struct CrtEhControlLive {
    const CrtEhHost *host;
    const EhGuardLive *guard;
    /* Binding to the active native unwind record (fs:[0]) for 00561852.
       Host must present the real 32-bit registration, not a synthesized flag. */
    const CrtUnwindGuard *(*currentUnwindGuard)(void *);
} CrtEhControlLive;
/* The abort binding never returns. These two functions likewise never return
   with a conforming native host. */
void CrtTerminateLive(const CrtEhControlLive *c); /* 005637EE */
void CrtInconsistencyLive(const CrtEhControlLive *c); /* 00563844 */
void CrtDestructExceptionObjectLive(const CrtEhControlLive *c,
    CrtEhRecord *record,uint8_t throwNotAllowed); /* 0056400A */
void CrtFrameUnwindToStateLive(const CrtEhControlLive *c,
    CrtEhRegistration *frame,void *dispatcher,const CrtEhFuncInfo *info,
    int32_t targetState); /* 00563BE1 */
/* prefixWord is the actual native word immediately preceding frame. Explicit
   argument avoids undefined C pointer arithmetic outside a typed object. */
void *CrtCallCatchBlockLive(const CrtEhControlLive *c,
    CrtEhRecord *record,CrtEhRegistration *frame,void *exceptionContext,
    const CrtEhFuncInfo *info,void *handler,int32_t catchDepth,uint32_t code,
    uint32_t *prefixWord); /* 00563D10 */
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(CrtEhRecord,throwInfo)==0x1c,"throw info");
_Static_assert(offsetof(CrtEhRecord,object)==0x18,"object");
_Static_assert(offsetof(CrtEhThrowInfo,unwindFunction)==4,"destructor");
_Static_assert(offsetof(CrtEhRegistration,state)==8,"frame state");
_Static_assert(offsetof(CrtEhFuncInfo,unwindMap)==8,"unwind map");
_Static_assert(sizeof(CrtEhUnwindEntry)==8,"unwind entry");
#endif
