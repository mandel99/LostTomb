#pragma once

#include <stdint.h>

/* Native00489950 and its CRT thunk00489940. The binary64 constant10.0,
 * FTOL and exact integer multiplications yield2000 in every x87 PC/RC mode.
 * The observed CRT consumer discards EAX; no incidental result is exposed.
 * This is the unsaved program owner BCA34C, not a per-frame derived value. */
void FarmMaxProgressInitialize(int32_t *maximum);
void FarmMaxProgressConstruct(int32_t *maximum);
