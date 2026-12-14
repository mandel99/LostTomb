#pragma once

#include <stdint.h>

#pragma pack(push, 1)
typedef struct CrtDoubleBits {
    uint32_t low;
    uint32_t high;
} CrtDoubleBits;

typedef struct CrtExtended80Bits {
    uint32_t significandLow;
    uint32_t significandHigh;
    uint16_t signExponent;
} CrtExtended80Bits;

typedef struct CrtFloatFormatBindings {
    uintptr_t convertPrimary;
    uintptr_t formatA;
    uintptr_t assign;
    uintptr_t formatB;
    uintptr_t formatC;
    uintptr_t convertSecondary;
} CrtFloatFormatBindings;
#pragma pack(pop)

void CrtShiftRight96(uint32_t words[3], int32_t bitCount);
void CrtDoubleToExtended80(
    CrtExtended80Bits *destination,
    const CrtDoubleBits *source);
uint64_t CrtUnsignedDivide64(
    uint64_t dividend, uint64_t divisor);
uint64_t CrtUnsignedRemainder64(
    uint64_t dividend, uint64_t divisor);
uint32_t CrtX87ControlToFlags(uint32_t controlWord);
uint32_t CrtFlagsToX87Control(uint32_t flags);
uint16_t CrtDefaultX87ControlWord(uint32_t argument);
uint32_t CrtDoubleExponentClass(uint32_t highWord);
int32_t CrtX87StatusWord(int16_t statusWord);
int32_t CrtUpdateX87ControlWord(
    int16_t originalControl,
    uint32_t requestedBits,
    uint32_t mask,
    uint16_t *updatedControl);
void CrtFloatFormatBindingsInitialize(
    CrtFloatFormatBindings *bindings,
    uintptr_t convert,
    uintptr_t formatA,
    uintptr_t assign,
    uintptr_t formatB,
    uintptr_t formatC);
void CrtCopy96(uint32_t destination[3], const uint32_t source[3]);
void CrtClear96(uint32_t words[3]);
uint32_t CrtIsZero96(const uint32_t words[3]);
uint32_t CrtTailIsZero96(
    const uint32_t words[3], int32_t bitIndex);
uint32_t CrtAddU32WithCarry(
    uint32_t left, uint32_t right, uint32_t *sum);
void CrtShiftLeftOne96(uint32_t words[3]);
void CrtShiftRightOne96(uint32_t words[3]);
