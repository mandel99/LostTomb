#include "runtime/LegacyStreamPool.h"

#include <stddef.h>

_Static_assert(sizeof(LegacyStream) == 0x20,
               "native legacy stream size");
_Static_assert(offsetof(LegacyStream, flags) == 0x0c,
               "native legacy stream flags offset");
_Static_assert(offsetof(LegacyStream, descriptor) == 0x10,
               "native legacy stream file offset");
_Static_assert(offsetof(LegacyStream, temporaryName) == 0x1c,
               "native legacy stream temporary-name offset");

LegacyStream *LegacyStreamAcquire(
    LegacyStreamPool *pool)
{
    int32_t index;

    for (index = 0; index < pool->streamCount; ++index) {
        LegacyStream *stream = pool->streams[index];

        if (stream == NULL) {
            stream = (LegacyStream *)pool->allocate(
                pool->allocatorUserData, 0x20u);
            pool->streams[index] = stream;
            if (stream == NULL) return NULL;
        } else if ((stream->flags & 0x83u) != 0) {
            continue;
        }

        stream->descriptor = UINT32_MAX;
        stream->count = 0;
        stream->flags = 0;
        stream->base = NULL;
        stream->current = NULL;
        stream->temporaryName = NULL;
        return stream;
    }

    return NULL;
}
