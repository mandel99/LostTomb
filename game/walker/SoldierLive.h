#pragma once
#include <stdint.h>
#include "walker/ModelTypes.h"
#include "walker/RecordQueries.h"
#include "military/FormationRecord.h"
#include "walker/WalkerTypeProperties.h"

typedef struct CityRecord CityRecord;

/* Live context of the player soldier action (infantry 11, archer 12,
   charioteer 13) of walker action table 0x005DC28C. */
typedef struct SoldierLive {
    void *userData;
    void (*ferryDrown)(void *, int32_t walker);                           /* 0x004BD250 */
    void (*melee)(void *, int32_t walker);                                 /* 0x004B17D0 */
    void (*corpseTick)(void *, int32_t walker);                           /* 0x004B1D50 */
    void (*refreshTile)(void *, int32_t walker);                          /* 0x004B53B0 */
    void (*move)(void *, int32_t walker, int32_t speed);                   /* 0x004A5DA0 */
    void (*detachSlot)(void *, int32_t walker);                           /* 0x004B3250 */
    int32_t (*combatTarget)(void *, int32_t walker, int32_t range);       /* 0x00499B50 */
    int32_t (*nearestEnemy)(void *, int32_t x, int32_t y, int32_t range,
        int32_t walker);                                                   /* 0x004999E0 */
    uint8_t (*targetDirection)(void *, int32_t x, int32_t y, int32_t tx,
        int32_t ty);                                                       /* 0x0051CD80 */
    void (*fire)(void *, int32_t walker, int32_t x, int32_t y, int32_t tx, int32_t ty,
        int32_t type);                                                     /* 0x004B45C0 */
    void (*scanContacts)(void *, int32_t walker);                         /* 0x004B1700 */
    char (*queuedForFerry)(void *, int32_t walker);                      /* 0x004A35E0 */
    void (*leaveTile)(void *, int32_t walker);                            /* 0x004B5420 */
    const int32_t *currentWalker;     /* 0x00D056F8 */
    const int32_t *currentPlayer;     /* 0x00EAAC28 */
    CityRecord *players; /* 0x00EA1870 */
    const uint32_t *terrain;           /* 0x00AF598C */
    const int32_t *gridStart;         /* 0x00BCA2D8 */
    const int32_t *orientation;        /* 0x00BCA2E0 */
    int32_t *imageDirection;          /* 0x00E94E00 */
    int32_t *distanceX;               /* 0x00D3B4FC */
    int32_t *distanceY;               /* 0x00D3B4F8 */
    const char *alternateImages;      /* 0x00784CBD */
    const int32_t (*imageGroups)[2];  /* 0x00F55BB4, stride 8 */
    const uint8_t *turnOffsets;       /* 0x005CA500 */
    const uint8_t *formationSpots;    /* 0x005CD6F8 */
    const uint8_t *frameTables;       /* 0x005D048C */
    const WalkerTypeProperties *figureModels; /* 0x007090CC */
    FormationRecord *formations;  /* 0x00BCB9C8 */
    WalkerRecord *walkers; /* 0x00BCD5F8 */
} SoldierLive;

/* Byte copies of the pinned EXE tables the soldier action reads. */
extern const uint8_t soldierTurnOffsets[0x300];     /* 0x005CA500 */
extern const uint8_t soldierFormationSpots[0xB08];  /* 0x005CD6F8 */
extern const uint8_t soldierFrameTables[0x200];     /* 0x005D048C */

void WalkerSoldierActionLive(const SoldierLive *c); /* 0x0048E9E0 */
