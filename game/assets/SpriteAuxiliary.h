#pragma once

#include <stddef.h>
#include <stdint.h>

enum {
    SpriteAuxiliaryRecordBytes = 0x18,
    SpriteAuxiliaryRecordAllocationHeaderBytes = 4,
    SpriteAuxiliaryChildDisposeFlags = 3
};

typedef struct SpriteAuxiliary SpriteAuxiliary;

typedef struct SpriteAuxiliaryRecord {
    uint32_t reserved0;
    SpriteAuxiliary *owner;
    void *allocation;
    uint32_t reserved12;
    int32_t index;
    uint32_t reserved20;
} SpriteAuxiliaryRecord;

typedef struct SpriteAuxiliaryAllocationList {
    int32_t *nextFreeRecord;
    uint32_t reserved4;
    void *allocation;
} SpriteAuxiliaryAllocationList;

struct SpriteAuxiliary {
    uint8_t reserved000[0x114];
    void *childObject;
    SpriteAuxiliaryAllocationList *firstList;
    uint8_t *records;
    SpriteAuxiliaryAllocationList *freeRecordList;
};

typedef char SpriteAuxiliaryChildOffset[
    offsetof(SpriteAuxiliary, childObject) == 0x114 ? 1 : -1];
typedef char SpriteAuxiliaryRecordsOffset[
    offsetof(SpriteAuxiliary, records) == 0x11c ? 1 : -1];
typedef char SpriteAuxiliaryFreeStackOffset[
    offsetof(SpriteAuxiliary, freeRecordList) == 0x120 ? 1 : -1];
typedef char SpriteAuxiliaryNativeSize[
    sizeof(SpriteAuxiliary) == 0x124 ? 1 : -1];
typedef char SpriteAuxiliaryRecordNativeSize[
    sizeof(SpriteAuxiliaryRecord) ==
        SpriteAuxiliaryRecordBytes ? 1 : -1];
typedef char SpriteAuxiliaryRecordOwnerOffset[
    offsetof(SpriteAuxiliaryRecord, owner) == 4 ? 1 : -1];
typedef char SpriteAuxiliaryRecordAllocationOffset[
    offsetof(SpriteAuxiliaryRecord, allocation) == 8 ? 1 : -1];
typedef char SpriteAuxiliaryRecordIndexOffset[
    offsetof(SpriteAuxiliaryRecord, index) == 0x10 ? 1 : -1];
typedef char SpriteAuxiliaryListAllocationOffset[
    offsetof(SpriteAuxiliaryAllocationList, allocation) == 8 ? 1 : -1];
typedef char SpriteAuxiliaryListNativeSize[
    sizeof(SpriteAuxiliaryAllocationList) == 0x0c ? 1 : -1];

typedef struct SpriteAuxiliaryReleaseOperations {
    void *userData;
    void (*disposeChild)(void *userData, void *child, int32_t flags);
    void (*releasePrivateHeapBlock)(void *userData, void *allocation); /* operator delete 0x00561A2B */
    void **sharedAllocationSlot; /* 0x012652F8 */
    uint32_t *sharedAllocationUnits; /* 0x012652F4 */
} SpriteAuxiliaryReleaseOperations;

/* Native 0x0055D8B0 destroys nested members in field order. */
void SpriteAuxiliaryDestroy(
    SpriteAuxiliary *auxiliary,
    const SpriteAuxiliaryReleaseOperations *operations);

/* Typed C translation of 0x0055D960. The native routine captures the original
   slot value, destroys that object, releases the captured allocation, then
   clears the slot even if destruction changed it. */
void SpriteAuxiliaryReleaseSlot(
    SpriteAuxiliary **slot,
    const SpriteAuxiliaryReleaseOperations *operations);

/* Native 0x0055D990 returns one record to the auxiliary object's free stack.
   Negative indices are ignored; valid nonnegative indices are a caller
   precondition, as the original performs no bounds check. */
uint32_t SpriteAuxiliaryReturnRecord(
    SpriteAuxiliary *auxiliary, int32_t recordIndex);

/* Native 0x0055DB90 releases a record's private allocation and returns it to
   its owner when the stored owner and index qualify. */
void SpriteAuxiliaryDestroyRecord(
    SpriteAuxiliaryRecord *record,
    const SpriteAuxiliaryReleaseOperations *operations);
