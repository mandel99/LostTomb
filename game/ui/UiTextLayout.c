#include "ui/UiTextLayout.h"
#include "ui/WindowIds.h"
#include <stddef.h>

static int32_t Add(int32_t a, int32_t b)
{ return (int32_t)((uint32_t)a + (uint32_t)b); }
static int32_t Sub(int32_t a, int32_t b)
{ return (int32_t)((uint32_t)a - (uint32_t)b); }

static void Prepare(const UiTextLayoutContext *context,
    int32_t x, int32_t y, int32_t originX, int32_t originY,
    int32_t *relativeX, int32_t *relativeY, int32_t *width,
    int32_t replaceWidth)
{
    if (context->layout->state->initialized == 0) {
        UiLayoutInitialize(context->layout);
    }
    *relativeX = Sub(x, originX);
    *relativeY = Sub(y, originY);
    const int32_t window = *context->windowId;
    const int32_t key = UiLayoutWindowKey(window,
        window == WindowAdvisors ? *context->windowSevenLayoutBase : 0);
    UiLayoutNode *const node = UiLayoutFind(
        context->layout->state->entries, 1, key, *relativeX, *relativeY);
    if (node != NULL) {
        *relativeX = node->values08[0];
        *relativeY = node->values08[1];
        if (replaceWidth) *width = node->values08[2];
    }
    UiLayoutHighlight(context->highlight, 1, x, y, *width, 24,
        *relativeX, *relativeY, originX, originY);
}

void UiTextDrawLanguage(const UiTextLayoutContext *context,
    const BitmapFont *font, int32_t group, int32_t entry,
    int32_t x, int32_t y, int32_t fontId, uint16_t color,
    int32_t originX, int32_t originY)
{
    int32_t relativeX, relativeY, width = 100;
    Prepare(context, x, y, originX, originY,
        &relativeX, &relativeY, &width, 0);
    BitmapTextDrawSelectionNative(font, context->drawing,
        context->selection, group, entry, Add(relativeX, originX),
        Add(relativeY, originY), fontId, color);
}

void UiTextDrawCenteredLanguage(
    const UiTextLayoutContext *context, const BitmapFont *font,
    int32_t group, int32_t entry, int32_t x, int32_t y, int32_t width,
    int32_t fontId, uint16_t color, int32_t originX, int32_t originY)
{
    int32_t relativeX, relativeY;
    Prepare(context, x, y, originX, originY,
        &relativeX, &relativeY, &width, 1);
    const BitmapTextCenteredNativeContext drawing = {
        font, context->drawing, context->glyphMap, context->centerOffset
    };
    const BitmapTextCatalogCenteredNativeContext catalog = {
        context->selection, &drawing, context->currentText, context->resetFlag
    };
    BitmapTextDrawCatalogCenteredNative(&catalog, group, entry,
        Add(relativeX, originX), Add(relativeY, originY), width,
        fontId, color);
}

void UiTextDrawNumber(const UiTextLayoutContext *context,
    const BitmapFont *font, int32_t value, char prefix,
    const char *suffix, int32_t x, int32_t y, int32_t fontId,
    uint16_t color, int32_t originX, int32_t originY)
{
    int32_t relativeX, relativeY, width = 24;
    Prepare(context, x, y, originX, originY,
        &relativeX, &relativeY, &width, 0);
    BitmapTextDrawNumberNative(font, context->drawing,
        context->numberText, value, prefix, suffix,
        Add(relativeX, originX), Add(relativeY, originY), fontId, color);
}

void UiTextDrawCenteredInRect(const UiTextLayoutContext *context,
    const BitmapFont *font, int32_t group, int32_t entry, const int16_t *rect,
    int32_t fontId, uint16_t color, int32_t paddingX, int32_t paddingY,
    int32_t originX, int32_t originY)
{
    UiTextDrawCenteredLanguage(context, font, group, entry,
        rect[0] + paddingX + originX, rect[1] + paddingY + originY,
        (int32_t)rect[2] - (int32_t)rect[0], fontId, color, originX, originY);
}
