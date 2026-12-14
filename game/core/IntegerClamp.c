#include "core/IntegerClamp.h"

/* Complete C translation of Pharaoh.exe 0x004D0630. */
int32_t Int32Clamp(int32_t value, int32_t minimum, int32_t maximum)
{
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}

/* Complete C translation of Pharaoh.exe 0x004CDE80. */
/* Complete C translation of Pharaoh.exe 0x004BD5E0. */
void Int32AddClamped0_100(int32_t *value, int32_t delta)
{
    int32_t result = *value + delta;
    if (result < 0) result = 0;
    else if (result > 100) result = 100;
    *value = result;
}

/* Complete C translation of Pharaoh.exe 0x00495DA0. */
int32_t HundredsMaxIndex(const int32_t values[4])
{
    int32_t index, best = -1, maximum = 0;
    for (index = 0; index < 4; ++index) {
        const int32_t current = values[index] / 100;
        if (maximum < current) {
            best = index;
            maximum = current;
        }
    }
    return best;
}
