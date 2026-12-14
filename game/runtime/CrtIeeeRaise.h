#pragma once

#include <stdint.h>

/* Native caller-owned record. Reserved bits retain the actual owned bytes;
 * neither the dispatcher nor this entry zeroes the entire scratch record. */
typedef struct CrtIeeeRecord {
    uint8_t bytes[88];
} CrtIeeeRecord;

/* Whole00567F58. Uses the real Win32 RaiseException path. A continuing
 * handler may update the record, control word and floating result. */
void CrtIeeeRaise(CrtIeeeRecord *record, uint32_t *control,
    uint32_t exceptions, uint32_t operation, const uint64_t *operand,
    uint64_t *result);

/* Native56971F record construction. Reads arg2 only for operations10/16/1D;
 * otherwise only the second-operand validity bit is cleared. */
void CrtIeeePrepareSecondOperand(CrtIeeeRecord *record,
    uint32_t operation, const uint64_t *operand);
