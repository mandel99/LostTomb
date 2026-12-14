#pragma once
#include "walker/Contact.h"
#include "building/Lifecycle.h"
#include "runtime/WalkerActionProfile.h"
#include "scenario/PlayerRecord.h"
/* One walker action of the native type-indexed table. */
typedef void (*WalkerUpdateAction)(void *user);
typedef struct WalkerUpdateCycleLiveState {
    CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    int32_t *currentWalker; /* 0x00D056F8 */
    uint32_t *activeCount; /* 0x00D056F4 */
    WalkerActionProfileState *profile;
    LifecycleContext *lifecycle;
    void *user;
    const WalkerUpdateAction *actions; /* 0x005DC28C, native type-indexed dispatch */
} WalkerUpdateCycleLiveState;
void WalkerUpdateCycleLive(const WalkerUpdateCycleLiveState *); /* 0x00489B70 */

typedef struct WalkerRouteTickLive {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    WalkerMovementRecord *movement; /* same backing as walkers */
    uint32_t *movementScratch; /* 0x00BCD5E8 */
    const WalkerMotionContext *motion;
    void *user;
    void (*prepare)(void *,int32_t,int32_t); /* 0x004BAA10 */
    void (*routeStart)(void *,int32_t); /* 0x004B2D20 */
    void (*routeStep)(void *,int32_t); /* 0x004B33D0 */
    void (*routeDirection)(void *,int32_t); /* 0x004B3530 */
} WalkerRouteTickLive;
void WalkerRouteTicksLive(const WalkerRouteTickLive *,int32_t,int32_t); /* 0x004B27E0 */
