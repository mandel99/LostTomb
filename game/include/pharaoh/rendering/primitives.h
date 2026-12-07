#ifndef PHARAOH_RENDERING_PRIMITIVES_H
#define PHARAOH_RENDERING_PRIMITIVES_H

#include <stdint.h>

/* The native callers pass the whole colour DWORD to 0x0040FA40. */
typedef void (*PharaohPrimitivePixelWriter)(void *user_data, int32_t x,
    int32_t y, int32_t color);

typedef struct PharaohGraphicsPrimitives {
    int32_t display_width;                       /* 0x00E38D9C */
    int32_t screen_height;                       /* 0x00E38D98 */
    /* The clip reset (0x005370D0) reads the screen size globals instead. */
    int32_t clip_screen_width, clip_screen_height; /* 0x00E38DB0/AC */
    int32_t clip_x0, clip_x1, clip_y0, clip_y1;  /* 0x00D3B55C/58/54/50 */
    int32_t line_error, line_end_x, line_end_y;  /* 0x00D3B4BC/C0/C4 */
    int32_t line_start_x, line_start_y, line_dx, line_dy; /* 0x00D3B4C8/CC/D0/D4 */
    int32_t line_x_direction, line_y_direction; /* 0x00D3B4D8/DC */
    int32_t dash_blink_frame;                    /* 0x00E36C84 */
    int32_t dash_step, dash_color, dash_base_color; /* 0x00D3B4E8/F0/F4 */
    uint16_t *rgb565_pixels;                     /* value of DWORD 0x00E92E18 */
    int32_t rgb565_pitch_bytes;                  /* 0x00E38D94 */
    PharaohPrimitivePixelWriter write_pixel;     /* 0x0040FA40 */
    void *user_data;
} PharaohGraphicsPrimitives;

typedef struct PharaohSpriteClipState {
    int32_t image_width;
    int32_t image_height;
    int32_t draw_x;
    int32_t draw_y;
    int32_t clip_x_min;
    int32_t clip_x_max;
    int32_t clip_y_min;
    int32_t clip_y_max;
    int32_t window_width;
    int32_t horizontal_clip;
    int32_t vertical_clip;
    int32_t clipped_left;
    int32_t clipped_top;
    int32_t clipped_right;
    int32_t clipped_bottom;
    int32_t visible_width;
    int32_t visible_height;
    int32_t source_row_skip;
    int32_t destination_row_skip;
} PharaohSpriteClipState;

enum {
    PHARAOH_PRIMITIVE_DASH_LENGTH = 4,
    PHARAOH_PRIMITIVE_DASH_BLINK_FRAMES = 20,
    PHARAOH_PRIMITIVE_DASH_BOTTOM_MARGIN = 32,
    PHARAOH_PRIMITIVE_COLOR_BLACK = 0,
    PHARAOH_PRIMITIVE_COLOR_GREY = 0x8410,
    PHARAOH_PRIMITIVE_COLOR_RED = 0xf800,
    PHARAOH_PRIMITIVE_COLOR_WHITE = 0xffff
};

void pharaoh_graphics_draw_line_setup(PharaohGraphicsPrimitives *,
    int32_t x1, int32_t y1, int32_t x2, int32_t y2);
void pharaoh_graphics_draw_line_step(PharaohGraphicsPrimitives *, int32_t walk_y);
void pharaoh_graphics_draw_pixel_clipped(PharaohGraphicsPrimitives *,
    int32_t x, int32_t y, int32_t color);
void pharaoh_graphics_draw_line(PharaohGraphicsPrimitives *, int32_t x1,
    int32_t y1, int32_t x2, int32_t y2, int32_t color);
void pharaoh_graphics_draw_rect(PharaohGraphicsPrimitives *, int32_t x,
    int32_t y, int32_t width, int32_t height, int32_t color);
void pharaoh_graphics_draw_dashed_rect(PharaohGraphicsPrimitives *, int32_t x,
    int32_t y, int32_t width, int32_t height);
void pharaoh_graphics_dash_blink(PharaohGraphicsPrimitives *);
void pharaoh_graphics_dash_step(PharaohGraphicsPrimitives *);
void pharaoh_graphics_draw_dash_pixel(
    PharaohGraphicsPrimitives *, int32_t x, int32_t y);
void pharaoh_graphics_draw_inset_rect(PharaohGraphicsPrimitives *, int32_t x,
    int32_t y, int32_t width, int32_t height);
void pharaoh_graphics_draw_raised_rect(PharaohGraphicsPrimitives *, int32_t x,
    int32_t y, int32_t width, int32_t height);
void pharaoh_graphics_fill_rect(PharaohGraphicsPrimitives *, int32_t x,
    int32_t y, int32_t width, int32_t height, int32_t color);
int32_t pharaoh_graphics_point_in_clip(const PharaohGraphicsPrimitives *,
    int32_t x, int32_t y);
void pharaoh_graphics_set_pixel_raw(PharaohGraphicsPrimitives *,
    int32_t x, int32_t y, uint16_t color);
void pharaoh_graphics_and_pixel_raw(PharaohGraphicsPrimitives *,
    int32_t x, int32_t y, uint16_t mask);
void pharaoh_graphics_and_rect(PharaohGraphicsPrimitives *, int32_t x,
    int32_t y, int32_t width, int32_t height, uint16_t mask);
void pharaoh_graphics_or_pixel_raw(PharaohGraphicsPrimitives *,
    int32_t x, int32_t y, uint16_t mask);
void pharaoh_graphics_copy_pixel_pair_raw(PharaohGraphicsPrimitives *,
    int32_t x, int32_t y, const uint16_t colors[2]);
void pharaoh_graphics_set_pixel_pair_raw(PharaohGraphicsPrimitives *,
    int32_t x, int32_t y, uint32_t colors);
void pharaoh_graphics_blit_l_pixel_raw(PharaohGraphicsPrimitives *,
    int32_t x, int32_t y, const uint16_t colors[2]);
void pharaoh_graphics_reset_clip_rectangle(PharaohGraphicsPrimitives *);
uint32_t pharaoh_graphics_read_pixel_masked(const uint8_t *pixels,
    int32_t pitch_bytes, int32_t x, uint32_t y, uint32_t mask,
    uint32_t *scratch_value);
void pharaoh_graphics_clip_sprite_horizontal(PharaohSpriteClipState *state);
void pharaoh_graphics_clip_sprite_vertical(PharaohSpriteClipState *state);

#endif
