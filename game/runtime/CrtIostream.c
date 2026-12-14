/* MSVC 6 classic iostream members linked into Pharaoh.exe.
   EH-prolog state bookkeeping of the native constructors is not modelled:
   C has no subobject destructors to run during unwinding. */
#include "runtime/CrtIostream.h"

#include <stddef.h>

#include "core/MemoryStrings.h"
#include "runtime/FormatUnbounded.h"
#include "walker/WalkerMotionIds.h"

_Static_assert(sizeof(void *) != 4 || offsetof(CrtStrstreambuf, release) == 0x44,
    "native strstreambuf layout");
_Static_assert(sizeof(void *) != 4 || offsetof(CrtIos, width) == 0x30, "native ios layout");
_Static_assert(sizeof(void *) != 4 || (sizeof(CrtIstream) == 0x0c &&
    sizeof(CrtIostream) == 0x14 && offsetof(CrtStrstream, ios) == 0x14),
    "native stream parts before the virtual ios base");

enum {
    IosBadFail = 6,
    IosFail = 2,
    IosSkipws = 0x0001,
    IosLeft = 0x0002,
    IosInternal = 0x0008,
    IosOct = 0x0020,
    IosHex = 0x0040,
    IosShowbase = 0x0080,
    IosUppercase = 0x0200,
    IosShowpos = 0x0400,
    IosUnitbuf = 0x2000,
    IosStdio = 0x4000,
    StreambufEof = -1,
    StreambufDefaultBytes = 0x200 /* the doallocate buffer */
};

#define VtableStrstreambuf UINT32_C(0x0057053C)
#define VtableStrstreamIos UINT32_C(0x0057056C)
#define VtableOstreamIos UINT32_C(0x00570588)
#define VtableIstreamIos UINT32_C(0x005705C8)
#define VtableIostreamIos UINT32_C(0x005705D8)

static const char emptyLeader[1] = { 0 };                               /* 0x007027D4 */

CrtIos *CrtIosOf(void *object)
{
    const CrtVbtable *table = *(const CrtVbtable *const *)object;
    return (CrtIos *)((char *)object + table->iosDisplacement);
}

static int32_t Span(const char *begin, const char *end)
{
    return begin < end ? (int32_t)(end - begin) : 0;
}

/* Complete typed translation of Pharaoh.exe 0x0056062C. */
CrtIos *CrtIosScalarDelete(const CrtIostreamHost *host,
    CrtIos *ios, uint8_t flags)
{
    host->iosDestroy(host->context, ios);
    if (flags & 1) host->release(host->context, ios);
    return ios;
}

/* Complete typed translation of Pharaoh.exe 0x005606A0. */
CrtStrstreambuf *CrtStrstreambufConstruct(const CrtIostreamHost *host,
    CrtStrstreambuf *buffer)
{
    host->streambufConstruct(host->context, &buffer->streambuf);
    buffer->streambuf.vtable = (const CrtStreambufVtable *)(uintptr_t)VtableStrstreambuf;
    buffer->dynamic = 1;
    buffer->minimum = 1;
    buffer->reserved3c = 0;
    buffer->allocate = NULL;
    buffer->release = NULL;
    return buffer;
}

/* Complete typed translation of Pharaoh.exe 0x005606C6. */
CrtStrstreambuf *CrtStrstreambufScalarDelete(const CrtIostreamHost *host,
    CrtStrstreambuf *buffer, uint8_t flags)
{
    CrtStrstreambufDestroy(host, buffer);
    if (flags & 1) host->release(host->context, buffer);
    return buffer;
}

/* Complete typed translation of Pharaoh.exe 0x005606E2. */
void CrtStrstreambufDestroy(const CrtIostreamHost *host,
    CrtStrstreambuf *buffer)
{
    buffer->streambuf.vtable = (const CrtStreambufVtable *)(uintptr_t)VtableStrstreambuf;
    if (buffer->dynamic && buffer->streambuf.base) {
        if (buffer->release) buffer->release(buffer->streambuf.base);
        else host->release(host->context, buffer->streambuf.base);
    }
    host->streambufDestroy(host->context, &buffer->streambuf);
}

