#pragma once

#include "rendering/UpperSpriteDraw.h"

#include <stdint.h>

typedef struct OpenTombOverlayContext {
    const uint32_t *terrain;            /* 0x00AF598C */
    const int32_t *imageIds;           /* 0x00B7482C */
    const uint8_t *footprintSizes;     /* 0x00B285CC */
    const int32_t *currentTile;        /* 0x0070E488 */
    const int32_t *waterTileImage;    /* 0x00F56D14 */
    int32_t *activeImage;              /* 0x00D3B5C0 */
    const int32_t *tileWidth;          /* 0x0070E45C */
    const int32_t *tileHeight;         /* 0x0070E44C */
    const int32_t *size2X;             /* 0x0070E458 */
    const int32_t *size2Y;             /* 0x0070E448 */
    const int32_t *size3X;             /* 0x0070E454 */
    const int32_t *size3Y;             /* 0x0070E444 */
    const int32_t *size4X;             /* 0x0070E450 */
    const int32_t *size4Y;             /* 0x0070E440 */
    const UpperSpriteDrawContext *upperSprite; /* ImageCollection 0x00F55BB0 */
} OpenTombOverlayContext;

/* 0x00432820; reached only from the overlay top 0x00439F10, which 0x00430D30
   runs only for an overlay other than 51 without the alternate overlay. */
void MapDrawOpenTombOverlayTop(
    const OpenTombOverlayContext *context, int32_t x, int32_t y);
