#pragma once
#include <stddef.h>
#include <stdint.h>
#include "runtime/CrtNumericBits.h"
typedef struct CrtDecimalRecord {
    int32_t sign, decimalPosition;
    uint32_t native08;
    const char *digits;
} CrtDecimalRecord;
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(CrtDecimalRecord,digits)==0xc,"decimal digits offset");
#endif
typedef struct CrtDecimalFormatContext {
    CrtDecimalRecord *const *record; /* 0x01266420 */
    const uint8_t *reuse; /* 0x01266424 */
    const int32_t *reusePrecision; /* 0x01266428 */
    const char *decimalSeparator; /* 0x00604E68 */
    CrtDecimalRecord *(*convert)(double); /* 0x00568D88 */
    void (*renderDigits)(char *,int32_t,CrtDecimalRecord *); /* 0x00568D11 */
} CrtDecimalFormatContext;
char *CrtFormatScientific(const CrtDecimalFormatContext *,const double *,char *,int32_t,int32_t); /* 0x00564263 */
char *CrtFormatFixed(const CrtDecimalFormatContext *,const double *,char *,int32_t); /* 0x00564367 */
/* Input must have nonzero magnitude, as in the original caller. Zero never normalizes. */
void CrtDecimalDigitsToExtended96(const int8_t *,uint32_t,uint32_t [3]); /* 0x00569EE6 */
