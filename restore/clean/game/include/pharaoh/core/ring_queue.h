#ifndef PHARAOH_CORE_RING_QUEUE_H
#define PHARAOH_CORE_RING_QUEUE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { PHARAOH_RING_QUEUE_CAPACITY = 50 };
enum { PHARAOH_FERRY_QUEUE_COUNT = 50 };
enum { PHARAOH_GROUP_CHILDREN_COUNT = 50 };

typedef struct PharaohRingQueue {
    int32_t state;
    int32_t head;
    int32_t tail;
    int32_t capacity;
    int32_t reserved;
    int32_t items[PHARAOH_RING_QUEUE_CAPACITY];
} PharaohRingQueue;

typedef struct PharaohDynamicQueueHeader {
    int32_t reserved_00;
    int32_t head;
    int32_t tail;
    int32_t count;
    int32_t capacity;
    int32_t *items;
} PharaohDynamicQueueHeader;

typedef struct PharaohDynamicQueueSlot {
    PharaohDynamicQueueHeader queue;
    uint32_t reserved_18;
} PharaohDynamicQueueSlot;

typedef struct PharaohBuildingQueueSelectorRecord {
    uint8_t reserved_000[0xcb];
    uint8_t queue_id;
    uint8_t reserved_0cc[0x108 - 0xcc];
} PharaohBuildingQueueSelectorRecord;

_Static_assert(offsetof(PharaohDynamicQueueHeader, head) == 4 &&
    offsetof(PharaohDynamicQueueHeader, count) == 0x0c &&
    offsetof(PharaohDynamicQueueHeader, capacity) == 0x10 &&
    offsetof(PharaohDynamicQueueHeader, items) == 0x14,
    "native dynamic queue layout");
_Static_assert(sizeof(PharaohDynamicQueueSlot) == 0x1c &&
    sizeof(PharaohBuildingQueueSelectorRecord) == 0x108 &&
    offsetof(PharaohBuildingQueueSelectorRecord, queue_id) == 0xcb,
    "native building queue selector layout");

typedef struct PharaohFerryQueueRecord {
    PharaohRingQueue queue;
    int32_t building_id;
} PharaohFerryQueueRecord;

typedef struct PharaohGroupChildrenRecord {
    uint8_t active;
    uint8_t reserved_01[3];
    int32_t children[4];
    uint8_t reserved_14[0x18];
} PharaohGroupChildrenRecord;

_Static_assert(sizeof(PharaohRingQueue) == 220,
    "The native ring queue prefix is 220 bytes");
_Static_assert(sizeof(PharaohFerryQueueRecord) == 224,
    "The native ferry queue record is 224 bytes");
_Static_assert(offsetof(PharaohFerryQueueRecord, queue) == 0 &&
    offsetof(PharaohFerryQueueRecord, building_id) == 0xdc,
    "native ferry queue layout");
_Static_assert(sizeof(PharaohGroupChildrenRecord) == 0x2c &&
    offsetof(PharaohGroupChildrenRecord, children) == 4,
    "native group-children layout");

/* Original addresses 0x004F6520, 0x004F6560, 0x004F6570,
 * 0x004F65B0, 0x004F65F0, 0x004F6620 and 0x004F6650. */
bool pharaoh_ring_queue_initialize(PharaohRingQueue *queue);
void pharaoh_ring_queue_clear(PharaohRingQueue *queue);
PharaohRingQueue *pharaoh_ring_queue_construct(PharaohRingQueue *queue);
int32_t pharaoh_ring_queue_destroy(PharaohRingQueue *queue);
void pharaoh_ferry_queue_array_construct(
    PharaohFerryQueueRecord queues[PHARAOH_FERRY_QUEUE_COUNT]);
void pharaoh_ferry_queue_array_destroy(
    PharaohFerryQueueRecord queues[PHARAOH_FERRY_QUEUE_COUNT]);
bool pharaoh_ring_queue_contains(const PharaohRingQueue *queue, int32_t value);
bool pharaoh_ring_queue_push(PharaohRingQueue *queue, const int32_t *value);
int32_t pharaoh_ring_queue_next(const PharaohRingQueue *queue, int32_t *cursor);
int32_t pharaoh_ring_queue_pop(PharaohRingQueue *queue);
bool pharaoh_ring_queue_is_full(const PharaohRingQueue *queue);
int32_t pharaoh_ring_queue_size(const PharaohRingQueue *queue);

/* Complete C translation of Pharaoh.exe 0x004F6A10. */
bool pharaoh_dynamic_queue_wrap_index(
    volatile PharaohDynamicQueueHeader *queue, volatile int32_t *index);
int32_t pharaoh_dynamic_queue_pop(
    volatile PharaohDynamicQueueHeader *queue);
int32_t pharaoh_dynamic_queue_pop_thunk(
    volatile PharaohDynamicQueueHeader *queue);
uint32_t pharaoh_walker_id_is_reserved(
    const PharaohFerryQueueRecord ferry_queues[PHARAOH_FERRY_QUEUE_COUNT],
    const PharaohGroupChildrenRecord groups[PHARAOH_GROUP_CHILDREN_COUNT],
    int32_t walker_id);
uint8_t pharaoh_building_queue_pop(
    const PharaohBuildingQueueSelectorRecord *buildings, int32_t building_id,
    PharaohDynamicQueueSlot *queues, int32_t *value);

#endif
