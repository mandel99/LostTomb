/* CRT allocation over the small-block heap and the process heap. */
#include "pharaoh/runtime/crt_heap_alloc.h"

#include "pharaoh/core/memory_strings.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

enum {
    HEADER_BYTES = 0x14,
    REGION_BYTES = 0x41c4,
    REGION_GROUP_USE = 0x00,
    REGION_COUNTS = 0x04,          /* BYTE[64] entries per bin */
    REGION_GROUP_HIGH = 0x44,      /* DWORD[32] bins 0..31 */
    REGION_GROUP_LOW = 0xc4,       /* DWORD[32] bins 32..63 */
    REGION_GROUPS = 0x144,
    GROUP_BYTES = 0x204,           /* DWORD entry count + 64 list heads */
    GROUP_PAGES_BYTES = 0x8000,
    PAGE_BYTES = 0x1000,
    PAGE_FREE_BYTES = 0xff0,
    PAGE_START_SENTINEL = 0x08,    /* -1 before the first block of a page */
    PAGE_FIRST_BLOCK = 0x0c,       /* the page's free block: size, next, previous */
    PAGE_END_SENTINEL = PAGE_BYTES - 4,
    LAST_GROUP_PAGE = GROUP_PAGES_BYTES - PAGE_BYTES,
    BLOCK_NEXT = 4,                /* also the next link of a bin list head */
    BLOCK_PREVIOUS = 8,
    BLOCK_SIZE_ROUNDING = 2 * 4 + 0xf, /* size tag and footer, rounded to 16 bytes */
    LAST_BIN = 63,
    MAX_REQUEST = 0xffffffe0u
};

_Static_assert(sizeof(PharaohCrtSmallHeapState) == HEADER_BYTES, "native heap header size");

static uint32_t *u32(uint32_t address)
{
    return (uint32_t *)(uintptr_t)address;
}

static uint8_t *u8(uint32_t address)
{
    return (uint8_t *)(uintptr_t)address;
}

static uint32_t address_of(const void *pointer)
{
    return (uint32_t)(uintptr_t)pointer;
}

static HANDLE process_heap(const PharaohCrtHeapAllocContext *c)
{
    return (HANDLE)*c->heap->process_heap_01266a7c;
}

static uint32_t round_heap_request(uint32_t size)
{
    return ((size == 0 ? 1u : size) + 0xfu) & ~0xfu;
}

/* 0x00565AC4: append a header with a fresh region descriptor and 1 MiB reservation. */
PharaohCrtSmallHeapState *pharaoh_crt_small_heap_new_region(PharaohCrtHeapAllocContext *c)
{
    PharaohCrtSmallHeapFreeContext *h = c->heap;
    PharaohCrtSmallHeapState *header;
    void *memory;

    if (*h->dword_01266a74 == *c->header_capacity) {
        memory = HeapReAlloc(process_heap(c), 0, (void *)(uintptr_t)*h->dword_01266a78,
            (*c->header_capacity * 5u + 0x50u) * 4u);
        if (memory == NULL) {
            return NULL;
        }
        *c->header_capacity += 0x10u;
        *h->dword_01266a78 = address_of(memory);
    }
    header = (PharaohCrtSmallHeapState *)(uintptr_t)(*h->dword_01266a78 +
        *h->dword_01266a74 * HEADER_BYTES);
    memory = HeapAlloc(process_heap(c), HEAP_ZERO_MEMORY, REGION_BYTES);
    header->metadata_base = address_of(memory);
    if (memory == NULL) {
        return NULL;
    }
    memory = VirtualAlloc(NULL, 0x100000, MEM_RESERVE, PAGE_READWRITE);
    header->arena_base = address_of(memory);
    if (memory == NULL) {
        (void)HeapFree(process_heap(c), 0, (void *)(uintptr_t)header->metadata_base);
        return NULL;
    }
    header->region_bitmap = UINT32_MAX;
    header->nonempty_bins_low = 0;
    header->nonempty_bins_high = 0;
    ++*h->dword_01266a74;
    *u32(header->metadata_base + REGION_GROUP_USE) = UINT32_MAX;
    return header;
}

