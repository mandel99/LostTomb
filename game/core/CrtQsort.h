#pragma once

#include <stddef.h>

#include "core/MemoryStrings.h"

/* Complete typed C translation of the statically linked CRT qsort at
   Pharaoh.exe 0x00562069 (cutoff 8, explicit 30-entry stack, signed partition
   size comparison as in the native code). */
void CrtQsort(void *base, size_t count, size_t elementSize,
    MemoryCompare compare);
