#pragma once

#include <stdint.h>

void MemoryFillBytes(uint32_t *destination, uint32_t byteCount,
    uint8_t value);
void MemoryAndU32(
    uint32_t *destination, int32_t dwordCount, uint32_t mask);