/* 0x00565B75: commit the first uncommitted 32 KiB group as eight free pages. */
int32_t pharaoh_crt_small_heap_new_group(PharaohCrtSmallHeapState *header)
{
    const uint32_t region = header->metadata_base;
    int32_t group = 0;
    uint32_t group_head, pages, page, sentinel;

    for (uint32_t bits = header->region_bitmap; (int32_t)bits >= 0; bits <<= 1) {
        ++group;
    }
    group_head = region + REGION_GROUPS + (uint32_t)group * GROUP_BYTES;
    /* Native initializes 63 list heads; head 63 is linked to the pages below. */
    for (uint32_t i = 0; i < LAST_BIN; ++i) {
        const uint32_t head = group_head + i * 8u;
        *u32(head + BLOCK_PREVIOUS) = head;
        *u32(head + BLOCK_NEXT) = head;
    }
    pages = header->arena_base + (uint32_t)group * GROUP_PAGES_BYTES;
    if (VirtualAlloc((void *)(uintptr_t)pages, GROUP_PAGES_BYTES, MEM_COMMIT, PAGE_READWRITE) == NULL) {
        return -1;
    }
    page = pages;
    do {
        const uint32_t block = page + PAGE_FIRST_BLOCK;
        *u32(page + PAGE_START_SENTINEL) = UINT32_MAX;
        *u32(page + PAGE_END_SENTINEL) = UINT32_MAX;
        *u32(block) = PAGE_FREE_BYTES;
        *u32(block + BLOCK_NEXT) = block + PAGE_BYTES;
        *u32(block + BLOCK_PREVIOUS) = block - PAGE_BYTES;
        *u32(block + PAGE_FREE_BYTES - 4u) = PAGE_FREE_BYTES; /* the size footer */
        page += PAGE_BYTES;
    } while (page <= pages + LAST_GROUP_PAGE);
    sentinel = group_head + LAST_BIN * 8u;
    *u32(sentinel + BLOCK_NEXT) = pages + PAGE_FIRST_BLOCK;
    *u32(pages + PAGE_FIRST_BLOCK + BLOCK_PREVIOUS) = sentinel;
    *u32(sentinel + BLOCK_PREVIOUS) = pages + LAST_GROUP_PAGE + PAGE_FIRST_BLOCK;
    *u32(pages + LAST_GROUP_PAGE + PAGE_FIRST_BLOCK + BLOCK_NEXT) = sentinel;
    *u32(region + REGION_GROUP_HIGH + (uint32_t)group * 4u) = 0;
    *u32(region + REGION_GROUP_LOW + (uint32_t)group * 4u) = 1;
    if ((*u8(region + REGION_COUNTS + LAST_BIN))++ == 0) {
        header->nonempty_bins_high |= 1u;
    }
    header->region_bitmap &= ~(UINT32_C(0x80000000) >> ((uint32_t)group & 31u));
    return group;
}

static int header_has_bin(const PharaohCrtSmallHeapState *h, uint32_t high, uint32_t low)
{
    return (h->nonempty_bins_high & low) != 0 || (h->nonempty_bins_low & high) != 0;
}

static int group_has_bin(uint32_t region, uint32_t group, uint32_t high, uint32_t low)
{
    return (*u32(region + REGION_GROUP_LOW + group * 4u) & low) != 0 ||
        (*u32(region + REGION_GROUP_HIGH + group * 4u) & high) != 0;
}

