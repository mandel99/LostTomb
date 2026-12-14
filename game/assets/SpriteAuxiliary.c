#include "assets/SpriteAuxiliary.h"

#if defined(_MSC_VER) && defined(_M_IX86)
#include <excpt.h>
#endif

static void DestroyRecordArray(SpriteAuxiliaryRecord *records,
    uint32_t recordCount,
    const SpriteAuxiliaryReleaseOperations *operations)
{
    for (uint32_t remaining = recordCount; remaining != 0; --remaining) {
        SpriteAuxiliaryDestroyRecord(&records[remaining - 1],
            operations);
    }
}

void SpriteAuxiliaryReleaseSlot(
    SpriteAuxiliary **slot,
    const SpriteAuxiliaryReleaseOperations *operations)
{
    SpriteAuxiliary *const savedAuxiliary = *slot;

    if (savedAuxiliary != 0) {
        SpriteAuxiliaryDestroy(savedAuxiliary, operations);
        operations->releasePrivateHeapBlock(operations->userData,
            savedAuxiliary);
        *slot = 0;
    }
}

uint32_t SpriteAuxiliaryReturnRecord(
    SpriteAuxiliary *auxiliary, int32_t recordIndex)
{
    if (recordIndex >= 0) {
        const uint32_t recordOffset = (uint32_t)recordIndex *
            SpriteAuxiliaryRecordBytes;
        uint8_t *const record = auxiliary->records + recordOffset;
        int32_t *freeRecordTop =
            auxiliary->freeRecordList->nextFreeRecord - 1;

        auxiliary->freeRecordList->nextFreeRecord = freeRecordTop;
        *freeRecordTop = (int32_t)(uintptr_t)record;
    }

    return 0;
}

void SpriteAuxiliaryDestroyRecord(
    SpriteAuxiliaryRecord *record,
    const SpriteAuxiliaryReleaseOperations *operations)
{
    void *const allocation = record->allocation;

    if (allocation != 0) {
        operations->releasePrivateHeapBlock(operations->userData,
            allocation);
        record->allocation = 0;
    }

    if (record->owner != 0 && record->index >= 0) {
        (void)SpriteAuxiliaryReturnRecord(record->owner,
            record->index);
    }
}

void SpriteAuxiliaryDestroy(
    SpriteAuxiliary *auxiliary,
    const SpriteAuxiliaryReleaseOperations *operations)
{
    void *const child = auxiliary->childObject;

    if (child != 0) {
        operations->disposeChild(operations->userData, child,
            SpriteAuxiliaryChildDisposeFlags);
        auxiliary->childObject = 0;
    }

    SpriteAuxiliaryAllocationList *const firstList =
        auxiliary->firstList;
    if (firstList != 0) {
        operations->releasePrivateHeapBlock(operations->userData,
            firstList->allocation);
        operations->releasePrivateHeapBlock(operations->userData,
            firstList);
        auxiliary->firstList = 0;
    }

    uint8_t *const recordBytes = auxiliary->records;
    if (recordBytes != 0) {
        uint8_t *const allocationBase = recordBytes -
            SpriteAuxiliaryRecordAllocationHeaderBytes;
        const uint32_t recordCount =
            *(const uint32_t *)(const void *)allocationBase;
        SpriteAuxiliaryRecord *const records =
            (SpriteAuxiliaryRecord *)(void *)recordBytes;

#if defined(_MSC_VER) && defined(_M_IX86)
        __try {
            DestroyRecordArray(records, recordCount, operations);
        }
        __finally {
            if (AbnormalTermination()) {
                DestroyRecordArray(records, recordCount, operations);
            }
        }
#else
        DestroyRecordArray(records, recordCount, operations);
#endif

        operations->releasePrivateHeapBlock(operations->userData,
            allocationBase);
        auxiliary->records = 0;
    }

    SpriteAuxiliaryAllocationList *const freeRecordList =
        auxiliary->freeRecordList;
    if (freeRecordList != 0) {
        operations->releasePrivateHeapBlock(operations->userData,
            freeRecordList->allocation);
        operations->releasePrivateHeapBlock(operations->userData,
            freeRecordList);
        auxiliary->freeRecordList = 0;
    }

    void *const sharedAllocation = *operations->sharedAllocationSlot;
    if (sharedAllocation != 0) {
        operations->releasePrivateHeapBlock(operations->userData,
            sharedAllocation);
        *operations->sharedAllocationSlot = 0;
        *operations->sharedAllocationUnits = 0;
    }
}
