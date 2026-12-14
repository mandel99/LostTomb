#pragma once
#include <stdint.h>
#include "core/PercentageScale.h"
typedef struct WarningScrollLive {
    const int32_t *count;
    const int32_t *x; /* 0x00E95100 */
    const int32_t *y; /* 0x00E950FC */
    const int32_t *widthBlocks; /* 0x00E950F8 */
    const int32_t *heightBlocks; /* 0x00E950F4 */
    const int32_t *mouseX,*mouseY;
    const uint8_t *mouseActive;
    int32_t *scroll,*thumb,*dragging;
    uint8_t *redraw;
    void (*divideFault)(void); /* nonreturning native divide fault adapter */
} WarningScrollLive;
uint32_t WarningScrollDragLive(const WarningScrollLive *); /* 0x004E2090 */
