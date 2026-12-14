#pragma once

#include <stdint.h>

enum {
    MausoleumPartCount = 116,
    MausoleumViewTop = 0,
    MausoleumViewRight = 2,
    MausoleumViewBottom = 4,
    MausoleumViewLeft = 6
};

typedef struct MausoleumPartDescriptor {
    int32_t dx;
    int32_t dy;
    int32_t size;
    int32_t kind;
    int32_t gridDelta;
    int32_t viewX[4];
    int32_t viewY[4];
} MausoleumPartDescriptor;

_Static_assert(sizeof(MausoleumPartDescriptor) == 52,
    "native mausoleum descriptor is thirteen 32-bit words");

typedef struct MausoleumProjectionContext {
    const MausoleumPartDescriptor *initialParts; /* 0x005E2AD8 */
    MausoleumPartDescriptor *projectedParts; /* 0x005E2AD8, updated in place */
    uint32_t projectionScaleX; /* 0x0070E45C */
    uint32_t projectionScaleY; /* 0x0070E44C */
} MausoleumProjectionContext;

typedef struct MausoleumWorkTileRecord {
    uint8_t unknown00[2];
    int16_t x;
    int16_t y;
    uint8_t unknown06[0x102];
} MausoleumWorkTileRecord;

_Static_assert(sizeof(MausoleumWorkTileRecord) == 0x108,
    "native mausoleum work-tile record size changed");

/* Native direct consumers either test AL or discard the result. */
uint8_t MausoleumGetWorkTile(
    const MausoleumWorkTileRecord *records, int32_t index,
    int32_t *x, int32_t *y);

/* Original address 0x004DED50. */
void MausoleumPartDescribe(
    const MausoleumProjectionContext *context,
    MausoleumPartDescriptor *destination, int32_t part,
    int32_t view, int32_t orientation);

/* Original address 0x004DEE10. */
void MausoleumProjectionInitialize(
    MausoleumProjectionContext *context);
