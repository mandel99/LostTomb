/* MSVC 6 classic iostream members linked into Pharaoh.exe.
   EH-prolog state bookkeeping of the native constructors is not modelled:
   C has no subobject destructors to run during unwinding. */
#include "pharaoh/runtime/crt_iostream.h"

#include <stddef.h>

#include "pharaoh/core/memory_strings.h"
#include "pharaoh/runtime/format_unbounded.h"

_Static_assert(sizeof(void *) != 4 || offsetof(PharaohCrtStrstreambuf, release) == 0x44,
    "native strstreambuf layout");
_Static_assert(sizeof(void *) != 4 || offsetof(PharaohCrtIos, width) == 0x30, "native ios layout");

enum {
    IOS_BAD_FAIL = 6,
    IOS_FAIL = 2,
    IOS_SKIPWS = 0x0001,
    IOS_LEFT = 0x0002,
    IOS_INTERNAL = 0x0008,
    IOS_OCT = 0x0020,
    IOS_HEX = 0x0040,
    IOS_SHOWBASE = 0x0080,
    IOS_UPPERCASE = 0x0200,
    IOS_SHOWPOS = 0x0400,
    IOS_UNITBUF = 0x2000,
    IOS_STDIO = 0x4000,
    STREAMBUF_EOF = -1
};

#define VTABLE_STRSTREAMBUF UINT32_C(0x0057053C)
#define VTABLE_STRSTREAM_IOS UINT32_C(0x0057056C)
#define VTABLE_OSTREAM_IOS UINT32_C(0x00570588)
#define VTABLE_ISTREAM_IOS UINT32_C(0x005705C8)
#define VTABLE_IOSTREAM_IOS UINT32_C(0x005705D8)

static const PharaohCrtVbtable strstream_istream_vbtable = { 0, 0x14 };  /* 0x00570578 */
static const PharaohCrtVbtable strstream_ostream_vbtable = { 0, 0x08 };  /* 0x00570570 */
static const PharaohCrtVbtable ostream_vbtable = { 0, 0x08 };            /* 0x0057058C */
static const PharaohCrtVbtable istream_vbtable = { 0, 0x0c };            /* 0x005705CC */
static const PharaohCrtVbtable iostream_istream_vbtable = { 0, 0x14 };   /* 0x005705E4 */
static const PharaohCrtVbtable iostream_ostream_vbtable = { 0, 0x08 };   /* 0x005705DC */
static const char empty_leader[1] = { 0 };                               /* 0x007027D4 */

PharaohCrtIos *pharaoh_crt_ios_of(void *object)
{
    const PharaohCrtVbtable *table = *(const PharaohCrtVbtable *const *)object;
    return (PharaohCrtIos *)((char *)object + table->ios_displacement);
}

static int32_t span(const char *begin, const char *end)
{
    return begin < end ? (int32_t)(end - begin) : 0;
}

/* Complete typed translation of Pharaoh.exe 0x0056062C. */
PharaohCrtIos *pharaoh_crt_ios_scalar_delete(const PharaohCrtIostreamHost *host,
    PharaohCrtIos *ios, uint8_t flags)
{
    host->ios_destroy(host->context, ios);
    if (flags & 1) host->release(host->context, ios);
    return ios;
}

/* Complete typed translation of Pharaoh.exe 0x005606A0. */
PharaohCrtStrstreambuf *pharaoh_crt_strstreambuf_construct(const PharaohCrtIostreamHost *host,
    PharaohCrtStrstreambuf *buffer)
{
    host->streambuf_construct(host->context, &buffer->streambuf);
    buffer->streambuf.vtable = (const PharaohCrtStreambufVtable *)(uintptr_t)VTABLE_STRSTREAMBUF;
    buffer->dynamic = 1;
    buffer->minimum = 1;
    buffer->reserved_3c = 0;
    buffer->allocate = NULL;
    buffer->release = NULL;
    return buffer;
}

/* Complete typed translation of Pharaoh.exe 0x005606C6. */
PharaohCrtStrstreambuf *pharaoh_crt_strstreambuf_scalar_delete(const PharaohCrtIostreamHost *host,
    PharaohCrtStrstreambuf *buffer, uint8_t flags)
{
    pharaoh_crt_strstreambuf_destroy(host, buffer);
    if (flags & 1) host->release(host->context, buffer);
    return buffer;
}

