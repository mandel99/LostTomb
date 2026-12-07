#include "pharaoh/runtime/crt_control_dispatch.h"
#include "pharaoh/runtime/crt_numeric_bits.h"

#if !defined(_MSC_VER) || !defined(_M_IX86)
#error The x87 control-word owner requires MSVC Win32.
#endif

/* Complete C translation of Pharaoh.exe 0x005687BF: WAIT/FNSTCW, merge the
 * abstract flags, then FLDCW the converted word. */
uint32_t pharaoh_crt_control87(uint32_t flags, uint32_t mask)
{
    uint16_t control_word;
    uint16_t new_word;
    uint32_t result;
    __asm { wait }
    __asm { fnstcw control_word }
    result = pharaoh_crt_x87_control_to_flags(control_word);
    result = (result & ~mask) | (flags & mask);
    new_word = (uint16_t)pharaoh_crt_flags_to_x87_control(result);
    __asm { fldcw new_word }
    return result;
}

/* Complete C translation of Pharaoh.exe 0x005687F4. */
uint32_t pharaoh_crt_control87_filtered(uint32_t flags, uint32_t mask)
{
    return pharaoh_crt_control87(flags, mask & UINT32_C(0xfff7ffff));
}

/* Complete C translation of Pharaoh.exe 0x005640EC. */
uint32_t pharaoh_crt_control_initialize(void)
{
    return pharaoh_crt_control87_filtered(0x10000u, 0x30000u);
}
