#pragma once
#include <stdint.h>
uint32_t CrtControl87(uint32_t flags, uint32_t mask); /* 0x005687BF */
uint32_t CrtControl87Filtered(uint32_t flags, uint32_t mask); /* 0x005687F4 */
uint32_t CrtControlInitialize(void); /* 0x005640EC */
