#ifndef PHARAOH_CRT_DECIMAL_PARSE96_H
#define PHARAOH_CRT_DECIMAL_PARSE96_H
#include <stdint.h>
#include "pharaoh/runtime/locale_case_live.h"
#include "pharaoh/runtime/crt_scale96_live.h"

typedef struct PharaohCrtDecimalParse96Context {
    const PharaohCrtLocaleCaseContext *classification;
    const PharaohCrtScale96Context *scaling;
    const uint8_t *decimal_separator; /* 0x00604E68 */
} PharaohCrtDecimalParse96Context;
/* 0x00569FAD. Native 12-byte output: 16-bit tail, two DWORDs, sign/exponent.
   Status bits: 1 underflow, 2 overflow, 4 no mantissa. Scaling flag is opaque.
   Input is NUL-terminated; native classification is assumed to recognize
   ordinary decimal digits only. End points to the first unconsumed byte. */
uint32_t pharaoh_crt_parse_decimal96(const PharaohCrtDecimalParse96Context *,
    PharaohCrtScale96Value *,const uint8_t **,const uint8_t *,int32_t,
    int32_t,int32_t,int32_t);
#endif
