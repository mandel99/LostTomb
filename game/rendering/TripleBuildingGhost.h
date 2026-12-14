#pragma once

#include <stdint.h>
#include "scenario/PlayerRecord.h"

typedef struct TripleGhostOperations {
    void *userData;
    void (*tileToPixel)(void *, int32_t x, int32_t y, int32_t *px, int32_t *py);  /* 0x004F0BA0 */
    uint8_t (*outsideMap)(void *, int32_t x, int32_t y, int32_t size);           /* 0x0046F9A0 AL */
    void (*drawImage)(void *, int32_t image, int32_t x, int32_t y);               /* 0x0053E590 */
    void (*drawTop)(void *, int32_t image, int32_t x, int32_t y);                 /* 0x0053F250 */
    void (*drawMasked)(void *, int32_t image, int32_t x, int32_t y, uint32_t mask); /* 0x0053F4F0 */
} TripleGhostOperations;

typedef struct TripleGhostContext {
    const int32_t *tile, *tileX, *tileY;      /* 0x00BCA300/0x00BCA304/0x00BCA308 */
    const int32_t *orientation;                 /* 0x00BCA2E0 */
    const CityRecord *players;                     /* 0x00EA1870 */
    const uint32_t *currentPlayer;             /* 0x00EAAC28 */
    const uint32_t *terrain;                    /* 0x00AF598C */
    const int32_t *partSize;                   /* 0x005CFCEC */
    const int32_t (*tileOffsets)[36];          /* 0x005CFE10, by orientation/2 */
    const int32_t (*pixelOffsets)[2];          /* 0x005CFCF0 */
    const int32_t *secondOffset;               /* 0x005CDFA8, by orientation/2 */
    const int32_t *thirdOffset;                /* 0x005CDFB8 */
    const int32_t (*stepA)[2];                 /* 0x005D28B4, times tile 2 size */
    const int32_t (*stepB)[2];                 /* 0x005D28D4 */
    const int32_t *extraA;                     /* 0x005D28F4 */
    const int32_t *extraB;                     /* 0x005D2904 */
    const int32_t (*tilesA)[2];                /* 0x007756AC, times tile 3 size */
    const int32_t (*tilesB)[2];                /* 0x007756CC */
    const int32_t *tileWidth2, *tileHeight2;  /* 0x0070E458/0x0070E448 */
    const int32_t *tileWidth3, *tileHeight3;  /* 0x0070E45C/0x0070E44C */
    const int32_t *imageA, *imageB, *imageC; /* 0x00F56D54/0x00F56D5C/0x00F56D64 */
    const int32_t *arrowImage;                 /* 0x00F56BE4 */
    uint16_t *drawMask;                        /* 0x0070E120 */
} TripleGhostContext;

/* Complete typed C translation of Pharaoh.exe 0x00441490: ghost of the
   three-part building at the cursor. Any part tile outside the map or with
   terrain & 0xEEFED77F (or an active player WORD +0x433A or treasury below
   -4999) draws the per-tile markers (red 0xFFFFF863); otherwise the three
   parts are drawn with mask 0x1FE3 in the orientation's order. */
void TripleBuildingGhostDraw(const TripleGhostContext *c,
    const TripleGhostOperations *o);
