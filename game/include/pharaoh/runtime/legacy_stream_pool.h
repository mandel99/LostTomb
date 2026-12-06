#ifndef PHARAOH_RUNTIME_LEGACY_STREAM_POOL_H
#define PHARAOH_RUNTIME_LEGACY_STREAM_POOL_H

#include <stddef.h>
#include <stdint.h>

typedef struct PharaohLegacyStream {
    void *current;
    int32_t remaining;
    void *base;
    uint32_t flags;
    int32_t native_file;
    uint32_t reserved_14;
    uint32_t reserved_18;
    char *temporary_name;
} PharaohLegacyStream;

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
