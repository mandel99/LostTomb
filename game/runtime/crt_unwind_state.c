#include "pharaoh/runtime/crt_unwind_state.h"

#include <stddef.h>

_Static_assert(sizeof(PharaohCrtUnwindGuard) == 16 &&
               offsetof(PharaohCrtUnwindGuard, registration) == 0x0c &&
               offsetof(PharaohCrtUnwindRegistration, level) == 0x0c,
               "CRT unwind layouts must match Pharaoh.exe");
_Static_assert(offsetof(PharaohCrtNlgState, destination) == 4 &&
               offsetof(PharaohCrtNlgState, code) == 8 &&
               offsetof(PharaohCrtNlgState, frame) == 12,
               "CRT NLG record layout must match Pharaoh.exe");

/* Complete zero-callee C translation of Pharaoh.exe 0x00561852. */
int32_t pharaoh_crt_abnormal_termination(
    const PharaohCrtUnwindGuard *guard, uint32_t unwind_handler)
{
    if (guard->handler != unwind_handler) return 0;
    return guard->level == guard->registration->level ? 1 : 0;
}

/* Complete zero-callee logical C translation of Pharaoh.exe 0x0056187E.
 * The native EAX/EBP inputs are explicit arguments here. */
uint32_t pharaoh_crt_notify_frame(PharaohCrtNlgState *state,
    uint32_t destination, uint32_t code, uint32_t parent_frame)
{
    state->code = code;
    state->destination = destination;
    state->frame = parent_frame;
    return destination;
}

/* Complete zero-callee logical C translation of Pharaoh.exe 0x00561875.
 * This entry receives the NLG code in ECX instead of loading it from the
 * caller frame.  EAX and EBP remain explicit so their live values are not
 * replaced by invented zeroes. */
uint32_t pharaoh_crt_notify_frame_fast(PharaohCrtNlgState *state,
    uint32_t destination, uint32_t code, uint32_t parent_frame)
{
    state->code = code;
    state->destination = destination;
    state->frame = parent_frame;
    return destination;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00564071. */
uintptr_t pharaoh_crt_adjust_pointer_to_base(
    uintptr_t object, const PharaohCrtPmd *displacement)
{
    uintptr_t result = object + (uint32_t)displacement->member_displacement;

    if (displacement->vbtable_displacement >= 0) {
        const uintptr_t vbtable = *(const uintptr_t *)(object +
            (uint32_t)displacement->vbtable_displacement);
        result += (uint32_t)displacement->vbtable_displacement +
            *(const int32_t *)(vbtable +
                (uint32_t)displacement->virtual_base_displacement);
    }
    return result;
}

/* Complete zero-callee unwind funclets from Pharaoh.exe. */
void pharaoh_crt_unwind_noop_0056b670(void) { /* 0x0056B670 */ }
void pharaoh_crt_unwind_noop_0056b7f0(void) { /* 0x0056B7F0 */ }
