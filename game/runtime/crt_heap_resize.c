#include "pharaoh/runtime/crt_heap_resize.h"
#include "pharaoh/runtime/crt_small_heap_free.h"
#include "pharaoh/core/memory_strings.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

enum {
    PHARAOH_CRT_BIN_COUNT = 64,
    PHARAOH_CRT_REGION_SHIFT = 15,
    PHARAOH_CRT_METADATA_COUNTS = 0x04,
    PHARAOH_CRT_METADATA_REGION_LOW = 0x44,
    PHARAOH_CRT_METADATA_REGION_HIGH = 0xC4,
    PHARAOH_CRT_METADATA_REGION_BINS = 0x144,
    PHARAOH_CRT_REGION_BIN_STRIDE = 0x204,
    PHARAOH_CRT_GROUP_PAGES_BYTES = 0x8000,
    PHARAOH_CRT_BLOCK_SIZE_ROUNDING = 2 * 4 + 0xf /* size tag and footer, rounded to 16 */
};

typedef struct PharaohCrtSmallFreeBlock {
    uint32_t size;
    uint32_t previous;
    uint32_t next;
} PharaohCrtSmallFreeBlock;

_Static_assert(sizeof(PharaohCrtSmallHeapRegion) == 0x14,
               "native small-heap region stride changed");
_Static_assert(sizeof(PharaohCrtSmallHeapState) == 0x14,
               "native small-heap state stride changed");

/* Complete typed translation of Pharaoh.exe 0x00565465. */
const PharaohCrtSmallHeapRegion *pharaoh_crt_small_heap_find_region(
    const PharaohCrtSmallHeapRegion *regions, uint32_t region_count,
    uint32_t address)
{
    for (uint32_t index = 0; index < region_count; ++index) {
        if (address - regions[index].base < UINT32_C(0x100000))
            return &regions[index];
    }
    return NULL;
}

/* Complete typed translation of Pharaoh.exe 0x005647C2. */
size_t pharaoh_crt_heap_allocation_size(
    const PharaohCrtSmallHeapRegion *regions, uint32_t region_count,
    void *process_heap, const void *allocation)
{
    const uint32_t address = (uint32_t)(uintptr_t)allocation;
    if (pharaoh_crt_small_heap_find_region(
            regions, region_count, address) != NULL) {
        uint32_t tagged_size;
        memcpy(&tagged_size, (const uint8_t *)allocation - 4,
            sizeof(tagged_size));
        return (size_t)(tagged_size - 9u);
    }
    return HeapSize((HANDLE)process_heap, 0, allocation);
}

_Static_assert(offsetof(PharaohCrtSmallHeapState, arena_base) == 0x0C,
               "native small-heap arena offset changed");
_Static_assert(offsetof(PharaohCrtSmallHeapState, metadata_base) == 0x10,
               "native small-heap metadata offset changed");
_Static_assert(offsetof(PharaohCrtSmallFreeBlock, previous) == 4 &&
               offsetof(PharaohCrtSmallFreeBlock, next) == 8,
               "native free-block links changed");

static uint32_t native_address(const void *pointer)
{
    return (uint32_t)(uintptr_t)pointer;
}

static uint32_t *native_u32(uint32_t address)
{
    return (uint32_t *)(uintptr_t)address;
}

static uint8_t *native_u8(uint32_t address)
{
    return (uint8_t *)(uintptr_t)address;
}

static uint32_t bin_for_size(uint32_t size)
{
    uint32_t bin = (size >> 4) - 1u;
    return bin < PHARAOH_CRT_BIN_COUNT ? bin : PHARAOH_CRT_BIN_COUNT - 1u;
}

static uint32_t bin_mask(uint32_t bin)
{
    return UINT32_C(0x80000000) >> (bin & 31u);
}

static uint32_t bin_sentinel(uint32_t metadata, uint32_t region, uint32_t bin)
{
    return metadata + PHARAOH_CRT_METADATA_REGION_BINS +
        region * PHARAOH_CRT_REGION_BIN_STRIDE + bin * 8u;
}

static void remove_nonempty_bin(PharaohCrtSmallHeapState *heap,
    uint32_t metadata, uint32_t region, uint32_t bin)
{
    const uint32_t mask = bin_mask(bin);
    const uint32_t map_offset = bin < 32u ?
        PHARAOH_CRT_METADATA_REGION_LOW : PHARAOH_CRT_METADATA_REGION_HIGH;
    uint8_t *count = native_u8(metadata + PHARAOH_CRT_METADATA_COUNTS + bin);
    uint32_t *region_map = native_u32(metadata + map_offset + region * 4u);

    *region_map &= ~mask;
    --*count;
    if (*count == 0u) {
        if (bin < 32u)
            heap->nonempty_bins_low &= ~mask;
        else
            heap->nonempty_bins_high &= ~mask;
    }
}

