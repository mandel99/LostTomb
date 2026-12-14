#pragma once

#include "walker/Contact.h"
#include "walker/SpeedScheduleLive.h"
#include "map/BuildingAccessQueries.h"
#include "building/TypeQueries.h"
#include "scenario/ScenarioInitCustom.h"
#include "scenario/PlayerRecord.h"

/* Walker actions of table 0x005DC28C for immigrants, emigrants and the
   homeless (types 1, 2 and 3). All pointers are the live native cells. */
typedef struct MigrantActionContext {
    WalkerQueryRecord *walkers;            /* 0x00BCD5F8 */
    const int32_t *currentWalker;                /* 0x00D056F8 */
    BuildingTypeRecord *buildings;         /* 0x007999D8 */
    const int32_t *highestBuilding;              /* 0x0078D790 */
    int32_t *distanceX, *distanceY;             /* 0x00D3B4FC/0x00D3B4F8 */
    const uint32_t *terrain;                      /* 0x00AF598C */
    const uint8_t *waterTileByte;               /* 0x00ADC36C */
    const WalkerTypeProperties *properties;/* 0x007090CC, speed at +0x20 */
    const HouseModel *houseModels;        /* 0x0070CDCC, capacity +0x48 */
    const CityRecord *players;                       /* 0x00EA1870 */
    const uint32_t *currentPlayer;               /* 0x00EAAC28 */
    const int32_t *viewOrientation;              /* 0x00BCA2E0 */
    int32_t *imageDirection;                     /* 0x00E94E00 */
    int32_t *cartDirection;                      /* 0x00BCB9A0 */
    const int32_t *sweepCountdown;               /* 0x0078D7B0, read by 0x0047A1C0 */
    const int32_t *sweepStart;                   /* 0x0078D7AC */
    const int32_t *housesFrozen;                 /* 0x00978D70 */
    const int32_t (*imageGroups)[2];             /* 0x00F55BB4, stride 8 */
    const RoadAccessMap *road;             /* 0x0047FE60, results D3B4E4/E0 */
    int16_t *slotWalkers;                        /* 0x00D04E58 */
    const WalkerMotionContext *motion;     /* 0x004B3FF0 */
    const SpeedScheduleContext *speed;     /* 0x004A5DA0 */
    void *user;
    void (*melee)(void *, int32_t walker);                             /* 0x004B17D0 */
    void (*houseType)(void *, int32_t house, int16_t type);           /* 0x0046CEA0 */
    void (*populationChange)(void *, int32_t player, int32_t people); /* 0x004E90F0 */
    void (*addDisplaced)(void *, int32_t player, int32_t people);     /* 0x004E91E0 */
} MigrantActionContext;

void WalkerImmigrantAction(const MigrantActionContext *c); /* 0x00489CA0 */
void WalkerEmigrantAction(const MigrantActionContext *c);  /* 0x0048A260 */
void WalkerHomelessAction(const MigrantActionContext *c);  /* 0x0048A720 */
