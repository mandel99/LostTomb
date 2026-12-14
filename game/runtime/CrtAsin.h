#pragma once

#include <stdint.h>

/* Actual process cells12663C0/605490/1266430; no default state is invented. */
typedef struct CrtMathEnvironment {
    const volatile uint32_t *bypassErrors; /* 0x012663C0 */
    const volatile uint32_t *hookMode;     /* 0x00605490 */
    int32_t *errorCode;                    /* 0x01266430, errno */
} CrtMathEnvironment;

/* Native562D00/562D1D consume live ST0 and retain its extended result.
 * Core classification is the actual5675E8 result for the binary64 snapshot. */
void CrtAsinLive(const CrtMathEnvironment *environment);
void CrtAsinCoreLive(uint32_t classification, uint64_t operand,
    const CrtMathEnvironment *environment);
