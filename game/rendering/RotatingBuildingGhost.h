#pragma once

#include <stdint.h>
#include "building/BuildingTypeProperties.h"
#include "scenario/PlayerRecord.h"

typedef struct RotatingGhostOperations {
    void *userData;
    void (*tileToPixel)(void *, int32_t x, int32_t y, int32_t *px, int32_t *py);  /* 0x004F0BA0 */
    int16_t (*keyState)(void *, int32_t key);                                     /* GetAsyncKeyState (0x0056F1E4) */
    void (*drawImage)(void *, int32_t image, int32_t x, int32_t y);               /* 0x0053E590 */
    void (*drawTop)(void *, int32_t image, int32_t x, int32_t y);                 /* 0x0053F250 */
    void (*drawMasked)(void *, int32_t image, int32_t x, int32_t y, uint32_t mask); /* 0x0053F4F0 */
} RotatingGhostOperations;

typedef struct RotatingGhostContext {
    const int32_t *tile, *tileX, *tileY;      /* 0x00BCA300/0x00BCA304/0x00BCA308 */
    const int32_t *orientation;                 /* 0x00BCA2E0 */
    const int32_t *tool;                        /* 0x006059E8 */
    const BuildingTypeProperties *buildingProperties; /* 0x005D06DC */
    int32_t *rotation;                          /* 0x00BC9714, 0..15 */
    const int32_t (*imageGroups)[2];           /* 0x00F55BB0 */
    const int32_t *rotatedSize1, *rotatedSize2, *rotatedOther; /* 0x00F5730C/0x00F57304/0x00F572FC */
    const uint32_t *editorActive;              /* 0x00605A3C */
    const int32_t *mapWidth, *mapHeight;      /* 0x00BCA2D0/0x00BCA2D4 */
    const uint32_t *terrain;                    /* 0x00AF598C */
    const uint8_t *const *floodTiles;          /* 0x00D05720, BYTE +0x18 */
    const int16_t *walkerIds;                  /* 0x00B350DC */
    const int32_t *partSizes;                  /* 0x005CFCD4 */
    const int32_t (*tileOffsets)[36];          /* 0x005CFE10, by orientation/2 */
    const int32_t (*pixelOffsets)[2];          /* 0x005CFCF0 */
    const CityRecord *players;                     /* 0x00EA1870 */
    const uint32_t *currentPlayer;             /* 0x00EAAC28 */
    const int32_t *arrowImage;                 /* 0x00F56BE4 */
    uint16_t *drawMask;                        /* 0x0070E120 */
} RotatingGhostContext;

/* Complete typed C translation of Pharaoh.exe 0x00441F80: ghost of a
   rotatable building. Pressing R advances the rotation (0..15) choosing one
   of four images and a frame; outside the editor the 3-tile map border,
   floodable tiles, other terrain, walkers or a treasury below -4999 show the
   tile markers instead (red 0xFFFFF863). */
void RotatingBuildingGhostDraw(const RotatingGhostContext *c,
    const RotatingGhostOperations *o);
