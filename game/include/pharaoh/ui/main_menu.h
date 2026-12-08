#ifndef PHARAOH_UI_MAIN_MENU_H
#define PHARAOH_UI_MAIN_MENU_H

#include "pharaoh/ui/label_text.h"

enum { PHARAOH_MENU_BUTTON_COUNT = 5 };

typedef struct PharaohMenuRect {
    int16_t left, top, right, bottom;
} PharaohMenuRect;

/* Only the geometry consumed by drawing is projected from GenericButton.
 * Input callbacks and button parameters belong to the input owner. */
extern const PharaohMenuRect pharaoh_front_menu_rects[PHARAOH_MENU_BUTTON_COUNT];
extern const PharaohMenuRect pharaoh_game_menu_rects[PHARAOH_MENU_BUTTON_COUNT];
extern const int32_t pharaoh_front_menu_labels[PHARAOH_MENU_BUTTON_COUNT];
/* The menu music path, native string 0x005761AC. */
extern const char pharaoh_logo_window_music_path[];

typedef struct PharaohMenuRenderer {
    const PharaohLabelRenderer *labels;
    void *context;
    /* Native centered language text and button border raster endpoints. */
    void (*draw_centered)(void *, int32_t group, int32_t text,
        int32_t x, int32_t y, int32_t width, int32_t font, int32_t color); /* 0x004CCB30 */
    void (*draw_border)(void *, int32_t style, int32_t x, int32_t y,
        int32_t width, int32_t height, int32_t selected); /* 0x00536C30 */
} PharaohMenuRenderer;

typedef struct PharaohMainMenuState {
    int32_t focused_button; /* 0x007056C8, one-based focus index */
    int32_t font;           /* 0x00F56F8C */
    int32_t digital_sound_ok; /* 0x00F55B88 */
    uint8_t music_enabled; /* 0x00E38E64 */
    uint8_t can_start;     /* 0x00D3B188 */
    uint8_t has_saves;     /* 0x00D3B18A */
    uint8_t can_continue;  /* 0x00D3B18B */
} PharaohMainMenuState;

typedef struct PharaohMainMenuSound {
    void *context;
    void (*update)(void *, int32_t mode); /* 0x0055F561 */
    /* Native receiver 0x00E92BF8. */
    int32_t (*is_playing)(void *, int32_t channel); /* 0x0055F5A1 */
    void (*play)(void *, const char *path, int32_t channel,
        int32_t flags); /* 0x0055F449 */
} PharaohMainMenuSound;

void pharaoh_menu_draw_centered_rect(const PharaohMenuRenderer *renderer,
    int32_t group, int32_t text, const PharaohMenuRect *rect,
    int32_t font, int32_t color, int32_t dx, int32_t dy);
void pharaoh_menu_draw_border_rect(const PharaohMenuRenderer *renderer,
    int32_t style, const PharaohMenuRect *rect, int32_t selected,
    int32_t dx, int32_t dy);
void pharaoh_front_menu_draw(const PharaohMenuRenderer *renderer,
    const PharaohMainMenuState *state,
    const PharaohMenuRect rects[PHARAOH_MENU_BUTTON_COUNT],
    const int32_t labels[PHARAOH_MENU_BUTTON_COUNT]);
void pharaoh_main_menu_draw_foreground(const PharaohMenuRenderer *renderer,
    const PharaohMainMenuState *state, const PharaohMainMenuSound *sound,
    const PharaohMenuRect rects[PHARAOH_MENU_BUTTON_COUNT]);

#endif
