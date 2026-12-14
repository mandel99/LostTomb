#include "runtime/CrtStreamOpenDispatch.h"

_Static_assert(sizeof(LegacyStream) == 0x20, "native stream stride");
_Static_assert(offsetof(LegacyStream, descriptor) == 0x10, "native descriptor");
_Static_assert(offsetof(LegacyStream, temporaryName) == 0x1c, "native temporary name");

/* 0x005648C9: only an invalid initial character fails immediately. A repeated
   or unrecognized modifier terminates parsing and still attempts the open. */
LegacyStream *CrtStreamOpenAcquired(const CrtStreamModeContext *c,
    const char *path, const char *mode, int32_t sharing, LegacyStream *stream)
{
    uint32_t streamFlags = *c->defaultFlags, flags;
    int commitSeen = 0, accessHintSeen = 0;
    int32_t descriptor;
    switch (*mode) {
    case 'a': flags = 0x109u; streamFlags |= 2u; break;
    case 'r': flags = 0; streamFlags |= 1u; break;
    case 'w': flags = 0x301u; streamFlags |= 2u; break;
    default: return NULL;
    }
    for (++mode; *mode != '\0'; ++mode) {
        switch (*mode) {
        case '+':
            if (flags & 2u) goto openFile;
            flags = (flags & ~1u) | 2u;
            streamFlags = (streamFlags & ~3u) | 0x80u;
            break;
        case 'D':
            if (flags & 0x40u) goto openFile;
            flags |= 0x40u;
            break;
        case 'R':
        case 'S':
            if (accessHintSeen) goto openFile;
            accessHintSeen = 1;
            flags |= *mode == 'R' ? 0x10u : 0x20u;
            break;
        case 'T':
            if (flags & 0x1000u) goto openFile;
            flags |= 0x1000u;
            break;
        case 'b':
        case 't':
            if (flags & 0xc000u) goto openFile;
            flags |= *mode == 'b' ? 0x8000u : 0x4000u;
            break;
        case 'c':
        case 'n':
            if (commitSeen) goto openFile;
            commitSeen = 1;
            if (*mode == 'c') streamFlags |= 0x4000u;
            else streamFlags &= ~0x4000u;
            break;
        default: goto openFile;
        }
    }
openFile:
    descriptor = c->openDescriptor(c->userData, path, flags, sharing, 0x1a4u);
    if (descriptor < 0) return NULL;
    ++*c->openCount;
    stream->flags = streamFlags;
    stream->count = 0;
    stream->current = NULL;
    stream->base = NULL;
    stream->temporaryName = NULL;
    stream->descriptor = (uint32_t)descriptor;
    return stream;
}

/* 0x005619EA */
LegacyStream *CrtStreamOpenShared(const CrtStreamOpenContext *c,
    const char *path, const char *mode, int32_t sharing)
{
    LegacyStream *stream = LegacyStreamAcquire(c->pool);
    if (stream == NULL) return NULL;
    return CrtStreamOpenAcquired(c->modeContext, path, mode, sharing, stream);
}
/* 0x00561A0A */
LegacyStream *CrtStreamOpen(const CrtStreamOpenContext *c,
    const char *path, const char *mode)
{
    return CrtStreamOpenShared(c, path, mode, 0x40);
}
