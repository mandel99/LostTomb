#pragma once

#include <stdint.h>
#include "building/BuildingRecord.h"
#include "building/BuildingTypeProperties.h"

typedef struct FerryGhostOperations {
    void *userData;
    void (*tileToPixel)(void *, int32_t x, int32_t y, int32_t *px, int32_t *py);  /* 0x004F0BA0 */
    int32_t (*waterOrientation)(void *, int32_t x, int32_t y, uint32_t rotate, uint8_t allow); /* 0x0047CC70 */
    int32_t (*isLanding)(void *, int32_t tile);                                   /* 0x00486CF0 */
    uint32_t (*shorePattern)(void *, int32_t x, int32_t y, int32_t flags);        /* 0x0047CBD0 */
    uint32_t (*routeValid)(void *, int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t layout,
        int32_t orientation, int32_t wanted, uint32_t *path, int32_t *count);      /* 0x00486A30 */
    void (*drawImage)(void *, int32_t image, int32_t x, int32_t y);               /* 0x0053E590 */
    void (*drawTop)(void *, int32_t image, int32_t x, int32_t y);                 /* 0x0053F250 */
    void (*drawMasked)(void *, int32_t image, int32_t x, int32_t y, uint32_t mask); /* 0x0053F4F0 */
    void (*prepareFirstLanding)(void *, int32_t x, int32_t y, int32_t flags);     /* 0x0047F3E0 */
    void (*markRoute)(void *, int32_t a, int32_t b);                              /* 0x0043DD70 */
} FerryGhostOperations;

typedef struct FerryGhostContext {
    const int16_t *buildingIds;          /* 0x00B4E6FC */
    const BuildingRecord *buildings;             /* 0x007999D8, stride 0x108, DWORD +0xC4 */
    const int32_t *mapGridStart;        /* 0x00BCA2D8 */
    const int32_t *viewOrientation;      /* 0x00BCA2E0 */
    const int32_t (*imageGroups)[2];     /* 0x00F55BB0 */
    const BuildingTypeProperties *landing; /* 0x005D117C, the ferry landing */
    const int32_t *arrowImage;           /* 0x00F56BE4 */
    const int32_t (*arrowOffsets)[2];    /* 0x005CFCF0, 4 pixel offsets */
    uint16_t *drawMask;                  /* 0x0070E120 */
    /* 0x0043D300 placement state */
    const int32_t *tile;                  /* 0x00BCA300 */
    const int32_t *tileX, *tileY;       /* 0x00BCA304/0x00BCA308 */
    const int32_t *secondLanding;        /* 0x00BCA310, non-zero after the first click */
    uint8_t *routeOk;                    /* 0x00BCA314 */
    const int32_t *direction;             /* 0x00BC96E0 */
    const int32_t *range;                 /* 0x00BC96E4 */
    const int32_t *firstBuilding;        /* 0x00BC9800 */
    int32_t *pendingRoute;               /* 0x0070E13C */
    const int32_t *tileHeight;           /* 0x0070E44C */
} FerryGhostContext;

/* Complete typed C translation of Pharaoh.exe 0x0043D030: scans the widening
   wedge (half-width up to 5) of 2*range+1 rows in `direction` (0, 2, 4 or
   other) from the landing tile (x, y). Other free ferry landings get the red
   ghost; a matching shore with a valid ferry route gets the four arrows at the
   tile's pixel. AL 1 when anything was drawn. */
uint8_t FerryGhostScan(const FerryGhostContext *c,
    const FerryGhostOperations *o, int32_t direction, int32_t x, int32_t y,
    int32_t pixelX, int32_t pixelY, int32_t range);

/* Complete typed C translation of Pharaoh.exe 0x0043D300: the ferry
   landing ghost. First landing: on a free landing the ghost plus scan,
   otherwise on open water a successful scan marks the route; second landing:
   the route to the first building (WORD +6/+8, layout BYTE +3, orientation
   BYTE +0xAA) is validated into a 250-entry path. Failure shows the four
   arrows with mask 0xFFFFF863. */
void FerryGhostDraw(const FerryGhostContext *c,
    const FerryGhostOperations *o);
