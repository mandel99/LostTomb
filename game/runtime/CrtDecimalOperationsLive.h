#pragma once
#include <stdint.h>
#include <stddef.h>
typedef struct CrtDecimalLive {
    int32_t sign,exponent;
    uint32_t reserved08;
    const char *digits;
} CrtDecimalLive;
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(CrtDecimalLive)==16 && offsetof(CrtDecimalLive,digits)==12,"native decimal record");
#endif
typedef struct CrtDecimalFormatLive {
    CrtDecimalLive *volatile *decimal; /* 0x01266420 */
    const volatile uint8_t *preformatted; /* 0x01266424 */
    volatile int32_t *exponent; /* 0x01266428 */
    volatile uint8_t *rounded; /* 0x0126642C */
    const uint8_t *decimalPoint; /* 0x00604E68 */
    CrtDecimalLive *(*decode)(double); /* 0x00568D88, binary64 spill */
    char *(*exponential)(const double *,char *,int32_t,int32_t); /* 0x005644E0 */
    char *(*fixed)(const double *,char *,int32_t); /* 0x00564507 */
} CrtDecimalFormatLive;
typedef struct CrtDecimalInsertLive {
    const volatile int32_t *localeWidth; /* 0x00604E64 */
    const uint16_t *const volatile *attributes; /* 0x00604C58; signed-char index */
    const volatile uint8_t *decimalPoint; /* 0x00604E68 */
    int32_t (*lower)(int32_t); /* 0x00566682 */
    int32_t (*classify)(int32_t,int32_t); /* 0x00565F66 */
} CrtDecimalInsertLive;
void CrtRoundDecimalLive(char *out,int32_t precision,CrtDecimalLive *record); /* 0x00568D11 */
char *CrtFormatGeneralLive(const CrtDecimalFormatLive *c,const double *value,char *buffer,int32_t precision,int32_t capitals); /* 0x00564445 */
void CrtInsertDecimalPointLive(const CrtDecimalInsertLive *c,char *text); /* 0x00564165 */
