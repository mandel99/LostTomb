#include "core/RingQueue.h"
#include "building/BuildingRecord.h"

/* Complete C translation of Pharaoh.exe 0x004F6630. */
int32_t RingQueueSize(const RingQueue *queue)
{
    const uint32_t difference =
        (uint32_t)queue->tail - (uint32_t)queue->head;

    if ((difference & UINT32_C(0x80000000)) != 0u) {
        return (int32_t)((uint32_t)queue->capacity + difference);
    }
    return (int32_t)difference;
}

bool RingQueueInitialize(RingQueue *queue)
{
    int32_t index;

    queue->head = 0;
    queue->tail = 0;
    queue->capacity = RingQueueCapacity;
    for (index = 0; index < RingQueueCapacity; ++index) {
        queue->items[index] = 0;
    }
    return true;
}

void RingQueueClear(RingQueue *queue)
{
    queue->tail = 0;
    queue->head = 0;
}

/* Complete C translation of the constructor callback at 0x004F6500. */
RingQueue *RingQueueConstruct(RingQueue *queue)
{
    queue->tail = 0;
    queue->head = 0;
    queue->state = 0;
    return queue;
}

/* Complete C translation of the destructor callback at 0x004F6510. */
int32_t RingQueueDestroy(RingQueue *queue)
{
    RingQueueClear(queue);
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004F64B0. The native vector
 * helper receives base 0x00EAAF68, stride 0xE0 and count 0x32. */
void FerryQueueArrayConstruct(
    FerryQueueRecord queues[FerryQueueCount])
{
    int32_t index;

    for (index = 0; index < FerryQueueCount; ++index) {
        (void)RingQueueConstruct(&queues[index].queue);
    }
}

/* Complete C translation of the reverse destructor callback at 0x004F64E0. */
void FerryQueueArrayDestroy(
    FerryQueueRecord queues[FerryQueueCount])
{
    int32_t index = FerryQueueCount;

    while (index != 0) {
        --index;
        (void)RingQueueDestroy(&queues[index].queue);
    }
}

bool RingQueueContains(const RingQueue *queue, int32_t value)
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

bool RingQueuePush(RingQueue *queue, const int32_t *value)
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

int32_t RingQueueNext(const RingQueue *queue, int32_t *cursor)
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
int32_t RingQueuePop(RingQueue *queue)
{
    return RingQueueNext(queue, &queue->head);
}

bool RingQueueIsFull(const RingQueue *queue)
{
    return RingQueueSize(queue) == queue->capacity - 1;
}

bool DynamicQueueWrapIndex(
    volatile DynamicQueueHeader *queue, volatile int32_t *index)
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
int32_t DynamicQueuePop(
    volatile DynamicQueueHeader *queue)
{
    int32_t index;
    if (queue->count == 0) return 0;
    index = queue->head;
    ++queue->head;
    (void)DynamicQueueWrapIndex(queue, &queue->head);
    --queue->count;
    return queue->items[index];
}

/* Complete C owner of the native jump thunk at Pharaoh.exe 0x004F68A0. */
int32_t DynamicQueuePopThunk(
    volatile DynamicQueueHeader *queue)
{
    return DynamicQueuePop(queue);
}

/* Complete one-callee C translation of Pharaoh.exe 0x004B47A0. */
uint32_t WalkerIdIsReserved(
    const FerryQueueRecord ferryQueues[FerryQueueCount],
    const GroupChildrenRecord groups[GroupChildrenCount],
    int32_t walkerId)
{
    int32_t index;
    for (index = 0; index < FerryQueueCount; ++index) {
        if (ferryQueues[index].queue.state != 0 &&
            RingQueueContains(&ferryQueues[index].queue,
                walkerId)) return 1;
    }
    for (index = 0; index < GroupChildrenCount; ++index) {
        int32_t child;
        if (groups[index].active == 0u) continue;
        for (child = 0; child < 4; ++child) {
            if (groups[index].children[child] == walkerId) return 1;
        }
    }
    return 0;
}

/* Complete logical-byte one-callee C translation of Pharaoh.exe 0x00460F70. */
uint8_t BuildingQueuePop(
    const BuildingRecord *buildings, int32_t buildingId,
    DynamicQueueSlot *queues, int32_t *value)
{
    const uint8_t queueId = buildings[buildingId].repairQueueId;
    int32_t result;
    if (queueId == 0u) return 0;
    result = DynamicQueuePopThunk(&queues[queueId - 1u].queue);
    *value = result;
    return (uint8_t)(result != 0);
}
