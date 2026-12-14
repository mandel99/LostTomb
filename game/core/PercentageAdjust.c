#include "core/PercentageAdjust.h"

static int64_t SignedDwordValue(uint32_t bits)
{
    if ((bits & UINT32_C(0x80000000)) != 0) {
        return (int64_t)bits - INT64_C(0x100000000);
    }
    return bits;
}

int32_t AdjustByPercentage(int32_t value, int32_t percentage)
{
    const uint32_t productBits = (uint32_t)value * (uint32_t)percentage;
    const int64_t signedProduct = SignedDwordValue(productBits);

    return (int32_t)(signedProduct / 100);
}