/* Complete typed translation of Pharaoh.exe 0x0056073C. */
int32_t CrtStrstreambufDoallocate(const CrtIostreamHost *host,
    CrtStrstreambuf *buffer)
{
    CrtStreambuf *sb = &buffer->streambuf;
    int32_t size = buffer->minimum;
    const int32_t step = size > 1 ? size : 1;
    int32_t used = Span(sb->base, sb->ebuf);
    ptrdiff_t delta = 0;
    char *fresh;

    if (size <= used + step) {
        if (size < 2) size = 1;
        size += Span(sb->base, sb->ebuf);
    }
    fresh = buffer->allocate ? (char *)buffer->allocate(size)
                             : (char *)host->allocate(host->context, (uint32_t)size);
    if (!fresh) return StreambufEof;
    used = Span(sb->base, sb->ebuf);
    if (used) {
        MemoryMove(fresh, sb->base, (size_t)Span(sb->base, sb->ebuf));
        delta = fresh - sb->base;
    }
    if (buffer->release) buffer->release(sb->base);
    else host->release(host->context, sb->base);
    CrtStreambufSetb(host, sb, fresh, fresh + size, 0);
    if (delta && sb->egptr) {
        sb->eback += delta;
        sb->gptr += delta;
        sb->lastCharacter = -1;
        sb->egptr += delta;
    }
    if (sb->epptr) {
        char *const oldPbase = sb->pbase;
        char *const oldPptr = sb->pptr;
        sb->epptr += delta;
        sb->pbase = oldPbase + delta;
        sb->pptr = oldPbase + delta;
        if (sb->epptr) sb->pptr = oldPptr + delta;
    }
    return 1;
}

/* Complete typed translation of Pharaoh.exe 0x00560855. */
int32_t CrtStrstreambufOverflow(const CrtIostreamHost *host,
    CrtStrstreambuf *buffer, int32_t character)
{
    CrtStreambuf *sb = &buffer->streambuf;

    if (sb->pptr >= sb->epptr) {
        if (!buffer->dynamic || CrtStrstreambufDoallocate(host, buffer) == StreambufEof)
            return StreambufEof;
        if (!sb->epptr) {
            char *const start = sb->base + (sb->egptr - sb->eback);
            sb->pbase = start;
            sb->pptr = start;
            sb->epptr = sb->ebuf;
        } else {
            char *const current = sb->pptr;
            sb->pptr = sb->pbase;
            sb->epptr = sb->ebuf;
            if (sb->ebuf) sb->pptr = current;
        }
    }
    if (character != StreambufEof) {
        *sb->pptr = (char)character;
        if (sb->epptr) ++sb->pptr;
    }
    return 1;
}

/* Complete typed translation of Pharaoh.exe 0x0056090C. */
int32_t CrtStrstreambufSeekoff(const CrtIostreamHost *host,
    CrtStrstreambuf *buffer, int32_t offset, int32_t direction, uint32_t mode)
{
    CrtStreambuf *sb = &buffer->streambuf;
    int32_t result = -1;
    char *origin;
    char *target;

    if (mode & 1) {
        host->syncGetArea(host->context, sb);
        if (direction == WalkerDirectionTop) origin = sb->eback;
        else if (direction == WalkerDirectionTopRight) origin = sb->gptr;
        else if (direction == WalkerDirectionRight) origin = sb->egptr;
        else return -1;
        target = origin + offset;
        result = (int32_t)(target - sb->eback);
        if ((uintptr_t)target < (uintptr_t)sb->eback) return -1;
        if ((uintptr_t)sb->egptr < (uintptr_t)target) return -1;
        if (sb->egptr) sb->gptr = target;
    }
    if (!(mode & 2)) return result;
    if (!sb->epptr && CrtStrstreambufOverflow(host, buffer, StreambufEof) == StreambufEof)
        return -1;
    if (direction == WalkerDirectionTop) origin = sb->pbase;
    else if (direction == WalkerDirectionTopRight) origin = sb->pptr;
    else if (direction == WalkerDirectionRight) origin = sb->epptr;
    else return -1;
    target = origin + offset;
    result = (int32_t)(target - sb->pbase);
    if ((uintptr_t)sb->pbase > (uintptr_t)target) return -1;
    if ((uintptr_t)target > (uintptr_t)sb->epptr) {
        if (!buffer->dynamic) return -1;
        buffer->minimum = buffer->minimum <= result ? result : buffer->minimum;
        if (CrtStrstreambufDoallocate(host, buffer) == StreambufEof) return -1;
    }
    if (sb->epptr) sb->pptr = target;
    return result;
}

