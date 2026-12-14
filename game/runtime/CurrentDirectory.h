#pragma once

#include <stdint.h>

#include "runtime/CrtErrorTranslation.h"

/* Native entry 0x0056B2DD. On failure, writes the translated Win32 error to
   the supplied CRT error state and returns -1; success returns zero. */
int32_t ApplicationSetCurrentDirectory(CrtErrorState *crtErrorState,
                                      const char *directory);
