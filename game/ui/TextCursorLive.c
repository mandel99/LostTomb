#include "ui/TextCursorLive.h"
#include "runtime/StatusLogFormat.h"
static int32_t Add(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }
void TextCursorDraw(const TextCursorContext *c, int32_t x, int32_t y, int32_t color)
{
    uint32_t now = *c->ticks;
    int32_t visible = *c->visible;
    int32_t elapsed = (int32_t)(now - *c->lastTick);
    if (visible == 0) {
        if (elapsed < 200) return;
        *c->lastTick = now;
        *c->visible = 1;
    } else if (visible == 1 && elapsed >= 400) {
        *c->lastTick = now;
        *c->visible = 0;
        return;
    }
    int32_t px = Add(*c->originX, x), py = Add(*c->originY, y);
    if (!*c->insertMode) {
        GraphicsFillRect(c->graphics, px, Add(py, 14), *c->cursorWidth, 2, color);
        return;
    }
    GraphicsDrawLine(c->graphics, Add(px, -3), Add(py, -3), Add(px, 1), Add(py, -3), color);
    px = Add(*c->originX, x); py = Add(*c->originY, y);
    GraphicsDrawLine(c->graphics, Add(px, -1), Add(py, -3), Add(px, -1), Add(py, 13), color);
    px = Add(*c->originX, x); py = Add(*c->originY, y);
    GraphicsDrawLine(c->graphics, Add(px, -3), Add(py, 14), Add(px, 1), Add(py, 14), color);
}
void TextDrawNumberBetween(const NumberTextContext *c, int32_t number,
    const char *prefix, const char *suffix, int32_t x, int32_t y, int32_t width, int32_t font, uint16_t color)
{
    int32_t n = 0;
    while (prefix[n]) ++n;
    int32_t end = StatusLogIntegerToText(c->scratch, number, n + 1, 0);
    n = 0;
    while (*prefix) { c->scratch[n++] = *prefix++; }
    c->scratch[n] = ' ';
    c->scratch[end++] = ' ';
    while (*suffix) { c->scratch[end++] = *suffix++; }
    c->scratch[end] = '\0';
    BitmapTextDrawCenteredNative(c->renderer, (const uint8_t *)c->scratch, x, y, width, font, color);
    *c->textFlag = 0;
}
