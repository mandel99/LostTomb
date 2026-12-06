#ifndef PHARAOH_CORE_CRT_QSORT_H
#define PHARAOH_CORE_CRT_QSORT_H

#include <stddef.h>

#include "pharaoh/core/memory_strings.h"

/* Complete typed C translation of the statically linked CRT qsort at
   Pharaoh.exe 0x00562069 (cutoff 8, explicit 30-entry stack, signed partition
   size comparison as in the native code). */
void pharaoh_crt_qsort(void *base, size_t count, size_t element_size,
    PharaohMemoryCompare compare);

#endif
