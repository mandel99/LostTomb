#ifndef PHARAOH_WARNING_SCROLL_LIVE_H
#define PHARAOH_WARNING_SCROLL_LIVE_H
#include <stdint.h>
#include "pharaoh/core/percentage_scale.h"
typedef struct PharaohWarningScrollLive {
    const int32_t *count,*x,*y,*width_blocks,*height_blocks;
    const int32_t *mouse_x,*mouse_y;
    const uint8_t *mouse_active;
    int32_t *scroll,*thumb,*dragging;
    uint8_t *redraw;
    void (*divide_fault)(void); /* nonreturning native divide fault adapter */
} PharaohWarningScrollLive;
uint32_t pharaoh_warning_scroll_drag_live(const PharaohWarningScrollLive *); /* 0x004E2090 */
#endif
