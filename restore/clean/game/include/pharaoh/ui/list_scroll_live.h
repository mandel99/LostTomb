#ifndef PHARAOH_UI_LIST_SCROLL_LIVE_H
#define PHARAOH_UI_LIST_SCROLL_LIVE_H
#include <stdint.h>
#include "pharaoh/runtime/game_file_upgrade.h"
#include "pharaoh/rendering/image_draw.h"
typedef struct PharaohListScrollInput {
    const int32_t *count, *origin_x, *origin_y;
    const int32_t *mouse_x; /* 0x00E38E34 */
    const int32_t *mouse_y; /* 0x00E38E30 */
    const uint8_t *mouse_active; /* 0x00E38E00 */
    uint8_t *redraw; /* 0x00E38DCA */
} PharaohListScrollInput;
typedef struct PharaohPlayerListScroll {
    PharaohListScrollInput input; /* count F53E6C, x F53F0C, y F53F08 */
    const int32_t *current_player; /* 0x00EAAC28 */
    PharaohUpgradePlayerRecord *players; /* 0x00EA1870 */
    const int32_t *image_base; /* 0x00F56494 */
    PharaohImageDrawContext *drawing; /* 0x00F55BB0 */
} PharaohPlayerListScroll;
/* 0x0055BB90 */
uint32_t pharaoh_ui_player_list_scroll_click(const PharaohPlayerListScroll *c);
/* 0x0055A060 */
void pharaoh_ui_player_list_scroll_draw(const PharaohPlayerListScroll *c);
/* 0x005168E0; count EADFB0, x E38DA8, y E38DA4, scroll EADFC8 */
uint32_t pharaoh_ui_profile_list_scroll_click(const PharaohListScrollInput *c,int32_t *scroll);
#endif
