#pragma once
#include "walker/RecordQueries.h"
#include "military/LegionOrders.h"
#include "building/TypeQueries.h"
#include "military/FormationRecord.h"

/* Arrow walkers: the player arrow (Pharaoh.exe 0x0049AC00, type 61) hits
   invaders found by 0x004B56D0; the enemy arrow (0x0049A5A0, type 59) hits the
   player walkers found by 0x004B5770 and marks the hit formation. */
typedef struct ArrowLive {
    void *userData;
    int32_t (*moveCrossCountry)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    int32_t (*findInvader)(void *,int32_t); /* 0x004B56D0 */
    int32_t (*findPlayerWalker)(void *,int32_t); /* 0x004B5770 */
    int32_t (*facingAway)(void *,int32_t,int32_t); /* 0x004B1D10 */
    void (*die)(void *,int32_t); /* 0x004B5050 */
    void (*contactLoss)(void *,int32_t); /* 0x004B7AB0, takes a formation */
    void (*playSound)(void *,int32_t); /* 0x0047D350 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    const int32_t (*imageGroups)[2]; /* 0x00F55BB4, stride 8 */
    FormationRecord *formations; /* 0x00BCB9C8 */
    WalkerRecord *walkers; /* 0x00BCD5F8 */
} ArrowLive;
void WalkerArrowActionLive(const ArrowLive *c); /* 0x0049AC00 */
void WalkerEnemyArrowActionLive(const ArrowLive *c); /* 0x0049A5A0 */
/* Player javelin walker (Pharaoh.exe 0x0049A880, type 60): thrown by player
   soldiers and warships at invaders; a kill raises the thrower's formation
   strength unless the victim is an animal. */
typedef struct JavelinLive {
    void *userData;
    int32_t (*moveCrossCountry)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    int32_t (*findInvader)(void *,int32_t); /* 0x004B56D0 */
    void (*die)(void *,int32_t); /* 0x004B5050 */
    void (*contactLoss)(void *,int32_t); /* 0x004B7AB0, takes a formation */
    uint8_t (*isDangerousAnimal)(void *,int32_t); /* 0x004EA9C0 */
    uint8_t (*isHerdAnimal)(void *,int32_t); /* 0x004EA9A0 */
    void (*playSound)(void *,int32_t); /* 0x0047D350 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    const int32_t (*imageGroups)[2]; /* 0x00F55BB4, stride 8 */
    FormationRecord *formations; /* 0x00BCB9C8 */
    WalkerRecord *walkers; /* 0x00BCD5F8 */
} JavelinLive;
void WalkerJavelinActionLive(const JavelinLive *c); /* 0x0049A880 */
/* Tower ballista walker (Pharaoh.exe 0x0049AEB0, type 62): sits on its
   building's corner tile for the view orientation, aims at the nearest enemy
   in range and throws a type 60 javelin on the tenth tick of each shot. */
typedef struct BallistaLive {
    void *userData;
    void (*detachFromTile)(void *,int32_t); /* 0x004B5420 */
    void (*attachToTile)(void *,int32_t); /* 0x004B52F0 */
    int32_t (*findTarget)(void *,int32_t,int32_t); /* 0x00499B50 */
    int32_t (*targetDirection)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0051CD80 */
    int32_t (*createProjectile)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B45C0 */
    void (*playSound)(void *,int32_t); /* 0x0047D350 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *gridOrigin; /* 0x00BCA2D8 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    const int32_t (*imageGroups)[2]; /* 0x00F55BB4, stride 8 */
    const BuildingRecord *buildings; /* 0x007999D8 */
    WalkerRecord *walkers; /* 0x00BCD5F8 */
} BallistaLive;
void WalkerBallistaActionLive(const BallistaLive *c); /* 0x0049AEB0 */
