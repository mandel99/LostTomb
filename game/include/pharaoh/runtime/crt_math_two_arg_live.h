#ifndef PHARAOH_CRT_MATH_TWO_ARG_LIVE_H
#define PHARAOH_CRT_MATH_TWO_ARG_LIVE_H
#include "pharaoh/runtime/crt_math_dispatch.h"
/* Explicit host adapter for the native ST0 and x87 control-word operations.
 * st0_stored_bits is the exact FSTP m64 result, not a re-rounded C value. */
typedef struct PharaohCrtMathTwoArgLive {
    const volatile uint32_t *math_hook_mode; /* 0x00605490 */
    int32_t *error_code; /* 0x01266430 */
    void *user_data;
    void (*load_st0)(void *user_data,uint64_t bits);
    void (*load_control)(void *user_data,uint16_t control);
} PharaohCrtMathTwoArgLive;
void pharaoh_crt_math_two_arg_error_live(const PharaohCrtMathTwoArgLive *c,
    int32_t type,const char *name,uint32_t operation,uint16_t saved_control,
    uint64_t arg1,uint64_t arg2,uint64_t st0_stored_bits); /* 00567500 */
#endif
