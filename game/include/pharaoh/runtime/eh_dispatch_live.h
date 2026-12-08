#ifndef PHARAOH_EH_DISPATCH_LIVE_H
#define PHARAOH_EH_DISPATCH_LIVE_H
#include "pharaoh/runtime/crt_eh_search_live.h"
/* 0056389A, 00563ADC and 00563C95 over the live search/control contexts.
 * The remaining C++ unwind/catch/translator owners need real SEH adapters. */
uint32_t pharaoh_crt_internal_cxx_frame_handler(const PharaohEhSearchLive *c,
    PharaohCrtEhRecord *record, PharaohCrtEhRegistration *frame, void *context,
    void *dispatcher, const PharaohCrtEhFuncInfo *info, int32_t catch_depth,
    PharaohCrtEhRegistration *marker, uint32_t recursive); /* 0x0056389A */
void pharaoh_crt_find_foreign_handler(const PharaohCrtEhControlLive *c, PharaohCrtEhRecord *record,
    PharaohCrtEhRegistration *frame, void *context, void *dispatcher,
    const PharaohCrtEhFuncInfo *info, int32_t state, int32_t catch_depth,
    PharaohCrtEhRegistration *marker); /* 0x00563ADC */
void pharaoh_crt_catch_it(const PharaohCrtEhControlLive *c, PharaohCrtEhRecord *record,
    PharaohCrtEhRegistration *frame, void *context, void *dispatcher,
    const PharaohCrtEhFuncInfo *info, const PharaohCrtEhHandlerType *handler,
    const PharaohCrtEhCatchableType *conversion, const PharaohCrtEhTryBlock *entry,
    int32_t catch_depth, PharaohCrtEhRegistration *marker); /* 0x00563C95 */
#endif