/* Complete typed translation of Pharaoh.exe 0x005609DA (strstream::strstream()). */
CrtIostream *CrtStrstreamConstruct(const CrtIostreamHost *host,
    CrtIostream *stream, int32_t mostDerived)
{
    CrtStrstreambuf *buffer;
    CrtIos *ios;

    if (mostDerived) {
        stream->istream.vbtable = host->strstreamIstreamVbtable;
        stream->ostream.vbtable = host->strstreamOstreamVbtable;
        host->iosConstruct(host->context, (CrtIos *)((char *)stream + sizeof(CrtIostream)));
    }
    buffer = (CrtStrstreambuf *)host->allocate(host->context, 0x48);
    if (buffer) buffer = CrtStrstreambufConstruct(host, buffer);
    CrtIostreamConstruct(host, stream, &buffer->streambuf, 0);
    ios = CrtIosOf(stream);
    ios->vtable = VtableStrstreamIos;
    ios->delbuf = 1;
    return stream;
}

/* Complete typed translation of Pharaoh.exe 0x00560A9B. */
void CrtStrstreamVbaseDestroy(const CrtIostreamHost *host, void *atVbase)
{
    CrtIosOf((char *)atVbase - offsetof(CrtStrstream, ios))->vtable = VtableStrstreamIos;
    CrtIostreamVbaseDestroy(host, atVbase);
}

static void PutFill(const CrtIostreamHost *host, CrtIos *ios)
{
    if (host->sputc(host->context, ios->bp, (uint8_t)ios->fill) == StreambufEof)
        ios->state |= IosBadFail;
}

/* Complete typed translation of Pharaoh.exe 0x00560AAE. */
CrtOstream *CrtOstreamPutChar(const CrtIostreamHost *host,
    CrtOstream *stream, char character)
{
    CrtIos *ios;
    char text[2];

    if (!host->prefix(host->context, stream)) return stream;
    ios = CrtIosOf(stream);
    if (ios->width) {
        text[0] = character;
        text[1] = '\0';
        CrtOstreamWritepad(host, stream, emptyLeader, text);
    } else if (host->sputc(host->context, ios->bp, (uint8_t)character) == StreambufEof) {
        ios = CrtIosOf(stream);
        if (ios->bp->vtable->overflow(ios->bp, (uint8_t)character) == StreambufEof)
            CrtIosOf(stream)->state |= IosBadFail;
    }
    CrtOstreamSuffix(host, stream);
    return stream;
}

/* Complete typed translation of Pharaoh.exe 0x00560B4C. */
CrtOstream *CrtOstreamPutLong(const CrtIostreamHost *host,
    CrtOstream *stream, int32_t value)
{
    char format[4] = { '%', 'd', 0, 0 };   /* 0x005D9A18 */
    char leader[4] = { 0, 0, 0, 0 };
    char digits[12];
    uint32_t flags;

    if (!host->prefix(host->context, stream)) return stream;
    if (value) {
        flags = CrtIosOf(stream)->flags;
        if (!(flags & (IosOct | IosHex))) {
            if (value > 0 && (flags & IosShowpos)) leader[0] = '+';
        } else {
            if (!(flags & IosHex)) {
                format[1] = 'o';
            } else {
                const char letter = (flags & IosUppercase) ? 'X' : 'x';
                format[1] = letter;
                leader[1] = letter;
            }
            if (CrtIosOf(stream)->flags & IosShowbase) leader[0] = '0';
        }
    }
    FormatUnbounded(digits, format, value);
    CrtOstreamWritepad(host, stream, leader, digits);
    CrtOstreamSuffix(host, stream);
    return stream;
}

