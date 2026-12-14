#pragma once

#include <stdint.h>

typedef enum PercentageScaleStatus {
    PercentageScaleValue,
    PercentageScaleSignedDivideOverflow
} PercentageScaleStatus;

typedef struct PercentageScaleResult {
    PercentageScaleStatus status;
    int32_t value;
} PercentageScaleResult;

/* Original entry 0x004CDE60. The product wraps to 32 bits before signed
   division. A zero denominator returns zero; x86 IDIV overflow is reported
   explicitly because the native instruction raises a divide exception. */
PercentageScaleResult ScaleValueToPercent(
    int32_t value, int32_t denominator);
