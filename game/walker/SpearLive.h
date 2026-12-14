#pragma once
#include "walker/RecordQueries.h"
#include "military/LegionOrders.h"
#include "military/FormationRecord.h"

typedef struct SpearLive {
    void *userData;
    int32_t (*moveCrossCountry)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    int32_t (*hitTarget)(void *,int32_t); /* 0x004B5770 */
    int32_t (*facingAway)(void *,int32_t,int32_t); /* 0x004B1D10 */
    void (*die)(void *,int32_t); /* 0x004B5050 */
    void (*killed)(void *,int32_t); /* 0x004B7AB0 */
    void (*playSound)(void *,int32_t); /* 0x0047D350 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    const int32_t *enemySpearImage; /* 0x00F56F1C */
    const int32_t *enemySpearShadow; /* 0x00F56F14 */
    const int32_t *spearImage; /* 0x00F55CEC */
    const int32_t *spearShadow; /* 0x00F55CF4 */
    FormationRecord *formations; /* 0x00BCB9C8 */
    WalkerRecord *walkers; /* 0x00BCD5F8 */
} SpearLive;
void WalkerSpearActionLive(const SpearLive *c); /* 0x004A1EF0 */
