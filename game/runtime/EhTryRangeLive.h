#pragma once
#include "runtime/CrtEhControlLive.h"
/* 0056172C: existing interface. The native table lookup can read a sentinel
   record immediately before tryBlocks when the walk reaches index -1.
   The host must provide a valid preceding record for this native path. */
const CrtEhTryBlock *CrtGetRangeOfTrys(const CrtEhControlLive *c,
    const CrtEhFuncInfo *info, int32_t catchDepth, int32_t state,
    uint32_t *start, uint32_t *end); /* 0x0056172C */
