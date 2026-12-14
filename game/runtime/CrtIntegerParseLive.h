#pragma once
#include "runtime/LocaleCaseLive.h"

typedef struct CrtIntegerParseLive {
    const CrtLocaleCaseContext *locale;
    int32_t *errorCode; /* 0x01266430 */
} CrtIntegerParseLive;
/* Flags: bit 0 unsigned, bit 1 negative, bit 2 overflow, bit 3 digit seen. */
uint32_t CrtParseIntegerLive(const CrtIntegerParseLive *, const uint8_t *, const uint8_t **, int32_t, uint32_t); /* 0x00562DE2 */
uint32_t CrtParseSignedIntegerLive(const CrtIntegerParseLive *, const uint8_t *, const uint8_t **, int32_t); /* 0x00562DCB */
