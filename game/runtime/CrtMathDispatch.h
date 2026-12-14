#pragma once

#include <stdint.h>

typedef struct CrtMathExceptionRecord {
    int32_t type;
    const char *name;
    uint64_t arg1;
    uint64_t arg2;
    uint64_t result;
} CrtMathExceptionRecord;

/* Whole0056971F. Globals605490/1266430 are the actual shared mode/error
 * cells. The mode remains live until the Native post-control-load gate. */
void CrtMathDispatch(uint32_t operation,
    CrtMathExceptionRecord *record, const uint16_t *savedControl,
    const volatile uint32_t *mathHookMode, int32_t *errorCode);

/* Native567517/56760B have shared-stack/register entry contracts. These C
 * forms expose their logical inputs and retain the actual live ST0 result. */
void CrtMathOneArgErrorLive(int32_t type, const char *name,
    uint32_t operation, uint64_t operand, const uint16_t *savedControl,
    const volatile uint32_t *mathHookMode, int32_t *errorCode);
void CrtMathFinishLive(const uint16_t *savedControl,
    uint64_t operand, uint32_t operation, const char *name,
    const volatile uint32_t *mathHookMode, int32_t *errorCode);
