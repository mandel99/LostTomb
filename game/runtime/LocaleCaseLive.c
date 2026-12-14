#include "runtime/LocaleCaseLive.h"

static int32_t EncodeCharacter(const uint16_t *table, uint32_t value, uint8_t bytes[4])
{
    const uint8_t high = (uint8_t)(value >> 8);
    if ((table[high] & 0x8000u) != 0) {
        bytes[0] = high;
        bytes[1] = (uint8_t)value;
        bytes[2] = 0;
        return 2;
    }
    bytes[0] = (uint8_t)value;
    bytes[1] = 0;
    return 1;
}

/* 0x00565F66 */
uint32_t CrtClassifyCharacter(const CrtLocaleCaseContext *c,
                                       int32_t ch, uint32_t mask)
{
    uint8_t bytes[4];
    /* The native output cell is the high word of the argument slot. */
    uint16_t classification = (uint16_t)((uint32_t)ch >> 16);
    int32_t length;
    if ((uint32_t)ch + 1u <= 0x100u)
        return (*c->characterTable)[ch] & mask;
    length = EncodeCharacter(*c->characterTable, (uint32_t)ch, bytes);
    if (c->classifyBytes(1, bytes, length, &classification, 0, 0, 1) == 0)
        return 0;
    return classification & mask;
}

static uint32_t ConvertCase(const CrtLocaleCaseContext *c, int32_t ch,
                             uint32_t mask, uint32_t mapFlag, int32_t lo, int32_t hi,
                             int32_t adjustment)
{
    uint8_t bytes[4], output[4];
    int32_t length, result;
    if (*c->locale == 0) {
        if (ch >= lo && ch <= hi) return (uint32_t)(ch + adjustment);
        return (uint32_t)ch;
    }
    if (ch < 256) {
        uint32_t classification;
        if (*c->width > 1) classification = CrtClassifyCharacter(c, ch, mask);
        else classification = (*c->characterTable)[ch] & mask;
        if (classification == 0) return (uint32_t)ch;
    }
    /* Native local is the original argument word, modified in its low bytes. */
    bytes[0] = (uint8_t)ch;
    bytes[1] = (uint8_t)((uint32_t)ch >> 8);
    bytes[2] = (uint8_t)((uint32_t)ch >> 16);
    bytes[3] = (uint8_t)((uint32_t)ch >> 24);
    length = EncodeCharacter(*c->characterTable, (uint32_t)ch, bytes);
    result = c->mapBytes(*c->locale, mapFlag, bytes, length, output, 3, 0, 1);
    if (result == 0) return (uint32_t)ch;
    if (result == 1) return output[0];
    return (uint32_t)output[0] | ((uint32_t)output[1] << 8);
}

/* 0x00566682 */
uint32_t CrtCharacterLower(const CrtLocaleCaseContext *c, int32_t ch)
{
    return ConvertCase(c, ch, 1, 0x100, 0x41, 0x5a, 0x20);
}

/* 0x005676EC */
uint32_t CrtCharacterUpper(const CrtLocaleCaseContext *c, int32_t ch)
{
    return ConvertCase(c, ch, 2, 0x200, 0x61, 0x7a, -0x20);
}

static uint8_t AsciiLower(uint8_t ch)
{
    return ch >= 0x41 && ch <= 0x5a ? (uint8_t)(ch + 0x20) : ch;
}

/* 0x00562370 */
int32_t CrtCompareCaseInsensitive(const CrtLocaleCaseContext *c,
                                             const uint8_t *left, const uint8_t *right)
{
    if (*c->locale == 0) {
        uint8_t a, b;
        do {
            b = *right++;
            a = *left++;
            if (a != b) { b = AsciiLower(b); a = AsciiLower(a); }
            if (a != b) return a < b ? -1 : 1;
        } while (b != 0);
        return 0;
    }
    /* The native locale loop writes AL and BL only, retaining the upper bits
       of the last case-conversion results even on the next iteration. */
    uint32_t eax = 0xff, ebx = 0;
    while ((uint8_t)eax != 0) {
        eax = (eax & 0xffffff00u) | *right++;
        ebx = (ebx & 0xffffff00u) | *left++;
        if ((uint8_t)eax == (uint8_t)ebx) continue;
        ebx = CrtCharacterLower(c, (int32_t)ebx);
        eax = CrtCharacterLower(c, (int32_t)eax);
        if ((uint8_t)ebx != (uint8_t)eax)
            return (uint8_t)ebx < (uint8_t)eax ? -1 : 1;
    }
    return (int32_t)eax;
}

/* 0x0056B240: compares exactly count bytes; unlike 0x00562370 it does not stop at
   a terminator. The locale loop keeps the upper bits of the previous results. */
int32_t CrtCompareCaseInsensitiveN(const CrtLocaleCaseContext *c,
                                               const uint8_t *left, const uint8_t *right, uint32_t count)
{
    if (count == 0) return 0;
    if (*c->locale == 0) {
        do {
            uint8_t a = *left++, b = *right++;
            if (a != b) {
                a = AsciiLower(a);
                b = AsciiLower(b);
                if (a != b) return a < b ? -1 : 1;
            }
        } while (--count != 0);
        return 0;
    }
    uint32_t eax = 0, ebx = 0;
    do {
        eax = (eax & 0xffffff00u) | *left++;
        ebx = (ebx & 0xffffff00u) | *right++;
        if ((uint8_t)eax != (uint8_t)ebx) {
            ebx = CrtCharacterLower(c, (int32_t)ebx);
            eax = CrtCharacterLower(c, (int32_t)eax);
            if ((uint8_t)eax != (uint8_t)ebx) return (uint8_t)eax < (uint8_t)ebx ? -1 : 1;
        }
    } while (--count != 0);
    return 0;
}
