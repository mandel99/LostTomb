#pragma once
#include "scenario/PlayerRecord.h"

#include "ui/TooltipGoods.h"
#include "ui/RichText.h"

#include <stdint.h>

typedef struct ComposedTooltipContext {
    const TooltipGoodsDrawing *drawing;
    RichTextState *richText;
    const RichTextOperations *richTextOperations;
    const uint8_t *text;
} ComposedTooltipContext;

/* The senate panel reads the current player's city record. */
typedef struct SenateTooltipContext {
    const TooltipGoodsDrawing *drawing;
    const CityRecord *players;   /* 0x00EA1870 */
    const int32_t *playerIndex;  /* 0x00EAAC28 */
    char *numberScratch;
    const char *percentSuffix;   /* 0x005E03FC */
    const char *emptySuffix;     /* 0x0057C048 */
} SenateTooltipContext;

/* Complete typed translations of native 0x004CAF10 and 0x004CB0B0. */
void TooltipDrawComposedTextBox(
    const ComposedTooltipContext *context);
void TooltipDrawSenate(
    const SenateTooltipContext *context);
