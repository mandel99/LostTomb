#pragma once

#include <stdint.h>

#include "building/TypeQueries.h"
#include "rendering/ImageDraw.h"

typedef struct HouseStatusOverlayContext {
    const BuildingTypeRecord *buildings;
    ImageDrawContext *images;           /* 0x0053E590, receiver 0x00F55BB0 */
    const uint32_t *tileImages;               /* 0x00B7482C */
    const int32_t *currentCell;               /* 0x0070E488 */
    int32_t *activeImage;                     /* 0x00D3B5C0 */
    const int32_t *tileWidth;                 /* 0x0070E45C */
    const int32_t *sicknessImage, *frogImage; /* 0x00F56724/0x00F572E4 */
} HouseStatusOverlayContext;

/* Complete typed C translation of Pharaoh.exe 0x004360A0: houses (BYTE +5)
   with status BYTE +0x87 1 (sick) or 2 (frogs) get their marker. */
void HouseStatusOverlayDraw(const HouseStatusOverlayContext *c,
    int32_t buildingId, int32_t x, int32_t y);
