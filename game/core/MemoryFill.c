#include "core/MemoryFill.h"

#define MemoryFillBytePattern UINT32_C(0x01010101)

/* 0040f8f0 writes complete DWORDs first, then the trailing bytes. */
void MemoryFillBytes(uint32_t *destination, uint32_t byteCount,
    uint8_t value)
{
    const uint32_t dwordCount = byteCount >> 2;
    const uint32_t dwordValue =
        (uint32_t)value * MemoryFillBytePattern;

    for (uint32_t index = 0; index < dwordCount; ++index) {
        destination[index] = dwordValue;
    }

    uint8_t *tail = (uint8_t *)(void *)(destination + dwordCount);
    const uint32_t tailBytes = byteCount & UINT32_C(3);
    for (uint32_t index = 0; index < tailBytes; ++index) {
        tail[index] = value;
    }
}

/* Complete C translation of Pharaoh.exe 0x00455540. The count is signed:
 * eight-DWORD blocks run while count - 7 is positive, the tail while the
 * index is below the count. */
void MemoryAndU32(
    uint32_t *destination, int32_t dwordCount, uint32_t mask)
{
    uint32_t index = 0;
    if ((int32_t)((uint32_t)dwordCount - 7u) > 0) {
        for (uint32_t blocks = (uint32_t)dwordCount >> 3; blocks != 0u;
             --blocks) {
            destination[index + 0] &= mask;
            destination[index + 1] &= mask;
            destination[index + 2] &= mask;
            destination[index + 3] &= mask;
            destination[index + 4] &= mask;
            destination[index + 5] &= mask;
            destination[index + 6] &= mask;
            destination[index + 7] &= mask;
            index += 8;
        }
    }
    while ((int32_t)index < dwordCount) destination[index++] &= mask;
}
