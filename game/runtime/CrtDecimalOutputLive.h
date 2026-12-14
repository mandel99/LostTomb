#pragma once
#include <stddef.h>
#include <stdint.h>
typedef struct CrtDecimalOutputLive {
    int16_t decimalExponent;
    uint8_t sign, count;
    char digits[22]; /* max 21 retained digits, plus guard digit/NUL */
} CrtDecimalOutputLive;
_Static_assert(offsetof(CrtDecimalOutputLive,digits)==4 && sizeof(CrtDecimalOutputLive)==26,"decimal output layout");
typedef struct CrtDecimalScaleLive {
    void *userData;
    void (*scale)(void *userData,uint32_t words[3],int32_t power,int32_t mode); /* 0056AB24 */
} CrtDecimalScaleLive;
int32_t CrtExtended80FormatDigitsLive(const CrtDecimalScaleLive *c,
    uint32_t low,uint32_t high,uint32_t signExponent,int32_t precision,uint8_t flags,
    CrtDecimalOutputLive *out); /* 0056A47E */
