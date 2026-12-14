#pragma once

#include <stdint.h>

typedef struct WaterRoutingContext {
    const uint8_t *routingTiles; /* 0x00ED4140, 51984 bytes */
    uint32_t *distance;           /* 0x00EED760, 51984 DWORDs shared with access queries */
    uint8_t *deferredVisits;     /* 0x00EAE010, 51984 bytes, DWORD-aligned */
    uint32_t *queue;              /* 0x00F203A0, 51984 DWORDs */
    uint32_t *start;              /* 0x00EAE004 */
    uint32_t *queueHead;         /* 0x00EAE00C */
    uint32_t *queueTail;         /* 0x00EAE008 */
    const int32_t *origin;        /* 0x00BCA2D8 */
} WaterRoutingContext;

/* Complete native0051CE90. Fixed228 pitch, native sentinel-bordered backing
 * grids and queue; no additional clipping or queue-full policy. Full EAX0/1. */
uint32_t WaterRoutingBuildDistance(
    const WaterRoutingContext *, int32_t x, int32_t y);
