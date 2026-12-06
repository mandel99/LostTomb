#include "pharaoh/runtime/crt_varargs.h"

#include <string.h>

/* Complete zero-callee C translation of Pharaoh.exe 0x005653A5. */
uint32_t pharaoh_crt_vararg_fetch_u32(PharaohCrtVarargCursor *cursor)
{
    uint32_t value;
    memcpy(&value, cursor->host_address, sizeof(value));
    cursor->host_address += 4;
    cursor->native_address += 4;
    return value;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x005653B2. */
uint64_t pharaoh_crt_vararg_fetch_u64(PharaohCrtVarargCursor *cursor)
{
    uint64_t value;
    memcpy(&value, cursor->host_address, sizeof(value));
    cursor->host_address += 8;
    cursor->native_address += 8;
    return value;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x005653C2. Native MOV
   AX retains the high word of EAX, which holds the advanced cursor address. */
uint32_t pharaoh_crt_vararg_fetch_promoted_u16(
    PharaohCrtVarargCursor *cursor)
{
    uint16_t value;
    memcpy(&value, cursor->host_address, sizeof(value));
    cursor->host_address += 4;
    cursor->native_address += 4;
    return (cursor->native_address & UINT32_C(0xffff0000)) | value;
}