/* Complete typed translation of Pharaoh.exe 0x005606E2. */
void pharaoh_crt_strstreambuf_destroy(const PharaohCrtIostreamHost *host,
    PharaohCrtStrstreambuf *buffer)
{
    buffer->streambuf.vtable = (const PharaohCrtStreambufVtable *)(uintptr_t)VTABLE_STRSTREAMBUF;
    if (buffer->dynamic && buffer->streambuf.base) {
        if (buffer->release) buffer->release(buffer->streambuf.base);
        else host->release(host->context, buffer->streambuf.base);
    }
    host->streambuf_destroy(host->context, &buffer->streambuf);
}

/* Complete typed translation of Pharaoh.exe 0x0056073C. */
int32_t pharaoh_crt_strstreambuf_doallocate(const PharaohCrtIostreamHost *host,
    PharaohCrtStrstreambuf *buffer)
{
    PharaohCrtStreambuf *sb = &buffer->streambuf;
    int32_t size = buffer->minimum;
    const int32_t step = size > 1 ? size : 1;
    int32_t used = span(sb->base, sb->ebuf);
    ptrdiff_t delta = 0;
    char *fresh;

    if (size <= used + step) {
        if (size < 2) size = 1;
        size += span(sb->base, sb->ebuf);
    }
    fresh = buffer->allocate ? (char *)buffer->allocate(size)
                             : (char *)host->allocate(host->context, (uint32_t)size);
    if (!fresh) return STREAMBUF_EOF;
    used = span(sb->base, sb->ebuf);
    if (used) {
        pharaoh_memory_move(fresh, sb->base, (size_t)span(sb->base, sb->ebuf));
        delta = fresh - sb->base;
    }
    if (buffer->release) buffer->release(sb->base);
    else host->release(host->context, sb->base);
    pharaoh_crt_streambuf_setb(host, sb, fresh, fresh + size, 0);
    if (delta && sb->egptr) {
        sb->eback += delta;
        sb->gptr += delta;
        sb->last_character = -1;
        sb->egptr += delta;
    }
    if (sb->epptr) {
        char *const old_pbase = sb->pbase;
        char *const old_pptr = sb->pptr;
        sb->epptr += delta;
        sb->pbase = old_pbase + delta;
        sb->pptr = old_pbase + delta;
        if (sb->epptr) sb->pptr = old_pptr + delta;
    }
    return 1;
}

