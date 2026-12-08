#ifndef PHARAOH_CORE_DYNAMIC_QUEUE_GROWTH_H
#define PHARAOH_CORE_DYNAMIC_QUEUE_GROWTH_H

#include "pharaoh/core/ring_queue.h"
#include "pharaoh/scenario/saved_history.h"

PharaohDynamicQueueHeader *pharaoh_dynamic_queue_construct_empty(PharaohDynamicQueueHeader *q); /* 0x004F6670 */
/* Native 0x004F6690: clear the header, set head 1 and reserve capacity. */
PharaohDynamicQueueHeader *pharaoh_dynamic_queue_construct(PharaohDynamicQueueHeader *q,
    int32_t capacity, const PharaohHistoryMemory *memory);
/* Native 0x004F66C0: copy-construct from source. */
PharaohDynamicQueueHeader *pharaoh_dynamic_queue_construct_copy(PharaohDynamicQueueHeader *q,
    const PharaohDynamicQueueHeader *source, const PharaohHistoryMemory *memory);
/* Native 0x004F66F0: thunk of 0x004F6760 (release). */
void pharaoh_dynamic_queue_destroy(PharaohDynamicQueueHeader *q, const PharaohHistoryMemory *memory);
/* Native 0x004F6790: reserve source capacity, copy metadata, flag byte and items. */
void pharaoh_dynamic_queue_assign(PharaohDynamicQueueHeader *q,
    const PharaohDynamicQueueHeader *source, const PharaohHistoryMemory *memory);
/* Native 0x004F6A50: grow to capacity, preserving contents; always returns 1. */
int32_t pharaoh_dynamic_queue_grow(PharaohDynamicQueueHeader *q, int32_t capacity,
    const PharaohHistoryMemory *memory);
/* Native 0x004F6900 and its forwarding wrapper 0x004F68F0. */
void pharaoh_dynamic_queue_push(PharaohDynamicQueueHeader *q, int32_t value,
    const PharaohHistoryMemory *memory);
void pharaoh_dynamic_queue_push_thunk(PharaohDynamicQueueHeader *q, int32_t value,
    const PharaohHistoryMemory *memory);

/* Native 0x004F64D0: static initializer registering the destructor of the
   ferry queue array 0x00EAAF68 (0x004F64E0) through the CRT atexit 0x00561953. */
typedef void (*PharaohFerryQueueDestructor)(void);
typedef struct PharaohFerryQueueStaticInitContext {
    void *user_data;
    int32_t (*register_exit)(void *user_data,
        PharaohFerryQueueDestructor destructor); /* 0x00561953 */
    PharaohFerryQueueDestructor array_destructor; /* 0x004F64E0 */
} PharaohFerryQueueStaticInitContext;
void pharaoh_ferry_queue_static_init(const PharaohFerryQueueStaticInitContext *c);

#endif
