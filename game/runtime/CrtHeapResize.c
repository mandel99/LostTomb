#include "runtime/CrtHeapResize.h"
#include "runtime/CrtSmallHeapFree.h"
#include "core/MemoryStrings.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

enum {
    CrtBinCount = 64,
    CrtRegionShift = 15,
    CrtMetadataCounts = 0x04,
    CrtMetadataRegionLow = 0x44,
    CrtMetadataRegionHigh = 0xC4,
    CrtMetadataRegionBins = 0x144,
    CrtRegionBinStride = 0x204,
    CrtGroupPagesBytes = 0x8000,
    CrtBlockSizeRounding = 2 * 4 + 0xf /* size tag and footer, rounded to 16 */
};

typedef struct CrtSmallFreeBlock {
    uint32_t size;
    uint32_t previous;
    uint32_t next;
} CrtSmallFreeBlock;

_Static_assert(sizeof(CrtSmallHeapRegion) == 0x14,
               "native small-heap region stride changed");
_Static_assert(sizeof(CrtSmallHeapState) == 0x14,
               "native small-heap state stride changed");

/* Complete typed translation of Pharaoh.exe 0x00565465. */
const CrtSmallHeapRegion *CrtSmallHeapFindRegion(
    const CrtSmallHeapRegion *regions, uint32_t regionCount,
    uint32_t address)
{
    for (uint32_t index = 0; index < regionCount; ++index) {
        if (address - regions[index].base < UINT32_C(0x100000))
            return &regions[index];
    }
    return NULL;
}

/* Complete typed translation of Pharaoh.exe 0x005647C2. */
size_t CrtHeapAllocationSize(
    const CrtSmallHeapRegion *regions, uint32_t regionCount,
    void *processHeap, const void *allocation)
{
    const uint32_t address = (uint32_t)(uintptr_t)allocation;
    if (CrtSmallHeapFindRegion(
            regions, regionCount, address) != NULL) {
        uint32_t taggedSize;
        memcpy(&taggedSize, (const uint8_t *)allocation - 4,
            sizeof(taggedSize));
        return (size_t)(taggedSize - 9u);
    }
    return HeapSize((HANDLE)processHeap, 0, allocation);
}

_Static_assert(offsetof(CrtSmallHeapState, arenaBase) == 0x0C,
               "native small-heap arena offset changed");
_Static_assert(offsetof(CrtSmallHeapState, metadataBase) == 0x10,
               "native small-heap metadata offset changed");
_Static_assert(offsetof(CrtSmallFreeBlock, previous) == 4 &&
               offsetof(CrtSmallFreeBlock, next) == 8,
               "native free-block links changed");

static uint32_t NativeAddress(const void *pointer)
{
    return (uint32_t)(uintptr_t)pointer;
}

static uint32_t *NativeU32(uint32_t address)
{
    return (uint32_t *)(uintptr_t)address;
}

static uint8_t *NativeU8(uint32_t address)
{
    return (uint8_t *)(uintptr_t)address;
}

static uint32_t BinForSize(uint32_t size)
{
    uint32_t bin = (size >> 4) - 1u;
    return bin < CrtBinCount ? bin : CrtBinCount - 1u;
}

static uint32_t BinMask(uint32_t bin)
{
    return UINT32_C(0x80000000) >> (bin & 31u);
}

static uint32_t BinSentinel(uint32_t metadata, uint32_t region, uint32_t bin)
{
    return metadata + CrtMetadataRegionBins +
        region * CrtRegionBinStride + bin * 8u;
}

static void RemoveNonemptyBin(CrtSmallHeapState *heap,
    uint32_t metadata, uint32_t region, uint32_t bin)
{
    const uint32_t mask = BinMask(bin);
    const uint32_t mapOffset = bin < 32u ?
        CrtMetadataRegionLow : CrtMetadataRegionHigh;
    uint8_t *count = NativeU8(metadata + CrtMetadataCounts + bin);
    uint32_t *regionMap = NativeU32(metadata + mapOffset + region * 4u);

    *regionMap &= ~mask;
    --*count;
    if (*count == 0u) {
        if (bin < 32u)
            heap->nonemptyBinsLow &= ~mask;
        else
            heap->nonemptyBinsHigh &= ~mask;
    }
}

static void UnlinkFreeBlock(CrtSmallHeapState *heap,
    uint32_t metadata, uint32_t region, uint32_t blockAddress, uint32_t bin)
{
    CrtSmallFreeBlock *block =
        (CrtSmallFreeBlock *)(uintptr_t)blockAddress;

    if (block->previous == block->next)
        RemoveNonemptyBin(heap, metadata, region, bin);
    *NativeU32(block->next + 4u) = block->previous;
    *NativeU32(block->previous + 8u) = block->next;
}

