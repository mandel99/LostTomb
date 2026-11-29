#ifndef PHARAOH_RUNTIME_CRT_VARARGS_H
#define PHARAOH_RUNTIME_CRT_VARARGS_H

#include <stdint.h>

typedef struct PharaohCrtVarargCursor {
    const uint8_t *host_address;
    uint32_t native_address;
} PharaohCrtVarargCursor;

uint32_t pharaoh_crt_vararg_fetch_u32(PharaohCrtVarargCursor *cursor);
uint64_t pharaoh_crt_vararg_fetch_u64(PharaohCrtVarargCursor *cursor);
uint32_t pharaoh_crt_vararg_fetch_promoted_u16(
    PharaohCrtVarargCursor *cursor);

#endif
