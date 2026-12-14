#pragma once

#include <stddef.h>
#include <stdint.h>
#include "military/FormationRecord.h"



typedef struct ConstructionAlertContext {
    FormationRecord *formations; /* 0x00BCB9C8, 50 rows */
    uint32_t *distanceX; /* 0x00D3B4FC, DWORD scratch */
    uint32_t *distanceY; /* 0x00D3B4F8, DWORD scratch */
} ConstructionAlertContext;

/* Whole native004B9EE0, logical void. Fixed pool indices1..49; entry0 is
 * excluded. Distance subtraction wraps32bits, while max/radius tests remain
 * signed as native. No extra bounds/count policy is introduced. */
void ConstructionAlertFormations(
    const ConstructionAlertContext *,int32_t x,int32_t y);
