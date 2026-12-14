#pragma once

#include <stddef.h>
#include <stdint.h>

#include "runtime/CrtRuntimeLeaves.h"

/* The pool hands out the native 0x20-byte FILE record. */
typedef CrtFileLeaf LegacyStream;

typedef void *(*LegacyStreamAllocate)(
    void *userData, size_t byteCount);

typedef struct LegacyStreamPool {
    LegacyStream **streams;
    int32_t streamCount;
    LegacyStreamAllocate allocate;
    void *allocatorUserData;
} LegacyStreamPool;

/* Native entry 0x00564A39. */
LegacyStream *LegacyStreamAcquire(
    LegacyStreamPool *pool);
