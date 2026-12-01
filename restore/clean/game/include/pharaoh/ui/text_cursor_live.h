#ifndef PHARAOH_UI_TEXT_CURSOR_LIVE_H
#define PHARAOH_UI_TEXT_CURSOR_LIVE_H
#include "pharaoh/rendering/primitives.h"
#include "pharaoh/ui/bitmap_font.h"
typedef struct PharaohTextCursorContext {
    PharaohGraphicsPrimitives *graphics;
    const uint32_t *ticks; /* 0x00E92E0C */
    uint32_t *last_tick; /* 0x00F53FE4 */
    int32_t *visible; /* 0x00F53FE8 */
    const uint8_t *insert_mode; /* 0x00E2079B */
    const int32_t *origin_x; /* 0x00E20790 */
    const int32_t *origin_y; /* 0x00E20794 */
    const int32_t *cursor_width; /* 0x00E2078C */
} PharaohTextCursorContext;
void pharaoh_text_cursor_draw(const PharaohTextCursorContext *c, int32_t x, int32_t y, int32_t color); /* 0x00537140 */
typedef struct PharaohNumberTextContext {
    char *scratch; /* 0x00E34238, 256 bytes */
    uint32_t *text_flag; /* 0x00D3B504 */
    const PharaohBitmapTextCenteredNativeContext *renderer;
} PharaohNumberTextContext;
void pharaoh_text_draw_number_between(const PharaohNumberTextContext *c, int32_t number,
    const char *prefix, const char *suffix, int32_t x, int32_t y, int32_t width, int32_t font, uint16_t color); /* 0x004CCF20 */
#endif
