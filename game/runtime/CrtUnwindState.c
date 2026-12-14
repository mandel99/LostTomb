#include "runtime/CrtUnwindState.h"

#include <stddef.h>

_Static_assert(sizeof(CrtUnwindGuard) == 16 &&
               offsetof(CrtUnwindGuard, registration) == 0x0c &&
               offsetof(CrtUnwindRegistration, level) == 0x0c,
               "CRT unwind layouts must match Pharaoh.exe");
_Static_assert(offsetof(CrtNlgState, destination) == 4 &&
               offsetof(CrtNlgState, code) == 8 &&
               offsetof(CrtNlgState, frame) == 12,
               "CRT NLG record layout must match Pharaoh.exe");

/* Complete zero-callee C translation of Pharaoh.exe 0x00561852. */
int32_t CrtAbnormalTermination(
    const CrtUnwindGuard *guard, uint32_t unwindHandler)
{
    if (guard->handler != unwindHandler) return 0;
    return guard->level == guard->registration->level ? 1 : 0;
}

/* Complete zero-callee logical C translation of Pharaoh.exe 0x0056187E.
 * The native EAX/EBP inputs are explicit arguments here. */
uint32_t CrtNotifyFrame(CrtNlgState *state,
    uint32_t destination, uint32_t code, uint32_t parentFrame)
{
    state->code = code;
    state->destination = destination;
    state->frame = parentFrame;
    return destination;
}

/* Complete zero-callee logical C translation of Pharaoh.exe 0x00561875.
 * This entry receives the NLG code in ECX instead of loading it from the
 * caller frame.  EAX and EBP remain explicit so their live values are not
 * replaced by invented zeroes. */
uint32_t CrtNotifyFrameFast(CrtNlgState *state,
    uint32_t destination, uint32_t code, uint32_t parentFrame)
{
    state->code = code;
    state->destination = destination;
    state->frame = parentFrame;
    return destination;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00564071. */
uintptr_t CrtAdjustPointerToBase(
    uintptr_t object, const CrtPmd *displacement)
{
    uintptr_t result = object + (uint32_t)displacement->memberDisplacement;

    if (displacement->vbtableDisplacement >= 0) {
        const uintptr_t vbtable = *(const uintptr_t *)(object +
            (uint32_t)displacement->vbtableDisplacement);
        result += (uint32_t)displacement->vbtableDisplacement +
            *(const int32_t *)(vbtable +
                (uint32_t)displacement->virtualBaseDisplacement);
    }
    return result;
}

/* Complete zero-callee unwind funclets from Pharaoh.exe. */
void CrtUnwindNoop0056b670(void) { /* 0x0056B670 */ }
void CrtUnwindNoop0056b7f0(void) { /* 0x0056B7F0 */ }
