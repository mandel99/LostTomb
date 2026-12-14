#pragma once

#include <stddef.h>
#include <stdint.h>
#include "military/EnemyShipQueries.h"
#include "walker/RecordQueries.h"
#include "walker/WalkerRecord.h"

/* Native formation record (0x00BCB9C8, stride 0x90) as the transport ship
   code reads it. */
typedef struct TransportFormation {
    uint8_t reserved[3];
    uint8_t isAtFort;                 /* 0x03 */
    uint8_t reserved2[4];
    int16_t walkers[16];                /* 0x08 */
    uint8_t numWalkers;                /* 0x28 */
    uint8_t reserved3[0x2e - 0x29];
    int16_t x, y;                       /* 0x2E */
    int16_t orderX, orderY;           /* 0x32 */
    uint8_t reserved4[0x84 - 0x36];
    int32_t shipWalkerId;             /* 0x84 */
    uint8_t reserved5[0x90 - 0x88];
} TransportFormation;
_Static_assert(sizeof(TransportFormation) == 0x90 &&
    offsetof(TransportFormation, numWalkers) == 0x28 &&
    offsetof(TransportFormation, orderX) == 0x32 &&
    offsetof(TransportFormation, shipWalkerId) == 0x84,
    "transport formation view must keep the native offsets");

typedef struct TransportContext {
    WalkerRecord *walkers;                    /* 0x00BCD5F8 */
    TransportFormation *formations;          /* 0x00BCB9C8 */
    const WalkerTypeProperties *properties;  /* 0x007090CC, stride 0x38 */
    const int32_t *gridOrigin;                     /* 0x00BCA2D8 */
    void (*moveTicks)(void *, int32_t walkerId, int32_t speed);        /* 0x004A5DA0 */
    void (*removeRoute)(void *, int32_t walkerId);                     /* 0x004B3250 */
    void (*detachFromTile)(void *, int32_t walkerId);                 /* 0x004B5420 */
    void (*attachToTile)(void *, int32_t walkerId);                   /* 0x004B52F0 */
    void (*waitTick)(void *, int32_t walkerId);                        /* 0x004B1D50 */
    void (*calculateFigures)(void *);                                   /* 0x004B7C80 */
    int32_t (*dockOrderRank)(void *, int32_t dockBuildingId);        /* 0x004069E0 */
    int32_t (*findBestDock)(void *, int32_t walkerId);                /* 0x00406A30 */
    void (*assignDock)(void *, int32_t walkerId);                      /* 0x004A45D0 */
    void (*enqueueForBuilding)(void *, int32_t walkerId,
        int32_t buildingId);                                            /* 0x004A4340 */
    void (*landFarthestOnLine)(void *, int32_t x, int32_t y, int32_t toX,
        int32_t toY, int32_t *outX, int32_t *outY);                   /* 0x0040BDA0 */
    void (*nearestFreeLand)(void *, int32_t *x, int32_t *y);           /* 0x004AD880 */
    void (*legionMoveTo)(void *, int32_t x, int32_t y, int32_t formationId,
        int32_t mode);                                                   /* 0x004B6400 */
    int32_t (*findNearestEnemy)(void *, int32_t walkerId, int32_t kind); /* 0x004BCD60 */
    uint8_t (*targetDirection)(void *, int32_t x, int32_t y, int32_t toX,
        int32_t toY);                                                   /* 0x0051CD80 */
    void *userData;
} TransportContext;

/* 0x004A43F0: the formation of a ship whose soldiers all reached it. */
int32_t TransportLegionReady(const TransportContext *, int32_t walkerId);
int32_t FormationLegionIsOnShip(
    const int16_t formationWalkers[16],
    const WalkerRecord *walkers);
/* 0x004A4470 */
void TransportLegionBoard(const TransportContext *, int32_t formationId);
/* 0x004A44F0 */
void TransportLegionLand(const TransportContext *, int32_t formationId,
    int32_t x, int32_t y);
/* 0x004A46F0 */
void TransportSink(const TransportContext *, int32_t walkerId);
/* 0x004A4C40 */
void TransportSailToDock(const TransportContext *, int32_t walkerId,
    int32_t *moving);
/* 0x004A4D00 */
void TransportSailToLegion(const TransportContext *, int32_t walkerId,
    int32_t *moving);
/* 0x004A4E10 */
void TransportSailToLanding(const TransportContext *, int32_t walkerId,
    int32_t *moving);
/* 0x004A4F60 */
void TransportDocked(const TransportContext *, int32_t walkerId);
/* 0x004AD450 */
void TransportEnemyMove(const TransportContext *, int32_t walkerId,
    int32_t *moving);
