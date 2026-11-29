#include "pharaoh/core/ring_queue.h"

/* Complete C translation of Pharaoh.exe 0x004F6630. */
int32_t pharaoh_ring_queue_size(const PharaohRingQueue *queue)
{
    const uint32_t difference =
        (uint32_t)queue->tail - (uint32_t)queue->head;

    if ((difference & UINT32_C(0x80000000)) != 0u) {
        return (int32_t)((uint32_t)queue->capacity + difference);
    }
    return (int32_t)difference;
}

bool pharaoh_ring_queue_initialize(PharaohRingQueue *queue)
{
    int32_t index;

    queue->head = 0;
    queue->tail = 0;
    queue->capacity = PHARAOH_RING_QUEUE_CAPACITY;
    for (index = 0; index < PHARAOH_RING_QUEUE_CAPACITY; ++index) {
        queue->items[index] = 0;
    }
    return true;
}

void pharaoh_ring_queue_clear(PharaohRingQueue *queue)
{
    queue->tail = 0;
    queue->head = 0;
}

/* Complete C translation of the constructor callback at 0x004F6500. */
PharaohRingQueue *pharaoh_ring_queue_construct(PharaohRingQueue *queue)
{
    queue->tail = 0;
    queue->head = 0;
    queue->state = 0;
    return queue;
}

/* Complete C translation of the destructor callback at 0x004F6510. */
int32_t pharaoh_ring_queue_destroy(PharaohRingQueue *queue)
{
    pharaoh_ring_queue_clear(queue);
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004F64B0. The native vector
 * helper receives base 0x00EAAF68, stride 0xE0 and count 0x32. */
void pharaoh_ferry_queue_array_construct(
    PharaohFerryQueueRecord queues[PHARAOH_FERRY_QUEUE_COUNT])
{
    int32_t index;

    for (index = 0; index < PHARAOH_FERRY_QUEUE_COUNT; ++index) {
        (void)pharaoh_ring_queue_construct(&queues[index].queue);
    }
}

/* Complete C translation of the reverse destructor callback at 0x004F64E0. */
void pharaoh_ferry_queue_array_destroy(
    PharaohFerryQueueRecord queues[PHARAOH_FERRY_QUEUE_COUNT])
{
    int32_t index = PHARAOH_FERRY_QUEUE_COUNT;

    while (index != 0) {
        --index;
        (void)pharaoh_ring_queue_destroy(&queues[index].queue);
    }
}

bool pharaoh_ring_queue_contains(const PharaohRingQueue *queue, int32_t value)
{
    int32_t index = queue->head;

    while (index != queue->tail) {
        if (queue->items[index] == value) {
            return true;
        }
        index = (int32_t)((uint32_t)index + 1u);
        if (index >= queue->capacity) {
            index = 0;
        }
    }
    return false;
}

bool pharaoh_ring_queue_push(PharaohRingQueue *queue, const int32_t *value)
{
    const int32_t tail = queue->tail;
    int32_t next = (int32_t)((uint32_t)tail + 1u);

    if (next >= queue->capacity) {
        next = 0;
    }
    if (next == queue->head) {
        return false;
    }
    queue->items[tail] = *value;
    queue->tail = next;
    return true;
}

int32_t pharaoh_ring_queue_next(const PharaohRingQueue *queue, int32_t *cursor)
{
    int32_t index = *cursor;
    int32_t value = 0;

    if (index != queue->tail) {
        value = queue->items[index];
        index = (int32_t)((uint32_t)index + 1u);
        *cursor = index;
        /* The original permits cursor to alias a queue header word. */
        if (index >= queue->capacity) {
            *cursor = 0;
        }
    }
    return value;
}

/* Complete C translation of Pharaoh.exe 0x004F6620. */
int32_t pharaoh_ring_queue_pop(PharaohRingQueue *queue)
{
    return pharaoh_ring_queue_next(queue, &queue->head);
}

bool pharaoh_ring_queue_is_full(const PharaohRingQueue *queue)
{
    return pharaoh_ring_queue_size(queue) == queue->capacity - 1;
}

bool pharaoh_dynamic_queue_wrap_index(
    volatile PharaohDynamicQueueHeader *queue, volatile int32_t *index)
{
    int32_t capacity;
    int32_t value;

    if (queue->capacity == 0)
        return false;

    value = *index;
    while (value < 0) {
        value = (int32_t)((uint32_t)*index + (uint32_t)queue->capacity);
        *index = value;
    }

    capacity = queue->capacity;
    if (*index >= capacity) {
        do {
            value = (int32_t)((uint32_t)*index - (uint32_t)capacity);
            *index = value;
            capacity = queue->capacity;
        } while (value >= capacity);
    }
    return true;
}

/* Complete full-EAX one-callee C translation of Pharaoh.exe 0x004F68B0. */
int32_t pharaoh_dynamic_queue_pop(
    volatile PharaohDynamicQueueHeader *queue)
{
    int32_t index;
    if (queue->count == 0) return 0;
    index = queue->head;
    ++queue->head;
    (void)pharaoh_dynamic_queue_wrap_index(queue, &queue->head);
    --queue->count;
    return queue->items[index];
}

/* Complete C owner of the native jump thunk at Pharaoh.exe 0x004F68A0. */
int32_t pharaoh_dynamic_queue_pop_thunk(
    volatile PharaohDynamicQueueHeader *queue)
{
    return pharaoh_dynamic_queue_pop(queue);
}

/* Complete one-callee C translation of Pharaoh.exe 0x004B47A0. */
uint32_t pharaoh_walker_id_is_reserved(
    const PharaohFerryQueueRecord ferry_queues[PHARAOH_FERRY_QUEUE_COUNT],
    const PharaohGroupChildrenRecord groups[PHARAOH_GROUP_CHILDREN_COUNT],
    int32_t walker_id)
{
    int32_t index;
    for (index = 0; index < PHARAOH_FERRY_QUEUE_COUNT; ++index) {
        if (ferry_queues[index].queue.state != 0 &&
            pharaoh_ring_queue_contains(&ferry_queues[index].queue,
                walker_id)) return 1;
    }
    for (index = 0; index < PHARAOH_GROUP_CHILDREN_COUNT; ++index) {
        int32_t child;
        if (groups[index].active == 0u) continue;
        for (child = 0; child < 4; ++child) {
            if (groups[index].children[child] == walker_id) return 1;
        }
    }
    return 0;
}

/* Complete logical-byte one-callee C translation of Pharaoh.exe 0x00460F70. */
uint8_t pharaoh_building_queue_pop(
    const PharaohBuildingQueueSelectorRecord *buildings, int32_t building_id,
    PharaohDynamicQueueSlot *queues, int32_t *value)
{
    const uint8_t queue_id = buildings[building_id].queue_id;
    int32_t result;
    if (queue_id == 0u) return 0;
    result = pharaoh_dynamic_queue_pop_thunk(&queues[queue_id - 1u].queue);
    *value = result;
    return (uint8_t)(result != 0);
}
