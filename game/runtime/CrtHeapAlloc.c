/* CRT allocation over the small-block heap and the process heap. */
#include "runtime/CrtHeapAlloc.h"

#include "core/MemoryStrings.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

enum {
    HeaderBytes = 0x14,
    RegionBytes = 0x41c4,
    RegionGroupUse = 0x00,
    RegionCounts = 0x04,          /* BYTE[64] entries per bin */
    RegionGroupHigh = 0x44,      /* DWORD[32] bins 0..31 */
    RegionGroupLow = 0xc4,       /* DWORD[32] bins 32..63 */
    RegionGroups = 0x144,
    GroupBytes = 0x204,           /* DWORD entry count + 64 list heads */
    GroupPagesBytes = 0x8000,
    PageBytes = 0x1000,
    PageFreeBytes = 0xff0,
    PageStartSentinel = 0x08,    /* -1 before the first block of a page */
    PageFirstBlock = 0x0c,       /* the page's free block: size, next, previous */
    PageEndSentinel = PageBytes - 4,
    LastGroupPage = GroupPagesBytes - PageBytes,
    BlockNext = 4,                /* also the next link of a bin list head */
    BlockPrevious = 8,
    BlockSizeRounding = 2 * 4 + 0xf, /* size tag and footer, rounded to 16 bytes */
    LastBin = 63,
    MaxRequest = 0xffffffe0u
};

_Static_assert(sizeof(CrtSmallHeapState) == HeaderBytes, "native heap header size");

static uint32_t *U32(uint32_t address)
{
    return (uint32_t *)(uintptr_t)address;
}

static uint8_t *U8(uint32_t address)
{
    return (uint8_t *)(uintptr_t)address;
}

static uint32_t AddressOf(const void *pointer)
{
    return (uint32_t)(uintptr_t)pointer;
}

static HANDLE ProcessHeap(const CrtHeapAllocContext *c)
{
    return (HANDLE)*c->heap->processHeap01266a7c;
}

static uint32_t RoundHeapRequest(uint32_t size)
{
    return ((size == 0 ? 1u : size) + 0xfu) & ~0xfu;
}

/* 0x00565AC4: append a header with a fresh region descriptor and 1 MiB reservation. */
CrtSmallHeapState *CrtSmallHeapNewRegion(CrtHeapAllocContext *c)
{
    CrtSmallHeapFreeContext *h = c->heap;
    CrtSmallHeapState *header;
    void *memory;

    if (*h->dword01266a74 == *c->headerCapacity) {
        memory = HeapReAlloc(ProcessHeap(c), 0, (void *)(uintptr_t)*h->dword01266a78,
            (*c->headerCapacity * 5u + 0x50u) * 4u);
        if (memory == NULL) {
            return NULL;
        }
        *c->headerCapacity += 0x10u;
        *h->dword01266a78 = AddressOf(memory);
    }
    header = (CrtSmallHeapState *)(uintptr_t)(*h->dword01266a78 +
        *h->dword01266a74 * HeaderBytes);
    memory = HeapAlloc(ProcessHeap(c), HEAP_ZERO_MEMORY, RegionBytes);
    header->metadataBase = AddressOf(memory);
    if (memory == NULL) {
        return NULL;
    }
    memory = VirtualAlloc(NULL, 0x100000, MEM_RESERVE, PAGE_READWRITE);
    header->arenaBase = AddressOf(memory);
    if (memory == NULL) {
        (void)HeapFree(ProcessHeap(c), 0, (void *)(uintptr_t)header->metadataBase);
        return NULL;
    }
    header->regionBitmap = UINT32_MAX;
    header->nonemptyBinsLow = 0;
    header->nonemptyBinsHigh = 0;
    ++*h->dword01266a74;
    *U32(header->metadataBase + RegionGroupUse) = UINT32_MAX;
    return header;
}

