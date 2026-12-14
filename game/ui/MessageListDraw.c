/* Message list window background. */
#include "ui/MessageListDraw.h"

#include "core/PercentageAdjust.h"
#include "core/PercentageScale.h"
#include "ui/EventTextFormat.h"

#include <stddef.h>

_Static_assert(sizeof(MessageListLayout) == 0x20 &&
    offsetof(MessageListLayout, innerX) == 0x0c &&
    offsetof(MessageListLayout, x) == 0x1c, "native message list layout block");
_Static_assert(sizeof(MessageListRecord) == 0x30 &&
    offsetof(MessageListRecord, type) == 0x0a &&
    offsetof(MessageListRecord, isRead) == 0x0e &&
    offsetof(MessageListRecord, phrases) == 0x10,
    "native city message record");
_Static_assert(sizeof(MessageLanguageRecord) == 0x50 &&
    offsetof(MessageLanguageRecord, messageType) == 2 &&
    offsetof(MessageLanguageRecord, titleText) == 0x44,
    "native language message record");

enum { GROUP = 0x3f, White = 0xffff };

/* 0x004E1870 */
void MessageListDrawBackground(const MessageListState *s,
    const MessageListOperations *o)
{
    MessageListLayout *l = s->layout;

    l->y = *s->originY + 0x20;
    l->x = *s->originX;
    l->innerX = *s->originX + 0x10;
    l->innerY = *s->originY + 0x66;
    l->widthBlocks = 0x1e;
    l->heightBlocks = 0x16;
    l->innerWidthBlocks = 0x1a;
    l->innerHeightBlocks = 0x0d;
    o->city(o->userData);
    o->panel(o->userData, l->x, l->y, l->widthBlocks, l->heightBlocks);
    o->centered(o->userData, GROUP, 0, l->x, l->y + 0x10, l->widthBlocks << 4,
        *s->fontTitle, White);
    o->innerPanel(o->userData, l->innerX, l->innerY, l->innerWidthBlocks,
        l->innerHeightBlocks);
    if (*s->messageCount < 1) {
        o->wrapped(o->userData, GROUP, 1, l->innerX + 0x10, l->innerY + 0x50,
            (l->innerWidthBlocks - 3) * 0x10, *s->fontEmpty, White);
        return;
    }
    o->text(o->userData, GROUP, 2, l->innerX + 0x2a, l->innerY - 0x12, *s->fontNormal, 0);
    o->text(o->userData, GROUP, 3, l->innerX + 200, l->innerY - 0x12, *s->fontNormal, 0);
    o->wrapped(o->userData, GROUP, 4, l->innerX + 0x28,
        l->innerHeightBlocks * 0x10 + 3 + l->innerY, l->innerWidthBlocks * 0x10 - 0x32,
        *s->fontNormal, 0);
    o->centered(o->userData, GROUP, 6, (l->widthBlocks * 0x10) / 2 - 0x8c + l->x,
        l->heightBlocks * 0x10 - 0x21 + l->y, 0x118, *s->fontNormal, 0);
}

static int32_t MessageIconOffset(int32_t kind)
{
    if (kind == 4) return 4;
    return kind == 1 ? 2 : 0;
}

/* 0x004E1A50 */
void MessageListDrawMessages(MessageListForegroundState *s)
{
    const MessageListLayout *const l = s->layout;
    *s->uiRedraw = 1;
    ImageButtonsDraw(l->x + 16, l->heightBlocks * 16 - 42 + l->y,
        s->helpButton, 1, s->buttonDrawing);
    ImageButtonsDraw(l->widthBlocks * 16 - 38 + l->x,
        l->heightBlocks * 16 - 36 + l->y, s->closeButton, 1,
        s->buttonDrawing);
    if (*s->messageCount <= 0) return;

    const int32_t shown = *s->messageCount < 10 ? *s->messageCount : 10;
    int32_t messageIndex = *s->scroll;
    for (int32_t row = 0; row < shown; ++row, ++messageIndex) {
        char eventTitle[200];
        const MessageListRecord *const message = &s->messages[messageIndex];
        *s->shownType = message->type;
        const MessageLanguageRecord *const language =
            &s->languageMessages[*s->shownType];
        const int32_t icon = MessageIconOffset(language->messageType);
        const int32_t rowY = row * 20;
        if (message->isRead == 0 && icon != 4) {
            (void)ImageDraw(s->imageDrawing,
                *s->messageIconBase + 14 + icon, l->innerX + 8,
                rowY + l->innerY + 6);
        } else {
            (void)ImageDraw(s->imageDrawing,
                *s->messageIconBase + 15 + icon, l->innerX + 12,
                rowY + l->innerY + 6);
        }

        const int32_t focused = *s->focusPrimary == row + 1;
        const int32_t fontId = focused ? *s->fontRed : *s->fontWhite;
        const BitmapFont *const font = focused ? s->focusedFont : s->font;
        *s->textDrawing->cursorX = 0;
        BitmapTextDrawSelectionNative(font, s->textDrawing,
            s->textSelection, 25, message->month, l->innerX + 42,
            rowY + l->innerY + 8, fontId, 0);
        BitmapTextDrawYearNative(font, s->textDrawing,
            s->textSelection, s->numberScratch256, 0, message->year,
            l->innerX + 90, rowY + l->innerY + 8, fontId, 0);

        const uint8_t *title = s->languageMessageData + language->titleText;
        const int32_t eventText = message->phrases[1];
        if (eventText >= 0) {
            const int32_t savedIndex = *s->shownIndex;
            *s->shownIndex = messageIndex;
            EventTextFormat(s->eventTexts, s->eventTokens,
                s->eventOperations, eventText, eventTitle, 200);
            *s->shownIndex = savedIndex;
            title = (const uint8_t *)eventTitle;
        }
        BitmapTextDrawNative(font, s->textDrawing, title,
            l->innerX + 200, rowY + l->innerY + 8, fontId, 0);
    }

    ButtonBorderDraw(s->buttonBorder, 0,
        (int32_t)((uint32_t)l->widthBlocks * 16u) / 2 - 140 + l->x,
        l->heightBlocks * 16 - 40 + l->y, 280, 28,
        *s->focusSecondary != 0 ? UINT32_C(0xf800) : 0);
    if (*s->scrollPosition > 0) {
        const int32_t scrollX = l->innerWidthBlocks * 16 + l->innerX;
        ImageButtonsDraw(scrollX, l->innerY, s->scrollUpButton,
            1, s->buttonDrawing);
        ImageButtonsDraw(scrollX,
            l->innerHeightBlocks * 16 - 26 + l->innerY,
            s->scrollDownButton, 1, s->buttonDrawing);
        int32_t percent;
        if (*s->scroll <= 0) percent = 0;
        else if (*s->scroll >= *s->scrollPosition) percent = 100;
        else percent = ScaleValueToPercent(
            *s->scroll, *s->scrollPosition).value;
        int32_t offset = AdjustByPercentage(
            l->innerHeightBlocks * 16 - 77, percent);
        if (*s->thumbDragged != 0) offset = *s->thumbY;
        (void)ImageDraw(s->imageDrawing,
            *s->panelButtonBase + 39, scrollX + 9,
            l->innerY + 26 + offset);
    }
}
