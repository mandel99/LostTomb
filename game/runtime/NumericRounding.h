#pragma once
#include <stdint.h>
#include <stddef.h>
#include "runtime/CrtNumericBits.h"


/* 0x0056896E */
uint32_t CrtIncrementBit96(uint32_t words[3],int32_t bitIndex);
/* 0x005689C4 */
uint32_t CrtRound96(uint32_t words[3],int32_t bitIndex);
/* 0x00569E2D */
uint32_t CrtAdd96LowFirst(uint32_t destination[3],const uint32_t source[3]);
