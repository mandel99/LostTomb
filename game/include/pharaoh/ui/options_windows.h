#ifndef PHARAOH_UI_OPTIONS_WINDOWS_H
#define PHARAOH_UI_OPTIONS_WINDOWS_H

#include <stdint.h>

#include "pharaoh/ui/building_info_draw_live.h"

/* Bind these to the canonical drawing owners named in the comments. */
typedef struct PharaohOptionsWindowOperations {
    void *user_data;
    void (*panel)(void *, int32_t x, int32_t y, int32_t width_blocks,
        int32_t height_blocks);                                        /* 0x00536820 */
    void (*label)(void *, int32_t id, int32_t x, int32_t y, int32_t width_blocks,
        int32_t force, int32_t type, int32_t origin_x, int32_t origin_y); /* 0x004D6480 */
    void (*centered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font_id, uint16_t color, int32_t origin_x,
        int32_t origin_y);                                             /* 0x004D6250 */
    void (*text)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t font_id, uint16_t color, int32_t origin_x, int32_t origin_y); /* 0x004D62F0 */
    void (*number)(void *, int32_t value, char prefix, const char *suffix, int32_t x,
        int32_t y, int32_t font_id, uint16_t color, int32_t origin_x,
        int32_t origin_y);                                             /* 0x004D6860 */
    void (*square_buttons)(void *, int32_t x, int32_t y,
        PharaohSquareButtonRecord *buttons, int32_t count);            /* 0x004256A0 */
    void (*reset_clip)(void *);                                        /* 0x005370D0 */
} PharaohOptionsWindowOperations;

typedef struct PharaohOptionsWindowState {
    const int32_t *origin_x, *origin_y;          /* 0x00E38DA8/0x00E38DA4 */
    const int32_t *focus;                        /* 0x007056C8 */
    const int32_t *font_title, *font_normal, *font_highlight; /* 0x00F56FB4/F8C/FA4 */
    const int32_t *fullscreen;                   /* 0x00E38E5C */
    const uint32_t *game_option_flags;           /* 0x006DE510 */
    const int32_t *game_speed, *scroll_speed;    /* 0x00E38E6C/0x00E38E70 */
    const uint8_t *music_on, *speech_on;         /* 0x00E38E64/0x00E38E65 */
    const uint8_t *effects_on, *city_sounds_on;  /* 0x00E38E63/0x00E38EC0 */
    const int32_t *music_volume, *speech_volume; /* 0x00E38EC8/0x00E38ECC */
    const int32_t *effects_volume, *city_volume; /* 0x00E38EC4/0x00E38ED0 */
    const int32_t *difficulty;                   /* 0x00E39080 */
    const char *percent_suffix;                  /* 0x005E03FC */
    PharaohSquareButtonRecord *difficulty_arrows; /* 0x005C8EE8, 2 records */
    int32_t *display_redraw, *game_redraw;       /* 0x00F53F18/0x00F53F4C */
    int32_t *speed_redraw, *sound_redraw;        /* 0x00F53F20/0x00F53F1C */
} PharaohOptionsWindowState;

/* Complete typed C translations of the option-window draw entries. */
void pharaoh_display_options_draw(const PharaohOptionsWindowState *s,
    const PharaohOptionsWindowOperations *o);                          /* 0x00531190 */
void pharaoh_game_options_draw(const PharaohOptionsWindowState *s,
    const PharaohOptionsWindowOperations *o);                          /* 0x00531480 */
void pharaoh_difficulty_options_draw(const PharaohOptionsWindowState *s,
    const PharaohOptionsWindowOperations *o);                          /* 0x00531BE0 */
void pharaoh_speed_options_draw(const PharaohOptionsWindowState *s,
    const PharaohOptionsWindowOperations *o);                          /* 0x00531CC0 */
void pharaoh_sound_options_draw(const PharaohOptionsWindowState *s,
    const PharaohOptionsWindowOperations *o);                          /* 0x00531EF0 */

#endif
