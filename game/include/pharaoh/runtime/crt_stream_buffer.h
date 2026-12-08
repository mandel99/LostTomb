#ifndef PHARAOH_RUNTIME_CRT_STREAM_BUFFER_H
#define PHARAOH_RUNTIME_CRT_STREAM_BUFFER_H

#include <stdint.h>

#include "pharaoh/runtime/crt_iostream.h"

typedef struct PharaohCrtStreamBuffer {
    uint32_t vtable;
    uint32_t buffer_owned;
    uint32_t character_mode;
    int32_t state;
    uint8_t *buffer_begin;
    uint8_t *write_begin;
    uint8_t *write_current;
    uint8_t *buffer_end;
    uint32_t reserved_20;
    uint8_t *read_begin;
    uint8_t *read_current;
    uint8_t *read_end;
} PharaohCrtStreamBuffer;

typedef struct PharaohCrtIosState {
    uint32_t vtable;
    uint32_t state_flags;
    uint32_t exception_mask;
    uint32_t precision;
    uint32_t width;
    uint32_t reserved_14;
    uint32_t reserved_18;
    uint32_t callback_head;
    uint32_t locale_state;
    uint32_t tie_stream;
    uint32_t format_flags;
    uint8_t fill_character;
    uint8_t reserved_2d[3];
    uint32_t stream_buffer;
} PharaohCrtIosState;

typedef struct PharaohCrtStringBuffer {
    uint8_t reserved_00[0x10];
    char *text;
    uint8_t reserved_14[0x1c];
    uint32_t delete_on_destroy;
} PharaohCrtStringBuffer;

typedef struct PharaohCrtVirtualBaseTable {
    uint32_t reserved_00;
    int32_t base_displacement;
} PharaohCrtVirtualBaseTable;

typedef struct PharaohCrtVirtualBaseSubobject {
    const PharaohCrtVirtualBaseTable *virtual_base_table;
    uint32_t reserved_04;
} PharaohCrtVirtualBaseSubobject;


uint32_t pharaoh_crt_stream_buffer_peek(PharaohCrtStreamBuffer *stream);
PharaohCrtStreamBuffer *pharaoh_crt_stream_buffer_construct(
    PharaohCrtStreamBuffer *stream);
uint32_t pharaoh_crt_stream_buffer_pending(
    const PharaohCrtStreamBuffer *stream);
PharaohCrtIosState *pharaoh_crt_ios_construct(PharaohCrtIosState *stream);
char *pharaoh_crt_string_buffer_release_text(
    PharaohCrtStringBuffer *stream);
void pharaoh_crt_ostream_restore_vtable(void *virtual_base_argument);
void pharaoh_crt_istream_restore_vtable(void *virtual_base_argument);
/* streambuf::xsgetn: unbuffered streams read one underflow character at a
   time, buffered ones copy each underflowed get area. */
int32_t pharaoh_crt_streambuf_read(PharaohCrtStreambuf *buffer, char *destination,
    int32_t count);                                                    /* 0x00560FF9 */

#endif