static void InsertFreeBlock(CrtSmallHeapState *heap,
    uint32_t metadata, uint32_t region, uint32_t blockAddress, uint32_t size)
{
    const uint32_t bin = BinForSize(size);
    const uint32_t sentinel = BinSentinel(metadata, region, bin);
    CrtSmallFreeBlock *block =
        (CrtSmallFreeBlock *)(uintptr_t)blockAddress;

    block->previous = *NativeU32(sentinel + 4u);
    block->next = sentinel;
    *NativeU32(sentinel + 4u) = blockAddress;
    *NativeU32(block->previous + 8u) = blockAddress;
    if (block->previous == block->next) {
        const uint32_t mask = BinMask(bin);
        const uint32_t mapOffset = bin < 32u ?
            CrtMetadataRegionLow : CrtMetadataRegionHigh;
        uint8_t *count = NativeU8(metadata + CrtMetadataCounts + bin);
        uint32_t *regionMap = NativeU32(metadata + mapOffset + region * 4u);
        const uint8_t oldCount = *count;

        *count = (uint8_t)(oldCount + 1u);
        if (oldCount == 0u) {
            if (bin < 32u)
                heap->nonemptyBinsLow |= mask;
            else
                heap->nonemptyBinsHigh |= mask;
        }
        *regionMap |= mask;
    }
}

/* Complete typed translation of Pharaoh.exe 0x00565490. */
void CrtSmallHeapFree(CrtSmallHeapFreeContext *context,
    CrtSmallHeapState *heap, void *allocation)
{
    const uint32_t allocationAddress = NativeAddress(allocation);
    const uint32_t metadata = heap->metadataBase;
    const uint32_t region =
        (allocationAddress - heap->arenaBase) >> CrtRegionShift;
    const uint32_t taggedSize = *NativeU32(allocationAddress - 4u);
    const uint32_t previousTag = *NativeU32(allocationAddress - 8u);
    uint32_t blockAddress = allocationAddress - 4u;
    uint32_t blockSize = taggedSize - 1u;
    const uint32_t nextAddress = blockAddress + blockSize;
    const uint32_t nextTag = *NativeU32(nextAddress);
    uint32_t *const regionFreeBlocks = NativeU32(metadata +
        CrtMetadataRegionBins + region * CrtRegionBinStride);
    uint32_t savedRegionIndex = *context->word01266a68;
    CrtSmallHeapState *savedHeapList =
        *context->heapStateList01266a70;

    if ((nextTag & 1u) == 0u) {
        UnlinkFreeBlock(heap, metadata, region, nextAddress,
            BinForSize(nextTag));
        blockSize += nextTag;
    }

    {
        uint32_t previousBin = UINT32_MAX;
        if ((previousTag & 1u) == 0u) {
            previousBin = BinForSize(previousTag);
            blockAddress -= previousTag;
            blockSize += previousTag;
            if (previousBin != BinForSize(blockSize))
                UnlinkFreeBlock(heap, metadata, region, blockAddress,
                    previousBin);
        }

        if ((previousTag & 1u) != 0u ||
            previousBin != BinForSize(blockSize)) {
            InsertFreeBlock(heap, metadata, region, blockAddress,
                blockSize);
        }
    }

    *NativeU32(blockAddress) = blockSize;
    *NativeU32(blockAddress + blockSize - 4u) = blockSize;
    --*regionFreeBlocks;

    if (*regionFreeBlocks == 0u) {
        savedRegionIndex = region;
        savedHeapList = heap;
        if (*context->heapStateList01266a70 != NULL) {
            CrtSmallHeapState *const heapList =
                *context->heapStateList01266a70;
            const uint32_t regionMask = UINT32_C(0x80000000) >>
                (*context->word01266a68 & 31u);
            uint8_t *const metadataRegionCount = NativeU8(
                heapList->metadataBase + CrtMetadataCounts +
                CrtBinCount - 1u);

            (void)VirtualFree((void *)(uintptr_t)(heapList->arenaBase +
                *context->word01266a68 * CrtGroupPagesBytes),
                CrtGroupPagesBytes, MEM_DECOMMIT);
            heapList->regionBitmap |= regionMask;
            *NativeU32(heapList->metadataBase + CrtMetadataRegionHigh +
                *context->word01266a68 * 4u) = 0;
            --*metadataRegionCount;
            if (*metadataRegionCount == 0u)
                heapList->nonemptyBinsHigh &= ~UINT32_C(1);

            if (heapList->regionBitmap == UINT32_MAX) {
                const uint32_t heapListAddress = NativeAddress(heapList);
                const uint32_t moveBytes = *context->dword01266a74 *
                    (uint32_t)sizeof(CrtSmallHeapState) - heapListAddress -
                    (uint32_t)sizeof(CrtSmallHeapState) + *context->dword01266a78;

                (void)VirtualFree((void *)(uintptr_t)heapList->arenaBase,
                    0, MEM_RELEASE);
                (void)HeapFree((HANDLE)*context->processHeap01266a7c,
                    0, (void *)(uintptr_t)heapList->metadataBase);
                (void)MemoryMoveCrt00562880(heapList,
                    heapList + 1, moveBytes);
                --*context->dword01266a74;
                if (heapListAddress < NativeAddress(heap))
                    heap = (CrtSmallHeapState *)((uint8_t *)heap -
                        sizeof(*heap));
                *context->word01266a6c = *context->dword01266a78;
                savedHeapList = heap;
            }
        }
    }

    *context->heapStateList01266a70 = savedHeapList;
    *context->word01266a68 = savedRegionIndex;
}

