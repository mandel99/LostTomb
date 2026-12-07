#ifndef PHARAOH_RUNTIME_CRT_CONTROL_DISPATCH_H
#define PHARAOH_RUNTIME_CRT_CONTROL_DISPATCH_H
#include <stdint.h>
uint32_t pharaoh_crt_control87(uint32_t flags, uint32_t mask); /* 0x005687BF */
uint32_t pharaoh_crt_control87_filtered(uint32_t flags, uint32_t mask); /* 0x005687F4 */
uint32_t pharaoh_crt_control_initialize(void); /* 0x005640EC */
#endif
