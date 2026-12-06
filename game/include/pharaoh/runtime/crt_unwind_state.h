#ifndef PHARAOH_RUNTIME_CRT_UNWIND_STATE_H
#define PHARAOH_RUNTIME_CRT_UNWIND_STATE_H

#include <stdint.h>

typedef struct PharaohCrtUnwindRegistration {
    uint32_t reserved_00[3];
    uint32_t level;
} PharaohCrtUnwindRegistration;

typedef struct PharaohCrtUnwindGuard {
    uint32_t previous;
    uint32_t handler;
    uint32_t level;
    const PharaohCrtUnwindRegistration *registration;
} PharaohCrtUnwindGuard;

typedef struct PharaohCrtNlgState {
    uint32_t reserved_00;
    uint32_t destination;
    uint32_t code;
    uint32_t frame;
} PharaohCrtNlgState;

typedef struct PharaohCrtPmd {
    int32_t member_displacement;
    int32_t vbtable_displacement;
    int32_t virtual_base_displacement;
} PharaohCrtPmd;

int32_t pharaoh_crt_abnormal_termination(
    const PharaohCrtUnwindGuard *guard, uint32_t unwind_handler);
uint32_t pharaoh_crt_notify_frame(PharaohCrtNlgState *state,
    uint32_t destination, uint32_t code, uint32_t parent_frame);
uint32_t pharaoh_crt_notify_frame_fast(PharaohCrtNlgState *state,
    uint32_t destination, uint32_t code, uint32_t parent_frame);
uintptr_t pharaoh_crt_adjust_pointer_to_base(
    uintptr_t object, const PharaohCrtPmd *displacement);
void pharaoh_crt_unwind_noop_0056b670(void);
void pharaoh_crt_unwind_noop_0056b7f0(void);

#endif
