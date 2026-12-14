#pragma once
#include <stdint.h>
#include <stddef.h>
#include "runtime/CrtNumericBits.h"

typedef struct CrtDecimalInputBindings {
    void (*parse)(uint32_t extended[3],const char **end,const char *text,int32_t,int32_t,int32_t,int32_t); /* 0x00569FAD */
    uint32_t (*toDouble)(const uint32_t extended[3],void *destination); /* 0x00568C8B */
    uint32_t (*toFloat)(const uint32_t extended[3],void *destination); /* 0x00568CA1 */
} CrtDecimalInputBindings;
typedef struct CrtDecimalRaw {
    int16_t exponent;
    int8_t sign;
    uint8_t length;
    char digits[28];
} CrtDecimalRaw;
typedef struct CrtDecimalView {
    int32_t sign,exponent,status;
    const char *digits;
} CrtDecimalView;
_Static_assert(offsetof(CrtDecimalRaw,digits)==4,"native decimal digits");
_Static_assert(sizeof(CrtDecimalRaw)==32,"native decimal scratch extent");
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(CrtDecimalView,digits)==12,"native decimal view pointer");
#endif
typedef struct CrtDecimalOutputBindings {
    CrtDecimalRaw *raw; /* 0x012666A8 */
    CrtDecimalView *view; /* 0x012666C8 */
    int32_t (*format)(const CrtExtended80Bits *value,int32_t precision,int32_t mode,CrtDecimalRaw *raw); /* 0x0056A47E */
} CrtDecimalOutputBindings;
/* 0x00568CB7 */
uint32_t CrtParseDouble(const CrtDecimalInputBindings *c,void *destination,const char *text);
/* 0x00568CE4 */
uint32_t CrtParseFloat(const CrtDecimalInputBindings *c,void *destination,const char *text);
/* 0x00564225 */
void CrtAssignFloatText(const CrtDecimalInputBindings *c,int32_t flag,void *destination,const char *text);
/* 0x00568D88 */
CrtDecimalView *CrtFormatDoubleView(const CrtDecimalOutputBindings *c,const CrtDoubleBits *value);
