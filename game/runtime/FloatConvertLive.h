#pragma once
#include "runtime/CrtNumericBits.h"
typedef struct CrtFloatTarget {int32_t overflowExponent,minimumExponent,precision,shift,width,bias;} CrtFloatTarget;
/* Native 12-byte input: low extension word, two significand dwords, sign/exponent word. */
uint32_t CrtConvertExtended12(const uint8_t input[12],uint32_t *result,const CrtFloatTarget *format); /* 0x00568B1F */
