#pragma once

#include <stdint.h>

typedef struct CheatRecord {
    const uint8_t *encodedName;
    void (*callback)(void);
    uint8_t allowedWhenDisabled;
    uint8_t reserved09[3];
} CheatRecord;

int32_t CheatFind(const char *text, uint8_t inputEnabled,
    uint8_t cheatsDisabled, const CheatRecord *records,
    uint32_t recordCount);
uint8_t CheatExecute(int32_t cheatIndex, int32_t *executionCount,
    const CheatRecord *records, uint32_t recordCount);
