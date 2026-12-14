#include "runtime/CrtVarargs.h"

#include <string.h>

/* Complete zero-callee C translation of Pharaoh.exe 0x005653A5. */
uint32_t CrtVarargFetchU32(CrtVarargCursor *cursor)
{
    uint32_t value;
    *cursor += 4;
    memcpy(&value, *cursor - 4, sizeof(value));
    return value;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x005653B2. */
uint64_t CrtVarargFetchU64(CrtVarargCursor *cursor)
{
    uint64_t value;
    *cursor += 8;
    memcpy(&value, *cursor - 8, sizeof(value));
    return value;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x005653C2. Native MOV
   AX retains the high word of EAX, which holds the advanced cursor address. */
uint32_t CrtVarargFetchPromotedU16(
    CrtVarargCursor *cursor)
{
    uint16_t value;
    *cursor += 4;
    memcpy(&value, *cursor - 4, sizeof(value));
    return ((uint32_t)(uintptr_t)*cursor & UINT32_C(0xffff0000)) | value;
}
