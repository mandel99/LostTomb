#ifndef PHARAOH_EH_TRY_RANGE_LIVE_H
#define PHARAOH_EH_TRY_RANGE_LIVE_H
#include "pharaoh/runtime/crt_eh_control_live.h"
/* 0056172C: existing interface. The native table lookup can read a sentinel
   record immediately before try_blocks when the walk reaches index -1.
   The host must provide a valid preceding record for this native path. */
const PharaohCrtEhTryBlock *pharaoh_crt_get_range_of_trys(const PharaohCrtEhControlLive *c,
    const PharaohCrtEhFuncInfo *info, int32_t catch_depth, int32_t state,
    uint32_t *start, uint32_t *end); /* 0x0056172C */
#endif
