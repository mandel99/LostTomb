#pragma once
#include "ui/TooltipTextPanels.h"
#include "ui/EmpireHitTesting.h"
#include "ui/Briefing.h"
#include "commerce/EmpireQueries.h"
typedef struct TooltipResourcePairLive { int32_t text,other; } TooltipResourcePairLive;
/* 0x005D2A3C: per empire object byte +0x19, the text (group 23) of the luxury
   goods resource 0x13 it sells. 65 whole records end at the next referenced
   table 0x005D2C48. */
extern const TooltipResourcePairLive empireLuxuryGoodsText[65];
typedef struct ActiveTooltipLive {
    const TooltipGoodsDrawing *drawing;
    RichTextState *rich;
    const RichTextOperations *richOps;
    const ComposedTooltipContext *composed;
    const SenateTooltipContext *senate;
    const LuxuryGoodsTooltipContext *luxury;
    const WalkerGoodsTooltipContext *walker;
    const EmpireTradeTooltipView *trade;
    const GenericButton *soldRows,*tradeRows; /* 0x005C3EC0, 0x005C4048 */
    const BriefingTradeGoods *briefing;
    const EmpireObjectRecord *hitObjects; /* 0x0077F748 */
    const TooltipResourcePairLive *resourceText; /* 0x005D2A3C */
    const int32_t *kind; /* 0x00D3A6C0 */
    const int32_t *textId; /* 0x00D3A6E4 */
    const int32_t *selectedObject; /* 0x00784F14 */
    const int32_t *editorObject; /* 0x0077591C */
    const uint32_t *smallFont; /* 0x00F56F84 */
    const uint8_t *window; /* 0x00E38DDA */
    const int32_t *originX; /* 0x00E38DA8 */
    const int32_t *originY; /* 0x00E38DA4 */
    const int32_t *empireMode; /* 0x00605A44 */
    /* The box follows the button hit coordinates, not the live cursor. */
    const int32_t *hitMouseX; /* 0x00E38E2C */
    const int32_t *hitMouseY; /* 0x00E38E28 */
} ActiveTooltipLive;
void TooltipDrawActiveLive(const ActiveTooltipLive *); /* 004CABD0 */