static void unlink_free_block(PharaohCrtSmallHeapState *heap,
    uint32_t metadata, uint32_t region, uint32_t block_address, uint32_t bin)
{
    PharaohCrtSmallFreeBlock *block =
        (PharaohCrtSmallFreeBlock *)(uintptr_t)block_address;

    if (block->previous == block->next)
        remove_nonempty_bin(heap, metadata, region, bin);
    *native_u32(block->next + 4u) = block->previous;
    *native_u32(block->previous + 8u) = block->next;
}

static void insert_free_block(PharaohCrtSmallHeapState *heap,
    uint32_t metadata, uint32_t region, uint32_t block_address, uint32_t size)
{
    const uint32_t bin = bin_for_size(size);
    const uint32_t sentinel = bin_sentinel(metadata, region, bin);
    PharaohCrtSmallFreeBlock *block =
        (PharaohCrtSmallFreeBlock *)(uintptr_t)block_address;

    block->previous = *native_u32(sentinel + 4u);
    block->next = sentinel;
    *native_u32(sentinel + 4u) = block_address;
    *native_u32(block->previous + 8u) = block_address;
    if (block->previous == block->next) {
        const uint32_t mask = bin_mask(bin);
        const uint32_t map_offset = bin < 32u ?
            PHARAOH_CRT_METADATA_REGION_LOW : PHARAOH_CRT_METADATA_REGION_HIGH;
        uint8_t *count = native_u8(metadata + PHARAOH_CRT_METADATA_COUNTS + bin);
        uint32_t *region_map = native_u32(metadata + map_offset + region * 4u);
        const uint8_t old_count = *count;

        *count = (uint8_t)(old_count + 1u);
        if (old_count == 0u) {
            if (bin < 32u)
                heap->nonempty_bins_low |= mask;
            else
                heap->nonempty_bins_high |= mask;
        }
        *region_map |= mask;
    }
}

/* Complete typed translation of Pharaoh.exe 0x00565490. */
void pharaoh_crt_small_heap_free(PharaohCrtSmallHeapFreeContext *context,
    PharaohCrtSmallHeapState *heap, void *allocation)
{
    const uint32_t allocation_address = native_address(allocation);
    const uint32_t metadata = heap->metadata_base;
    const uint32_t region =
        (allocation_address - heap->arena_base) >> PHARAOH_CRT_REGION_SHIFT;
    const uint32_t tagged_size = *native_u32(allocation_address - 4u);
    const uint32_t previous_tag = *native_u32(allocation_address - 8u);
    uint32_t block_address = allocation_address - 4u;
    uint32_t block_size = tagged_size - 1u;
    const uint32_t next_address = block_address + block_size;
    const uint32_t next_tag = *native_u32(next_address);
    uint32_t *const region_free_blocks = native_u32(metadata +
        PHARAOH_CRT_METADATA_REGION_BINS + region * PHARAOH_CRT_REGION_BIN_STRIDE);
    uint32_t saved_region_index = *context->word_01266a68;
    PharaohCrtSmallHeapState *saved_heap_list =
        *context->heap_state_list_01266a70;

    if ((next_tag & 1u) == 0u) {
        unlink_free_block(heap, metadata, region, next_address,
            bin_for_size(next_tag));
        block_size += next_tag;
    }

    {
        uint32_t previous_bin = UINT32_MAX;
        if ((previous_tag & 1u) == 0u) {
            previous_bin = bin_for_size(previous_tag);
            block_address -= previous_tag;
            block_size += previous_tag;
            if (previous_bin != bin_for_size(block_size))
                unlink_free_block(heap, metadata, region, block_address,
                    previous_bin);
        }

        if ((previous_tag & 1u) != 0u ||
            previous_bin != bin_for_size(block_size)) {
            insert_free_block(heap, metadata, region, block_address,
                block_size);
        }
    }

    *native_u32(block_address) = block_size;
    *native_u32(block_address + block_size - 4u) = block_size;
    --*region_free_blocks;

    if (*region_free_blocks == 0u) {
        saved_region_index = region;
        saved_heap_list = heap;
        if (*context->heap_state_list_01266a70 != NULL) {
            PharaohCrtSmallHeapState *const heap_list =
                *context->heap_state_list_01266a70;
            const uint32_t region_mask = UINT32_C(0x80000000) >>
                (*context->word_01266a68 & 31u);
            uint8_t *const metadata_region_count = native_u8(
                heap_list->metadata_base + PHARAOH_CRT_METADATA_COUNTS +
                PHARAOH_CRT_BIN_COUNT - 1u);

            (void)VirtualFree((void *)(uintptr_t)(heap_list->arena_base +
                *context->word_01266a68 * PHARAOH_CRT_GROUP_PAGES_BYTES),
                PHARAOH_CRT_GROUP_PAGES_BYTES, MEM_DECOMMIT);
            heap_list->region_bitmap |= region_mask;
            *native_u32(heap_list->metadata_base + PHARAOH_CRT_METADATA_REGION_HIGH +
                *context->word_01266a68 * 4u) = 0;
            --*metadata_region_count;
            if (*metadata_region_count == 0u)
                heap_list->nonempty_bins_high &= ~UINT32_C(1);

            if (heap_list->region_bitmap == UINT32_MAX) {
                const uint32_t heap_list_address = native_address(heap_list);
                const uint32_t move_bytes = *context->dword_01266a74 *
                    (uint32_t)sizeof(PharaohCrtSmallHeapState) - heap_list_address -
                    (uint32_t)sizeof(PharaohCrtSmallHeapState) + *context->dword_01266a78;

                (void)VirtualFree((void *)(uintptr_t)heap_list->arena_base,
                    0, MEM_RELEASE);
                (void)HeapFree((HANDLE)*context->process_heap_01266a7c,
                    0, (void *)(uintptr_t)heap_list->metadata_base);
                (void)pharaoh_memory_move_crt_00562880(heap_list,
                    heap_list + 1, move_bytes);
                --*context->dword_01266a74;
                if (heap_list_address < native_address(heap))
                    heap = (PharaohCrtSmallHeapState *)((uint8_t *)heap -
                        sizeof(*heap));
                *context->word_01266a6c = *context->dword_01266a78;
                saved_heap_list = heap;
            }
        }
    }

    *context->heap_state_list_01266a70 = saved_heap_list;
    *context->word_01266a68 = saved_region_index;
}

