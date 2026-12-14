#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { RingQueueCapacity = 50 };
enum { FerryQueueCount = 50 };
enum { GroupChildrenCount = 50 };

typedef struct RingQueue {
    int32_t state;
    int32_t head;
    int32_t tail;
    int32_t capacity;
    int32_t reserved;
    int32_t items[RingQueueCapacity];
} RingQueue;

typedef struct DynamicQueueHeader {
    int32_t reserved00;
    int32_t head;
    int32_t tail;
    int32_t count;
    int32_t capacity;
    int32_t *items;
} DynamicQueueHeader;

typedef struct DynamicQueueSlot {
    DynamicQueueHeader queue;
    uint32_t reserved18;
} DynamicQueueSlot;

typedef struct BuildingQueueSelectorRecord {
    uint8_t reserved000[0xcb];
    uint8_t queueId;
    uint8_t reserved0cc[0x108 - 0xcc];
} BuildingQueueSelectorRecord;

_Static_assert(offsetof(DynamicQueueHeader, head) == 4 &&
    offsetof(DynamicQueueHeader, count) == 0x0c &&
    offsetof(DynamicQueueHeader, capacity) == 0x10 &&
    offsetof(DynamicQueueHeader, items) == 0x14,
    "native dynamic queue layout");
_Static_assert(sizeof(DynamicQueueSlot) == 0x1c &&
    sizeof(BuildingQueueSelectorRecord) == 0x108 &&
    offsetof(BuildingQueueSelectorRecord, queueId) == 0xcb,
    "native building queue selector layout");

typedef struct FerryQueueRecord {
    RingQueue queue;
    int32_t buildingId;
} FerryQueueRecord;

typedef struct GroupChildrenRecord {
    uint8_t active;
    uint8_t reserved01[3];
    int32_t children[4];
    uint8_t reserved14[0x18];
} GroupChildrenRecord;

_Static_assert(sizeof(RingQueue) == 220,
    "The native ring queue prefix is 220 bytes");
_Static_assert(sizeof(FerryQueueRecord) == 224,
    "The native ferry queue record is 224 bytes");
_Static_assert(offsetof(FerryQueueRecord, queue) == 0 &&
    offsetof(FerryQueueRecord, buildingId) == 0xdc,
    "native ferry queue layout");
_Static_assert(sizeof(GroupChildrenRecord) == 0x2c &&
    offsetof(GroupChildrenRecord, children) == 4,
    "native group-children layout");

/* Original addresses 0x004F6520, 0x004F6560, 0x004F6570,
 * 0x004F65B0, 0x004F65F0, 0x004F6620 and 0x004F6650. */
bool RingQueueInitialize(RingQueue *queue);
void RingQueueClear(RingQueue *queue);
RingQueue *RingQueueConstruct(RingQueue *queue);
int32_t RingQueueDestroy(RingQueue *queue);
void FerryQueueArrayConstruct(
    FerryQueueRecord queues[FerryQueueCount]);
void FerryQueueArrayDestroy(
    FerryQueueRecord queues[FerryQueueCount]);
bool RingQueueContains(const RingQueue *queue, int32_t value);
bool RingQueuePush(RingQueue *queue, const int32_t *value);
int32_t RingQueueNext(const RingQueue *queue, int32_t *cursor);
int32_t RingQueuePop(RingQueue *queue);
bool RingQueueIsFull(const RingQueue *queue);
int32_t RingQueueSize(const RingQueue *queue);

/* Complete C translation of Pharaoh.exe 0x004F6A10. */
bool DynamicQueueWrapIndex(
    volatile DynamicQueueHeader *queue, volatile int32_t *index);
int32_t DynamicQueuePop(
    volatile DynamicQueueHeader *queue);
int32_t DynamicQueuePopThunk(
    volatile DynamicQueueHeader *queue);
uint32_t WalkerIdIsReserved(
    const FerryQueueRecord ferryQueues[FerryQueueCount],
    const GroupChildrenRecord groups[GroupChildrenCount],
    int32_t walkerId);
uint8_t BuildingQueuePop(
    const BuildingQueueSelectorRecord *buildings, int32_t buildingId,
    DynamicQueueSlot *queues, int32_t *value);
