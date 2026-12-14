#pragma once
#include "building/TypeQueries.h"
#include "core/RingQueue.h"

typedef struct FerryMapContext {
    const uint32_t *origin;                /* 0x00BCA2D8 */
    const uint32_t *orientation;           /* 0x00BCA2E0 */
    uint32_t *terrain;                     /* 0x00AF598C */
    const uint8_t *waterCost;             /* 0x00ED4140 */
    const uint8_t *tileRandom;            /* 0x00ACF85C */
    uint8_t *landRouting;                 /* 0x00EE0C50 */
    const uint32_t (*shorePatterns)[4];   /* 0x005DBDA8 */
    const int32_t *cornerOffsets;         /* 0x005CCCC8 */
    const int32_t *ringOffsets;           /* 0x005CC9E0, 24 per size */
    const int32_t (*ringXy)[2];           /* 0x005CCE98, 24 per size */
    const int32_t *directionOffsets;      /* 0x005F80FC */
    uint32_t *currentTile;                /* 0x00BC9768 */
    uint32_t *adjacentFlags;              /* 0x00BC97C0 */
    int32_t *resultX;                     /* 0x00D3B4E4 */
    int32_t *resultY;                     /* 0x00D3B4E0 */
    uint32_t *distances;                   /* 0x00EED760, 51984 DWORDs */
    uint32_t *queue;                       /* 0x00F203A0, 51984 DWORDs */
    uint32_t *activeTile;                 /* 0x00EAE004 */
    uint32_t *queueHead;                  /* 0x00EAE00C */
    uint32_t *queueTail;                  /* 0x00EAE008 */
    const uint32_t *randomSecond7;       /* 0x00D3B374 */
    uint8_t *temporaryPath;               /* 0x00F533C8, 500 bytes */
    uint8_t *routeSlots;                  /* 0x00C8AD38, 1000 x 500 bytes */
} FerryMapContext;

typedef struct FerryContext {
    BuildingTypeRecord *buildings;  /* 0x007999D8 */
    WalkerQueryRecord *walkers;     /* 0x00BCD5F8 */
    int16_t *slotWalkers;                 /* 0x00D04E58 */
    FerryQueueRecord *queues;       /* 0x00EAAF68 */
    FerryMapContext *map;
} FerryContext;

/* Complete0047CBD0/004806C0/0051DE70/0051E720. Native fixed arrays,
   lookup tables, border cells and shared scratch must all be genuine. */
uint32_t MapShorePattern(const FerryMapContext *,int32_t x,int32_t y);
uint32_t MapWaterTileNextTo(FerryMapContext *,int32_t x,int32_t y,uint32_t size);
uint32_t MapFerryWaterDistances(FerryMapContext *,int32_t x,int32_t y,int32_t endX,int32_t endY);
int32_t MapWaterPath4dir(FerryMapContext *,int32_t route,int32_t targetX,int32_t targetY,int32_t x,int32_t y,int32_t variation,uint32_t *output);
/* Complete0043F060/004A3630/004A36B0. */
void FerryUpdateTiles(FerryContext *,int32_t building,uint8_t enabled,int32_t marker);
void FerryQueueRelease(FerryContext *,int32_t building);
void FerryQueuesRelease(FerryContext *,int32_t building);
typedef struct SceneRouting SceneRouting;
/* Bind actual C implementations to existing scene-routing callbacks. */
void FerryBindSceneRouting(SceneRouting *,FerryContext *);