/* Native masks: bins 0..31 live in the first header/group word, 32..63 in the second. */
static void bin_clear(PharaohCrtSmallHeapState *h, uint32_t region, uint32_t group, int32_t bin)
{
    uint8_t *count = u8(region + REGION_COUNTS + (uint32_t)bin);
    if (bin < 32) {
        const uint32_t mask = ~(UINT32_C(0x80000000) >> ((uint32_t)bin & 31u));
        *u32(region + REGION_GROUP_HIGH + group * 4u) &= mask;
        if (--*count == 0) {
            h->nonempty_bins_low &= mask;
        }
    } else {
        const uint32_t mask = ~(UINT32_C(0x80000000) >> ((uint32_t)(bin - 32) & 31u));
        *u32(region + REGION_GROUP_LOW + group * 4u) &= mask;
        if (--*count == 0) {
            h->nonempty_bins_high &= mask;
        }
    }
}

static void bin_set(PharaohCrtSmallHeapState *h, uint32_t region, uint32_t group, int32_t bin)
{
    uint8_t *count = u8(region + REGION_COUNTS + (uint32_t)bin);
    if (bin < 32) {
        const uint32_t mask = UINT32_C(0x80000000) >> ((uint32_t)bin & 31u);
        if ((*count)++ == 0) {
            h->nonempty_bins_low |= mask;
        }
        *u32(region + REGION_GROUP_HIGH + group * 4u) |= mask;
    } else {
        const uint32_t mask = UINT32_C(0x80000000) >> ((uint32_t)(bin - 32) & 31u);
        if ((*count)++ == 0) {
            h->nonempty_bins_high |= mask;
        }
        *u32(region + REGION_GROUP_LOW + group * 4u) |= mask;
    }
}

