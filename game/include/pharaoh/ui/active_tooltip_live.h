#ifndef PHARAOH_ACTIVE_TOOLTIP_LIVE_H
#define PHARAOH_ACTIVE_TOOLTIP_LIVE_H
#include "pharaoh/ui/tooltip_text_panels.h"
#include "pharaoh/ui/empire_hit_testing.h"
#include "pharaoh/ui/briefing.h"
typedef struct PharaohTooltipResourcePairLive { int32_t text,other; } PharaohTooltipResourcePairLive;
/* 0x005D2A3C: per empire object byte +0x19, the text (group 23) of the luxury
   goods resource 0x13 it sells. 65 whole records end at the next referenced
   table 0x005D2C48. */
extern const PharaohTooltipResourcePairLive pharaoh_empire_luxury_goods_text[65];
typedef struct PharaohActiveTooltipLive {
    const PharaohTooltipGoodsDrawing *drawing;
    PharaohRichTextState *rich;
    const PharaohRichTextOperations *rich_ops;
    const PharaohComposedTooltipContext *composed;
    const PharaohSenateTooltipContext *senate;
    const PharaohLuxuryGoodsTooltipContext *luxury;
    const PharaohWalkerGoodsTooltipContext *walker;
    const PharaohEmpireTradeTooltipView *trade;
    const PharaohGenericButton *sold_rows,*trade_rows; /* 0x005C3EC0, 0x005C4048 */
    const PharaohBriefingTradeGoods *briefing;
    const PharaohEmpireHitObject *hit_objects; /* 0x0077F748 */
    const PharaohTooltipResourcePairLive *resource_text; /* 0x005D2A3C */
    const int32_t *kind; /* 0x00D3A6C0 */
    const int32_t *text_id; /* 0x00D3A6E4 */
    const int32_t *selected_object; /* 0x00784F14 */
    const int32_t *editor_object; /* 0x0077591C */
    const uint32_t *small_font; /* 0x00F56F84 */
    const uint8_t *window; /* 0x00E38DDA */
    const int32_t *origin_x; /* 0x00E38DA8 */
    const int32_t *origin_y; /* 0x00E38DA4 */
    const int32_t *empire_mode; /* 0x00605A44 */
    /* The box follows the button hit coordinates, not the live cursor. */
    const int32_t *hit_mouse_x; /* 0x00E38E2C */
    const int32_t *hit_mouse_y; /* 0x00E38E28 */
} PharaohActiveTooltipLive;
void pharaoh_tooltip_draw_active_live(const PharaohActiveTooltipLive *); /* 004CABD0 */
#endif
