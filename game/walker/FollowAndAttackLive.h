#pragma once
#include "walker/RecordQueries.h"
#include "walker/TileChain.h"
#include "monuments/PyramidWorkers.h"
#include "walker/ProjectileCreate.h"
#include "core/CrtRandom.h"
typedef struct FollowerLive {
    WalkerQueryRecord *walkers;
    WalkerTileChainContext *chain;
    MonumentWorkerMotionContext *monument;
    const int32_t *mapBase; /* 0x00BCA2D8 */
    const uint32_t *terrain; /* 0x00AF598C (not 0x00AF5988) */
    const uint8_t *bridge; /* 0x00ADC36C */
    const char *debugText; /* 0x005DF72C */
    void (*debug)(const char *); /* OutputDebugStringA, IAT 0x0056F0F8 */
} FollowerLive;
void WalkerFollowCloselyLive(const FollowerLive *,int32_t,int32_t,int32_t,int32_t); /* 004B23C0 */
typedef struct EnemyWarshipAttackLiveState {
    WalkerQueryRecord *walkers;
    const WalkerTypeProperties *properties;
    CrtRandom *random; /* 0x00604950 */
    ProjectileCreateContext *projectiles;
    const uint8_t *water; /* 0x00ED4140 */
    const int32_t *mapBase,*month; /* 0x00BCA2D8,0x0078D7C0 */
    int32_t *distanceDx,*distanceDy; /* 0x00D3B4FC,0x00D3B4F8 */
    int16_t *routeOwners;
    int32_t (*findTarget)(int32_t,int32_t); /* 4BCF40 */
    int32_t (*waterRoute)(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 51DC10 */
    void (*ramLive)(int32_t,int32_t *); /* 4AE2C0: adapter to normalized naval owner */
} EnemyWarshipAttackLiveState;
void EnemyWarshipAttackLive(const EnemyWarshipAttackLiveState *,int32_t,int32_t *); /* 004AE650 */