/* 0x005657BB: allocate a small block (rounded to 16 bytes with a 4-byte tag). */
void *pharaoh_crt_small_heap_alloc(PharaohCrtHeapAllocContext *c, uint32_t size)
{
    PharaohCrtSmallHeapFreeContext *g = c->heap;
    const uint32_t list = *g->dword_01266a78;
    const uint32_t end = list + *g->dword_01266a74 * HEADER_BYTES;
    const uint32_t scan_start = *g->word_01266a6c;
    const uint32_t block_size = (size + BLOCK_SIZE_ROUNDING) & ~0xfu;
    const int32_t wanted = ((int32_t)(size + BLOCK_SIZE_ROUNDING) >> 4) - 1;
    uint32_t high, low, scan, region, group_head, bits, entry;
    int32_t group, bin, remaining, new_bin;
    PharaohCrtSmallHeapState *h;

    if (wanted < 32) {
        high = UINT32_MAX >> ((uint32_t)wanted & 31u);
        low = UINT32_MAX;
    } else {
        low = UINT32_MAX >> ((uint32_t)(wanted - 32) & 31u);
        high = 0;
    }
    scan = scan_start;
    while (scan < end && !header_has_bin((PharaohCrtSmallHeapState *)(uintptr_t)scan, high, low)) {
        scan += HEADER_BYTES;
    }
    if (scan == end) {
        scan = list;
        while (scan < scan_start && !header_has_bin((PharaohCrtSmallHeapState *)(uintptr_t)scan, high, low)) {
            scan += HEADER_BYTES;
        }
        if (scan == scan_start) {
            while (scan < end && ((PharaohCrtSmallHeapState *)(uintptr_t)scan)->region_bitmap == 0) {
                scan += HEADER_BYTES;
            }
            if (scan == end) {
                scan = list;
                while (scan < scan_start && ((PharaohCrtSmallHeapState *)(uintptr_t)scan)->region_bitmap == 0) {
                    scan += HEADER_BYTES;
                }
                if (scan == scan_start) {
                    h = pharaoh_crt_small_heap_new_region(c);
                    if (h == NULL) {
                        return NULL;
                    }
                    scan = address_of(h);
                }
            }
            h = (PharaohCrtSmallHeapState *)(uintptr_t)scan;
            *u32(h->metadata_base + REGION_GROUP_USE) = (uint32_t)pharaoh_crt_small_heap_new_group(h);
            if (*u32(h->metadata_base + REGION_GROUP_USE) == UINT32_MAX) {
                return NULL;
            }
        }
    }
    h = (PharaohCrtSmallHeapState *)(uintptr_t)scan;
    region = h->metadata_base;
    group = (int32_t)*u32(region + REGION_GROUP_USE);
    if (group == -1 || !group_has_bin(region, (uint32_t)group, high, low)) {
        group = 0;
        while (!group_has_bin(region, (uint32_t)group, high, low)) {
            ++group;
        }
    }
    group_head = region + REGION_GROUPS + (uint32_t)group * GROUP_BYTES;
    bin = 0;
    bits = *u32(region + REGION_GROUP_HIGH + (uint32_t)group * 4u) & high;
    if (bits == 0) {
        bits = *u32(region + REGION_GROUP_LOW + (uint32_t)group * 4u) & low;
        bin = 32;
    }
    for (; (int32_t)bits >= 0; bits <<= 1) {
        ++bin;
    }
    entry = *u32(group_head + 4u + (uint32_t)bin * 8u);
    remaining = (int32_t)(*u32(entry) - block_size);
    new_bin = (remaining >> 4) - 1;
    if (new_bin > LAST_BIN) {
        new_bin = LAST_BIN;
    }
    *g->word_01266a6c = scan;
    if (new_bin != bin) {
        const uint32_t next = *u32(entry + 4u), previous = *u32(entry + 8u);
        if (next == previous) {
            bin_clear(h, region, (uint32_t)group, bin);
        }
        *u32(previous + 4u) = next;
        *u32(next + 8u) = previous;
        if (remaining != 0) {
            const uint32_t sentinel = group_head + (uint32_t)new_bin * 8u;
            *u32(entry + 4u) = *u32(sentinel + 4u);
            *u32(entry + 8u) = sentinel;
            *u32(sentinel + 4u) = entry;
            *u32(*u32(entry + 4u) + 8u) = entry;
            if (*u32(entry + 4u) == *u32(entry + 8u)) {
                bin_set(h, region, (uint32_t)group, new_bin);
            }
        }
    }
    if (remaining != 0) {
        *u32(entry) = (uint32_t)remaining;
        *u32(entry + (uint32_t)remaining - 4u) = (uint32_t)remaining;
    }
    entry += (uint32_t)remaining;
    *u32(entry) = block_size + 1u;
    *u32(entry + block_size - 4u) = block_size + 1u;
    if ((*u32(group_head))++ == 0 && address_of(*g->heap_state_list_01266a70) == scan &&
        (uint32_t)group == *g->word_01266a68) {
        *g->heap_state_list_01266a70 = NULL;
    }
    *u32(region + REGION_GROUP_USE) = (uint32_t)group;
    return (void *)(uintptr_t)(entry + 4u);
}

/* 0x00561BA6: small heap below the threshold, otherwise the process heap. */
void *pharaoh_crt_heap_allocate(PharaohCrtHeapAllocContext *c, uint32_t size)
{
    if (size <= *c->small_threshold) {
        void *block = pharaoh_crt_small_heap_alloc(c, size);
        if (block != NULL) {
            return block;
        }
    }
    return HeapAlloc(process_heap(c), 0, round_heap_request(size));
}

/* 0x00561B7A */
void *pharaoh_crt_new_handler_malloc(PharaohCrtHeapAllocContext *c, size_t size, int32_t new_mode)
{
    if (size <= MAX_REQUEST) {
        do {
            void *block = pharaoh_crt_heap_allocate(c, (uint32_t)size);
            if (block != NULL) {
                return block;
            }
            if (new_mode == 0) {
                return NULL;
            }
        } while (pharaoh_crt_invoke_new_handler(c->new_handler, (uint32_t)size) != 0);
    }
    return NULL;
}

/* 0x00561B68 */
void *pharaoh_crt_malloc(PharaohCrtHeapAllocContext *c, size_t size)
{
    return pharaoh_crt_new_handler_malloc(c, size, *c->new_mode);
}

