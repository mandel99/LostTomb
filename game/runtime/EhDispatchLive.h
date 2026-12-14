#pragma once
#include "runtime/CrtEhSearchLive.h"
/* 0056389A, 00563ADC and 00563C95 over the live search/control contexts.
 * The remaining C++ unwind/catch/translator owners need real SEH adapters. */
uint32_t CrtInternalCxxFrameHandler(const EhSearchLive *c,
    CrtEhRecord *record, CrtEhRegistration *frame, void *context,
    void *dispatcher, const CrtEhFuncInfo *info, int32_t catchDepth,
    CrtEhRegistration *marker, uint32_t recursive); /* 0x0056389A */
void CrtFindForeignHandler(const CrtEhControlLive *c, CrtEhRecord *record,
    CrtEhRegistration *frame, void *context, void *dispatcher,
    const CrtEhFuncInfo *info, int32_t state, int32_t catchDepth,
    CrtEhRegistration *marker); /* 0x00563ADC */
void CrtCatchIt(const CrtEhControlLive *c, CrtEhRecord *record,
    CrtEhRegistration *frame, void *context, void *dispatcher,
    const CrtEhFuncInfo *info, const CrtEhHandlerType *handler,
    const CrtEhCatchableType *conversion, const CrtEhTryBlock *entry,
    int32_t catchDepth, CrtEhRegistration *marker); /* 0x00563C95 */
