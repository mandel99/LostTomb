#pragma once

#include <stdint.h>

/* Native entry 0x00561F30. The native ABI supplies byteCount in EAX and
 * installs the returned address as ESP; this C owner implements every probe. */
uintptr_t CrtStackProbe(uintptr_t callerStackPointer,
                                  uint32_t byteCount);
