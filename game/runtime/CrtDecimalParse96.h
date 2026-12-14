#pragma once
#include <stdint.h>
#include "runtime/LocaleCaseLive.h"
#include "runtime/CrtScale96Live.h"

typedef struct CrtDecimalParse96Context {
    const CrtLocaleCaseContext *classification;
    const CrtScale96Context *scaling;
    const uint8_t *decimalSeparator; /* 0x00604E68 */
} CrtDecimalParse96Context;
/* 0x00569FAD. Native 12-byte output: 16-bit tail, two DWORDs, sign/exponent.
   Status bits: 1 underflow, 2 overflow, 4 no mantissa. Scaling flag is opaque.
   Input is NUL-terminated; native classification is assumed to recognize
   ordinary decimal digits only. End points to the first unconsumed byte. */
uint32_t CrtParseDecimal96(const CrtDecimalParse96Context *,
    CrtScale96Value *,const uint8_t **,const uint8_t *,int32_t,
    int32_t,int32_t,int32_t);
