/* Growable DWORD queue helpers (history objects of 0x1C bytes). */
#include "pharaoh/core/dynamic_queue_growth.h"

static void clear_header(PharaohDynamicQueueHeader *q)
{
    q->tail = 0;
    q->count = 0;
    q->items = 0;
    q->capacity = 0;
    ((uint8_t *)&q->reserved_00)[0] = 0;
    q->head = 1;
}

/* Complete C translation of Pharaoh.exe 0x004F6670 (thiscall): an empty queue. */
PharaohDynamicQueueHeader *pharaoh_dynamic_queue_construct_empty(PharaohDynamicQueueHeader *q)
{
    clear_header(q);
    return q;
}

PharaohDynamicQueueHeader *pharaoh_dynamic_queue_construct(PharaohDynamicQueueHeader *q,
    int32_t capacity, const PharaohHistoryMemory *memory)
{
    clear_header(q);
    (void)pharaoh_history_reserve(q, capacity, memory);
    return q;
}

PharaohDynamicQueueHeader *pharaoh_dynamic_queue_construct_copy(PharaohDynamicQueueHeader *q,
    const PharaohDynamicQueueHeader *source, const PharaohHistoryMemory *memory)
{
    clear_header(q);
    pharaoh_dynamic_queue_assign(q, source, memory);
    return q;
}

void pharaoh_dynamic_queue_destroy(PharaohDynamicQueueHeader *q, const PharaohHistoryMemory *memory)
{
    pharaoh_history_release(q, memory);
}

/* Like the EXE (rep movsd), copy destination-capacity DWORDs: after the
   growth in 0x004F6A50 this reads past the smaller source buffer, so the
   new tail holds whatever heap bytes follow the old items. */
void pharaoh_dynamic_queue_assign(PharaohDynamicQueueHeader *q,
    const PharaohDynamicQueueHeader *source, const PharaohHistoryMemory *memory)
{
    uint32_t words;
    (void)pharaoh_history_reserve(q, source->capacity, memory);
    q->count = source->count;
    q->head = source->head;
    q->tail = source->tail;
    ((uint8_t *)&q->reserved_00)[0] = ((const uint8_t *)&source->reserved_00)[0];
    words = ((uint32_t)q->capacity * 4u) >> 2;
    for (uint32_t i = 0; i < words; ++i) q->items[i] = source->items[i];
}

int32_t pharaoh_dynamic_queue_grow(PharaohDynamicQueueHeader *q, int32_t capacity,
    const PharaohHistoryMemory *memory)
{
    if (capacity > q->capacity) {
        PharaohDynamicQueueHeader saved;
        (void)pharaoh_dynamic_queue_construct_copy(&saved, q, memory);
        (void)pharaoh_history_reserve(q, capacity, memory);
        pharaoh_dynamic_queue_assign(q, &saved, memory);
        pharaoh_dynamic_queue_destroy(&saved, memory);
    }
    return 1;
}

void pharaoh_dynamic_queue_push(PharaohDynamicQueueHeader *q, int32_t value,
    const PharaohHistoryMemory *memory)
{
    if (q->count == q->capacity && pharaoh_dynamic_queue_grow(q, q->capacity + 10, memory) == 0)
        return;
    if (q->items != 0) {
        ++q->tail;
        (void)pharaoh_dynamic_queue_wrap_index(q, &q->tail);
        q->items[q->tail] = value;
        ++q->count;
    }
}

void pharaoh_dynamic_queue_push_thunk(PharaohDynamicQueueHeader *q, int32_t value,
    const PharaohHistoryMemory *memory)
{
    pharaoh_dynamic_queue_push(q, value, memory);
}

void pharaoh_ferry_queue_static_init(const PharaohFerryQueueStaticInitContext *c)
{
    (void)c->register_exit(c->user_data, c->array_destructor);
}
