#pragma once
#include <stddef.h>
#include <stdint.h>
#include "walker/WalkerTypeIds.h"
#include "walker/WalkerRecord.h"

enum {
    ShipGridStride = 228,
    ShipRerouteTicks = 100,
    RamSoundFirst = 11,  /* sound effects 11..15 by ram divisor 1..5 */
    RamDivisorMaximum = 5
};


typedef struct EnemyShipContext {
    WalkerRecord *walkers;          /* 0x00BCD5F8 */
    const int16_t *walkerGrid;           /* 0x00B350DC, first walker per tile */
    const int32_t *gridOrigin;           /* 0x00BCA2D8 */
    const int32_t *currentWalkerId;     /* 0x00D056F8 */
    const int32_t *landingX;             /* 0x00784DC4, three landing points */
    const int32_t *landingY;             /* 0x00784DD0 */
    int32_t (*warshipFindTargetAt)(void *, int32_t gridOffset,
        int32_t walkerId);                                          /* 0x004A5A20 */
    int32_t (*waterFarthestOnLine)(void *, int32_t x, int32_t y,
        int32_t toX, int32_t toY, int32_t *outX, int32_t *outY); /* 0x0040C180 */
    void (*waterFindFreeTile)(void *, int32_t *x, int32_t *y);    /* 0x004467A0 */
    void (*playSound)(void *, int32_t sound);                       /* 0x0053B090 */
    void (*removeRoute)(void *, int32_t walkerId);                 /* 0x004B3250 */
    void *userData;
} EnemyShipContext;

/* 0x004A4850: the farthest water point of three probe lines from the ship. */
void EnemyShipPickEscapePoint(const EnemyShipContext *c,
    int32_t *x, int32_t *y, int32_t dx0, int32_t dy0, int32_t dx1, int32_t dy1,
    int32_t dx2, int32_t dy2, int32_t walkerId);
/* 0x004A5880 */
void EnemyShipPlayRamSound(const EnemyShipContext *c, int32_t divisor);
/* 0x004A59C0 */
int32_t EnemyShipFindShipAt(const EnemyShipContext *c,
    int32_t gridOffset, int32_t excluded);
/* 0x004A5C10 */
int32_t EnemyShipFindRamTarget(const EnemyShipContext *c, int32_t walkerId);
/* 0x004A5560 */
int32_t ShipFindClosest(const EnemyShipContext *c,
    int32_t walkerId, int32_t size, int32_t any);
/* 0x004AECE0: the current ship drops its route every 100 ticks. */
void EnemyShipRerouteTick(const EnemyShipContext *c);
/* 0x004AEAB0 */
uint8_t EnemyShipLandingWaterTile(const EnemyShipContext *c,
    int32_t *x, int32_t *y);
