#pragma once

#include <stdint.h>

/* Native entry 0x004E7E40. The observed field is a signed 16-bit countdown
   in city player slot 1; its wider gameplay meaning is still unresolved. */
void CityPlayerOneCountdownAdvance(int16_t *countdown);
