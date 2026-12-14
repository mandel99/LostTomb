#include "runtime/CrtStreamBuffer.h"

#include "core/MemoryStrings.h"

#include <stddef.h>
#include <stdint.h>

_Static_assert(offsetof(CrtStreamBuffer, state) == 0x0c &&
               offsetof(CrtStreamBuffer, bufferBegin) == 0x10 &&
               offsetof(CrtStreamBuffer, writeBegin) == 0x14 &&
               offsetof(CrtStreamBuffer, writeCurrent) == 0x18 &&
               offsetof(CrtStreamBuffer, bufferEnd) == 0x1c &&
               offsetof(CrtStreamBuffer, readBegin) == 0x24 &&
               offsetof(CrtStreamBuffer, readCurrent) == 0x28 &&
               offsetof(CrtStreamBuffer, readEnd) == 0x2c,
               "CRT stream-buffer layout must match Pharaoh.exe");
_Static_assert(offsetof(CrtIosState, callbackHead) == 0x1c &&
               offsetof(CrtIosState, formatFlags) == 0x28 &&
               offsetof(CrtIosState, fillCharacter) == 0x2c &&
               offsetof(CrtIosState, streamBuffer) == 0x30 &&
               sizeof(CrtIosState) == 0x34,
               "CRT ios layout must match Pharaoh.exe");
_Static_assert(offsetof(CrtStringBuffer, text) == 0x10 &&
               offsetof(CrtStringBuffer, deleteOnDestroy) == 0x30,
               "CRT string-buffer layout must match Pharaoh.exe");

/* Complete zero-callee C translation of Pharaoh.exe 0x005605FA. */
CrtIosState *CrtIosConstruct(CrtIosState *stream)
{
    stream->vtable = UINT32_C(0x00570534);
    stream->stateFlags = 0;
    stream->exceptionMask = 4;
    stream->precision = 0;
    stream->width = 0;
    stream->localeState = 0;
    stream->tieStream = 0;
    stream->formatFlags = 6;
    stream->fillCharacter = 0x20;
    stream->streamBuffer = 0;
    stream->callbackHead = 0;
    return stream;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00560F02. */
CrtStreamBuffer *CrtStreamBufferConstruct(
    CrtStreamBuffer *stream)
{
    stream->state = -1;
    stream->vtable = UINT32_C(0x00570598);
    stream->bufferOwned = 0;
    stream->characterMode = 0;
    stream->bufferBegin = 0;
    stream->writeBegin = 0;
    stream->writeCurrent = 0;
    stream->bufferEnd = 0;
    stream->reserved20 = 0;
    stream->readBegin = 0;
    stream->readCurrent = 0;
    stream->readEnd = 0;
    return stream;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00561090. */
uint32_t CrtStreamBufferPending(
    const CrtStreamBuffer *stream)
{
    if ((uintptr_t)stream->readEnd <= (uintptr_t)stream->readCurrent &&
        (uintptr_t)stream->bufferEnd <= (uintptr_t)stream->writeCurrent)
        return 0;
    return UINT32_MAX;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00560734. */
char *CrtStringBufferReleaseText(CrtStringBuffer *stream)
{
    stream->deleteOnDestroy = 0;
    return stream->text;
}

static void RestoreVirtualBaseVtable(void *virtualBaseArgument,
    int32_t subobjectOffset, uint32_t vtable)
{
    CrtVirtualBaseSubobject *const stream =
        (CrtVirtualBaseSubobject *)((uint8_t *)virtualBaseArgument -
            subobjectOffset);
    uint8_t *const virtualBase = (uint8_t *)stream +
        stream->virtualBaseTable->baseDisplacement;
    *(uint32_t *)(void *)virtualBase = vtable;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00560D87. */
void CrtOstreamRestoreVtable(void *virtualBaseArgument)
{
    RestoreVirtualBaseVtable(virtualBaseArgument, 8,
        UINT32_C(0x00570588));
}

/* Complete zero-callee C translation of Pharaoh.exe 0x0056123E. */
void CrtIstreamRestoreVtable(void *virtualBaseArgument)
{
    RestoreVirtualBaseVtable(virtualBaseArgument, 12,
        UINT32_C(0x005705c8));
}

/* Complete typed translation of Pharaoh.exe 0x00560FF9 (streambuf::xsgetn). */
int32_t CrtStreambufRead(CrtStreambuf *buffer, char *destination,
    int32_t count)
{
    int32_t total = 0;
    if (buffer->unbuffered != 0) {
        if (buffer->lastCharacter == -1)
            buffer->lastCharacter = buffer->vtable->underflow(buffer);
        while (count-- != 0 && buffer->lastCharacter != -1) {
            *destination++ = (char)buffer->lastCharacter;
            ++total;
            buffer->lastCharacter = buffer->vtable->underflow(buffer);
        }
        return total;
    }
    while (count != 0 && buffer->vtable->underflow(buffer) != -1) {
        int32_t chunk = (int32_t)(buffer->egptr - buffer->gptr);
        if (chunk >= count) chunk = count;
        if (chunk > 0) {
            MemoryMove(destination, buffer->gptr, (size_t)chunk);
            destination += chunk;
            buffer->gptr += chunk;
            total += chunk;
            count -= chunk;
        }
    }
    return total;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x005608CC. */
uint32_t CrtStreamBufferPeek(CrtStreamBuffer *stream)
{
    uint8_t *current = stream->readCurrent;

    if ((uintptr_t)stream->readEnd <= (uintptr_t)current) {
        if ((uintptr_t)stream->readEnd < (uintptr_t)stream->bufferEnd) {
            const uintptr_t oldBegin = (uintptr_t)stream->readBegin;
            stream->readBegin = stream->bufferBegin;
            stream->readEnd = stream->bufferEnd;
            stream->state = -1;
            stream->readCurrent = (uint8_t *)((uintptr_t)current +
                ((uintptr_t)stream->bufferBegin - oldBegin));
        }
        current = stream->readCurrent;
        if ((uintptr_t)stream->readEnd <= (uintptr_t)current)
            return UINT32_MAX;
    }
    return *current;
}
