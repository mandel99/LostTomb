#include "pharaoh/runtime/crt_stream_buffer.h"

#include "pharaoh/core/memory_strings.h"

#include <stddef.h>
#include <stdint.h>

_Static_assert(offsetof(PharaohCrtStreamBuffer, state) == 0x0c &&
               offsetof(PharaohCrtStreamBuffer, buffer_begin) == 0x10 &&
               offsetof(PharaohCrtStreamBuffer, write_begin) == 0x14 &&
               offsetof(PharaohCrtStreamBuffer, write_current) == 0x18 &&
               offsetof(PharaohCrtStreamBuffer, buffer_end) == 0x1c &&
               offsetof(PharaohCrtStreamBuffer, read_begin) == 0x24 &&
               offsetof(PharaohCrtStreamBuffer, read_current) == 0x28 &&
               offsetof(PharaohCrtStreamBuffer, read_end) == 0x2c,
               "CRT stream-buffer layout must match Pharaoh.exe");
_Static_assert(offsetof(PharaohCrtIosState, callback_head) == 0x1c &&
               offsetof(PharaohCrtIosState, format_flags) == 0x28 &&
               offsetof(PharaohCrtIosState, fill_character) == 0x2c &&
               offsetof(PharaohCrtIosState, stream_buffer) == 0x30 &&
               sizeof(PharaohCrtIosState) == 0x34,
               "CRT ios layout must match Pharaoh.exe");
_Static_assert(offsetof(PharaohCrtStringBuffer, text) == 0x10 &&
               offsetof(PharaohCrtStringBuffer, delete_on_destroy) == 0x30,
               "CRT string-buffer layout must match Pharaoh.exe");

/* Complete zero-callee C translation of Pharaoh.exe 0x005605FA. */
PharaohCrtIosState *pharaoh_crt_ios_construct(PharaohCrtIosState *stream)
{
    stream->vtable = UINT32_C(0x00570534);
    stream->state_flags = 0;
    stream->exception_mask = 4;
    stream->precision = 0;
    stream->width = 0;
    stream->locale_state = 0;
    stream->tie_stream = 0;
    stream->format_flags = 6;
    stream->fill_character = 0x20;
    stream->stream_buffer = 0;
    stream->callback_head = 0;
    return stream;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00560F02. */
PharaohCrtStreamBuffer *pharaoh_crt_stream_buffer_construct(
    PharaohCrtStreamBuffer *stream)
{
    stream->state = -1;
    stream->vtable = UINT32_C(0x00570598);
    stream->buffer_owned = 0;
    stream->character_mode = 0;
    stream->buffer_begin = 0;
    stream->write_begin = 0;
    stream->write_current = 0;
    stream->buffer_end = 0;
    stream->reserved_20 = 0;
    stream->read_begin = 0;
    stream->read_current = 0;
    stream->read_end = 0;
    return stream;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00561090. */
uint32_t pharaoh_crt_stream_buffer_pending(
    const PharaohCrtStreamBuffer *stream)
{
    if ((uintptr_t)stream->read_end <= (uintptr_t)stream->read_current &&
        (uintptr_t)stream->buffer_end <= (uintptr_t)stream->write_current)
        return 0;
    return UINT32_MAX;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00560734. */
char *pharaoh_crt_string_buffer_release_text(PharaohCrtStringBuffer *stream)
{
    stream->delete_on_destroy = 0;
    return stream->text;
}

static void restore_virtual_base_vtable(void *virtual_base_argument,
    int32_t subobject_offset, uint32_t vtable)
{
    PharaohCrtVirtualBaseSubobject *const stream =
        (PharaohCrtVirtualBaseSubobject *)((uint8_t *)virtual_base_argument -
            subobject_offset);
    uint8_t *const virtual_base = (uint8_t *)stream +
        stream->virtual_base_table->base_displacement;
    *(uint32_t *)(void *)virtual_base = vtable;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00560D87. */
void pharaoh_crt_ostream_restore_vtable(void *virtual_base_argument)
{
    restore_virtual_base_vtable(virtual_base_argument, 8,
        UINT32_C(0x00570588));
}

/* Complete zero-callee C translation of Pharaoh.exe 0x0056123E. */
void pharaoh_crt_istream_restore_vtable(void *virtual_base_argument)
{
    restore_virtual_base_vtable(virtual_base_argument, 12,
        UINT32_C(0x005705c8));
}

/* Complete typed translation of Pharaoh.exe 0x00560FF9. */
int32_t pharaoh_crt_stream_buffer_read(PharaohCrtStreamBuffer *stream,
    uint8_t *destination, uint32_t count,
    PharaohCrtStreamReadNext read_next, void *user_data)
{
    int32_t total = 0;
    if (stream->character_mode == 0u) {
        while (count != 0u && read_next(user_data, stream) != -1) {
            int32_t chunk = (int32_t)((uint32_t)(uintptr_t)stream->read_end -
                (uint32_t)(uintptr_t)stream->read_current);
            if ((int32_t)count <= chunk) chunk = (int32_t)count;
            if (chunk > 0) {
                pharaoh_memory_move(destination, stream->read_current,
                    (size_t)chunk);
                destination += chunk;
                stream->read_current += chunk;
                total += chunk;
                count -= (uint32_t)chunk;
            }
        }
    } else {
        if (stream->state == -1) stream->state = read_next(user_data, stream);
        while (count-- != 0u && stream->state != -1) {
            *destination++ = (uint8_t)stream->state;
            ++total;
            stream->state = read_next(user_data, stream);
        }
    }
    return total;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x005608CC. */
uint32_t pharaoh_crt_stream_buffer_peek(PharaohCrtStreamBuffer *stream)
{
    uint8_t *current = stream->read_current;

    if ((uintptr_t)stream->read_end <= (uintptr_t)current) {
        if ((uintptr_t)stream->read_end < (uintptr_t)stream->buffer_end) {
            const uintptr_t old_begin = (uintptr_t)stream->read_begin;
            stream->read_begin = stream->buffer_begin;
            stream->read_end = stream->buffer_end;
            stream->state = -1;
            stream->read_current = (uint8_t *)((uintptr_t)current +
                ((uintptr_t)stream->buffer_begin - old_begin));
        }
        current = stream->read_current;
        if ((uintptr_t)stream->read_end <= (uintptr_t)current)
            return UINT32_MAX;
    }
    return *current;
}
