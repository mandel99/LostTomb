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
    const PharaohEmpireHitObject *hit_objects;
    const PharaohTooltipResourcePairLive *resource_text; /* 5D2A3C */
    const int32_t *kind,*text_id,*selected_object,*editor_object; /* D3A6C0,D3A6E4,784F14,77591C */
    const uint32_t *small_font; /* F56F84 */
    const uint8_t *window; /* E38DDA */
    const int32_t *origin_x,*origin_y,*empire_mode; /* E38DA8,E38DA4,605A44 */
} PharaohActiveTooltipLive;
void pharaoh_tooltip_draw_active_live(const PharaohActiveTooltipLive *); /* 004CABD0 */
#endif
