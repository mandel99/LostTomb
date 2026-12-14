#pragma once

#include <stdint.h>

/* Complete00406070/004060E0. Supply actual native DWORD arrays; the menu
   discards callback returns, so residual native EAX is not a C result. */
void DropdownResetFourDwordPairs(
    uint32_t first[4], uint32_t second[4]);
void DropdownResetTwoDwordPairs(
    uint32_t first[2], uint32_t second[2]);
