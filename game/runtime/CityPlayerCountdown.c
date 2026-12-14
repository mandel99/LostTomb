#include "runtime/CityPlayerCountdown.h"

void CityPlayerOneCountdownAdvance(int16_t *countdown)
{
    if (*countdown > 0) {
        --*countdown;
    }
}