/* Complete typed translation of Pharaoh.exe 0x00560855. */
int32_t pharaoh_crt_strstreambuf_overflow(const PharaohCrtIostreamHost *host,
    PharaohCrtStrstreambuf *buffer, int32_t character)
{
    PharaohCrtStreambuf *sb = &buffer->streambuf;

    if (sb->pptr >= sb->epptr) {
        if (!buffer->dynamic || pharaoh_crt_strstreambuf_doallocate(host, buffer) == STREAMBUF_EOF)
            return STREAMBUF_EOF;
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
    if (character != STREAMBUF_EOF) {
        *sb->pptr = (char)character;
        if (sb->epptr) ++sb->pptr;
    }
    return 1;
}

/* Complete typed translation of Pharaoh.exe 0x0056090C. */
int32_t pharaoh_crt_strstreambuf_seekoff(const PharaohCrtIostreamHost *host,
    PharaohCrtStrstreambuf *buffer, int32_t offset, int32_t direction, uint32_t mode)
{
    PharaohCrtStreambuf *sb = &buffer->streambuf;
    int32_t result = -1;
    char *origin;
    char *target;

    if (mode & 1) {
        host->sync_get_area(host->context, sb);
        if (direction == 0) origin = sb->eback;
        else if (direction == 1) origin = sb->gptr;
        else if (direction == 2) origin = sb->egptr;
        else return -1;
        target = origin + offset;
        result = (int32_t)(target - sb->eback);
        if ((uintptr_t)target < (uintptr_t)sb->eback) return -1;
        if ((uintptr_t)sb->egptr < (uintptr_t)target) return -1;
        if (sb->egptr) sb->gptr = target;
    }
    if (!(mode & 2)) return result;
    if (!sb->epptr && pharaoh_crt_strstreambuf_overflow(host, buffer, STREAMBUF_EOF) == STREAMBUF_EOF)
        return -1;
    if (direction == 0) origin = sb->pbase;
    else if (direction == 1) origin = sb->pptr;
    else if (direction == 2) origin = sb->epptr;
    else return -1;
    target = origin + offset;
    result = (int32_t)(target - sb->pbase);
    if ((uintptr_t)sb->pbase > (uintptr_t)target) return -1;
    if ((uintptr_t)target > (uintptr_t)sb->epptr) {
        if (!buffer->dynamic) return -1;
        buffer->minimum = buffer->minimum <= result ? result : buffer->minimum;
        if (pharaoh_crt_strstreambuf_doallocate(host, buffer) == STREAMBUF_EOF) return -1;
    }
    if (sb->epptr) sb->pptr = target;
    return result;
}

/* Complete typed translation of Pharaoh.exe 0x005609DA (strstream::strstream()). */
PharaohCrtIostream *pharaoh_crt_strstream_construct(const PharaohCrtIostreamHost *host,
    PharaohCrtIostream *stream, int32_t most_derived)
{
    PharaohCrtStrstreambuf *buffer;
    PharaohCrtIos *ios;

    if (most_derived) {
        stream->istream.vbtable = &strstream_istream_vbtable;
        stream->ostream.vbtable = &strstream_ostream_vbtable;
        host->ios_construct(host->context, (PharaohCrtIos *)((char *)stream + 0x14));
    }
    buffer = (PharaohCrtStrstreambuf *)host->allocate(host->context, 0x48);
    if (buffer) buffer = pharaoh_crt_strstreambuf_construct(host, buffer);
    pharaoh_crt_iostream_construct(host, stream, &buffer->streambuf, 0);
    ios = pharaoh_crt_ios_of(stream);
    ios->vtable = VTABLE_STRSTREAM_IOS;
    ios->delbuf = 1;
    return stream;
}

/* Complete typed translation of Pharaoh.exe 0x00560A9B. */
void pharaoh_crt_strstream_vbase_destroy(const PharaohCrtIostreamHost *host, void *at_vbase)
{
    pharaoh_crt_ios_of((char *)at_vbase - 0x14)->vtable = VTABLE_STRSTREAM_IOS;
    pharaoh_crt_iostream_vbase_destroy(host, at_vbase);
}

static void put_fill(const PharaohCrtIostreamHost *host, PharaohCrtIos *ios)
{
    if (host->sputc(host->context, ios->bp, (uint8_t)ios->fill) == STREAMBUF_EOF)
        ios->state |= IOS_BAD_FAIL;
}

/* Complete typed translation of Pharaoh.exe 0x00560AAE. */
PharaohCrtOstream *pharaoh_crt_ostream_put_char(const PharaohCrtIostreamHost *host,
    PharaohCrtOstream *stream, char character)
{
    PharaohCrtIos *ios;
    char text[2];

    if (!host->prefix(host->context, stream)) return stream;
    ios = pharaoh_crt_ios_of(stream);
    if (ios->width) {
        text[0] = character;
        text[1] = '\0';
        pharaoh_crt_ostream_writepad(host, stream, empty_leader, text);
    } else if (host->sputc(host->context, ios->bp, (uint8_t)character) == STREAMBUF_EOF) {
        ios = pharaoh_crt_ios_of(stream);
        if (ios->bp->vtable->overflow(ios->bp, (uint8_t)character) == STREAMBUF_EOF)
            pharaoh_crt_ios_of(stream)->state |= IOS_BAD_FAIL;
    }
    pharaoh_crt_ostream_suffix(host, stream);
    return stream;
}

/* Complete typed translation of Pharaoh.exe 0x00560B4C. */
PharaohCrtOstream *pharaoh_crt_ostream_put_long(const PharaohCrtIostreamHost *host,
    PharaohCrtOstream *stream, int32_t value)
{
    char format[4] = { '%', 'd', 0, 0 };   /* 0x005D9A18 */
    char leader[4] = { 0, 0, 0, 0 };
    char digits[12];
    uint32_t flags;

    if (!host->prefix(host->context, stream)) return stream;
    if (value) {
        flags = pharaoh_crt_ios_of(stream)->flags;
        if (!(flags & (IOS_OCT | IOS_HEX))) {
            if (value > 0 && (flags & IOS_SHOWPOS)) leader[0] = '+';
        } else {
            if (!(flags & IOS_HEX)) {
                format[1] = 'o';
            } else {
                const char letter = (flags & IOS_UPPERCASE) ? 'X' : 'x';
                format[1] = letter;
                leader[1] = letter;
            }
            if (pharaoh_crt_ios_of(stream)->flags & IOS_SHOWBASE) leader[0] = '0';
        }
    }
    pharaoh_format_unbounded(digits, format, value);
    pharaoh_crt_ostream_writepad(host, stream, leader, digits);
    pharaoh_crt_ostream_suffix(host, stream);
    return stream;
}

/* Complete typed translation of Pharaoh.exe 0x00560C26 (ostream::osfx);
   the native EAX is scratch and no caller consumes it. */
void pharaoh_crt_ostream_suffix(const PharaohCrtIostreamHost *host, PharaohCrtOstream *stream)
{
    PharaohCrtIos *ios = pharaoh_crt_ios_of(stream);

    ios->width = 0;
    if ((ios->flags & IOS_UNITBUF) && ios->bp->vtable->sync(ios->bp) == STREAMBUF_EOF)
        pharaoh_crt_ios_of(stream)->state = IOS_BAD_FAIL;
    if (pharaoh_crt_ios_of(stream)->flags & IOS_STDIO) {
        if (host->flush_file(host->context, host->standard_output) == -1)
            pharaoh_crt_ios_of(stream)->state |= IOS_FAIL;
        if (host->flush_file(host->context, host->standard_error) == -1)
            pharaoh_crt_ios_of(stream)->state |= IOS_FAIL;
    }
}

/* Complete typed translation of Pharaoh.exe 0x00560CA6. */
PharaohCrtOstream *pharaoh_crt_ostream_put_string(const PharaohCrtIostreamHost *host,
    PharaohCrtOstream *stream, const char *text)
{
    if (host->prefix(host->context, stream)) {
        pharaoh_crt_ostream_writepad(host, stream, empty_leader, text);
        pharaoh_crt_ostream_suffix(host, stream);
    }
    return stream;
}

/* Complete typed translation of Pharaoh.exe 0x00560D22. */
PharaohCrtOstream *pharaoh_crt_ostream_construct(const PharaohCrtIostreamHost *host,
    PharaohCrtOstream *stream, PharaohCrtStreambuf *buffer, int32_t most_derived)
{
    PharaohCrtIos *ios;

    if (most_derived) {
        stream->vbtable = &ostream_vbtable;
        host->ios_construct(host->context, (PharaohCrtIos *)((char *)stream + 8));
    }
    ios = pharaoh_crt_ios_of(stream);
    ios->vtable = VTABLE_OSTREAM_IOS;
    host->ios_init(host->context, ios, buffer);
    stream->reserved_04 = 0;
    return stream;
}

/* Complete typed translation of Pharaoh.exe 0x00560D96 (ostream::writepad). */
PharaohCrtOstream *pharaoh_crt_ostream_writepad(const PharaohCrtIostreamHost *host,
    PharaohCrtOstream *stream, const char *leader, const char *value)
{
    const uint32_t leader_length = (uint32_t)pharaoh_string_length(leader);
    const uint32_t value_length = (uint32_t)pharaoh_string_length(value);
    const uint32_t width = pharaoh_crt_ios_of(stream)->width;
    int32_t pad = value_length + leader_length < width
        ? (int32_t)(width - value_length - leader_length) : 0;
    PharaohCrtIos *ios;

    if (!(pharaoh_crt_ios_of(stream)->flags & (IOS_LEFT | IOS_INTERNAL)))
        while (pad-- > 0) put_fill(host, pharaoh_crt_ios_of(stream));
    ios = pharaoh_crt_ios_of(stream);
    if (leader_length && (uint32_t)ios->bp->vtable->xsputn(ios->bp, leader,
            (int32_t)leader_length) != leader_length)
        pharaoh_crt_ios_of(stream)->state |= IOS_BAD_FAIL;
    if (pharaoh_crt_ios_of(stream)->flags & IOS_INTERNAL)
        while (pad-- > 0) put_fill(host, pharaoh_crt_ios_of(stream));
    ios = pharaoh_crt_ios_of(stream);
    if ((uint32_t)ios->bp->vtable->xsputn(ios->bp, value, (int32_t)value_length) != value_length)
        pharaoh_crt_ios_of(stream)->state |= IOS_BAD_FAIL;
    if ((pharaoh_crt_ios_of(stream)->flags & IOS_LEFT) && pad > 0)
        do put_fill(host, pharaoh_crt_ios_of(stream)); while (--pad != 0);
    return stream;
}

/* Complete typed translation of Pharaoh.exe 0x00560F2F. */
PharaohCrtStreambuf *pharaoh_crt_streambuf_scalar_delete(const PharaohCrtIostreamHost *host,
    PharaohCrtStreambuf *buffer, uint8_t flags)
{
    host->streambuf_destroy(host->context, buffer);
    if (flags & 1) host->release(host->context, buffer);
    return buffer;
}

/* Complete typed translation of Pharaoh.exe 0x005610A7. */
int32_t pharaoh_crt_streambuf_doallocate(const PharaohCrtIostreamHost *host,
    PharaohCrtStreambuf *buffer)
{
    char *base = (char *)host->allocate(host->context, 0x200);

    if (!base) return STREAMBUF_EOF;
    pharaoh_crt_streambuf_setb(host, buffer, base, base + 0x200, 1);
    return 1;
}

/* Complete typed translation of Pharaoh.exe 0x005610D4. */
void pharaoh_crt_streambuf_setb(const PharaohCrtIostreamHost *host, PharaohCrtStreambuf *buffer,
    char *base, char *ebuf, int32_t allocated)
{
    if (buffer->allocated && buffer->base) host->release(host->context, buffer->base);
    buffer->base = base;
    buffer->allocated = allocated;
    buffer->ebuf = ebuf;
}

/* Complete typed translation of Pharaoh.exe 0x0056111C. */
int32_t pharaoh_crt_streambuf_pbackfail(const PharaohCrtIostreamHost *host,
    PharaohCrtStreambuf *buffer, int32_t character)
{
    if (buffer->eback < buffer->gptr)
        return host->sputbackc(host->context, buffer, character);
    if (buffer->vtable->seekoff(buffer, -1, 1, 1) == STREAMBUF_EOF) return STREAMBUF_EOF;
    if (!buffer->unbuffered && buffer->egptr) {
        pharaoh_memory_move_crt_00562880(buffer->gptr + 1, buffer->gptr,
            (size_t)(buffer->egptr - buffer->gptr - 1));
        *buffer->gptr = (char)character;
    }
    return character;
}

/* Complete typed translation of Pharaoh.exe 0x005611C8. */
PharaohCrtIstream *pharaoh_crt_istream_construct(const PharaohCrtIostreamHost *host,
    PharaohCrtIstream *stream, PharaohCrtStreambuf *buffer, int32_t most_derived)
{
    PharaohCrtIos *ios;

    if (most_derived) {
        stream->vbtable = &istream_vbtable;
        host->ios_construct(host->context, (PharaohCrtIos *)((char *)stream + 0x0c));
    }
    ios = pharaoh_crt_ios_of(stream);
    ios->vtable = VTABLE_ISTREAM_IOS;
    host->ios_init(host->context, ios, buffer);
    pharaoh_crt_ios_of(stream)->flags |= IOS_SKIPWS;
    stream->gcount = 0;
    stream->reserved_04 = 0;
    return stream;
}

/* Complete typed translation of Pharaoh.exe 0x00561278. */
PharaohCrtIostream *pharaoh_crt_iostream_construct(const PharaohCrtIostreamHost *host,
    PharaohCrtIostream *stream, PharaohCrtStreambuf *buffer, int32_t most_derived)
{
    if (most_derived) {
        stream->istream.vbtable = &iostream_istream_vbtable;
        stream->ostream.vbtable = &iostream_ostream_vbtable;
        host->ios_construct(host->context, (PharaohCrtIos *)((char *)stream + 0x14));
    }
    pharaoh_crt_istream_construct(host, &stream->istream, buffer, 0);
    pharaoh_crt_ostream_construct(host, &stream->ostream, buffer, 0);
    pharaoh_crt_ios_of(stream)->vtable = VTABLE_IOSTREAM_IOS;
    return stream;
}

/* Complete typed translation of Pharaoh.exe 0x005612ED; at_vbase is the
   ios position of the iostream (object + 0x14). */
void pharaoh_crt_iostream_vbase_destroy(const PharaohCrtIostreamHost *host, void *at_vbase)
{
    char *const stream = (char *)at_vbase - 0x14;

    pharaoh_crt_ios_of(stream)->vtable = VTABLE_IOSTREAM_IOS;
    host->ostream_vbase_destroy(host->context, stream ? (void *)(stream + 0x14) : (void *)8);
    host->istream_vbase_destroy(host->context, (char *)at_vbase - 8);
}
