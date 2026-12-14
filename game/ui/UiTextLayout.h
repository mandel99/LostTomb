#pragma once

#include "ui/WindowLayout.h"
#include "ui/ButtonLayout.h"

typedef struct UiTextLayoutContext {
    const UiLayoutContext *layout;
    LayoutHighlightState *highlight;
    const uint8_t *windowId;                /* 0x00E38DDA */
    const int32_t *windowSevenLayoutBase; /* 0x00605A44 */
    TextSelection *selection;         /* 0x00E20764 */
    BitmapTextDrawState *drawing;
    const uint8_t *glyphMap;
    const char **currentText;               /* 0x00E20768 */
    int32_t *centerOffset;
    uint32_t *resetFlag;
    char *numberText; /* native 256-byte formatter buffer */
} UiTextLayoutContext;

/* Complete 0x004D62F0, 0x004D6250 and 0x004D6860. font is the native
   fontId's asset view. currentText aliases selection->current and
   resetFlag aliases drawing->resetFlag; glyph state is shared. */
void UiTextDrawLanguage(const UiTextLayoutContext *,
    const BitmapFont *font, int32_t group, int32_t entry,
    int32_t x, int32_t y, int32_t fontId, uint16_t color,
    int32_t originX, int32_t originY);
void UiTextDrawCenteredLanguage(const UiTextLayoutContext *,
    const BitmapFont *font, int32_t group, int32_t entry,
    int32_t x, int32_t y, int32_t width, int32_t fontId, uint16_t color,
    int32_t originX, int32_t originY);
void UiTextDrawNumber(const UiTextLayoutContext *,
    const BitmapFont *font, int32_t value, char prefix,
    const char *suffix, int32_t x, int32_t y, int32_t fontId,
    uint16_t color, int32_t originX, int32_t originY);

/* Complete typed C translation of Pharaoh.exe 0x004D6380: centred text in a
   button rectangle (WORD left, top, right), offset by padding and origin. */
void UiTextDrawCenteredInRect(const UiTextLayoutContext *,
    const BitmapFont *font, int32_t group, int32_t entry, const int16_t *rect,
    int32_t fontId, uint16_t color, int32_t paddingX, int32_t paddingY,
    int32_t originX, int32_t originY);
