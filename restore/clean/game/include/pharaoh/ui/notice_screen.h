#ifndef PHARAOH_UI_NOTICE_SCREEN_H
#define PHARAOH_UI_NOTICE_SCREEN_H

#include <stdint.h>

typedef struct PharaohNoticeScreenOperations {
    void *user_data;
    void (*image)(void *, int32_t image, int32_t x, int32_t y);          /* 0x0053E590 */
    void (*panel)(void *, int32_t x, int32_t y, int32_t width_blocks,
        int32_t height_blocks);                                          /* 0x00536820 */
    void (*centered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font_id, uint16_t color);                 /* 0x004CCB30 */
    void (*wrapped)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font_id, uint16_t color);                 /* 0x004CCFD0 */
} PharaohNoticeScreenOperations;

typedef struct PharaohNoticeScreenState {
    const int32_t *origin_x, *origin_y;          /* 0x00E38DA8/0x00E38DA4 */
    const int32_t *screen_width, *screen_height; /* 0x00E38DB0/0x00E38DAC */
    int32_t *panel_x, *panel_y;                  /* 0x00F53DB8/0x00F53DB4 */
    int32_t *background_x, *background_y;        /* 0x00D3B56C/0x00D3B568 */
    int32_t *background_width, *background_height; /* 0x00D3B574/0x00D3B570 */
    const int32_t *background_image;             /* 0x00F55BFC */
    const int32_t *font_title, *font_normal;     /* 0x00F56FB4/0x00F56F8C */
} PharaohNoticeScreenState;

/* Complete typed C translation of Pharaoh.exe 0x00417F10: a 1024x768
   background centred on the screen with a group 0x3E notice panel. */
void pharaoh_notice_screen_draw(const PharaohNoticeScreenState *s,
    const PharaohNoticeScreenOperations *o);

#endif
