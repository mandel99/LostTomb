#pragma once
#include "walker/ServiceChoicesLive.h"
#include "walker/SpeedScheduleLive.h"
#include "walker/WalkerMoreActions.h"
#include "walker/Contact.h"
typedef struct ServiceRoamContext {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    WalkerMovementRecord *movement; /* 0x00BCD600, walker pool + 8 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    uint32_t *movementScratch; /* 0x00BCD5E8 */
    const WalkerTypeProperties *properties; /* 0x007090CC, speed at +0x20 */
    const uint8_t *tileRandom; /* 0x00ACF85C */
    const ServiceChoicesContext *choices;
    const SpeedScheduleContext *speed;
    const WalkerRoadTurnContext *roadTurn;
    const WalkerMotionContext *motion;
    void *userData;
    int32_t (*prepareEax)(void *,int32_t,int32_t); /* 004BAA10, full return */
} ServiceRoamContext;
void WalkerServiceRoamLive(const ServiceRoamContext *,int32_t,int32_t); /* 004B1EF0 */