/* 0x00565B75: commit the first uncommitted 32 KiB group as eight free pages. */
int32_t CrtSmallHeapNewGroup(CrtSmallHeapState *header)
{
    const uint32_t region = header->metadataBase;
    int32_t group = 0;
    uint32_t groupHead, pages, page, sentinel;

    for (uint32_t bits = header->regionBitmap; (int32_t)bits >= 0; bits <<= 1) {
        ++group;
    }
    groupHead = region + RegionGroups + (uint32_t)group * GroupBytes;
    /* Native initializes 63 list heads; head 63 is linked to the pages below. */
    for (uint32_t i = 0; i < LastBin; ++i) {
        const uint32_t head = groupHead + i * 8u;
        *U32(head + BlockPrevious) = head;
        *U32(head + BlockNext) = head;
    }
    pages = header->arenaBase + (uint32_t)group * GroupPagesBytes;
    if (VirtualAlloc((void *)(uintptr_t)pages, GroupPagesBytes, MEM_COMMIT, PAGE_READWRITE) == NULL) {
        return -1;
    }
    page = pages;
    do {
        const uint32_t block = page + PageFirstBlock;
        *U32(page + PageStartSentinel) = UINT32_MAX;
        *U32(page + PageEndSentinel) = UINT32_MAX;
        *U32(block) = PageFreeBytes;
        *U32(block + BlockNext) = block + PageBytes;
        *U32(block + BlockPrevious) = block - PageBytes;
        *U32(block + PageFreeBytes - 4u) = PageFreeBytes; /* the size footer */
        page += PageBytes;
    } while (page <= pages + LastGroupPage);
    sentinel = groupHead + LastBin * 8u;
    *U32(sentinel + BlockNext) = pages + PageFirstBlock;
    *U32(pages + PageFirstBlock + BlockPrevious) = sentinel;
    *U32(sentinel + BlockPrevious) = pages + LastGroupPage + PageFirstBlock;
    *U32(pages + LastGroupPage + PageFirstBlock + BlockNext) = sentinel;
    *U32(region + RegionGroupHigh + (uint32_t)group * 4u) = 0;
    *U32(region + RegionGroupLow + (uint32_t)group * 4u) = 1;
    if ((*U8(region + RegionCounts + LastBin))++ == 0) {
        header->nonemptyBinsHigh |= 1u;
    }
    header->regionBitmap &= ~(UINT32_C(0x80000000) >> ((uint32_t)group & 31u));
    return group;
}

static int HeaderHasBin(const CrtSmallHeapState *h, uint32_t high, uint32_t low)
{
    return (h->nonemptyBinsHigh & low) != 0 || (h->nonemptyBinsLow & high) != 0;
}

static int GroupHasBin(uint32_t region, uint32_t group, uint32_t high, uint32_t low)
{
    return (*U32(region + RegionGroupLow + group * 4u) & low) != 0 ||
        (*U32(region + RegionGroupHigh + group * 4u) & high) != 0;
}

/* Native masks: bins 0..31 live in the first header/group word, 32..63 in the second. */
static void BinClear(CrtSmallHeapState *h, uint32_t region, uint32_t group, int32_t bin)
{
    uint8_t *count = U8(region + RegionCounts + (uint32_t)bin);
    if (bin < 32) {
        const uint32_t mask = ~(UINT32_C(0x80000000) >> ((uint32_t)bin & 31u));
        *U32(region + RegionGroupHigh + group * 4u) &= mask;
        if (--*count == 0) {
            h->nonemptyBinsLow &= mask;
        }
    } else {
        const uint32_t mask = ~(UINT32_C(0x80000000) >> ((uint32_t)(bin - 32) & 31u));
        *U32(region + RegionGroupLow + group * 4u) &= mask;
        if (--*count == 0) {
            h->nonemptyBinsHigh &= mask;
        }
    }
}

static void BinSet(CrtSmallHeapState *h, uint32_t region, uint32_t group, int32_t bin)
{
    uint8_t *count = U8(region + RegionCounts + (uint32_t)bin);
    if (bin < 32) {
        const uint32_t mask = UINT32_C(0x80000000) >> ((uint32_t)bin & 31u);
        if ((*count)++ == 0) {
            h->nonemptyBinsLow |= mask;
        }
        *U32(region + RegionGroupHigh + group * 4u) |= mask;
    } else {
        const uint32_t mask = UINT32_C(0x80000000) >> ((uint32_t)(bin - 32) & 31u);
        if ((*count)++ == 0) {
            h->nonemptyBinsHigh |= mask;
        }
        *U32(region + RegionGroupLow + group * 4u) |= mask;
    }
}

