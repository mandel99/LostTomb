#pragma once

#include "core/RingQueue.h"
#include "scenario/SavedHistory.h"

DynamicQueueHeader *DynamicQueueConstructEmpty(DynamicQueueHeader *q); /* 0x004F6670 */
/* Native 0x004F6690: clear the header, set head 1 and reserve capacity. */
DynamicQueueHeader *DynamicQueueConstruct(DynamicQueueHeader *q,
    int32_t capacity, const HistoryMemory *memory);
/* Native 0x004F66C0: copy-construct from source. */
DynamicQueueHeader *DynamicQueueConstructCopy(DynamicQueueHeader *q,
    const DynamicQueueHeader *source, const HistoryMemory *memory);
/* Native 0x004F66F0: thunk of 0x004F6760 (release). */
void DynamicQueueDestroy(DynamicQueueHeader *q, const HistoryMemory *memory);
/* Native 0x004F6790: reserve source capacity, copy metadata, flag byte and items. */
void DynamicQueueAssign(DynamicQueueHeader *q,
    const DynamicQueueHeader *source, const HistoryMemory *memory);
/* Native 0x004F6A50: grow to capacity, preserving contents; always returns 1. */
int32_t DynamicQueueGrow(DynamicQueueHeader *q, int32_t capacity,
    const HistoryMemory *memory);
/* Native 0x004F6900 and its forwarding wrapper 0x004F68F0. */
void DynamicQueuePush(DynamicQueueHeader *q, int32_t value,
    const HistoryMemory *memory);
void DynamicQueuePushThunk(DynamicQueueHeader *q, int32_t value,
    const HistoryMemory *memory);

/* Native 0x004F64D0: static initializer registering the destructor of the
   ferry queue array 0x00EAAF68 (0x004F64E0) through the CRT atexit 0x00561953. */
typedef void (*FerryQueueDestructor)(void);
typedef struct FerryQueueStaticInitContext {
    void *userData;
    int32_t (*registerExit)(void *userData,
        FerryQueueDestructor destructor); /* 0x00561953 */
    FerryQueueDestructor arrayDestructor; /* 0x004F64E0 */
} FerryQueueStaticInitContext;
void FerryQueueStaticInit(const FerryQueueStaticInitContext *c);
