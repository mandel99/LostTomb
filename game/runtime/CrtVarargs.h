#pragma once

#include <stdint.h>

/* The native va_list: a byte pointer into the caller's argument words. */
typedef const uint8_t *CrtVarargCursor;

uint32_t CrtVarargFetchU32(CrtVarargCursor *cursor);
uint64_t CrtVarargFetchU64(CrtVarargCursor *cursor);
uint32_t CrtVarargFetchPromotedU16(
    CrtVarargCursor *cursor);
