#ifndef PHARAOH_RUNTIME_LEGACY_STREAM_POOL_H
#define PHARAOH_RUNTIME_LEGACY_STREAM_POOL_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/runtime/crt_runtime_leaves.h"

/* The pool hands out the native 0x20-byte FILE record. */
typedef PharaohCrtFileLeaf PharaohLegacyStream;

typedef void *(*PharaohLegacyStreamAllocate)(
    void *user_data, size_t byte_count);

typedef struct PharaohLegacyStreamPool {
    PharaohLegacyStream **streams;
    int32_t stream_count;
    PharaohLegacyStreamAllocate allocate;
    void *allocator_user_data;
} PharaohLegacyStreamPool;

/* Native entry 0x00564A39. */
PharaohLegacyStream *pharaoh_legacy_stream_acquire(
    PharaohLegacyStreamPool *pool);

#endif
