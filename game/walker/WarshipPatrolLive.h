#pragma once
#include "walker/RecordQueries.h"
#include "walker/ProjectileCreate.h"

typedef struct WarshipPatrolLiveState {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const WalkerTypeProperties *properties; /* 0x007090CC */
    ProjectileCreateContext *projectiles;
    int16_t *slotWalkers;
    int32_t *distanceDx, *distanceDy; /* 0x00D3B4FC, 0x00D3B4F8 */
    int32_t *enemyX, *enemyY, *enemyBestDistance; /* 0x00D3B4E4, 0x00D3B4E0, 0x00BCD5EC */
    void *userData;
    void (*moveShip)(void *, int32_t, int32_t); /* 0x004A5680 */
    /* 0x004A6160: adapter to WarshipMoveToAttack; must synchronize
       normalized naval fields with the live record before returning. */
    void (*moveToAttack)(void *, int32_t, int32_t *);
} WarshipPatrolLiveState;

/* 0x004A6300: native secondary-action state machine. */
void WarshipPatrolLive(const WarshipPatrolLiveState *context,
    int32_t walkerId, int32_t *moving);
