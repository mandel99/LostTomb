#pragma once
#include "rendering/ImageDraw.h"
typedef struct ScrollMarkerLive {
    const int32_t *mode; /* 0x006059EC */
    const int32_t *position; /* 0x006059F4 */
    const int32_t *total; /* 0x006059F8 */
    const int32_t *originX,*originY; /* 0x00E38DA8, 0x00E38DA4 */
    const int32_t *imageBase; /* 0x00F56494 */
    ImageDrawContext *drawing; /* receiver 0x00F55BB0 */
} ScrollMarkerLive;
void UiDrawScrollMarkerLive(const ScrollMarkerLive *c); /* 0x00532830 */
