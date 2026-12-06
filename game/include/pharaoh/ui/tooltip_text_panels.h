#ifndef PHARAOH_UI_TOOLTIP_TEXT_PANELS_H
#define PHARAOH_UI_TOOLTIP_TEXT_PANELS_H

#include "pharaoh/ui/tooltip_goods.h"
#include "pharaoh/ui/rich_text.h"

#include <stdint.h>

typedef struct PharaohComposedTooltipContext {
    const PharaohTooltipGoodsDrawing *drawing;
    PharaohRichTextState *rich_text;
    const PharaohRichTextOperations *rich_text_operations;
    const uint8_t *text;
} PharaohComposedTooltipContext;

/* The senate panel reads the current player's city record: records
   0x00EA1870 of 0x49D8 bytes indexed by 0x00EAAC28. */
typedef struct PharaohSenateTooltipContext {
    const PharaohTooltipGoodsDrawing *drawing;
    const uint8_t *city_records;  /* 0x00EA1870 */
    const int32_t *player_index;  /* 0x00EAAC28 */
    char *number_scratch;
    const char *percent_suffix;   /* 0x005E03FC */
    const char *empty_suffix;     /* 0x0057C048 */
} PharaohSenateTooltipContext;

/* Complete typed translations of native 0x004CAF10 and 0x004CB0B0. */
void pharaoh_tooltip_draw_composed_text_box(
    const PharaohComposedTooltipContext *context);
void pharaoh_tooltip_draw_senate(
    const PharaohSenateTooltipContext *context);

#endif
