#include "core/PercentageScale.h"

#include <limits.h>

static int64_t SignedDwordValue(uint32_t bits)
{
    if ((bits & UINT32_C(0x80000000)) != 0) {
        return (int64_t)bits - INT64_C(0x100000000);
    }
    return bits;
}

PercentageScaleResult ScaleValueToPercent(
    int32_t value, int32_t denominator)
{
    PercentageScaleResult result = {
        PercentageScaleValue, 0
    };

    if (denominator == 0) {
        return result;
    }

    const uint32_t productBits = (uint32_t)value * UINT32_C(100);
    const int64_t signedProduct = SignedDwordValue(productBits);
    const int64_t quotient = signedProduct / denominator;

    if (quotient < INT32_MIN || quotient > INT32_MAX) {
        result.status = PercentageScaleSignedDivideOverflow;
        return result;
    }

    result.value = (int32_t)quotient;
    return result;
}
