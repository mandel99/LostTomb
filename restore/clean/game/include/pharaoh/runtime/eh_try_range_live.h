#ifndef PHARAOH_EH_TRY_RANGE_LIVE_H
#define PHARAOH_EH_TRY_RANGE_LIVE_H
#include "pharaoh/runtime/crt_cxx_eh.h"
/* 0056172C: existing interface. The native table lookup can read a sentinel
   record immediately before try_blocks when the walk reaches index -1.
   The host must provide a valid preceding record for this native path. */
#endif
