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

/* The EXE copies destination-capacity DWORDs (rep movsd); after the growth in
   0x004F6A50 that reads past the smaller source buffer. C copies only the
   words both buffers hold and keeps the zero fill of the reserve. */
void pharaoh_dynamic_queue_assign(PharaohDynamicQueueHeader *q,
    const PharaohDynamicQueueHeader *source, const PharaohHistoryMemory *memory)
{
    int32_t words;
    (void)pharaoh_history_reserve(q, source->capacity, memory);
    q->count = source->count;
    q->head = source->head;
    q->tail = source->tail;
    ((uint8_t *)&q->reserved_00)[0] = ((const uint8_t *)&source->reserved_00)[0];
    words = q->capacity < source->capacity ? q->capacity : source->capacity;
    for (int32_t i = 0; i < words; ++i) q->items[i] = source->items[i];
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
