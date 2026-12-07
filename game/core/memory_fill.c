#include "pharaoh/core/memory_fill.h"

#define PHARAOH_MEMORY_FILL_BYTE_PATTERN UINT32_C(0x01010101)

/* 0040f8f0 writes complete DWORDs first, then the trailing bytes. */
void pharaoh_memory_fill_bytes(uint32_t *destination, uint32_t byte_count,
    uint8_t value)
{
    const uint32_t dword_count = byte_count >> 2;
    const uint32_t dword_value =
        (uint32_t)value * PHARAOH_MEMORY_FILL_BYTE_PATTERN;

    for (uint32_t index = 0; index < dword_count; ++index) {
        destination[index] = dword_value;
    }

    uint8_t *tail = (uint8_t *)(void *)(destination + dword_count);
    const uint32_t tail_bytes = byte_count & UINT32_C(3);
    for (uint32_t index = 0; index < tail_bytes; ++index) {
        tail[index] = value;
    }
}

/* Complete C translation of Pharaoh.exe 0x00455540. The count is signed:
 * eight-DWORD blocks run while count - 7 is positive, the tail while the
 * index is below the count. */
void pharaoh_memory_and_u32(
    uint32_t *destination, int32_t dword_count, uint32_t mask)
{
    uint32_t index = 0;
    if ((int32_t)((uint32_t)dword_count - 7u) > 0) {
        for (uint32_t blocks = (uint32_t)dword_count >> 3; blocks != 0u;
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
    while ((int32_t)index < dword_count) destination[index++] &= mask;
}