/* Complete typed translation of Pharaoh.exe 0x00561BDC. */
void CrtHeapFree(CrtSmallHeapFreeContext *context,
    void *allocation)
{
    const CrtSmallHeapRegion *heapRegion;

    if (allocation == NULL) return;
    heapRegion = CrtSmallHeapFindRegion(
        (const CrtSmallHeapRegion *)(uintptr_t)
            *context->dword01266a78, /* header list, as native 0x00565465 */
        *context->dword01266a74, NativeAddress(allocation));
    if (heapRegion != NULL) {
        CrtSmallHeapFree(context,
            (CrtSmallHeapState *)(void *)heapRegion, allocation);
        return;
    }

    (void)HeapFree((HANDLE)*context->processHeap01266a7c, 0, allocation);
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00565C70. */
int32_t CrtSmallHeapResizeInPlace(
    CrtSmallHeapState *heap, void *payload, uint32_t requestedBytes)
{
    const uint32_t payloadAddress = NativeAddress(payload);
    const uint32_t metadata = heap->metadataBase;
    const uint32_t requestedSize =
        (requestedBytes + CrtBlockSizeRounding) & ~0x0Fu;
    const uint32_t region =
        (payloadAddress - heap->arenaBase) >> CrtRegionShift;
    const uint32_t taggedOldSize = *NativeU32(payloadAddress - 4u);
    const uint32_t oldSize = taggedOldSize - 1u;
    const uint32_t nextAddress = payloadAddress + taggedOldSize - 5u;
    const uint32_t nextSize = *NativeU32(nextAddress);

    if ((int32_t)oldSize < (int32_t)requestedSize) {
        uint32_t remainder;

        if ((nextSize & 1u) != 0u ||
            (int32_t)(nextSize + oldSize) < (int32_t)requestedSize)
            return 0;
        UnlinkFreeBlock(heap, metadata, region, nextAddress,
                          BinForSize(nextSize));
        remainder = nextSize + (oldSize - requestedSize);
        if ((int32_t)remainder > 0) {
            const uint32_t remainderAddress =
                payloadAddress - 4u + requestedSize;
            InsertFreeBlock(heap, metadata, region, remainderAddress, remainder);
            *NativeU32(remainderAddress) = remainder;
            *NativeU32(remainderAddress + remainder - 4u) = remainder;
        }
        *NativeU32(payloadAddress - 4u) = requestedSize + 1u;
        *NativeU32(payloadAddress + requestedSize - 8u) = requestedSize + 1u;
    } else if ((int32_t)requestedSize < (int32_t)oldSize) {
        uint32_t freeSize = oldSize - requestedSize;
        const uint32_t freeAddress = payloadAddress - 4u + requestedSize;

        *NativeU32(payloadAddress - 4u) = requestedSize + 1u;
        *NativeU32(freeAddress - 4u) = requestedSize + 1u;
        if ((nextSize & 1u) == 0u) {
            UnlinkFreeBlock(heap, metadata, region, nextAddress,
                              BinForSize(nextSize));
            freeSize += nextSize;
        }
        InsertFreeBlock(heap, metadata, region, freeAddress, freeSize);
        *NativeU32(freeAddress) = freeSize;
        *NativeU32(freeAddress + freeSize - 4u) = freeSize;
    }
    return 1;
}
