#pragma once

#include <stdint.h>
#include "building/BuildingRecord.h"

/* Native state of house merging, expansion and splitting
   (Pharaoh.exe 0x0046B840..0x0046CCF0). */
typedef struct HouseMergeContext {
    BuildingRecord *buildings;               /* 0x007999D8, stride 0x108 */
    uint32_t *terrain;                /* 0x00AF598C */
    const int16_t *buildingIds;      /* 0x00B4E6FC */
    const uint8_t *tileVariant;      /* 0x00ACF85C */
    const int32_t *gridStart;        /* 0x00BCA2D8 */
    int32_t *expansionX;             /* 0x0078D770 */
    int32_t *expansionY;             /* 0x0078D76C */
    const int32_t *expansionDelta;   /* 0x005DA2C4: x, y */
    const int32_t *tileOffsets;      /* 0x005DA2F4: 0, 1, 228, 229, ... */
    const int32_t *stockTotals;      /* 0x0078D590, 12 DWORD (low WORD added) */
    const int32_t *imageGroups;      /* 0x00F55BB4, stride 8 */
    const int32_t *levelGroup;       /* 0x005D03EC, by house level */
    const int32_t *levelOffset;      /* 0x005D043C, by house level */
    const uint32_t *currentPlayer;   /* 0x00EAAC28 */
    void *user;
    int32_t (*collectStock)(void *user, int32_t buildingId, int32_t tiles);   /* 0x0046B9E0 */
    void (*clearTiles)(void *user, int32_t buildingId, int32_t x, int32_t y);  /* 0x0047C480 */
    void (*placeSquare)(void *user, int32_t buildingId, int32_t x, int32_t y, int32_t w,
        int32_t h, int32_t image, int32_t flags);                                /* 0x0047BF50 */
    int32_t (*allocate)(void *user, uint32_t player, int32_t type, int32_t x, int32_t y,
        int32_t a, int32_t b);                                                   /* 0x0046A400 */
    void (*refreshGardens)(void *user);                                         /* 0x00476530 */
    void (*routingUpdateCitizenRect)(void *user, int32_t x0, int32_t y0, int32_t x1,
        int32_t y1, int32_t flag);                                               /* 0x00516F90 */
    void (*routingUpdateNoncitizenRect)(void *user, int32_t x0, int32_t y0, int32_t x1,
        int32_t y1);                                                             /* 0x005173A0 */
} HouseMergeContext;

/* 0x0046B840: merge a 1x1 house with three matching neighbours into a 2x2. */
int32_t HouseTryMerge(HouseMergeContext *c, int32_t buildingId);
/* 0x0046B940: split neighbouring houses under the expansion footprint. */
void HouseSplitNeighbours(HouseMergeContext *c, int32_t buildingId,
    int32_t tiles);
/* 0x0046BAB0 / 0x0046BBC0 / 0x0046BCB0: expand to type 0x14/0x18/0x1C. */
void HouseExpandTo2x2(HouseMergeContext *c, int32_t buildingId, int16_t people);
void HouseExpandTo3x3(HouseMergeContext *c, int32_t buildingId, int16_t people);
void HouseExpandTo4x4(HouseMergeContext *c, int32_t buildingId, int16_t people);
/* 0x0046BDA0: grow to a merged 2x2 keeping the type. */
void HouseMergeTo2x2(HouseMergeContext *c, int32_t buildingId, int16_t people);
/* 0x0046BE90: split a merged 2x2 into four 1x1 houses of its type. */
void HouseSplitMerged(HouseMergeContext *c, int32_t buildingId);
/* 0x0046C1C0: devolve a 2x2 into four type 0x13 houses. */
void HouseSplit2x2(HouseMergeContext *c, int32_t buildingId);
/* 0x0046C500: devolve a 3x3 into nine type 0x13 houses. */
void HouseSplit3x3(HouseMergeContext *c, int32_t buildingId);
/* 0x0046CB30 / 0x0046CCF0: shrink 3x3 to a 2x2 type 0x17 (4x4 to 3x3 type
   0x1B) and mark the freed L-shaped strip as garden terrain 0x20. */
void HouseShrink3x3(HouseMergeContext *c, int32_t buildingId);
void HouseShrink4x4(HouseMergeContext *c, int32_t buildingId);
