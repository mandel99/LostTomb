#ifndef PHARAOH_UI_MENU_SCREENS_H
#define PHARAOH_UI_MENU_SCREENS_H

#include "pharaoh/ui/main_menu.h"
#include "pharaoh/runtime/text_loading.h"

typedef struct PharaohMenuScreenState {
    uint16_t *screen_pixels;
    uint32_t screen_width;  /* 0x00E38DB0 */
    uint32_t screen_height; /* 0x00E38DAC */
    int32_t window_width;   /* 0x00E38D9C */
    uint8_t redraw_request;  /* 0x00E38DCA */
    int32_t background_image; /* 0x00F55CAC */
    int32_t title_font;       /* 0x00F56FB4 */
    int32_t logo_image;  /* 0x00F55BEC */
    int32_t prompt_font; /* 0x00F56F84 */
    /* Shared with EventTextExpand; its wider meaning is not assumed here. */
    int32_t text_expansion_control; /* 0x00784F0C */
} PharaohMenuScreenState;

typedef struct PharaohMenuScreenOperations {
    void *context;
    void (*draw_sprite)(void *, int32_t image, int32_t x, int32_t y); /* 0x0053E590 */
    void (*draw_panel)(void *, int32_t x, int32_t y,
        int32_t width_blocks, int32_t height_blocks); /* 0x00536820 */
    void (*expand_event_text)(void *, const char *source, char *destination,
        int32_t capacity); /* 0x00448370 */
    void (*draw_centered_text)(void *, const char *, int32_t x, int32_t y,
        int32_t width, int32_t font, int32_t color); /* 0x004CC720 */
    /* Layout-aware native language draw: origin arguments are significant. */
    void (*draw_centered_language_ui)(void *, int32_t group, int32_t entry,
        int32_t x, int32_t y, int32_t width, int32_t font, int32_t color,
        int32_t origin_x, int32_t origin_y); /* 0x004D6250 */
} PharaohMenuScreenOperations;

typedef struct PharaohMenuScreenContext {
    PharaohMenuScreenState *screen;
    PharaohTextSelection *text;
    const PharaohMenuRenderer *renderer;
    const PharaohMainMenuState *menu;
    const PharaohMainMenuSound *sound;
    const PharaohMenuScreenOperations *operations;
    const PharaohMenuRect *game_menu_rects;
} PharaohMenuScreenContext;

void pharaoh_video_clear_display_buffer(uint16_t *pixels,
    uint32_t screen_width, uint32_t screen_height);
void pharaoh_main_menu_draw_background(const PharaohMenuScreenContext *context);
void pharaoh_logo_window_draw(const PharaohMenuScreenContext *context);

#endif
