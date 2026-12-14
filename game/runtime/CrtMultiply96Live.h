#pragma once
#include <stdint.h>
/* Native 12-byte decimal conversion intermediate, not a C long double. */
void CrtMultiplyRaw96Live(uint32_t left[3], const uint32_t right[3]); /* 0x0056A904 */
