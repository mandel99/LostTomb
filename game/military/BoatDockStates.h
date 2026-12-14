#pragma once

#include <stddef.h>

#include "walker/RecordQueries.h"

/* Native building record (0x007999D8, stride 0x108) as a docking boat reads it. */
typedef struct BoatDockBuilding {
    uint8_t reserved000[3];
    uint8_t size;                           /* 0x03 */
    uint8_t reserved004[2];
    int16_t x, y;                           /* 0x06 */
    uint8_t reserved00a[0xb4 - 0x0a];
    int16_t dockedBoatId;                 /* 0xB4 */
    uint8_t reserved0b6[0x108 - 0xb6];
} BoatDockBuilding;
_Static_assert(sizeof(BoatDockBuilding) == 0x108 &&
    offsetof(BoatDockBuilding, dockedBoatId) == 0xb4,
    "dock building view must keep the native offsets");

typedef struct BoatDockContext {
    WalkerQueryRecord *walkers;                  /* 0x00BCD5F8 */
    const WalkerTypeProperties *properties;      /* 0x007090CC */
    BoatDockBuilding *buildings;                 /* 0x007999D8 */
    const int32_t *mapResultX;                        /* 0x00D3B4E4 */
    const int32_t *mapResultY;                        /* 0x00D3B4E0 */
    void *userData;
    void (*moveTicks)(void *userData, int32_t walkerId, int32_t speed);  /* 0x004A5DA0 */
    void (*removeRoute)(void *userData, int32_t walkerId);               /* 0x004B3250 */
    uint8_t (*isDocked)(void *userData, int32_t walkerId);               /* 0x004A4300 */
    void (*waterTileNextTo)(void *userData, int32_t x, int32_t y,
        int32_t size);                                                      /* 0x004806C0 */
    int32_t (*findClosest)(void *userData, int32_t walkerId,
        int32_t range, int32_t filter);                                     /* 0x004A5560 */
    uint32_t (*generalDirection)(void *userData,
        int32_t fromX, int32_t fromY, int32_t toX, int32_t toY);        /* 0x0051CBA0 */
    void (*pickEscapePoint)(void *userData, int32_t *x, int32_t *y,
        int32_t dx1, int32_t dy1, int32_t dx2, int32_t dy2,
        int32_t dx3, int32_t dy3, int32_t walkerId);                       /* 0x004A4850 */
} BoatDockContext;

void BoatMoveToDock(BoatDockContext *context,
    int32_t walkerId, int32_t *moving);
void BoatEvade(BoatDockContext *context,
    int32_t walkerId, int32_t *moving);
