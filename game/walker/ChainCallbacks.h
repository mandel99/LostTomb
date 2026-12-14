#pragma once

#include "walker/CombatSteps.h"

typedef struct WalkerChainCallbackContext {
    const WalkerMotionContext *motion;
    BuildingTypeRecord *buildings;
    const volatile int32_t *currentWalkerId; /* 0x00D056F8 */
    const volatile uint32_t *orientation;      /* 0x00BCA2E0 */
    volatile int32_t *relativeDirection;      /* 0x00E94E00 */
    const volatile uint8_t *rotateSpear;      /* 0x00784CB0 */
    const volatile uint32_t *spearSprite;     /* 0x00F55D44 */
    const volatile uint32_t *spearRotatedSprite; /* 0x00F55CEC */
    const volatile uint32_t *spearRotatedCart;   /* 0x00F55CF4 */
    const volatile uint32_t *carrierSprite;   /* 0x00F55D34 */
    const uint8_t *corpseFrames;              /* 0x005D048C */
} WalkerChainCallbackContext;

int32_t WalkerFindTypeOnCurrentTile(const WalkerQueryRecord *walkers,
    const int16_t *gridHeads,int32_t walkerId,uint32_t type);
void WalkerHunterSpearTick(const WalkerChainCallbackContext *context);
void WalkerCarrierTick(const WalkerChainCallbackContext *context);
