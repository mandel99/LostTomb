#include "runtime/CrtNumericBits.h"

#include <stddef.h>

_Static_assert(sizeof(CrtDoubleBits) == 8,
               "native double bit container must be 8 bytes");
_Static_assert(sizeof(CrtExtended80Bits) == 10 &&
               offsetof(CrtExtended80Bits, signExponent) == 8,
               "native x87 extended container must be 10 bytes");

/* Complete zero-callee C translation of Pharaoh.exe 0x00568A92. */
void CrtShiftRight96(uint32_t words[3], int32_t bitCount)
{
    const int32_t wordCount = bitCount / 32;
    const uint32_t bitShift = (uint32_t)(bitCount % 32) & 31u;
    const uint32_t mask = bitShift == 0u ? 0u :
        (UINT32_C(1) << bitShift) - 1u;
    uint32_t carry = 0;
    int index;

    for (index = 0; index < 3; ++index) {
        const uint32_t word = words[index];
        words[index] = (word >> bitShift) | carry;
        carry = bitShift == 0u ? 0u :
            (word & mask) << (32u - bitShift);
    }

    for (index = 2; index >= 0; --index) {
        if (index < wordCount)
            words[index] = 0;
        else
            words[index] = words[index - wordCount];
    }
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00568DEC. */
void CrtDoubleToExtended80(
    CrtExtended80Bits *destination,
    const CrtDoubleBits *source)
{
    const uint16_t top = (uint16_t)(source->high >> 16);
    const uint16_t sign = top & UINT16_C(0x8000);
    const uint32_t sourceExponent = (top & UINT16_C(0x7ff0)) >> 4;
    const uint32_t fractionHigh = source->high & UINT32_C(0x000fffff);
    uint32_t significandHigh = UINT32_C(0x80000000);
    uint32_t exponent;

    if (sourceExponent == 0u) {
        if (fractionHigh == 0u && source->low == 0u) {
            destination->significandLow = 0;
            destination->significandHigh = 0;
            destination->signExponent = 0;
            return;
        }
        exponent = UINT32_C(0x3c01);
        significandHigh = 0;
    } else if (sourceExponent == UINT32_C(0x7ff)) {
        exponent = UINT32_C(0x7fff);
    } else {
        exponent = sourceExponent + UINT32_C(0x3c00);
    }

    significandHigh |= (source->low >> 21) | (fractionHigh << 11);
    destination->significandLow = source->low << 11;
    destination->significandHigh = significandHigh;

    while ((significandHigh & UINT32_C(0x80000000)) == 0u) {
        significandHigh = (destination->significandLow >> 31) |
            (significandHigh << 1);
        destination->significandLow <<= 1;
        destination->significandHigh = significandHigh;
        --exponent;
    }
    destination->signExponent = sign | (uint16_t)exponent;
}

/* Complete zero-callee logical C translations of the Visual C++ helpers at
 * Pharaoh.exe 0x00569250 (__aulldiv) and 0x005692C0 (__aullrem). */
uint64_t CrtUnsignedDivide64(
    uint64_t dividend, uint64_t divisor)
{
    return dividend / divisor;
}

uint64_t CrtUnsignedRemainder64(
    uint64_t dividend, uint64_t divisor)
{
    return dividend % divisor;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x0056880A. */
uint32_t CrtX87ControlToFlags(uint32_t controlWord)
{
    uint32_t flags = 0;
    if ((controlWord & 0x0001u) != 0) flags |= 0x00010u;
    if ((controlWord & 0x0004u) != 0) flags |= 0x00008u;
    if ((controlWord & 0x0008u) != 0) flags |= 0x00004u;
    if ((controlWord & 0x0010u) != 0) flags |= 0x00002u;
    if ((controlWord & 0x0020u) != 0) flags |= 0x00001u;
    if ((controlWord & 0x0002u) != 0) flags |= 0x80000u;
    switch (controlWord & 0x0c00u) {
    case 0x0400u: flags |= 0x00100u; break;
    case 0x0800u: flags |= 0x00200u; break;
    case 0x0c00u: flags |= 0x00300u; break;
    default: break;
    }
    if ((controlWord & 0x0300u) == 0)
        flags |= 0x20000u;
    else if ((controlWord & 0x0300u) == 0x0200u)
        flags |= 0x10000u;
    if ((controlWord & 0x1000u) != 0) flags |= 0x40000u;
    return flags;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x0056889C. */
uint32_t CrtFlagsToX87Control(uint32_t flags)
{
    uint32_t controlWord = (flags & 0x00010u) != 0;
    if ((flags & 0x00008u) != 0) controlWord |= 0x0004u;
    if ((flags & 0x00004u) != 0) controlWord |= 0x0008u;
    if ((flags & 0x00002u) != 0) controlWord |= 0x0010u;
    if ((flags & 0x00001u) != 0) controlWord |= 0x0020u;
    if ((flags & 0x80000u) != 0) controlWord |= 0x0002u;
    switch (flags & 0x00300u) {
    case 0x00100u: controlWord |= 0x0400u; break;
    case 0x00200u: controlWord |= 0x0800u; break;
    case 0x00300u: controlWord |= 0x0c00u; break;
    default: break;
    }
    if ((flags & 0x30000u) == 0)
        controlWord |= 0x0300u;
    else if ((flags & 0x30000u) == 0x10000u)
        controlWord |= 0x0200u;
    if ((flags & 0x40000u) != 0) controlWord |= 0x1000u;
    return controlWord;
}

/* Complete zero-callee logical C translation of Pharaoh.exe 0x00567575.
 * Native writes this value into the high word of its stack argument and loads
 * it with FLDCW. */
uint16_t CrtDefaultX87ControlWord(uint32_t argument)
{
    return (uint16_t)((argument & UINT32_C(0x300)) | UINT32_C(0x7f));
}

/* Complete zero-callee C translation of Pharaoh.exe 0x005675E8. */
uint32_t CrtDoubleExponentClass(uint32_t highWord)
{
    const uint32_t exponent = highWord & UINT32_C(0x7ff00000);
    return exponent == UINT32_C(0x7ff00000) ? highWord : exponent;
}

/* Complete zero-callee logical C translation of Pharaoh.exe 0x00568532.
 * FSTSW supplies the live hardware word; MOVSX determines the full result. */
int32_t CrtX87StatusWord(int16_t statusWord)
{
    return (int32_t)statusWord;
}

/* Complete zero-callee logical C translation of Pharaoh.exe 0x0056854F.
 * The original control word is returned sign-extended while FLDCW consumes
 * the separately exposed updated value. */
int32_t CrtUpdateX87ControlWord(
    int16_t originalControl,
    uint32_t requestedBits,
    uint32_t mask,
    uint16_t *updatedControl)
{
    const uint32_t original = (uint16_t)originalControl;
    *updatedControl = (uint16_t)((original & ~mask) |
        (requestedBits & mask));
    return (int32_t)originalControl;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x005618AE. The native
 * routine binds the same conversion callback into its first and last slots. */
void CrtFloatFormatBindingsInitialize(
    CrtFloatFormatBindings *bindings,
    uintptr_t convert,
    uintptr_t formatA,
    uintptr_t assign,
    uintptr_t formatB,
    uintptr_t formatC)
{
    bindings->convertPrimary = convert;
    bindings->formatA = formatA;
    bindings->assign = assign;
    bindings->formatB = formatB;
    bindings->formatC = formatC;
    bindings->convertSecondary = convert;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00568A50. */
void CrtCopy96(uint32_t destination[3], const uint32_t source[3])
{
    destination[0] = source[0];
    destination[1] = source[1];
    destination[2] = source[2];
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00568A6B. */
void CrtClear96(uint32_t words[3])
{
    words[0] = 0;
    words[1] = 0;
    words[2] = 0;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00568A77. */
uint32_t CrtIsZero96(const uint32_t words[3])
{
    return (uint32_t)(words[0] == 0 && words[1] == 0 && words[2] == 0);
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00568925. */
uint32_t CrtTailIsZero96(
    const uint32_t words[3], int32_t bitIndex)
{
    const int32_t wordIndex = bitIndex / 32;
    const uint32_t shift = (31u - (uint32_t)(bitIndex % 32)) & 31u;
    int32_t index;

    if ((words[wordIndex] & ~(UINT32_MAX << shift)) != 0)
        return 0;
    for (index = wordIndex + 1; index < 3; ++index) {
        if (words[index] != 0)
            return 0;
    }
    return 1;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00569E0C. */
uint32_t CrtAddU32WithCarry(
    uint32_t left, uint32_t right, uint32_t *sum)
{
    const uint32_t value = left + right;
    *sum = value;
    return (uint32_t)(value < left || value < right);
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00569E8B. */
void CrtShiftLeftOne96(uint32_t words[3])
{
    const uint32_t low = words[0];
    const uint32_t middle = words[1];
    words[0] = low << 1;
    words[1] = (middle << 1) | (low >> 31);
    words[2] = (words[2] << 1) | (middle >> 31);
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00569EB9. */
void CrtShiftRightOne96(uint32_t words[3])
{
    const uint32_t middle = words[1];
    words[1] = (middle >> 1) | (words[2] << 31);
    words[2] >>= 1;
    words[0] = (words[0] >> 1) | (middle << 31);
}
