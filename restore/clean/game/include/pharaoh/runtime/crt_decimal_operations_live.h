#ifndef PHARAOH_CRT_DECIMAL_OPERATIONS_LIVE_H
#define PHARAOH_CRT_DECIMAL_OPERATIONS_LIVE_H
#include <stdint.h>
#include <stddef.h>
typedef struct PharaohCrtDecimalLive {
    int32_t sign,exponent;
    uint32_t reserved_08;
    const char *digits;
} PharaohCrtDecimalLive;
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(PharaohCrtDecimalLive)==16 && offsetof(PharaohCrtDecimalLive,digits)==12,"native decimal record");
#endif
typedef struct PharaohCrtDecimalFormatLive {
    PharaohCrtDecimalLive **volatile decimal; /* 0x01266420 */
    const volatile uint8_t *preformatted; /* 0x01266424 */
    volatile int32_t *exponent; /* 0x01266428 */
    volatile uint8_t *rounded; /* 0x0126642C */
    const uint8_t *decimal_point; /* 0x00604E68 */
    PharaohCrtDecimalLive *(*decode)(double); /* 0x00568D88, binary64 spill */
    char *(*exponential)(const double *,char *,int32_t,int32_t); /* 0x005644E0 */
    char *(*fixed)(const double *,char *,int32_t); /* 0x00564507 */
} PharaohCrtDecimalFormatLive;
typedef struct PharaohCrtDecimalInsertLive {
    const volatile int32_t *locale_width; /* 0x00604E64 */
    const uint16_t *const volatile *attributes; /* 0x00604C58; signed-char index */
    const volatile uint8_t *decimal_point; /* 0x00604E68 */
    int32_t (*lower)(int32_t); /* 0x00566682 */
    int32_t (*classify)(int32_t,int32_t); /* 0x00565F66 */
} PharaohCrtDecimalInsertLive;
void pharaoh_crt_round_decimal_live(char *out,int32_t precision,PharaohCrtDecimalLive *record); /* 0x00568D11 */
char *pharaoh_crt_format_general_live(const PharaohCrtDecimalFormatLive *c,const double *value,char *buffer,int32_t precision,int32_t capitals); /* 0x00564445 */
void pharaoh_crt_insert_decimal_point_live(const PharaohCrtDecimalInsertLive *c,char *text); /* 0x00564165 */
#endif
