#pragma once
#include "runtime/CrtMathDispatch.h"
/* Whole00567500 (__startTwoArgErrorHandling) with its native contract: the
 * operation result is the live ST(0), which it pops into the record and
 * reloads after the dispatch; savedControl is the caller's control word on
 * the stack. Its only native call site (0x0056768E) lies in the CRT block
 * 0x00567635-0x005676EB, which no call, jump or address in the EXE reaches. */
void CrtMathTwoArgErrorLive(int32_t type,const char *name,
    uint32_t operation,uint64_t arg1,uint64_t arg2,const uint16_t *savedControl,
    const volatile uint32_t *mathHookMode,int32_t *errorCode); /* 00567500 */