/* 0x005657BB: allocate a small block (rounded to 16 bytes with a 4-byte tag). */
void *CrtSmallHeapAlloc(CrtHeapAllocContext *c, uint32_t size)
{
    CrtSmallHeapFreeContext *g = c->heap;
    const uint32_t list = *g->dword01266a78;
    const uint32_t end = list + *g->dword01266a74 * HeaderBytes;
    const uint32_t scanStart = *g->word01266a6c;
    const uint32_t blockSize = (size + BlockSizeRounding) & ~0xfu;
    const int32_t wanted = ((int32_t)(size + BlockSizeRounding) >> 4) - 1;
    uint32_t high, low, scan, region, groupHead, bits, entry;
    int32_t group, bin, remaining, newBin;
    CrtSmallHeapState *h;

    if (wanted < 32) {
        high = UINT32_MAX >> ((uint32_t)wanted & 31u);
        low = UINT32_MAX;
    } else {
        low = UINT32_MAX >> ((uint32_t)(wanted - 32) & 31u);
        high = 0;
    }
    scan = scanStart;
    while (scan < end && !HeaderHasBin((CrtSmallHeapState *)(uintptr_t)scan, high, low)) {
        scan += HeaderBytes;
    }
    if (scan == end) {
        scan = list;
        while (scan < scanStart && !HeaderHasBin((CrtSmallHeapState *)(uintptr_t)scan, high, low)) {
            scan += HeaderBytes;
        }
        if (scan == scanStart) {
            while (scan < end && ((CrtSmallHeapState *)(uintptr_t)scan)->regionBitmap == 0) {
                scan += HeaderBytes;
            }
            if (scan == end) {
                scan = list;
                while (scan < scanStart && ((CrtSmallHeapState *)(uintptr_t)scan)->regionBitmap == 0) {
                    scan += HeaderBytes;
                }
                if (scan == scanStart) {
                    h = CrtSmallHeapNewRegion(c);
                    if (h == NULL) {
                        return NULL;
                    }
                    scan = AddressOf(h);
                }
            }
            h = (CrtSmallHeapState *)(uintptr_t)scan;
            *U32(h->metadataBase + RegionGroupUse) = (uint32_t)CrtSmallHeapNewGroup(h);
            if (*U32(h->metadataBase + RegionGroupUse) == UINT32_MAX) {
                return NULL;
            }
        }
    }
    h = (CrtSmallHeapState *)(uintptr_t)scan;
    region = h->metadataBase;
    group = (int32_t)*U32(region + RegionGroupUse);
    if (group == -1 || !GroupHasBin(region, (uint32_t)group, high, low)) {
        group = 0;
        while (!GroupHasBin(region, (uint32_t)group, high, low)) {
            ++group;
        }
    }
    groupHead = region + RegionGroups + (uint32_t)group * GroupBytes;
    bin = 0;
    bits = *U32(region + RegionGroupHigh + (uint32_t)group * 4u) & high;
    if (bits == 0) {
        bits = *U32(region + RegionGroupLow + (uint32_t)group * 4u) & low;
        bin = 32;
    }
    for (; (int32_t)bits >= 0; bits <<= 1) {
        ++bin;
    }
    entry = *U32(groupHead + 4u + (uint32_t)bin * 8u);
    remaining = (int32_t)(*U32(entry) - blockSize);
    newBin = (remaining >> 4) - 1;
    if (newBin > LastBin) {
        newBin = LastBin;
    }
    *g->word01266a6c = scan;
    if (newBin != bin) {
        const uint32_t next = *U32(entry + 4u), previous = *U32(entry + 8u);
        if (next == previous) {
            BinClear(h, region, (uint32_t)group, bin);
        }
        *U32(previous + 4u) = next;
        *U32(next + 8u) = previous;
        if (remaining != 0) {
            const uint32_t sentinel = groupHead + (uint32_t)newBin * 8u;
            *U32(entry + 4u) = *U32(sentinel + 4u);
            *U32(entry + 8u) = sentinel;
            *U32(sentinel + 4u) = entry;
            *U32(*U32(entry + 4u) + 8u) = entry;
            if (*U32(entry + 4u) == *U32(entry + 8u)) {
                BinSet(h, region, (uint32_t)group, newBin);
            }
        }
    }
    if (remaining != 0) {
        *U32(entry) = (uint32_t)remaining;
        *U32(entry + (uint32_t)remaining - 4u) = (uint32_t)remaining;
    }
    entry += (uint32_t)remaining;
    *U32(entry) = blockSize + 1u;
    *U32(entry + blockSize - 4u) = blockSize + 1u;
    if ((*U32(groupHead))++ == 0 && AddressOf(*g->heapStateList01266a70) == scan &&
        (uint32_t)group == *g->word01266a68) {
        *g->heapStateList01266a70 = NULL;
    }
    *U32(region + RegionGroupUse) = (uint32_t)group;
    return (void *)(uintptr_t)(entry + 4u);
}

/* 0x00561BA6: small heap below the threshold, otherwise the process heap. */
void *CrtHeapAllocate(CrtHeapAllocContext *c, uint32_t size)
{
    if (size <= *c->smallThreshold) {
        void *block = CrtSmallHeapAlloc(c, size);
        if (block != NULL) {
            return block;
        }
    }
    return HeapAlloc(ProcessHeap(c), 0, RoundHeapRequest(size));
}

