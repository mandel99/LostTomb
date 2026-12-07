#include "pharaoh/ui/label_text.h"

#include "pharaoh/core/static_objects.h"

enum {
    PHARAOH_LABEL_CLICK_COMPLETED_SLOT = 6,
    PHARAOH_LABEL_CLICK_COMPLETED_VALUE = 100,
    PHARAOH_LABEL_CLICK_TRANSITION_VALUE = 7
};

int32_t pharaoh_label_animation_click(int32_t *animations, int32_t style)
{
    animations[PHARAOH_LABEL_CLICK_COMPLETED_SLOT] =
        PHARAOH_LABEL_CLICK_COMPLETED_VALUE;
    if (animations[style] == PHARAOH_LABEL_CLICK_TRANSITION_VALUE) {
        (void)pharaoh_native_return_zero_0047d350();
    }
    return 1;
}

void pharaoh_text_draw_number_rect(const PharaohLabelRenderer *r,
    int32_t value, int32_t prefix, const char *postfix, const int16_t rect[4],
    int32_t font, int32_t color, int32_t dx, int32_t dy)
{
    r->draw_number(r->user_data, value, prefix, postfix,
        rect[0] + r->origin_x + dx, rect[1] + r->origin_y + dy, font, color);
}

void pharaoh_text_draw_language_rect(const PharaohLabelRenderer *r,
    int32_t group, int32_t index, const int16_t rect[4], int32_t font,
    int32_t color, int32_t dx, int32_t dy, int32_t offset_x, int32_t offset_y)
{
    r->draw_language(r->user_data, group, index,
        rect[0] + r->origin_x + dx, rect[1] + r->origin_y + dy,
        font, color, offset_x, offset_y);
}

const PharaohPanelOpeningFrame pharaoh_label_opening_frames[10] = {
    {0, 14, 10}, {0, 14, 10}, {1, 13, 9}, {1, 13, 9}, {2, 12, 8},
    {3, 11, 7}, {4, 9, 5}, {5, 7, 3}, {6, 5, 1}, {7, 4, 0}
};

enum {
    LABEL_BLOCK_PIXELS = 16,
    LARGE_LABEL_OPENING_VALUE = 5,
    LARGE_LABEL_GROWING_VALUE = 15,
    LARGE_LABEL_BLOCKS_OFFSET = 13,
    LARGE_LABEL_OPENING_IMAGES = 24,
    LARGE_LABEL_OPENING_IMAGES_PER_STYLE = 8,
    LABEL_PIECES_PER_STYLE = 3,
    SMALL_LABEL_FIRST_VALUE = 20,
    SMALL_LABEL_BLOCKS_OFFSET = 18,
    SMALL_LABEL_IMAGES = 40
};

static int32_t add(int32_t a, int32_t b)
{ return (int32_t)((uint32_t)a + (uint32_t)b); }
static int32_t sub(int32_t a, int32_t b)
{ return (int32_t)((uint32_t)a - (uint32_t)b); }
static int32_t mul(int32_t a, uint32_t b)
{ return (int32_t)((uint32_t)a * b); }

static int32_t piece_part(int32_t index, int32_t blocks)
{
    if (index == 0) return 0;
    return index < blocks - 1 ? 1 : 2;
}

/* Draws the blocks of one strip from the piece images at first_image. */
static void draw_label_blocks(const PharaohLabelRenderer *r, int32_t blocks,
    int32_t x, int32_t y, int32_t first_image)
{
    for (int32_t i = 0; i < blocks; ++i) {
        const int32_t draw_x = add(mul(i, LABEL_BLOCK_PIXELS), x);
        *r->draw_y = y;
        *r->draw_x = draw_x;
        const int32_t image = add(add(r->panel_button_images, first_image),
            piece_part(i, blocks));
        *r->current_image = image;
        r->draw_image(r->user_data, image, draw_x, y);
    }
}

/* 0x00537000 */
void pharaoh_label_draw_animated(const PharaohLabelRenderer *r,
    int32_t id, int32_t x, int32_t y, int32_t width_blocks,
    int32_t force, int32_t type)
{
    int32_t blocks = width_blocks;
    if (force != 1) {
        const int32_t animation = r->animations[id];
        if (animation < SMALL_LABEL_FIRST_VALUE) return;
        blocks = sub(animation, SMALL_LABEL_BLOCKS_OFFSET);
        if (blocks > width_blocks) blocks = width_blocks;
        else x = add(x, mul(sub(width_blocks, blocks), LABEL_BLOCK_PIXELS) / 2);
    }
    draw_label_blocks(r, blocks, x, y,
        add(mul(type, LABEL_PIECES_PER_STYLE), SMALL_LABEL_IMAGES));
}

/* 0x00536710 */
void pharaoh_large_label_draw_animated(const PharaohLabelRenderer *r,
    int32_t id, int32_t x, int32_t y, int32_t width_blocks, int32_t type)
{
    const int32_t animation = r->animations[id];
    if (animation < LARGE_LABEL_OPENING_VALUE) return;
    if (animation < LARGE_LABEL_GROWING_VALUE) {
        const PharaohPanelOpeningFrame *const frame =
            &r->opening_frames[animation - LARGE_LABEL_OPENING_VALUE];
        const int32_t draw_x = add(add(
            mul(sub(width_blocks, 2), LABEL_BLOCK_PIXELS) / 2, frame->x), x);
        const int32_t draw_y = add(frame->y, y);
        *r->draw_x = draw_x;
        *r->draw_y = draw_y;
        const int32_t image = add(add(frame->image, add(
            mul(type, LARGE_LABEL_OPENING_IMAGES_PER_STYLE),
            LARGE_LABEL_OPENING_IMAGES)), r->panel_button_images);
        r->draw_image(r->user_data, image, draw_x, draw_y);
        return;
    }
    int32_t blocks = sub(animation, LARGE_LABEL_BLOCKS_OFFSET);
    if (blocks > width_blocks) blocks = width_blocks;
    else x = add(x, mul(sub(width_blocks, blocks), LABEL_BLOCK_PIXELS) / 2);
    draw_label_blocks(r, blocks, x, y, mul(type, LABEL_PIECES_PER_STYLE));
}
