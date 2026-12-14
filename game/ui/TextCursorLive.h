#pragma once
#include "rendering/Primitives.h"
#include "ui/BitmapFont.h"
typedef struct TextCursorContext {
    GraphicsPrimitives *graphics;
    const uint32_t *ticks; /* 0x00E92E0C */
    uint32_t *lastTick; /* 0x00F53FE4 */
    int32_t *visible; /* 0x00F53FE8 */
    const uint8_t *insertMode; /* 0x00E2079B */
    const int32_t *originX; /* 0x00E20790 */
    const int32_t *originY; /* 0x00E20794 */
    const int32_t *cursorWidth; /* 0x00E2078C */
} TextCursorContext;
void TextCursorDraw(const TextCursorContext *c, int32_t x, int32_t y, int32_t color); /* 0x00537140 */
typedef struct NumberTextContext {
    char *scratch; /* 0x00E34238, 256 bytes */
    uint32_t *textFlag; /* 0x00D3B504 */
    const BitmapTextCenteredNativeContext *renderer;
} NumberTextContext;
void TextDrawNumberBetween(const NumberTextContext *c, int32_t number,
    const char *prefix, const char *suffix, int32_t x, int32_t y, int32_t width, int32_t font, uint16_t color); /* 0x004CCF20 */
