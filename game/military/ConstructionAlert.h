#pragma once

#include <stddef.h>
#include <stdint.h>

typedef struct ConstructionAlertFormation {
    uint8_t state;
    uint8_t reserved01[0x28 - 1];
    uint8_t native28;
    uint8_t reserved29[0x2e - 0x29];
    int16_t x, y;
    uint8_t reserved32[0x42 - 0x32];
    uint8_t native42;
    uint8_t reserved43[0x4e - 0x43];
    uint16_t alertTicks;
    uint8_t reserved50[0x69 - 0x50];
    uint8_t native69;
    uint8_t reserved6a[0x76 - 0x6a];
    uint8_t direction;
    uint8_t reserved77[0x90 - 0x77];
} ConstructionAlertFormation;

_Static_assert(sizeof(ConstructionAlertFormation) == 144 &&
    offsetof(ConstructionAlertFormation, native28) == 0x28 &&
    offsetof(ConstructionAlertFormation, x) == 0x2e &&
    offsetof(ConstructionAlertFormation, y) == 0x30 &&
    offsetof(ConstructionAlertFormation, native42) == 0x42 &&
    offsetof(ConstructionAlertFormation, alertTicks) == 0x4e &&
    offsetof(ConstructionAlertFormation, native69) == 0x69 &&
    offsetof(ConstructionAlertFormation, direction) == 0x76,
    "native construction-alert formation fields");

typedef struct ConstructionAlertContext {
    ConstructionAlertFormation *formations; /* 0x00BCB9C8, 50 rows */
    uint32_t *distanceX; /* 0x00D3B4FC, DWORD scratch */
    uint32_t *distanceY; /* 0x00D3B4F8, DWORD scratch */
} ConstructionAlertContext;

/* Whole native004B9EE0, logical void. Fixed pool indices1..49; entry0 is
 * excluded. Distance subtraction wraps32bits, while max/radius tests remain
 * signed as native. No extra bounds/count policy is introduced. */
void ConstructionAlertFormations(
    const ConstructionAlertContext *,int32_t x,int32_t y);
