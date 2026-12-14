#pragma once

#include <stdint.h>
#include "scenario/PlayerRecord.h"
#include "building/BuildingRecord.h"

/* Native state of 0x0046D480, which turns map native-hut images into
   buildings (huts 0x58, meeting places 0x59, crops 0x5D) and links each hut
   to the nearest meeting place. */
typedef struct NativeSettlementContext {
    BuildingRecord *buildings;               /* 0x007999D8, stride 0x108 */
    const int32_t *highestBuilding;  /* 0x0078D790 */
    const uint32_t *terrain;          /* 0x00AF598C */
    int16_t *buildingIds;            /* 0x00B4E6FC */
    int32_t *images;                  /* 0x00B7482C */
    const uint8_t *tileVariant;      /* 0x00ACF85C */
    const int32_t *mapWidth;         /* 0x00BCA2D0 */
    const int32_t *mapHeight;        /* 0x00BCA2D4 */
    const int32_t *gridStart;        /* 0x00BCA2D8 */
    const int32_t *gridRowSkip;     /* 0x00BCA2DC */
    const int32_t *mapEditorMode;   /* 0x00605A3C */
    const int32_t *hutImage;         /* 0x00784CA4 */
    const int32_t *meetingImage;     /* 0x00784CA8 */
    const int32_t *cropsImage;       /* 0x00784CAC */
    const int32_t *nativeGroup;      /* 0x00F569D4 */
    const int32_t *cropsGroup;       /* 0x00F565DC */
    CityRecord *players;                 /* 0x00EA1870 */
    const uint32_t *currentPlayer;   /* 0x00EAAC28 */
    int32_t *meetingCount;           /* 0x0078D7F0 */
    int32_t *meetingScanCount;      /* 0x0078D7F4 */
    int16_t *meetingIds;             /* 0x0078D9A8, 500 WORDs */
    int32_t *distanceX, *distanceY; /* 0x00D3B4FC / 0x00D3B4F8 */
    void *user;
    void (*clearTiles)(void *user, int32_t buildingId, int32_t x, int32_t y);  /* 0x0047C480 */
    int32_t (*allocate)(void *user, uint32_t player, int32_t type, int32_t x, int32_t y,
        int32_t a, int32_t b);                                                   /* 0x0046A400 */
    void (*landMark)(void *user, int32_t x, int32_t y, int32_t size, int32_t radius);   /* 0x00482A90 */
    void (*landUnmark)(void *user, int32_t x, int32_t y, int32_t size, int32_t radius); /* 0x00482B50 */
} NativeSettlementContext;

void NativeSettlementsBuild(NativeSettlementContext *c);