/* 0x00561A1D: operator new always retries through the new handler. */
void *pharaoh_crt_operator_new(PharaohCrtHeapAllocContext *c, uint32_t size)
{
    return pharaoh_crt_new_handler_malloc(c, size, 1);
}

/* 0x00561A2B */
void pharaoh_crt_free(PharaohCrtHeapAllocContext *c, void *allocation)
{
    pharaoh_crt_heap_free(c->heap, allocation);
}

/* 0x00563129: the count*size product is not overflow checked, as natively. */
void *pharaoh_crt_calloc(PharaohCrtHeapAllocContext *c, uint32_t count, uint32_t size)
{
    const uint32_t bytes = count * size;
    uint32_t rounded = bytes;

    if (bytes <= MAX_REQUEST) {
        rounded = round_heap_request(bytes);
    }
    do {
        if (rounded <= MAX_REQUEST) {
            void *block;
            if (bytes <= *c->small_threshold) {
                block = pharaoh_crt_small_heap_alloc(c, bytes);
                if (block != NULL) {
                    (void)pharaoh_memory_set(block, 0, bytes);
                    return block;
                }
            }
            block = HeapAlloc(process_heap(c), HEAP_ZERO_MEMORY, rounded);
            if (block != NULL) {
                return block;
            }
        }
        if (*c->new_mode == 0) {
            return NULL;
        }
    } while (pharaoh_crt_invoke_new_handler(c->new_handler, rounded) != 0);
    return NULL;
}

/* Move a small-heap block into a process-heap block of `size` bytes. */
static void *move_to_process_heap(PharaohCrtHeapAllocContext *c, PharaohCrtSmallHeapState *h,
    void *allocation, uint32_t *size)
{
    void *block;
    uint32_t old_size;

    *size = round_heap_request(*size);
    block = HeapAlloc(process_heap(c), 0, *size);
    if (block == NULL) {
        return NULL;
    }
    old_size = *u32(address_of(allocation) - 4u) - 1u;
    (void)pharaoh_memory_move(block, allocation, *size <= old_size ? *size : old_size);
    pharaoh_crt_small_heap_free(c->heap, h, allocation);
    return block;
}

/* 0x005645A0 */
void *pharaoh_crt_realloc(PharaohCrtHeapAllocContext *c, void *allocation, uint32_t size)
{
    if (allocation == NULL) {
        return pharaoh_crt_malloc(c, size);
    }
    if (size == 0) {
        pharaoh_crt_heap_free(c->heap, allocation);
        return NULL;
    }
    do {
        if (size <= MAX_REQUEST) {
            PharaohCrtSmallHeapState *h = (PharaohCrtSmallHeapState *)(void *)
                pharaoh_crt_small_heap_find_region(
                    (const PharaohCrtSmallHeapRegion *)(uintptr_t)*c->heap->dword_01266a78,
                    *c->heap->dword_01266a74, address_of(allocation));
            void *block;

            if (h == NULL) {
                size = round_heap_request(size);
                block = HeapReAlloc(process_heap(c), 0, allocation, size);
            } else {
                block = NULL;
                if (size <= *c->small_threshold) {
                    if (pharaoh_crt_small_heap_resize_in_place(h, allocation, size) != 0) {
                        return allocation;
                    }
                    block = pharaoh_crt_small_heap_alloc(c, size);
                    if (block != NULL) {
                        const uint32_t old_size = *u32(address_of(allocation) - 4u) - 1u;
                        (void)pharaoh_memory_move(block, allocation, size <= old_size ? size : old_size);
                        pharaoh_crt_small_heap_free(c->heap, h, allocation);
                        return block;
                    }
                }
                block = move_to_process_heap(c, h, allocation, &size);
            }
            if (block != NULL) {
                return block;
            }
        }
        if (*c->new_mode == 0) {
            return NULL;
        }
    } while (pharaoh_crt_invoke_new_handler(c->new_handler, size) != 0);
    return NULL;
}
