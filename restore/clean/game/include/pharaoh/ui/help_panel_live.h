#ifndef PHARAOH_HELP_PANEL_LIVE_H
#define PHARAOH_HELP_PANEL_LIVE_H
#include "pharaoh/ui/unit_panel_live.h"
typedef struct PharaohHelpPanelLive {
    const int32_t *button_parameter; /* 0x00D3B198 */
    const int32_t *panel_x,*panel_y; /* 0x00F53F0C, 0x00F53F08 */
    const int32_t *origin_x,*origin_y; /* 0x00E38DA8, 0x00E38DA4 */
    const int32_t *font_id; /* 0x00F56F8C */
    const PharaohBitmapFont *font;
    const PharaohUnitPanelLiveContext *unit_panel;
    const PharaohPanelFrameNativeContext *frame;
    const PharaohInfoLayoutDrawContext *layout;
    const PharaohBitmapTextCatalogWrappedNativeContext *wrapped;
    const PharaohUiTextLayoutContext *text;
} PharaohHelpPanelLive;
void pharaoh_help_panel_draw_live(const PharaohHelpPanelLive *); /* 0x00538850 */
#endif
