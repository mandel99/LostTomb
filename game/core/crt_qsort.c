#include "pharaoh/core/crt_qsort.h"

#include <stdint.h>

enum { CUTOFF = 8, STACK_DEPTH = 30 };

/* 0x00562069 */
void pharaoh_crt_qsort(void *base, size_t count, size_t element_size,
    PharaohMemoryCompare compare)
{
    unsigned char *lo_stack[STACK_DEPTH];
    unsigned char *hi_stack[STACK_DEPTH];
    int32_t depth = 0;
    unsigned char *lo, *hi;

    if (count < 2 || element_size == 0) {
        return;
    }
    lo = (unsigned char *)base;
    hi = lo + (count - 1) * element_size;
    for (;;) {
        const size_t size = (size_t)(hi - lo) / element_size + 1;
        if (size <= CUTOFF) {
            pharaoh_memory_selection_sort(lo, hi, element_size, compare);
        } else {
            unsigned char *low_guy = lo;
            unsigned char *high_guy = hi + element_size;
            pharaoh_memory_swap(lo + (size >> 1) * element_size, lo, element_size);
            for (;;) {
                do {
                    low_guy += element_size;
                } while (low_guy <= hi && compare(low_guy, lo) <= 0);
                do {
                    high_guy -= element_size;
                } while (high_guy > lo && compare(high_guy, lo) >= 0);
                if (high_guy < low_guy) {
                    break;
                }
                pharaoh_memory_swap(low_guy, high_guy, element_size);
            }
            pharaoh_memory_swap(lo, high_guy, element_size);
            /* Native compares the two partition spans as signed 32-bit values. */
            if ((int32_t)((high_guy - lo) - 1) < (int32_t)(hi - low_guy)) {
                if (low_guy < hi) {
                    lo_stack[depth] = low_guy;
                    hi_stack[depth] = hi;
                    ++depth;
                }
                if (lo + element_size < high_guy) {
                    hi = high_guy - element_size;
                    continue;
                }
            } else {
                if (lo + element_size < high_guy) {
                    lo_stack[depth] = lo;
                    hi_stack[depth] = high_guy - element_size;
                    ++depth;
                }
                if (low_guy < hi) {
                    lo = low_guy;
                    continue;
                }
            }
        }
        if (--depth < 0) {
            return;
        }
        lo = lo_stack[depth];
        hi = hi_stack[depth];
    }
}
