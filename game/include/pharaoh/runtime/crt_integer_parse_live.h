#ifndef PHARAOH_CRT_INTEGER_PARSE_LIVE_H
#define PHARAOH_CRT_INTEGER_PARSE_LIVE_H
#include "pharaoh/runtime/locale_case_live.h"

typedef struct PharaohCrtIntegerParseLive {
    const PharaohCrtLocaleCaseContext *locale;
    int32_t *error_code; /* 0x01266430 */
} PharaohCrtIntegerParseLive;
/* Flags: bit 0 unsigned, bit 1 negative, bit 2 overflow, bit 3 digit seen. */
uint32_t pharaoh_crt_parse_integer_live(const PharaohCrtIntegerParseLive *, const uint8_t *, const uint8_t **, int32_t, uint32_t); /* 0x00562DE2 */
uint32_t pharaoh_crt_parse_signed_integer_live(const PharaohCrtIntegerParseLive *, const uint8_t *, const uint8_t **, int32_t); /* 0x00562DCB */
#endif
