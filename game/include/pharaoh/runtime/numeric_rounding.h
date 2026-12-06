#ifndef PHARAOH_RUNTIME_NUMERIC_ROUNDING_H
#define PHARAOH_RUNTIME_NUMERIC_ROUNDING_H
#include <stdint.h>
#include <stddef.h>
#include "pharaoh/runtime/crt_numeric_bits.h"


/* 0x0056896E */
uint32_t pharaoh_crt_increment_bit_96(uint32_t words[3],int32_t bit_index);
/* 0x005689C4 */
uint32_t pharaoh_crt_round_96(uint32_t words[3],int32_t bit_index);
/* 0x00569E2D */
uint32_t pharaoh_crt_add_96_low_first(uint32_t destination[3],const uint32_t source[3]);
#endif
