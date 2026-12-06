#ifndef PHARAOH_RUNTIME_DECIMAL_ASSIGNMENT_H
#define PHARAOH_RUNTIME_DECIMAL_ASSIGNMENT_H
#include <stdint.h>
#include <stddef.h>
#include "pharaoh/runtime/crt_numeric_bits.h"

typedef struct PharaohCrtDecimalInputBindings {
    void (*parse)(uint32_t extended[3],const char **end,const char *text,int32_t,int32_t,int32_t,int32_t); /* 0x00569FAD */
    uint32_t (*to_double)(const uint32_t extended[3],void *destination); /* 0x00568C8B */
    uint32_t (*to_float)(const uint32_t extended[3],void *destination); /* 0x00568CA1 */
} PharaohCrtDecimalInputBindings;
typedef struct PharaohCrtDecimalRaw {
    int16_t exponent;
    int8_t sign;
    uint8_t length;
    char digits[28];
} PharaohCrtDecimalRaw;
typedef struct PharaohCrtDecimalView {
    int32_t sign,exponent,status;
    const char *digits;
} PharaohCrtDecimalView;
_Static_assert(offsetof(PharaohCrtDecimalRaw,digits)==4,"native decimal digits");
_Static_assert(sizeof(PharaohCrtDecimalRaw)==32,"native decimal scratch extent");
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(PharaohCrtDecimalView,digits)==12,"native decimal view pointer");
#endif
typedef struct PharaohCrtDecimalOutputBindings {
    PharaohCrtDecimalRaw *raw; /* 0x012666A8 */
    PharaohCrtDecimalView *view; /* 0x012666C8 */
    int32_t (*format)(const PharaohCrtExtended80Bits *value,int32_t precision,int32_t mode,PharaohCrtDecimalRaw *raw); /* 0x0056A47E */
} PharaohCrtDecimalOutputBindings;
/* 0x00568CB7 */
uint32_t pharaoh_crt_parse_double(const PharaohCrtDecimalInputBindings *c,void *destination,const char *text);
/* 0x00568CE4 */
uint32_t pharaoh_crt_parse_float(const PharaohCrtDecimalInputBindings *c,void *destination,const char *text);
/* 0x00564225 */
void pharaoh_crt_assign_float_text(const PharaohCrtDecimalInputBindings *c,int32_t flag,void *destination,const char *text);
/* 0x00568D88 */
PharaohCrtDecimalView *pharaoh_crt_format_double_view(const PharaohCrtDecimalOutputBindings *c,const PharaohCrtDoubleBits *value);
#endif
