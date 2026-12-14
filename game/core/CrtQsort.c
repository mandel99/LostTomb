#include "core/CrtQsort.h"

#include <stdint.h>

enum { Cutoff = 8, StackDepth = 30 };

/* 0x00562069 */
void CrtQsort(void *base, size_t count, size_t elementSize,
    MemoryCompare compare)
{
    unsigned char *loStack[StackDepth];
    unsigned char *hiStack[StackDepth];
    int32_t depth = 0;
    unsigned char *lo, *hi;

    if (count < 2 || elementSize == 0) {
        return;
    }
    lo = (unsigned char *)base;
    hi = lo + (count - 1) * elementSize;
    for (;;) {
        const size_t size = (size_t)(hi - lo) / elementSize + 1;
        if (size <= Cutoff) {
            MemorySelectionSort(lo, hi, elementSize, compare);
        } else {
            unsigned char *lowGuy = lo;
            unsigned char *highGuy = hi + elementSize;
            MemorySwap(lo + (size >> 1) * elementSize, lo, elementSize);
            for (;;) {
                do {
                    lowGuy += elementSize;
                } while (lowGuy <= hi && compare(lowGuy, lo) <= 0);
                do {
                    highGuy -= elementSize;
                } while (highGuy > lo && compare(highGuy, lo) >= 0);
                if (highGuy < lowGuy) {
                    break;
                }
                MemorySwap(lowGuy, highGuy, elementSize);
            }
            MemorySwap(lo, highGuy, elementSize);
            /* Native compares the two partition spans as signed 32-bit values. */
            if ((int32_t)((highGuy - lo) - 1) < (int32_t)(hi - lowGuy)) {
                if (lowGuy < hi) {
                    loStack[depth] = lowGuy;
                    hiStack[depth] = hi;
                    ++depth;
                }
                if (lo + elementSize < highGuy) {
                    hi = highGuy - elementSize;
                    continue;
                }
            } else {
                if (lo + elementSize < highGuy) {
                    loStack[depth] = lo;
                    hiStack[depth] = highGuy - elementSize;
                    ++depth;
                }
                if (lowGuy < hi) {
                    lo = lowGuy;
                    continue;
                }
            }
        }
        if (--depth < 0) {
            return;
        }
        lo = loStack[depth];
        hi = hiStack[depth];
    }
}
