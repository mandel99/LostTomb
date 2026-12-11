#include "pharaoh/runtime/crt_stream_open_dispatch.h"

_Static_assert(sizeof(PharaohLegacyStream) == 0x20, "native stream stride");
_Static_assert(offsetof(PharaohLegacyStream, descriptor) == 0x10, "native descriptor");
_Static_assert(offsetof(PharaohLegacyStream, temporary_name) == 0x1c, "native temporary name");

/* 0x005648C9: only an invalid initial character fails immediately. A repeated
   or unrecognized modifier terminates parsing and still attempts the open. */
PharaohLegacyStream *pharaoh_crt_stream_open_acquired(const PharaohCrtStreamModeContext *c,
    const char *path, const char *mode, int32_t sharing, PharaohLegacyStream *stream)
{
    uint32_t stream_flags = *c->default_flags, flags;
    int commit_seen = 0, access_hint_seen = 0;
    int32_t descriptor;
    switch (*mode) {
    case 'a': flags = 0x109u; stream_flags |= 2u; break;
    case 'r': flags = 0; stream_flags |= 1u; break;
    case 'w': flags = 0x301u; stream_flags |= 2u; break;
    default: return NULL;
    }
    for (++mode; *mode != '\0'; ++mode) {
        switch (*mode) {
        case '+':
            if (flags & 2u) goto open_file;
            flags = (flags & ~1u) | 2u;
            stream_flags = (stream_flags & ~3u) | 0x80u;
            break;
        case 'D':
            if (flags & 0x40u) goto open_file;
            flags |= 0x40u;
            break;
        case 'R':
        case 'S':
            if (access_hint_seen) goto open_file;
            access_hint_seen = 1;
            flags |= *mode == 'R' ? 0x10u : 0x20u;
            break;
        case 'T':
            if (flags & 0x1000u) goto open_file;
            flags |= 0x1000u;
            break;
        case 'b':
        case 't':
            if (flags & 0xc000u) goto open_file;
            flags |= *mode == 'b' ? 0x8000u : 0x4000u;
            break;
        case 'c':
        case 'n':
            if (commit_seen) goto open_file;
            commit_seen = 1;
            if (*mode == 'c') stream_flags |= 0x4000u;
            else stream_flags &= ~0x4000u;
            break;
        default: goto open_file;
        }
    }
open_file:
    descriptor = c->open_descriptor(c->user_data, path, flags, sharing, 0x1a4u);
    if (descriptor < 0) return NULL;
    ++*c->open_count;
    stream->flags = stream_flags;
    stream->count = 0;
    stream->current = NULL;
    stream->base = NULL;
    stream->temporary_name = NULL;
    stream->descriptor = (uint32_t)descriptor;
    return stream;
}

/* 0x005619EA */
PharaohLegacyStream *pharaoh_crt_stream_open_shared(const PharaohCrtStreamOpenContext *c,
    const char *path, const char *mode, int32_t sharing)
{
    PharaohLegacyStream *stream = pharaoh_legacy_stream_acquire(c->pool);
    if (stream == NULL) return NULL;
    return pharaoh_crt_stream_open_acquired(c->mode_context, path, mode, sharing, stream);
}
/* 0x00561A0A */
PharaohLegacyStream *pharaoh_crt_stream_open(const PharaohCrtStreamOpenContext *c,
    const char *path, const char *mode)
{
    return pharaoh_crt_stream_open_shared(c, path, mode, 0x40);
}
