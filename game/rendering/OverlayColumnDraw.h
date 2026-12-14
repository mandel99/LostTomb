#pragma once

#include <stdint.h>

#include "building/TypeQueries.h"
#include "rendering/ImageDraw.h"

typedef struct OverlayColumnDrawContext {
    ImageDrawContext *images;      /* 0x0053E590, receiver 0x00F55BB0 */
    const int32_t *columnImageBase;     /* 0x00F56754 */
    const int32_t *imageCount;           /* 0x0126517C */
    const uint8_t *imageRecords;         /* 0x010D6A00, 0x40 bytes, WORD height +0x0E */
    int32_t *activeImage;                /* 0x00D3B5C0 */
    const BuildingTypeRecord *buildings;
} OverlayColumnDrawContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void OverlayColumnDraw(const OverlayColumnDrawContext *c, int32_t height,
    int32_t x, int32_t y, int32_t style);                                /* 0x004361A0 */
void OverlayColumnDrawOutlined(const OverlayColumnDrawContext *c,
    int32_t height, int32_t x, int32_t y, int32_t style);                /* 0x00436180 */
void OverlayCoverageColumnDraw(const OverlayColumnDrawContext *c,
    int32_t buildingId, int32_t x, int32_t y);                          /* 0x00436140 */