/* Complete typed translation of Pharaoh.exe 0x00561BDC. */
void pharaoh_crt_heap_free(PharaohCrtSmallHeapFreeContext *context,
    void *allocation)
{
    const PharaohCrtSmallHeapRegion *heap_region;

    if (allocation == NULL) return;
    heap_region = pharaoh_crt_small_heap_find_region(
        (const PharaohCrtSmallHeapRegion *)(uintptr_t)
            *context->dword_01266a78, /* header list, as native 0x00565465 */
        *context->dword_01266a74, native_address(allocation));
    if (heap_region != NULL) {
        pharaoh_crt_small_heap_free(context,
            (PharaohCrtSmallHeapState *)(void *)heap_region, allocation);
        return;
    }

    (void)HeapFree((HANDLE)*context->process_heap_01266a7c, 0, allocation);
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00565C70. */
int32_t pharaoh_crt_small_heap_resize_in_place(
    PharaohCrtSmallHeapState *heap, void *payload, uint32_t requested_bytes)
{
    const uint32_t payload_address = native_address(payload);
    const uint32_t metadata = heap->metadata_base;
    const uint32_t requested_size =
        (requested_bytes + PHARAOH_CRT_BLOCK_SIZE_ROUNDING) & ~0x0Fu;
    const uint32_t region =
        (payload_address - heap->arena_base) >> PHARAOH_CRT_REGION_SHIFT;
    const uint32_t tagged_old_size = *native_u32(payload_address - 4u);
    const uint32_t old_size = tagged_old_size - 1u;
    const uint32_t next_address = payload_address + tagged_old_size - 5u;
    const uint32_t next_size = *native_u32(next_address);

    if ((int32_t)old_size < (int32_t)requested_size) {
        uint32_t remainder;

        if ((next_size & 1u) != 0u ||
            (int32_t)(next_size + old_size) < (int32_t)requested_size)
            return 0;
        unlink_free_block(heap, metadata, region, next_address,
                          bin_for_size(next_size));
        remainder = next_size + (old_size - requested_size);
        if ((int32_t)remainder > 0) {
            const uint32_t remainder_address =
                payload_address - 4u + requested_size;
            insert_free_block(heap, metadata, region, remainder_address, remainder);
            *native_u32(remainder_address) = remainder;
            *native_u32(remainder_address + remainder - 4u) = remainder;
        }
        *native_u32(payload_address - 4u) = requested_size + 1u;
        *native_u32(payload_address + requested_size - 8u) = requested_size + 1u;
    } else if ((int32_t)requested_size < (int32_t)old_size) {
        uint32_t free_size = old_size - requested_size;
        const uint32_t free_address = payload_address - 4u + requested_size;

        *native_u32(payload_address - 4u) = requested_size + 1u;
        *native_u32(free_address - 4u) = requested_size + 1u;
        if ((next_size & 1u) == 0u) {
            unlink_free_block(heap, metadata, region, next_address,
                              bin_for_size(next_size));
            free_size += next_size;
        }
        insert_free_block(heap, metadata, region, free_address, free_size);
        *native_u32(free_address) = free_size;
        *native_u32(free_address + free_size - 4u) = free_size;
    }
    return 1;
}
