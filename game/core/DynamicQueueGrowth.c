/* Growable DWORD queue helpers (history objects of 0x1C bytes). */
#include "core/DynamicQueueGrowth.h"

static void ClearHeader(DynamicQueueHeader *q)
{
    q->tail = 0;
    q->count = 0;
    q->items = 0;
    q->capacity = 0;
    ((uint8_t *)&q->reserved00)[0] = 0;
    q->head = 1;
}

/* Complete C translation of Pharaoh.exe 0x004F6670 (thiscall): an empty queue. */
DynamicQueueHeader *DynamicQueueConstructEmpty(DynamicQueueHeader *q)
{
    ClearHeader(q);
    return q;
}

DynamicQueueHeader *DynamicQueueConstruct(DynamicQueueHeader *q,
    int32_t capacity, const HistoryMemory *memory)
{
    ClearHeader(q);
    (void)HistoryReserve(q, capacity, memory);
    return q;
}

DynamicQueueHeader *DynamicQueueConstructCopy(DynamicQueueHeader *q,
    const DynamicQueueHeader *source, const HistoryMemory *memory)
{
    ClearHeader(q);
    DynamicQueueAssign(q, source, memory);
    return q;
}

void DynamicQueueDestroy(DynamicQueueHeader *q, const HistoryMemory *memory)
{
    HistoryRelease(q, memory);
}

/* Like the EXE (rep movsd), copy destination-capacity DWORDs: after the
   growth in 0x004F6A50 this reads past the smaller source buffer, so the
   new tail holds whatever heap bytes follow the old items. */
void DynamicQueueAssign(DynamicQueueHeader *q,
    const DynamicQueueHeader *source, const HistoryMemory *memory)
{
    uint32_t words;
    (void)HistoryReserve(q, source->capacity, memory);
    q->count = source->count;
    q->head = source->head;
    q->tail = source->tail;
    ((uint8_t *)&q->reserved00)[0] = ((const uint8_t *)&source->reserved00)[0];
    words = ((uint32_t)q->capacity * 4u) >> 2;
    for (uint32_t i = 0; i < words; ++i) q->items[i] = source->items[i];
}

int32_t DynamicQueueGrow(DynamicQueueHeader *q, int32_t capacity,
    const HistoryMemory *memory)
{
    if (capacity > q->capacity) {
        DynamicQueueHeader saved;
        (void)DynamicQueueConstructCopy(&saved, q, memory);
        (void)HistoryReserve(q, capacity, memory);
        DynamicQueueAssign(q, &saved, memory);
        DynamicQueueDestroy(&saved, memory);
    }
    return 1;
}

void DynamicQueuePush(DynamicQueueHeader *q, int32_t value,
    const HistoryMemory *memory)
{
    if (q->count == q->capacity && DynamicQueueGrow(q, q->capacity + 10, memory) == 0)
        return;
    if (q->items != 0) {
        ++q->tail;
        (void)DynamicQueueWrapIndex(q, &q->tail);
        q->items[q->tail] = value;
        ++q->count;
    }
}

void DynamicQueuePushThunk(DynamicQueueHeader *q, int32_t value,
    const HistoryMemory *memory)
{
    DynamicQueuePush(q, value, memory);
}

void FerryQueueStaticInit(const FerryQueueStaticInitContext *c)
{
    (void)c->registerExit(c->userData, c->arrayDestructor);
}
