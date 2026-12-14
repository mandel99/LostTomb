#include "runtime/CrtControlDispatch.h"
#include "runtime/CrtNumericBits.h"

#if !defined(_MSC_VER) || !defined(_M_IX86)
#error The x87 control-word owner requires MSVC Win32.
#endif

/* Complete C translation of Pharaoh.exe 0x005687BF: WAIT/FNSTCW, merge the
 * abstract flags, then FLDCW the converted word. */
uint32_t CrtControl87(uint32_t flags, uint32_t mask)
{
    uint16_t controlWord;
    uint16_t newWord;
    uint32_t result;
    __asm { wait }
    __asm { fnstcw controlWord }
    result = CrtX87ControlToFlags(controlWord);
    result = (result & ~mask) | (flags & mask);
    newWord = (uint16_t)CrtFlagsToX87Control(result);
    __asm { fldcw newWord }
    return result;
}

/* Complete C translation of Pharaoh.exe 0x005687F4. */
uint32_t CrtControl87Filtered(uint32_t flags, uint32_t mask)
{
    return CrtControl87(flags, mask & UINT32_C(0xfff7ffff));
}

/* Complete C translation of Pharaoh.exe 0x005640EC. */
uint32_t CrtControlInitialize(void)
{
    return CrtControl87Filtered(0x10000u, 0x30000u);
}
