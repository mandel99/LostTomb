#ifndef PHARAOH_SCROLL_MARKER_LIVE_H
#define PHARAOH_SCROLL_MARKER_LIVE_H
#include "pharaoh/rendering/image_draw.h"
typedef struct PharaohScrollMarkerLive {
    const int32_t *mode; /* 0x006059EC */
    const int32_t *position; /* 0x006059F4 */
    const int32_t *total; /* 0x006059F8 */
    const int32_t *origin_x,*origin_y; /* 0x00E38DA8, 0x00E38DA4 */
    const int32_t *image_base; /* 0x00F56494 */
    PharaohImageDrawContext *drawing; /* receiver 0x00F55BB0 */
} PharaohScrollMarkerLive;
void pharaoh_ui_draw_scroll_marker_live(const PharaohScrollMarkerLive *c); /* 0x00532830 */
#endif
