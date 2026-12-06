#ifndef PHARAOH_FLOAT_CONVERT_LIVE_H
#define PHARAOH_FLOAT_CONVERT_LIVE_H
#include "pharaoh/runtime/crt_numeric_bits.h"
typedef struct PharaohCrtFloatTarget {int32_t overflow_exponent,minimum_exponent,precision,shift,width,bias;} PharaohCrtFloatTarget;
/* Native 12-byte input: low extension word, two significand dwords, sign/exponent word. */
uint32_t pharaoh_crt_convert_extended12(const uint8_t input[12],uint32_t *result,const PharaohCrtFloatTarget *format); /* 0x00568B1F */
#endif
