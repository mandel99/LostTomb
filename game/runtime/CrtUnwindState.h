#pragma once

#include <stdint.h>

typedef struct CrtUnwindRegistration {
    uint32_t reserved00[3];
    uint32_t level;
} CrtUnwindRegistration;

typedef struct CrtUnwindGuard {
    uint32_t previous;
    uint32_t handler;
    uint32_t level;
    const CrtUnwindRegistration *registration;
} CrtUnwindGuard;

typedef struct CrtNlgState {
    uint32_t reserved00;
    uint32_t destination;
    uint32_t code;
    uint32_t frame;
} CrtNlgState;

typedef struct CrtPmd {
    int32_t memberDisplacement;
    int32_t vbtableDisplacement;
    int32_t virtualBaseDisplacement;
} CrtPmd;

int32_t CrtAbnormalTermination(
    const CrtUnwindGuard *guard, uint32_t unwindHandler);
uint32_t CrtNotifyFrame(CrtNlgState *state,
    uint32_t destination, uint32_t code, uint32_t parentFrame);
uint32_t CrtNotifyFrameFast(CrtNlgState *state,
    uint32_t destination, uint32_t code, uint32_t parentFrame);
uintptr_t CrtAdjustPointerToBase(
    uintptr_t object, const CrtPmd *displacement);
void CrtUnwindNoop0056b670(void);
void CrtUnwindNoop0056b7f0(void);
