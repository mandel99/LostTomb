#include "runtime/CrtRuntimeLeaves.h"
#include "runtime/LowioWriteLive.h"

#include <string.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

typedef BOOL (WINAPI *CrtFeatureQuery)(DWORD feature);

/* Complete C translation of Pharaoh.exe 0x0055FBD8. The native clears the
   user counts of the first sampleCount cache entries. */
void CrtSpatialRefreshCacheUsers(CrtSpatialRuntime *runtime,
    const CrtSpatialOperations *o)
{
    int32_t index;
    for (index = 0; index < runtime->sampleCount; ++index)
        runtime->cacheEntries[index].users = 0;
    for (index = 0; index < runtime->sampleCount; ++index) {
        if (o->sampleStatus(o->context, runtime->sampleHandles[index]) == 4) {
            CrtSpatialCacheEntry *const entry =
                &runtime->cacheEntries[runtime->samples[index].cacheIndex];
            entry->users = entry->users + 1;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x0055FEC8. */
void CrtSpatialSetEnvironment(CrtSpatialRuntime *runtime,
    const CrtSpatialOperations *o, int32_t value)
{
    runtime->environment = value;
    if (runtime->disabled == 0 && runtime->provider != NULL &&
        runtime->providerReady != NULL)
        o->setProviderPreference(o->context, runtime->provider,
            o->environmentPreference, &value);
}

/* Complete C translation of Pharaoh.exe 0x00560113. */
void CrtSpatialSetPosition(CrtSpatialRuntime *runtime,
    const CrtSpatialOperations *o, int32_t index,
    uint32_t x, uint32_t y, uint32_t z)
{
    if (runtime->disabled == 0)
        o->setPosition(o->context, runtime->sampleHandles[index], x, y, z);
}

/* Complete C translation of Pharaoh.exe 0x00560150. */
void CrtSpatialSetOrientation(CrtSpatialRuntime *runtime,
    const CrtSpatialOperations *o, int32_t index,
    uint32_t forwardX, uint32_t forwardY, uint32_t forwardZ,
    uint32_t upX, uint32_t upY, uint32_t upZ)
{
    if (runtime->disabled == 0)
        o->setOrientation(o->context, runtime->sampleHandles[index],
            forwardX, forwardY, forwardZ, upX, upY, upZ);
}

/* Complete C translation of Pharaoh.exe 0x00560199. */
void CrtSpatialUpdateActive(CrtSpatialRuntime *runtime,
    const CrtSpatialOperations *o)
{
    int32_t index;
    if (runtime->disabled != 0) return;
    for (index = 0; index < runtime->sampleCount; ++index) {
        if (o->sampleStatus(o->context, runtime->sampleHandles[index]) == 4)
            o->updatePosition(o->context, runtime->sampleHandles[index], 0u);
    }
}

/* Complete typed translation of Pharaoh.exe 0x00560648 (ios::~ios). */
void CrtIosDestroy(CrtIos *ios)
{
    ios->vtable = UINT32_C(0x00570534);
    if (ios->delbuf != 0 && ios->bp != NULL) (void)ios->bp->vtable->scalarDelete(ios->bp, 1);
    ios->bp = NULL;
    ios->state = 4;
}

/* Complete typed translation of Pharaoh.exe 0x00560671 (ios::init). */
void CrtIosInit(CrtIos *ios, CrtStreambuf *buffer)
{
    if (ios->delbuf != 0 && ios->bp != NULL) (void)ios->bp->vtable->scalarDelete(ios->bp, 1);
    ios->bp = buffer;
    if (buffer != NULL) ios->state &= ~4u;
    else ios->state |= 4u;
}

/* Complete typed translation of Pharaoh.exe 0x00560B2A (streambuf::sputc):
   store below epptr, otherwise the virtual overflow. */
int32_t CrtStreambufPut(CrtStreambuf *buffer, int32_t character)
{
    if (buffer->pptr < buffer->epptr) {
        *buffer->pptr++ = (char)character;
        return (uint8_t)character;
    }
    return buffer->vtable->overflow(buffer, character);
}

/* Complete typed translation of Pharaoh.exe 0x00560BFD (ostream::opfx): a
   failed stream gains the fail bit; otherwise its tied stream is flushed. */
int32_t CrtOstreamPrefix(CrtOstream *stream)
{
    CrtIos *ios = CrtIosOf(stream);
    if (ios->state != 0) {
        ios->state |= 2u;
        return 0;
    }
    if (ios->tie != NULL) CrtOstreamFlush((CrtOstream *)ios->tie);
    return 1;
}

/* Complete typed translation of Pharaoh.exe 0x00560CCF (ostream::flush). */
CrtOstream *CrtOstreamFlush(CrtOstream *stream)
{
    CrtIos *ios = CrtIosOf(stream);
    if (ios->bp->vtable->sync(ios->bp) == -1) CrtIosOf(stream)->state |= 2u;
    return stream;
}

/* Complete typed destructor translation of Pharaoh.exe 0x00560F4B. */
void CrtByteStreamDestroy(CrtByteStream *stream,
    uintptr_t streamVtable, CrtFreeCallback release, void *context)
{
    stream->vtable = streamVtable;
    if (stream->bufferOwned && stream->bufferBegin) release(context, stream->bufferBegin);
}

/* Complete typed translation of Pharaoh.exe 0x00560FA3 (streambuf::xsputn):
   buffered bytes go to pptr (+0x1C) below epptr (+0x20); an unbuffered or
   full stream sends each byte, zero-extended, through the overflow virtual
   at vtable +0x1C and stops when it returns -1. */
int32_t CrtByteStreamWrite(CrtStreambuf *stream,
    const uint8_t *bytes, int32_t count)
{
    int32_t written = 0;
    while (count-- != 0) {
        if (!stream->unbuffered && stream->pptr < stream->epptr)
            *stream->pptr++ = (char)*bytes;
        else if (stream->vtable->overflow(stream, *bytes) == -1)
            break;
        ++bytes;
        ++written;
    }
    return written;
}

/* Complete typed translation of Pharaoh.exe 0x00561178 (streambuf::sputbackc):
   the character comes back sign-extended, as the native MOVSX. */
int32_t CrtStreambufPutback(CrtStreambuf *buffer, char character)
{
    if (buffer->eback < buffer->gptr) {
        *--buffer->gptr = character;
        return (int8_t)character;
    }
    return buffer->vtable->pbackfail(buffer, (int8_t)character);
}

/* Complete typed initialization ordering translation of Pharaoh.exe 0x00561896.
   The floating-point detection result goes to the CRT global 0x012663C4; EAX
   is the control-word setup's result, as the native returns it unchanged.
   The trailing FNCLEX that clears pending x87 exceptions is not modelled. */
int32_t CrtRuntimeInitialize(CrtVoidCallback bindFormats,
    CrtIntCallback detectCpu, CrtIntCallback initializeControl,
    int32_t *floatingPointPresent, void *context)
{
    bindFormats(context);
    *floatingPointPresent = detectCpu(context);
    return initializeControl(context);
}

/* Complete typed callback-table translation of Pharaoh.exe 0x005618E6. */
uintptr_t CrtExitRegistryAppend(CrtExitRegistry *registry, uintptr_t callback)
{
    const size_t size = registry->blockSize(registry->begin);
    if (size < (size_t)((uint8_t *)registry->next - (uint8_t *)registry->begin) + 4u) {
        uintptr_t *grown = (uintptr_t *)registry->resize(registry->begin,
            registry->blockSize(registry->begin) + 16u);
        if (grown == NULL) return 0;
        registry->next = grown + (registry->next - registry->begin);
        registry->begin = grown;
    }
    *registry->next = callback;
    registry->next++;
    return callback;
}

/* Complete one-callee translation of Pharaoh.exe 0x00561953. */
int32_t CrtRegisterExitCallback(CrtExitRegistry *registry,
    uintptr_t callback)
{
    return CrtExitRegistryAppend(registry, callback) != 0 ? 0 : -1;
}

/* Complete typed drive classification translation of Pharaoh.exe 0x005624E0. */
int32_t CrtDriveIsValid(uint32_t driveIndex,
    int32_t (*driveType)(void *context, const char root[4]), void *context)
{
    char root[4];
    int32_t type;
    if (driveIndex == 0) return 1;
    root[0] = (char)('@' + driveIndex); root[1] = ':'; root[2] = '\\'; root[3] = 0;
    type = driveType(context, root);
    return type != 0 && type != 1;
}

/* Complete typed lowio translation of Pharaoh.exe 0x00562517 (_commit). An
   out-of-range or closed descriptor reports errno 9 without a DOS error. */
int32_t CrtFlushDescriptor(CrtLowioLeafState *state, uint32_t descriptor)
{
    CrtLowioState *lowio = state->lowio;
    if (descriptor < lowio->capacity
            && (lowio->blocks[(int32_t)descriptor >> 5][descriptor & 31u].flags & 1u) != 0) {
        uint32_t handle = CrtGetOsHandle(lowio, descriptor);
        uint32_t error = state->flushBuffers(state->context, handle) != 0
            ? 0u : state->lastError(state->context);
        if (error == 0) return 0;
        *lowio->dosError = error;
    }
    *lowio->errorNumber = 9;
    return -1;
}

/* Complete typed stream flush translation of Pharaoh.exe 0x00562BEA. */
int32_t CrtFlushStream(CrtLowioLeafState *lowio,
    CrtFileLeaf *stream, const CrtFileWriteContext *writer)
{
    if (!stream) return 0;
    if (CrtFlushFileBuffer(stream, writer) != 0) return -1;
    if ((stream->flags & 0x4000u) != 0)
        return CrtFlushDescriptor(lowio, stream->descriptor) != 0 ? -1 : 0;
    return 0;
}

/* Complete typed buffer flush translation of Pharaoh.exe 0x00562C25. */
int32_t CrtFlushFileBuffer(CrtFileLeaf *stream,
    const CrtFileWriteContext *writer)
{
    int32_t result = 0;
    if ((stream->flags & 3u) == 2u && (stream->flags & 0x108u) != 0) {
        int32_t count = (int32_t)(stream->current - stream->base);
        if (count > 0 && writer->writeBytes(writer->userData, stream->descriptor,
                stream->base, count) != count) {
            stream->flags |= 0x20u;
            result = -1;
        } else if ((stream->flags & 0x80u) != 0) {
            stream->flags &= ~2u;
        }
    }
    stream->count = 0;
    stream->current = stream->base;
    return result;
}

/* Complete typed destructor translation of Pharaoh.exe 0x00563320. */
void CrtTypeInfoDestroy(CrtTypeInfoLeaf *info,
    uintptr_t typeInfoVtable, CrtFreeCallback release, void *context)
{
    info->vtable = typeInfoVtable;
    if (info->name) release(context, info->name);
}

/* Complete typed scalar deleting destructor translation of Pharaoh.exe 0x00563335. */
CrtTypeInfoLeaf *CrtTypeInfoScalarDelete(CrtTypeInfoLeaf *info,
    uint8_t flags, uintptr_t typeInfoVtable,
    CrtFreeCallback release, void *context)
{
    CrtTypeInfoDestroy(info, typeInfoVtable, release, context);
    if ((flags & 1u) != 0) release(context, info);
    return info;
}

/* Complete zero-callee translation of Pharaoh.exe 0x005640FE: the Pentium
   FDIV test. The quotient 4195835 / 3145727 (0x005706B0 / 0x005706B8) is
   multiplied back; a residue above 1.0 (0x0056F520) reports the flawed
   divider. The operands and the residue pass through memory as in the native. */
uint32_t CrtCpuFeatureFallback(void)
{
    volatile double divisor = 3145727.0, dividend = 4195835.0, residue;
    residue = dividend - dividend / divisor * divisor;
    return residue > 1.0 ? 1u : 0u;
}

/* Complete translation of Pharaoh.exe 0x0056413C: IsProcessorFeaturePresent(0)
   (PF_FLOATING_POINT_PRECISION_ERRATA) when KERNEL32 exports it, otherwise the
   FDIV test 0x005640FE. */
uint32_t CrtDetectFloatingPoint(void)
{
    const HMODULE kernel = GetModuleHandleA("KERNEL32");
    if (kernel) {
        const CrtFeatureQuery present = (CrtFeatureQuery)(void *)
            GetProcAddress(kernel, "IsProcessorFeaturePresent");
        if (present) return (uint32_t)present(0);
    }
    return CrtCpuFeatureFallback();
}

/* Complete typed memmove translation of Pharaoh.exe 0x0056457B. */
void CrtMoveStringBy(char *text, size_t offset)
{
    if (offset) memmove(text + offset, text, strlen(text) + 1u);
}

/* Complete typed character-output translation of Pharaoh.exe 0x00565307. */
void CrtOutputCharacter(uint32_t value, CrtFileLeaf *stream,
    int32_t *written, const struct LowioWriteLive *flush)
{
    int32_t result;
    if (--stream->count < 0)
        result = (int32_t)CrtFlushPutByteLive(flush, value, stream);
    else { *stream->current++ = (uint8_t)value; result = (int32_t)(value & 0xffu); }
    if (result == -1) *written = -1;
    else ++*written;
}

