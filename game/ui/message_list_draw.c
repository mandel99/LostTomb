/* Message list window background. */
#include "pharaoh/ui/message_list_draw.h"

#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/core/percentage_scale.h"
#include "pharaoh/ui/event_text_format.h"

#include <stddef.h>

_Static_assert(sizeof(PharaohMessageListLayout) == 0x20 &&
    offsetof(PharaohMessageListLayout, inner_x) == 0x0c &&
    offsetof(PharaohMessageListLayout, x) == 0x1c, "native message list layout block");
_Static_assert(sizeof(PharaohMessageListRecord) == 0x30 &&
    offsetof(PharaohMessageListRecord, type) == 0x0a &&
    offsetof(PharaohMessageListRecord, is_read) == 0x0e &&
    offsetof(PharaohMessageListRecord, phrases) == 0x10,
    "native city message record");
_Static_assert(sizeof(PharaohMessageLanguageRecord) == 0x50 &&
    offsetof(PharaohMessageLanguageRecord, message_type) == 2 &&
    offsetof(PharaohMessageLanguageRecord, title_text) == 0x44,
    "native language message record");

enum { GROUP = 0x3f, WHITE = 0xffff };

/* 0x004E1870 */
void pharaoh_message_list_draw_background(const PharaohMessageListState *s,
    const PharaohMessageListOperations *o)
{
    PharaohMessageListLayout *l = s->layout;

    l->y = *s->origin_y + 0x20;
    l->x = *s->origin_x;
    l->inner_x = *s->origin_x + 0x10;
    l->inner_y = *s->origin_y + 0x66;
    l->width_blocks = 0x1e;
    l->height_blocks = 0x16;
    l->inner_width_blocks = 0x1a;
    l->inner_height_blocks = 0x0d;
    o->city(o->user_data);
    o->panel(o->user_data, l->x, l->y, l->width_blocks, l->height_blocks);
    o->centered(o->user_data, GROUP, 0, l->x, l->y + 0x10, l->width_blocks << 4,
        *s->font_title, WHITE);
    o->inner_panel(o->user_data, l->inner_x, l->inner_y, l->inner_width_blocks,
        l->inner_height_blocks);
    if (*s->message_count < 1) {
        o->wrapped(o->user_data, GROUP, 1, l->inner_x + 0x10, l->inner_y + 0x50,
            (l->inner_width_blocks - 3) * 0x10, *s->font_empty, WHITE);
        return;
    }
    o->text(o->user_data, GROUP, 2, l->inner_x + 0x2a, l->inner_y - 0x12, *s->font_normal, 0);
    o->text(o->user_data, GROUP, 3, l->inner_x + 200, l->inner_y - 0x12, *s->font_normal, 0);
    o->wrapped(o->user_data, GROUP, 4, l->inner_x + 0x28,
        l->inner_height_blocks * 0x10 + 3 + l->inner_y, l->inner_width_blocks * 0x10 - 0x32,
        *s->font_normal, 0);
    o->centered(o->user_data, GROUP, 6, (l->width_blocks * 0x10) / 2 - 0x8c + l->x,
        l->height_blocks * 0x10 - 0x21 + l->y, 0x118, *s->font_normal, 0);
}

static int32_t message_icon_offset(int32_t kind)
{
    if (kind == 4) return 4;
    return kind == 1 ? 2 : 0;
}

/* 0x004E1A50 */
void pharaoh_message_list_draw_messages(PharaohMessageListForegroundState *s)
{
    const PharaohMessageListLayout *const l = s->layout;
    *s->ui_redraw = 1;
    pharaoh_image_buttons_draw(l->x + 16, l->height_blocks * 16 - 42 + l->y,
        s->help_button, 1, s->button_drawing);
    pharaoh_image_buttons_draw(l->width_blocks * 16 - 38 + l->x,
        l->height_blocks * 16 - 36 + l->y, s->close_button, 1,
        s->button_drawing);
    if (*s->message_count <= 0) return;

    const int32_t shown = *s->message_count < 10 ? *s->message_count : 10;
    int32_t message_index = *s->scroll;
    for (int32_t row = 0; row < shown; ++row, ++message_index) {
        char event_title[200];
        const PharaohMessageListRecord *const message = &s->messages[message_index];
        *s->shown_type = message->type;
        const PharaohMessageLanguageRecord *const language =
            &s->language_messages[*s->shown_type];
        const int32_t icon = message_icon_offset(language->message_type);
        const int32_t row_y = row * 20;
        if (message->is_read == 0 && icon != 4) {
            (void)pharaoh_image_draw(s->image_drawing,
                *s->message_icon_base + 14 + icon, l->inner_x + 8,
                row_y + l->inner_y + 6);
        } else {
            (void)pharaoh_image_draw(s->image_drawing,
                *s->message_icon_base + 15 + icon, l->inner_x + 12,
                row_y + l->inner_y + 6);
        }

        const int32_t focused = *s->focus_primary == row + 1;
        const int32_t font_id = focused ? *s->font_red : *s->font_white;
        const PharaohBitmapFont *const font = focused ? s->focused_font : s->font;
        *s->text_drawing->cursor_x = 0;
        pharaoh_bitmap_text_draw_selection_native(font, s->text_drawing,
            s->text_selection, 25, message->month, l->inner_x + 42,
            row_y + l->inner_y + 8, font_id, 0);
        pharaoh_bitmap_text_draw_year_native(font, s->text_drawing,
            s->text_selection, s->number_scratch_256, 0, message->year,
            l->inner_x + 90, row_y + l->inner_y + 8, font_id, 0);

        const uint8_t *title = s->language_message_data + language->title_text;
        const int32_t event_text = message->phrases[1];
        if (event_text >= 0) {
            const int32_t saved_index = *s->shown_index;
            *s->shown_index = message_index;
            pharaoh_event_text_format(s->event_texts, s->event_tokens,
                s->event_operations, event_text, event_title, 200);
            *s->shown_index = saved_index;
            title = (const uint8_t *)event_title;
        }
        pharaoh_bitmap_text_draw_native(font, s->text_drawing, title,
            l->inner_x + 200, row_y + l->inner_y + 8, font_id, 0);
    }

    pharaoh_button_border_draw(s->button_border, 0,
        (int32_t)((uint32_t)l->width_blocks * 16u) / 2 - 140 + l->x,
        l->height_blocks * 16 - 40 + l->y, 280, 28,
        *s->focus_secondary != 0 ? UINT32_C(0xf800) : 0);
    if (*s->scroll_position > 0) {
        const int32_t scroll_x = l->inner_width_blocks * 16 + l->inner_x;
        pharaoh_image_buttons_draw(scroll_x, l->inner_y, s->scroll_up_button,
            1, s->button_drawing);
        pharaoh_image_buttons_draw(scroll_x,
            l->inner_height_blocks * 16 - 26 + l->inner_y,
            s->scroll_down_button, 1, s->button_drawing);
        int32_t percent;
        if (*s->scroll <= 0) percent = 0;
        else if (*s->scroll >= *s->scroll_position) percent = 100;
        else percent = pharaoh_scale_value_to_percent(
            *s->scroll, *s->scroll_position).value;
        int32_t offset = pharaoh_adjust_by_percentage(
            l->inner_height_blocks * 16 - 77, percent);
        if (*s->thumb_dragged != 0) offset = *s->thumb_y;
        (void)pharaoh_image_draw(s->image_drawing,
            *s->panel_button_base + 39, scroll_x + 9,
            l->inner_y + 26 + offset);
    }
}
