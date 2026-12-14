#pragma once
#include <stdint.h>
#include <stddef.h>
#include "walker/RecordQueries.h"
#include "military/LegionOrders.h"
#include "walker/TileChain.h"
#include "walker/CombatSteps.h"
#include "walker/ProjectileCreate.h"

typedef struct SoldierTickPlayer {
    uint8_t reserved0000[0x4634];
    uint32_t soldierTicks;
    uint8_t reserved4638[0x47];
    uint8_t soundTimerA, soundTimerB;
    uint8_t reserved4681[0x49d8 - 0x4681];
} SoldierTickPlayer;
/* Anchored at first accessed property, not at the start of the full table. */
typedef struct SoldierTickProperty {
    int32_t searchRadius, searchInterval;
    uint32_t speed;
    uint8_t reserved0c[0x38 - 0xc];
} SoldierTickProperty;
typedef struct SoldierLayoutSpot {
    int16_t x; uint16_t reserved02; int16_t y; uint16_t reserved06;
} SoldierLayoutSpot;
typedef struct SoldierTickContext {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    SoldierTickPlayer *players; /* 0x00EA1870 */
    NativeLegionRecord *formations; /* 0x00BCB9C8 */
    const SoldierTickProperty *properties; /* 0x007090E4, stride 0x38 */
    const SoldierLayoutSpot *layout; /* 0x005CD6F8, stride 8 */
    const int32_t *targetX, *targetY; /* 0x00D3B4E4, 0x00D3B4E0 */
    int16_t *slotWalkers;
    const WalkerMeleeContext *melee;
    WalkerTileChainContext *tileChain;
    ProjectileCreateContext *projectiles;
    uint32_t *bestDistance, *distanceDx, *distanceDy; /* 0x00BCD5EC 0x00D3B4FC 0x00D3B4F8 */
    void *user;
    /* 00499E50 remains untranslated. 004A5DA0 binds the prior batch's owner. */
    int32_t (*findRangedTarget)(void *, int32_t, int32_t);
    void (*move)(void *, int32_t, uint32_t);
    /* 0051CD80 adapter: deliver native AL, including native error handling. */
    uint8_t (*targetDirection)(void *, int32_t, int32_t, int32_t, int32_t);
} SoldierTickContext;
void SoldierTickLive(SoldierTickContext *c); /* 0x004991A0 */
