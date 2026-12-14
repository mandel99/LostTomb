#pragma once

#include "building/TypeQueries.h"

typedef struct NativeMapLeafContext {
    volatile BuildingTypeRecord *buildings;  /* 0x007999D8 */
    const volatile int16_t *buildingGrid;          /* 0x00B4E6FC */
    const volatile int32_t *width;                  /* 0x00BCA2D0 */
    const volatile int32_t *height;                 /* 0x00BCA2D4 */
    const volatile uint32_t *origin;                /* 0x00BCA2D8 */
    const volatile int32_t *rowTiles;              /* 0x00BC9804 */
    const volatile int32_t *rowLeft;               /* 0x00BC9F24 */
    const volatile int32_t *rowRight;              /* 0x00BC9B94 */
    const volatile int32_t *cornerRotation;        /* 0x00E94E04 */
    const volatile uint32_t *bridgeTurn;           /* 0x00BC96C8 */
    const volatile uint32_t *terrain;               /* 0x00AF598C */
    volatile uint8_t *bridgeSprites;               /* 0x00ADC36C */
    volatile uint8_t *markers;                      /* 0x00B67D1C */
    const volatile uint8_t *bitfields;              /* 0x00B285CC */
    volatile uint32_t *resultX;                    /* 0x00D3B4E4 */
    volatile uint32_t *resultY;                    /* 0x00D3B4E0 */
    volatile uint32_t *cursor;                      /* 0x00BC9768 */
} NativeMapLeafContext;

typedef struct NativeDockPlayer {
    int16_t dockIds[10]; /* EA5CD0 + player*49D8 */
    uint8_t reserved014[0x49d8-20];
} NativeDockPlayer;

typedef struct WaterTargetContext {
    const volatile WalkerQueryRecord *walkers;   /* 0x00BCD5F8 */
    volatile BuildingTypeRecord *buildings;      /* 0x007999D8 */
    const volatile int16_t *walkerHeads;               /* 0x00B350DC */
    const volatile uint32_t *terrain;                   /* 0x00AF598C */
    const volatile int32_t *width;                      /* 0x00BCA2D0 */
    const volatile int32_t *height;                     /* 0x00BCA2D4 */
    const volatile uint32_t *origin;                    /* 0x00BCA2D8 */
    const volatile uint32_t *currentPlayer;            /* 0x00EAAC28 */
    const volatile int32_t *dockCount;                 /* 0x00705C1C */
    const volatile NativeDockPlayer *players;    /* 0x00EA5CD0 */
    const volatile int16_t *pointX;                    /* 0x00784B74 */
    const volatile int16_t *pointY;                    /* 0x00784B84 */
    const int32_t (*perimeterOffsets)[24];             /* 0x005CC9E0 */
    const int32_t (*coordinateOffsets)[24][2];         /* 0x005CCE98 */
    volatile uint32_t *resultX;                        /* 0x00D3B4E4 */
    volatile uint32_t *resultY;                        /* 0x00D3B4E0 */
    volatile uint32_t *differenceX;                    /* 0x00D3B4FC */
    volatile uint32_t *differenceY;                    /* 0x00D3B4F8 */
} WaterTargetContext;

void MapUpdateOrientationCorners(const NativeMapLeafContext *c);
void MapRotateBridgeSprites(const NativeMapLeafContext *c);
void MapMarkWellAccess(const NativeMapLeafContext *c,int32_t buildingId,int32_t radius);
void MapNativeLandMark(const NativeMapLeafContext *c,int32_t x,int32_t y,int32_t size,int32_t radius);
void MapNativeLandUnmark(const NativeMapLeafContext *c,int32_t x,int32_t y,int32_t size,int32_t radius);

int32_t MapFindPermittedNeighbor(const WaterTargetContext *c,int32_t x,int32_t y,int32_t row);
int32_t DockClaimPosition(const WaterTargetContext *c,int32_t id);
int32_t DockFindWaitingPosition(const WaterTargetContext *c,int32_t id);
int32_t WaterFindAvailableBuilding(const WaterTargetContext *c,int32_t id);
int32_t WaterFindNearestWaypoint(const WaterTargetContext *c,int32_t id);
int32_t WaterSpaceBlocked(const WaterTargetContext *c,int32_t id);
int32_t WaterFindUnoccupiedCross(const WaterTargetContext *c,int32_t id);
uint32_t MapNoFightingEnemy(const WaterTargetContext *c,int32_t tile);
uint32_t MapNoFightingFriendly(const WaterTargetContext *c,int32_t tile);
int32_t MapDistanceWithPenalty(const WaterTargetContext *c,
    int32_t x1,int32_t y1,int32_t x2,int32_t y2,int32_t region1,int32_t region2);
