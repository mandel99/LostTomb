#pragma once

#include "walker/Contact.h"

typedef struct WalkerMeleeContext {
    const WalkerContactContext *contact;
    int16_t *slotWalkers;
} WalkerMeleeContext;

void WalkerFollowChainSteps(const WalkerMotionContext *context,
    int32_t walkerId,int32_t predecessorId,int32_t steps);
void WalkerMeleeTick(const WalkerMeleeContext *context,int32_t walkerId);