/* Complete typed translation of Pharaoh.exe 0x00560C26 (ostream::osfx);
   the native EAX is scratch and no caller consumes it. */
void CrtOstreamSuffix(const CrtIostreamHost *host, CrtOstream *stream)
{
    CrtIos *ios = CrtIosOf(stream);

    ios->width = 0;
    if ((ios->flags & IosUnitbuf) && ios->bp->vtable->sync(ios->bp) == StreambufEof)
        CrtIosOf(stream)->state = IosBadFail;
    if (CrtIosOf(stream)->flags & IosStdio) {
        if (host->flushFile(host->context, host->standardOutput) == -1)
            CrtIosOf(stream)->state |= IosFail;
        if (host->flushFile(host->context, host->standardError) == -1)
            CrtIosOf(stream)->state |= IosFail;
    }
}

/* Complete typed translation of Pharaoh.exe 0x00560CA6. */
CrtOstream *CrtOstreamPutString(const CrtIostreamHost *host,
    CrtOstream *stream, const char *text)
{
    if (host->prefix(host->context, stream)) {
        CrtOstreamWritepad(host, stream, emptyLeader, text);
        CrtOstreamSuffix(host, stream);
    }
    return stream;
}

/* Complete typed translation of Pharaoh.exe 0x00560D22. */
CrtOstream *CrtOstreamConstruct(const CrtIostreamHost *host,
    CrtOstream *stream, CrtStreambuf *buffer, int32_t mostDerived)
{
    CrtIos *ios;

    if (mostDerived) {
        stream->vbtable = host->ostreamVbtable;
        host->iosConstruct(host->context, (CrtIos *)((char *)stream + 8));
    }
    ios = CrtIosOf(stream);
    ios->vtable = VtableOstreamIos;
    host->iosInit(host->context, ios, buffer);
    stream->reserved04 = 0;
    return stream;
}

/* Complete typed translation of Pharaoh.exe 0x00560D96 (ostream::writepad). */
CrtOstream *CrtOstreamWritepad(const CrtIostreamHost *host,
    CrtOstream *stream, const char *leader, const char *value)
{
    const uint32_t leaderLength = (uint32_t)StringLength(leader);
    const uint32_t valueLength = (uint32_t)StringLength(value);
    const uint32_t width = CrtIosOf(stream)->width;
    int32_t pad = valueLength + leaderLength < width
        ? (int32_t)(width - valueLength - leaderLength) : 0;
    CrtIos *ios;

    if (!(CrtIosOf(stream)->flags & (IosLeft | IosInternal)))
        while (pad-- > 0) PutFill(host, CrtIosOf(stream));
    ios = CrtIosOf(stream);
    if (leaderLength && (uint32_t)ios->bp->vtable->xsputn(ios->bp, leader,
            (int32_t)leaderLength) != leaderLength)
        CrtIosOf(stream)->state |= IosBadFail;
    if (CrtIosOf(stream)->flags & IosInternal)
        while (pad-- > 0) PutFill(host, CrtIosOf(stream));
    ios = CrtIosOf(stream);
    if ((uint32_t)ios->bp->vtable->xsputn(ios->bp, value, (int32_t)valueLength) != valueLength)
        CrtIosOf(stream)->state |= IosBadFail;
    if ((CrtIosOf(stream)->flags & IosLeft) && pad > 0)
        do PutFill(host, CrtIosOf(stream)); while (--pad != 0);
    return stream;
}

