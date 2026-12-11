#include "pharaoh/runtime/legacy_stream_pool.h"

#include <stddef.h>

_Static_assert(sizeof(PharaohLegacyStream) == 0x20,
               "native legacy stream size");
_Static_assert(offsetof(PharaohLegacyStream, flags) == 0x0c,
               "native legacy stream flags offset");
_Static_assert(offsetof(PharaohLegacyStream, descriptor) == 0x10,
               "native legacy stream file offset");
_Static_assert(offsetof(PharaohLegacyStream, temporary_name) == 0x1c,
               "native legacy stream temporary-name offset");

PharaohLegacyStream *pharaoh_legacy_stream_acquire(
    PharaohLegacyStreamPool *pool)
{
    int32_t index;

    for (index = 0; index < pool->stream_count; ++index) {
        PharaohLegacyStream *stream = pool->streams[index];

        if (stream == NULL) {
            stream = (PharaohLegacyStream *)pool->allocate(
                pool->allocator_user_data, 0x20u);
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
        stream->temporary_name = NULL;
        return stream;
    }

    return NULL;
}
