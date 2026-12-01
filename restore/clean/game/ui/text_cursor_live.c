#include "pharaoh/ui/text_cursor_live.h"
#include "pharaoh/runtime/status_log_format.h"
static int32_t add(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }
void pharaoh_text_cursor_draw(const PharaohTextCursorContext *c, int32_t x, int32_t y, int32_t color)
{
    uint32_t now = *c->ticks;
    int32_t visible = *c->visible;
    int32_t elapsed = (int32_t)(now - *c->last_tick);
    if (visible == 0) {
        if (elapsed < 200) return;
        *c->last_tick = now;
        *c->visible = 1;
    } else if (visible == 1 && elapsed >= 400) {
        *c->last_tick = now;
        *c->visible = 0;
        return;
    }
    int32_t px = add(*c->origin_x, x), py = add(*c->origin_y, y);
    if (!*c->insert_mode) {
        pharaoh_graphics_fill_rect(c->graphics, px, add(py, 14), *c->cursor_width, 2, color);
        return;
    }
    pharaoh_graphics_draw_line(c->graphics, add(px, -3), add(py, -3), add(px, 1), add(py, -3), color);
    px = add(*c->origin_x, x); py = add(*c->origin_y, y);
    pharaoh_graphics_draw_line(c->graphics, add(px, -1), add(py, -3), add(px, -1), add(py, 13), color);
    px = add(*c->origin_x, x); py = add(*c->origin_y, y);
    pharaoh_graphics_draw_line(c->graphics, add(px, -3), add(py, 14), add(px, 1), add(py, 14), color);
}
void pharaoh_text_draw_number_between(const PharaohNumberTextContext *c, int32_t number,
    const char *prefix, const char *suffix, int32_t x, int32_t y, int32_t width, int32_t font, uint16_t color)
{
    int32_t n = 0;
    while (prefix[n]) ++n;
    int32_t end = pharaoh_status_log_integer_to_text(c->scratch, number, n + 1, 0);
    n = 0;
    while (*prefix) { c->scratch[n++] = *prefix++; }
    c->scratch[n] = ' ';
    c->scratch[end++] = ' ';
    while (*suffix) { c->scratch[end++] = *suffix++; }
    c->scratch[end] = '\0';
    pharaoh_bitmap_text_draw_centered_native(c->renderer, (const uint8_t *)c->scratch, x, y, width, font, color);
    *c->text_flag = 0;
}