/* Complete typed translation of Pharaoh.exe 0x00560F2F. */
CrtStreambuf *CrtStreambufScalarDelete(const CrtIostreamHost *host,
    CrtStreambuf *buffer, uint8_t flags)
{
    host->streambufDestroy(host->context, buffer);
    if (flags & 1) host->release(host->context, buffer);
    return buffer;
}

/* Complete typed translation of Pharaoh.exe 0x005610A7. */
int32_t CrtStreambufDoallocate(const CrtIostreamHost *host,
    CrtStreambuf *buffer)
{
    char *base = (char *)host->allocate(host->context, StreambufDefaultBytes);

    if (!base) return StreambufEof;
    CrtStreambufSetb(host, buffer, base, base + StreambufDefaultBytes, 1);
    return 1;
}

/* Complete typed translation of Pharaoh.exe 0x005610D4. */
void CrtStreambufSetb(const CrtIostreamHost *host, CrtStreambuf *buffer,
    char *base, char *ebuf, int32_t allocated)
{
    if (buffer->allocated && buffer->base) host->release(host->context, buffer->base);
    buffer->base = base;
    buffer->allocated = allocated;
    buffer->ebuf = ebuf;
}

/* Complete typed translation of Pharaoh.exe 0x0056111C. */
int32_t CrtStreambufPbackfail(const CrtIostreamHost *host,
    CrtStreambuf *buffer, int32_t character)
{
    if (buffer->eback < buffer->gptr)
        return host->sputbackc(host->context, buffer, character);
    if (buffer->vtable->seekoff(buffer, -1, 1, 1) == StreambufEof) return StreambufEof;
    if (!buffer->unbuffered && buffer->egptr) {
        MemoryMoveCrt00562880(buffer->gptr + 1, buffer->gptr,
            (size_t)(buffer->egptr - buffer->gptr - 1));
        *buffer->gptr = (char)character;
    }
    return character;
}

/* Complete typed translation of Pharaoh.exe 0x005611C8. */
CrtIstream *CrtIstreamConstruct(const CrtIostreamHost *host,
    CrtIstream *stream, CrtStreambuf *buffer, int32_t mostDerived)
{
    CrtIos *ios;

    if (mostDerived) {
        stream->vbtable = host->istreamVbtable;
        host->iosConstruct(host->context, (CrtIos *)((char *)stream + sizeof(CrtIstream)));
    }
    ios = CrtIosOf(stream);
    ios->vtable = VtableIstreamIos;
    host->iosInit(host->context, ios, buffer);
    CrtIosOf(stream)->flags |= IosSkipws;
    stream->gcount = 0;
    stream->reserved04 = 0;
    return stream;
}

/* Complete typed translation of Pharaoh.exe 0x00561278. */
CrtIostream *CrtIostreamConstruct(const CrtIostreamHost *host,
    CrtIostream *stream, CrtStreambuf *buffer, int32_t mostDerived)
{
    if (mostDerived) {
        stream->istream.vbtable = host->iostreamIstreamVbtable;
        stream->ostream.vbtable = host->iostreamOstreamVbtable;
        host->iosConstruct(host->context, (CrtIos *)((char *)stream + sizeof(CrtIostream)));
    }
    CrtIstreamConstruct(host, &stream->istream, buffer, 0);
    CrtOstreamConstruct(host, &stream->ostream, buffer, 0);
    CrtIosOf(stream)->vtable = VtableIostreamIos;
    return stream;
}

/* Complete typed translation of Pharaoh.exe 0x005612ED; atVbase is the
   ios position of the iostream (after its istream and ostream parts). */
void CrtIostreamVbaseDestroy(const CrtIostreamHost *host, void *atVbase)
{
    char *const stream = (char *)atVbase - sizeof(CrtIostream);

    CrtIosOf(stream)->vtable = VtableIostreamIos;
    host->ostreamVbaseDestroy(host->context, stream ? (void *)(stream + sizeof(CrtIostream)) : (void *)8);
    host->istreamVbaseDestroy(host->context, (char *)atVbase - 8);
}
