#include "pharaoh/runtime/crt_runtime_leaves.h"
#include "pharaoh/runtime/lowio_write_live.h"

#include <string.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

typedef BOOL (WINAPI *PharaohCrtFeatureQuery)(DWORD feature);

/* Complete C translation of Pharaoh.exe 0x0055FBD8. The native clears the
   user counts of the first sample_count cache entries. */
void pharaoh_crt_spatial_refresh_cache_users(PharaohCrtSpatialRuntime *runtime,
    const PharaohCrtSpatialOperations *o)
{
    int32_t index;
    for (index = 0; index < runtime->sample_count; ++index)
        runtime->cache_entries[index].users = 0;
    for (index = 0; index < runtime->sample_count; ++index) {
        if (o->sample_status(o->context, runtime->sample_handles[index]) == 4) {
            PharaohCrtSpatialCacheEntry *const entry =
                &runtime->cache_entries[runtime->samples[index].cache_index];
            entry->users = entry->users + 1;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x0055FEC8. */
void pharaoh_crt_spatial_set_environment(PharaohCrtSpatialRuntime *runtime,
    const PharaohCrtSpatialOperations *o, int32_t value)
{
    runtime->environment = value;
    if (runtime->disabled == 0 && runtime->provider != NULL &&
        runtime->provider_ready != NULL)
        o->set_provider_preference(o->context, runtime->provider,
            o->environment_preference, &value);
}

/* Complete C translation of Pharaoh.exe 0x00560113. */
void pharaoh_crt_spatial_set_position(PharaohCrtSpatialRuntime *runtime,
    const PharaohCrtSpatialOperations *o, int32_t index,
    uint32_t x, uint32_t y, uint32_t z)
{
    if (runtime->disabled == 0)
        o->set_position(o->context, runtime->sample_handles[index], x, y, z);
}

/* Complete C translation of Pharaoh.exe 0x00560150. */
void pharaoh_crt_spatial_set_orientation(PharaohCrtSpatialRuntime *runtime,
    const PharaohCrtSpatialOperations *o, int32_t index,
    uint32_t forward_x, uint32_t forward_y, uint32_t forward_z,
    uint32_t up_x, uint32_t up_y, uint32_t up_z)
{
    if (runtime->disabled == 0)
        o->set_orientation(o->context, runtime->sample_handles[index],
            forward_x, forward_y, forward_z, up_x, up_y, up_z);
}

/* Complete C translation of Pharaoh.exe 0x00560199. */
void pharaoh_crt_spatial_update_active(PharaohCrtSpatialRuntime *runtime,
    const PharaohCrtSpatialOperations *o)
{
    int32_t index;
    if (runtime->disabled != 0) return;
    for (index = 0; index < runtime->sample_count; ++index) {
        if (o->sample_status(o->context, runtime->sample_handles[index]) == 4)
            o->update_position(o->context, runtime->sample_handles[index], 0u);
    }
}

/* Complete typed translation of Pharaoh.exe 0x00560648 (ios::~ios). */
void pharaoh_crt_ios_destroy(PharaohCrtIos *ios)
{
    ios->vtable = UINT32_C(0x00570534);
    if (ios->delbuf != 0 && ios->bp != NULL) (void)ios->bp->vtable->scalar_delete(ios->bp, 1);
    ios->bp = NULL;
    ios->state = 4;
}

/* Complete typed translation of Pharaoh.exe 0x00560671 (ios::init). */
void pharaoh_crt_ios_init(PharaohCrtIos *ios, PharaohCrtStreambuf *buffer)
{
    if (ios->delbuf != 0 && ios->bp != NULL) (void)ios->bp->vtable->scalar_delete(ios->bp, 1);
    ios->bp = buffer;
    if (buffer != NULL) ios->state &= ~4u;
    else ios->state |= 4u;
}

/* Complete typed translation of Pharaoh.exe 0x00560B2A (streambuf::sputc):
   store below epptr, otherwise the virtual overflow. */
int32_t pharaoh_crt_streambuf_put(PharaohCrtStreambuf *buffer, int32_t character)
{
    if (buffer->pptr < buffer->epptr) {
        *buffer->pptr++ = (char)character;
        return (uint8_t)character;
    }
    return buffer->vtable->overflow(buffer, character);
}

/* Complete typed translation of Pharaoh.exe 0x00560BFD (ostream::opfx): a
   failed stream gains the fail bit; otherwise its tied stream is flushed. */
int32_t pharaoh_crt_ostream_prefix(PharaohCrtOstream *stream)
{
    PharaohCrtIos *ios = pharaoh_crt_ios_of(stream);
    if (ios->state != 0) {
        ios->state |= 2u;
        return 0;
    }
    if (ios->tie != NULL) pharaoh_crt_ostream_flush((PharaohCrtOstream *)ios->tie);
    return 1;
}

/* Complete typed translation of Pharaoh.exe 0x00560CCF (ostream::flush). */
PharaohCrtOstream *pharaoh_crt_ostream_flush(PharaohCrtOstream *stream)
{
    PharaohCrtIos *ios = pharaoh_crt_ios_of(stream);
    if (ios->bp->vtable->sync(ios->bp) == -1) pharaoh_crt_ios_of(stream)->state |= 2u;
    return stream;
}

/* Complete typed destructor translation of Pharaoh.exe 0x00560F4B. */
void pharaoh_crt_byte_stream_destroy(PharaohCrtByteStream *stream,
    uintptr_t stream_vtable, PharaohCrtFreeCallback release, void *context)
{
    stream->vtable = stream_vtable;
    if (stream->buffer_owned && stream->buffer_begin) release(context, stream->buffer_begin);
}

/* Complete typed translation of Pharaoh.exe 0x00560FA3 (streambuf::xsputn):
   buffered bytes go to pptr (+0x1C) below epptr (+0x20); an unbuffered or
   full stream sends each byte, zero-extended, through the overflow virtual
   at vtable +0x1C and stops when it returns -1. */
int32_t pharaoh_crt_byte_stream_write(PharaohCrtStreambuf *stream,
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
int32_t pharaoh_crt_streambuf_putback(PharaohCrtStreambuf *buffer, char character)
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
int32_t pharaoh_crt_runtime_initialize(PharaohCrtVoidCallback bind_formats,
    PharaohCrtIntCallback detect_cpu, PharaohCrtIntCallback initialize_control,
    int32_t *floating_point_present, void *context)
{
    bind_formats(context);
    *floating_point_present = detect_cpu(context);
    return initialize_control(context);
}

/* Complete typed callback-table translation of Pharaoh.exe 0x005618E6. */
uintptr_t pharaoh_crt_exit_registry_append(PharaohCrtExitRegistry *registry, uintptr_t callback)
{
    const size_t size = registry->block_size(registry->begin);
    if (size < (size_t)((uint8_t *)registry->next - (uint8_t *)registry->begin) + 4u) {
        uintptr_t *grown = (uintptr_t *)registry->resize(registry->begin,
            registry->block_size(registry->begin) + 16u);
        if (grown == NULL) return 0;
        registry->next = grown + (registry->next - registry->begin);
        registry->begin = grown;
    }
    *registry->next = callback;
    registry->next++;
    return callback;
}

/* Complete one-callee translation of Pharaoh.exe 0x00561953. */
int32_t pharaoh_crt_register_exit_callback(PharaohCrtExitRegistry *registry,
    uintptr_t callback)
{
    return pharaoh_crt_exit_registry_append(registry, callback) != 0 ? 0 : -1;
}

/* Complete typed drive classification translation of Pharaoh.exe 0x005624E0. */
int32_t pharaoh_crt_drive_is_valid(uint32_t drive_index,
    int32_t (*drive_type)(void *context, const char root[4]), void *context)
{
    char root[4];
    int32_t type;
    if (drive_index == 0) return 1;
    root[0] = (char)('@' + drive_index); root[1] = ':'; root[2] = '\\'; root[3] = 0;
    type = drive_type(context, root);
    return type != 0 && type != 1;
}

/* Complete typed lowio translation of Pharaoh.exe 0x00562517 (_commit). An
   out-of-range or closed descriptor reports errno 9 without a DOS error. */
int32_t pharaoh_crt_flush_descriptor(PharaohCrtLowioLeafState *state, uint32_t descriptor)
{
    PharaohCrtLowioState *lowio = state->lowio;
    if (descriptor < lowio->capacity
            && (lowio->blocks[(int32_t)descriptor >> 5][descriptor & 31u].flags & 1u) != 0) {
        uint32_t handle = pharaoh_crt_get_os_handle(lowio, descriptor);
        uint32_t error = state->flush_buffers(state->context, handle) != 0
            ? 0u : state->last_error(state->context);
        if (error == 0) return 0;
        *lowio->dos_error = error;
    }
    *lowio->error_number = 9;
    return -1;
}

/* Complete typed stream flush translation of Pharaoh.exe 0x00562BEA. */
int32_t pharaoh_crt_flush_stream(PharaohCrtLowioLeafState *lowio,
    PharaohCrtFileLeaf *stream, const PharaohCrtFileWriteContext *writer)
{
    if (!stream) return 0;
    if (pharaoh_crt_flush_file_buffer(stream, writer) != 0) return -1;
    if ((stream->flags & 0x4000u) != 0)
        return pharaoh_crt_flush_descriptor(lowio, stream->descriptor) != 0 ? -1 : 0;
    return 0;
}

/* Complete typed buffer flush translation of Pharaoh.exe 0x00562C25. */
int32_t pharaoh_crt_flush_file_buffer(PharaohCrtFileLeaf *stream,
    const PharaohCrtFileWriteContext *writer)
{
    int32_t result = 0;
    if ((stream->flags & 3u) == 2u && (stream->flags & 0x108u) != 0) {
        int32_t count = (int32_t)(stream->current - stream->base);
        if (count > 0 && writer->write_bytes(writer->user_data, stream->descriptor,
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
void pharaoh_crt_type_info_destroy(PharaohCrtTypeInfoLeaf *info,
    uintptr_t type_info_vtable, PharaohCrtFreeCallback release, void *context)
{
    info->vtable = type_info_vtable;
    if (info->name) release(context, info->name);
}

/* Complete typed scalar deleting destructor translation of Pharaoh.exe 0x00563335. */
PharaohCrtTypeInfoLeaf *pharaoh_crt_type_info_scalar_delete(PharaohCrtTypeInfoLeaf *info,
    uint8_t flags, uintptr_t type_info_vtable,
    PharaohCrtFreeCallback release, void *context)
{
    pharaoh_crt_type_info_destroy(info, type_info_vtable, release, context);
    if ((flags & 1u) != 0) release(context, info);
    return info;
}

/* Complete zero-callee translation of Pharaoh.exe 0x005640FE: the Pentium
   FDIV test. The quotient 4195835 / 3145727 (0x005706B0 / 0x005706B8) is
   multiplied back; a residue above 1.0 (0x0056F520) reports the flawed
   divider. The operands and the residue pass through memory as in the native. */
uint32_t pharaoh_crt_cpu_feature_fallback(void)
{
    volatile double divisor = 3145727.0, dividend = 4195835.0, residue;
    residue = dividend - dividend / divisor * divisor;
    return residue > 1.0 ? 1u : 0u;
}

/* Complete translation of Pharaoh.exe 0x0056413C: IsProcessorFeaturePresent(0)
   (PF_FLOATING_POINT_PRECISION_ERRATA) when KERNEL32 exports it, otherwise the
   FDIV test 0x005640FE. */
uint32_t pharaoh_crt_detect_floating_point(void)
{
    const HMODULE kernel = GetModuleHandleA("KERNEL32");
    if (kernel) {
        const PharaohCrtFeatureQuery present = (PharaohCrtFeatureQuery)(void *)
            GetProcAddress(kernel, "IsProcessorFeaturePresent");
        if (present) return (uint32_t)present(0);
    }
    return pharaoh_crt_cpu_feature_fallback();
}

/* Complete typed memmove translation of Pharaoh.exe 0x0056457B. */
void pharaoh_crt_move_string_by(char *text, size_t offset)
{
    if (offset) memmove(text + offset, text, strlen(text) + 1u);
}

/* Complete typed character-output translation of Pharaoh.exe 0x00565307. */
void pharaoh_crt_output_character(uint32_t value, PharaohCrtFileLeaf *stream,
    int32_t *written, const struct PharaohLowioWriteLive *flush)
{
    int32_t result;
    if (--stream->count < 0)
        result = (int32_t)pharaoh_crt_flush_put_byte_live(flush, value, stream);
    else { *stream->current++ = (uint8_t)value; result = (int32_t)(value & 0xffu); }
    if (result == -1) *written = -1;
    else ++*written;
}

