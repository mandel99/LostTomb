#include "runtime/CrtScale96Live.h"
#include <string.h>

_Static_assert(sizeof(CrtScale96Value) == 12, "96-bit native stride");

/* 0x0056AB24: native base-8 exponent scaling. The multiplier remains an
   explicit dependency. Table data live in writable .data, not .rdata. */
void CrtScaleRaw96(const CrtScale96Context *c,
    CrtScale96Value *value,int32_t power,int32_t preserveTail)
{
    uint32_t magnitude = (uint32_t)power;
    const CrtScale96Value *row;
    if (power == 0) return;
    row = c->positive;
    if (power < 0) {
        magnitude = 0u - magnitude;
        row = c->negative;
    }
    if (preserveTail == 0) {
        const uint16_t zero = 0;
        memcpy(value->bytes,&zero,sizeof zero);
    }
    do {
        uint32_t index = magnitude & 7u;
        /* SAR rather than SHR: INT_MIN retains the native invalid-input behavior. */
        magnitude = (magnitude >> 3) | ((magnitude & 0x80000000u) ? 0xe0000000u : 0u);
        if (index != 0) {
            const CrtScale96Value *factor = &row[index-1u];
            CrtScale96Value adjusted;
            if ((factor->bytes[1] & 0x80u) != 0) {
                uint32_t middle;
                adjusted = *factor;
                memcpy(&middle,&adjusted.bytes[2],4);
                middle -= 1u;
                memcpy(&adjusted.bytes[2],&middle,4);
                factor = &adjusted;
            }
            c->multiply(c->userData,value,factor);
        }
        if (magnitude != 0) row += 7;
    } while (magnitude != 0);
}