/* 0x00561B7A */
void *CrtNewHandlerMalloc(CrtHeapAllocContext *c, size_t size, int32_t newMode)
{
    if (size <= MaxRequest) {
        do {
            void *block = CrtHeapAllocate(c, (uint32_t)size);
            if (block != NULL) {
                return block;
            }
            if (newMode == 0) {
                return NULL;
            }
        } while (CrtInvokeNewHandler(c->newHandler, (uint32_t)size) != 0);
    }
    return NULL;
}

/* 0x00561B68 */
void *CrtMalloc(CrtHeapAllocContext *c, size_t size)
{
    return CrtNewHandlerMalloc(c, size, *c->newMode);
}

/* 0x00561A1D: operator new always retries through the new handler. */
void *CrtOperatorNew(CrtHeapAllocContext *c, uint32_t size)
{
    return CrtNewHandlerMalloc(c, size, 1);
}

/* 0x00561A2B */
void CrtFree(CrtHeapAllocContext *c, void *allocation)
{
    CrtHeapFree(c->heap, allocation);
}

/* 0x00563129: the count*size product is not overflow checked, as natively. */
void *CrtCalloc(CrtHeapAllocContext *c, uint32_t count, uint32_t size)
{
    const uint32_t bytes = count * size;
    uint32_t rounded = bytes;

    if (bytes <= MaxRequest) {
        rounded = RoundHeapRequest(bytes);
    }
    do {
        if (rounded <= MaxRequest) {
            void *block;
            if (bytes <= *c->smallThreshold) {
                block = CrtSmallHeapAlloc(c, bytes);
                if (block != NULL) {
                    (void)MemorySet(block, 0, bytes);
                    return block;
                }
            }
            block = HeapAlloc(ProcessHeap(c), HEAP_ZERO_MEMORY, rounded);
            if (block != NULL) {
                return block;
            }
        }
        if (*c->newMode == 0) {
            return NULL;
        }
    } while (CrtInvokeNewHandler(c->newHandler, rounded) != 0);
    return NULL;
}

/* Move a small-heap block into a process-heap block of `size` bytes. */
static void *MoveToProcessHeap(CrtHeapAllocContext *c, CrtSmallHeapState *h,
    void *allocation, uint32_t *size)
{
    void *block;
    uint32_t oldSize;

    *size = RoundHeapRequest(*size);
    block = HeapAlloc(ProcessHeap(c), 0, *size);
    if (block == NULL) {
        return NULL;
    }
    oldSize = *U32(AddressOf(allocation) - 4u) - 1u;
    (void)MemoryMove(block, allocation, *size <= oldSize ? *size : oldSize);
    CrtSmallHeapFree(c->heap, h, allocation);
    return block;
}

/* 0x005645A0 */
void *CrtRealloc(CrtHeapAllocContext *c, void *allocation, uint32_t size)
{
    if (allocation == NULL) {
        return CrtMalloc(c, size);
    }
    if (size == 0) {
        CrtHeapFree(c->heap, allocation);
        return NULL;
    }
    do {
        if (size <= MaxRequest) {
            CrtSmallHeapState *h = (CrtSmallHeapState *)(void *)
                CrtSmallHeapFindRegion(
                    (const CrtSmallHeapRegion *)(uintptr_t)*c->heap->dword01266a78,
                    *c->heap->dword01266a74, AddressOf(allocation));
            void *block;

            if (h == NULL) {
                size = RoundHeapRequest(size);
                block = HeapReAlloc(ProcessHeap(c), 0, allocation, size);
            } else {
                block = NULL;
                if (size <= *c->smallThreshold) {
                    if (CrtSmallHeapResizeInPlace(h, allocation, size) != 0) {
                        return allocation;
                    }
                    block = CrtSmallHeapAlloc(c, size);
                    if (block != NULL) {
                        const uint32_t oldSize = *U32(AddressOf(allocation) - 4u) - 1u;
                        (void)MemoryMove(block, allocation, size <= oldSize ? size : oldSize);
                        CrtSmallHeapFree(c->heap, h, allocation);
                        return block;
                    }
                }
                block = MoveToProcessHeap(c, h, allocation, &size);
            }
            if (block != NULL) {
                return block;
            }
        }
        if (*c->newMode == 0) {
            return NULL;
        }
    } while (CrtInvokeNewHandler(c->newHandler, size) != 0);
    return NULL;
}
