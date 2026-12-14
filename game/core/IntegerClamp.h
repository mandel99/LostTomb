#pragma once

#include <stdint.h>

int32_t Int32Clamp(int32_t value, int32_t minimum, int32_t maximum);
int32_t Int32DivideRoundUp(int32_t value, int32_t divisor);
void Int32AddClamped0_100(int32_t *value, int32_t delta);
int32_t HundredsMaxIndex(const int32_t values[4]);
