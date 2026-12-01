#include "pharaoh/runtime/crt_control_dispatch.h"
#include "pharaoh/runtime/crt_numeric_bits.h"
/* 0x005687BF */
uint32_t pharaoh_crt_control87(const PharaohCrtControlOperations *o,
    uint32_t flags, uint32_t mask)
{
    uint32_t current = pharaoh_crt_x87_control_to_flags(o->read_control_word(o->user_data));
    uint32_t result = (current & ~mask) | (flags & mask);
    o->write_control_word(o->user_data, (uint16_t)pharaoh_crt_flags_to_x87_control(result));
    return result;
}
/* 0x005687F4 */
uint32_t pharaoh_crt_control87_filtered(const PharaohCrtControlOperations *o,
    uint32_t flags, uint32_t mask)
{
    return pharaoh_crt_control87(o, flags, mask & UINT32_C(0xfff7ffff));
}
/* 0x005640EC */
uint32_t pharaoh_crt_control_initialize(const PharaohCrtControlOperations *o)
{
    return pharaoh_crt_control87_filtered(o, 0x10000u, 0x30000u);
}
