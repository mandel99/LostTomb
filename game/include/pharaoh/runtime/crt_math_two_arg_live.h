#ifndef PHARAOH_CRT_MATH_TWO_ARG_LIVE_H
#define PHARAOH_CRT_MATH_TWO_ARG_LIVE_H
#include "pharaoh/runtime/crt_math_dispatch.h"
/* Whole00567500 (__startTwoArgErrorHandling) with its native contract: the
 * operation result is the live ST(0), which it pops into the record and
 * reloads after the dispatch; saved_control is the caller's control word on
 * the stack. Its only native call site (0x0056768E) lies in the CRT block
 * 0x00567635-0x005676EB, which no call, jump or address in the EXE reaches. */
void pharaoh_crt_math_two_arg_error_live(int32_t type,const char *name,
    uint32_t operation,uint64_t arg1,uint64_t arg2,const uint16_t *saved_control,
    const volatile uint32_t *math_hook_mode,int32_t *error_code); /* 00567500 */
#endif
