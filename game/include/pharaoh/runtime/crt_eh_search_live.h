#ifndef PHARAOH_CRT_EH_SEARCH_LIVE_H
#define PHARAOH_CRT_EH_SEARCH_LIVE_H
#include "pharaoh/runtime/crt_eh_control_live.h"
/* Existing clean name-record signature does not describe the native third
   pointer argument. Use the actual typed native handler/type/throw records. */
typedef struct PharaohEhSearchLive {
    const PharaohCrtEhControlLive *control;
    void *user;
    const PharaohCrtEhTryBlock *(*range)(void *,const PharaohCrtEhFuncInfo *,int32_t,int32_t,uint32_t *,uint32_t *); /* 0056172C */
    void (*catch_it)(void *,PharaohCrtEhRecord *,PharaohCrtEhRegistration *,void *,void *,const PharaohCrtEhFuncInfo *,const PharaohCrtEhHandlerType *,const PharaohCrtEhCatchableType *,const PharaohCrtEhTryBlock *,int32_t,PharaohCrtEhRegistration *,uint8_t); /* 0x00563C95 */
    void (*foreign)(void *,PharaohCrtEhRecord *,PharaohCrtEhRegistration *,void *,void *,const PharaohCrtEhFuncInfo *,int32_t,int32_t,PharaohCrtEhRegistration *); /* 0x00563ADC */
} PharaohEhSearchLive;
void pharaoh_crt_find_handler_live(const PharaohEhSearchLive *c,PharaohCrtEhRecord *r,PharaohCrtEhRegistration *frame,void *context,void *dispatcher,const PharaohCrtEhFuncInfo *info,uint8_t recursive,int32_t depth,PharaohCrtEhRegistration *marker); /* 00563935 */
/* dest_frame_base is native registration + 0x0C; it may be a parent frame,
   not a local C object. Guard must perform native unwind/termination. */
void pharaoh_crt_build_catch_object_live(const PharaohCrtEhControlLive *c,PharaohCrtEhRecord *r,uint8_t *dest_frame_base,const PharaohCrtEhHandlerType *handler,const PharaohCrtEhCatchableType *conversion); /* 00563E46 */
#endif
