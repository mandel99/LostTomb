#pragma once

#include <stdint.h>
#include "scenario/PlayerRecord.h"

typedef struct PairedGhostOperations {
    void *userData;
    void (*tileToPixel)(void *, int32_t x, int32_t y, int32_t *px, int32_t *py);  /* 0x004F0BA0 */
    void (*drawImage)(void *, int32_t image, int32_t x, int32_t y);               /* 0x0053E590 */
    void (*drawTop)(void *, int32_t image, int32_t x, int32_t y);                 /* 0x0053F250 */
    void (*drawMasked)(void *, int32_t image, int32_t x, int32_t y, uint32_t mask); /* 0x0053F4F0 */
} PairedGhostOperations;

typedef struct PairedGhostContext {
    const int32_t *tile, *tileX, *tileY;      /* 0x00BCA300/0x00BCA304/0x00BCA308 */
    const int32_t *orientation;                 /* 0x00BCA2E0 */
    const int32_t *existingCount;              /* 0x00BCB9B4, limit 6 */
    const CityRecord *players;                     /* 0x00EA1870 */
    const uint32_t *currentPlayer;             /* 0x00EAAC28 */
    const uint32_t *terrain;                    /* 0x00AF598C */
    const uint8_t *const *floodTiles;          /* 0x00D05720, BYTE +0x18 */
    const int16_t *walkerIds;                  /* 0x00B350DC */
    const int32_t *partSizes;                  /* 0x005CFCD4 */
    const int32_t *firstSize, *secondSize;    /* 0x005D0B50/0x005D0B14 */
    const int32_t (*tileOffsets)[36];          /* 0x005CFE10, by orientation/2 */
    const int32_t (*pixelOffsets)[2];          /* 0x005CFCF0 */
    const int32_t *secondTileOffset;          /* 0x005CDF78, by orientation/2 */
    const int32_t (*secondStepB)[2];          /* 0x005D27E4, times tile 2 width/height */
    const int32_t (*secondStepA)[2];          /* 0x005D2804, times tile 3 width/height */
    const int32_t *secondXExtra;              /* 0x005D2824 */
    const int32_t *tileWidth2, *tileHeight2;  /* 0x0070E458/0x0070E448 */
    const int32_t *tileWidth3, *tileHeight3;  /* 0x0070E45C/0x0070E44C */
    const int32_t *baseImage;                  /* 0x00F5662C, group 0x14F */
    const int32_t *arrowImage;                 /* 0x00F56BE4 */
    const int32_t *tool;                        /* 0x006059E8 */
    uint16_t *drawMask;                        /* 0x0070E120 */
} PairedGhostContext;

/* Complete typed C translation of Pharaoh.exe 0x0043D720: ghost of the
   two-part building at the cursor. Blocked tiles (terrain & 0xEEFFD77F, a
   flood tile with BYTE +0x18 == 0, or a walker; walkers are ignored when the
   first part draws its markers) show the per-tile markers, red (0xFFFFF863)
   also with 6 existing or treasury <= -5000. Otherwise the parts are drawn
   with mask 0x1FE3 back to front by orientation, with the tool variant
   (0x28 +3, 0x2D +4, 0x2C +2). */
void PairedBuildingGhostDraw(const PairedGhostContext *c,
    const PairedGhostOperations *o);
