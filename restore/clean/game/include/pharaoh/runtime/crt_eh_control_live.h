#ifndef PHARAOH_CRT_EH_CONTROL_LIVE_H
#define PHARAOH_CRT_EH_CONTROL_LIVE_H
#include <stddef.h>
#include "pharaoh/runtime/crt_cxx_eh.h"
/* Host implements native SEH search/unwind, not a C longjmp substitute.
 * run: call body; on normal completion call unwind once (finally), if nonnull,
 * before removing the native registration. On exception evaluate
 * filter (NULL means continue search), perform native global unwind, then
 * before_local_unwind for a locally accepted exception, then unwind exactly
 * once (also on outward propagation). The scope filter is inactive during
 * finally; preserve the true native unwind context throughout that action. Return 0 on normal completion, 1 on local acceptance; never
 * return on outward propagation. Filters may themselves terminate. For local acceptance
 * the native scope's handler executes before its local finally. */
typedef void (*PharaohEhActionLive)(void *);
typedef int32_t (*PharaohEhFilterLive)(void *,const PharaohCrtEhRecord *);
typedef struct PharaohEhGuardLive {
    void *user_data;
    int32_t (*run)(void *,PharaohEhActionLive,PharaohEhFilterLive,
                PharaohEhActionLive,PharaohEhActionLive,void *);
} PharaohEhGuardLive;
typedef struct PharaohCrtEhControlLive {
    const PharaohCrtEhHost *host;
    const PharaohEhGuardLive *guard;
    /* Binding to the active native unwind record (fs:[0]) for 00561852.
       Host must present the real 32-bit registration, not a synthesized flag. */
    const PharaohCrtUnwindGuard *(*current_unwind_guard)(void *);
} PharaohCrtEhControlLive;
/* The abort binding never returns. These two functions likewise never return
   with a conforming native host. */
void pharaoh_crt_terminate_live(const PharaohCrtEhControlLive *c); /* 005637EE */
void pharaoh_crt_inconsistency_live(const PharaohCrtEhControlLive *c); /* 00563844 */
void pharaoh_crt_destruct_exception_object_live(const PharaohCrtEhControlLive *c,
    PharaohCrtEhRecord *record,uint8_t throw_not_allowed); /* 0056400A */
void pharaoh_crt_frame_unwind_to_state_live(const PharaohCrtEhControlLive *c,
    PharaohCrtEhRegistration *frame,void *dispatcher,const PharaohCrtEhFuncInfo *info,
    int32_t target_state); /* 00563BE1 */
/* prefix_word is the actual native word immediately preceding frame. Explicit
   argument avoids undefined C pointer arithmetic outside a typed object. */
void *pharaoh_crt_call_catch_block_live(const PharaohCrtEhControlLive *c,
    PharaohCrtEhRecord *record,PharaohCrtEhRegistration *frame,void *exception_context,
    const PharaohCrtEhFuncInfo *info,void *handler,int32_t catch_depth,uint32_t code,
    uint32_t *prefix_word); /* 00563D10 */
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(PharaohCrtEhRecord,throw_info)==0x1c,"throw info");
_Static_assert(offsetof(PharaohCrtEhRecord,object)==0x18,"object");
_Static_assert(offsetof(PharaohCrtEhThrowInfo,unwind_function)==4,"destructor");
_Static_assert(offsetof(PharaohCrtEhRegistration,state)==8,"frame state");
_Static_assert(offsetof(PharaohCrtEhFuncInfo,unwind_map)==8,"unwind map");
_Static_assert(sizeof(PharaohCrtEhUnwindEntry)==8,"unwind entry");
#endif
#endif
